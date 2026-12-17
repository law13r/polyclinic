#include "logger.h"
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <typeinfo>
#include "FileException.h"
#include "CorruptedFileException.h"

#if defined(__has_include)
#if __has_include(<cxxabi.h>)
#include <cxxabi.h>
#define POLYCLINIC_HAS_CXXABI 1
#endif
#endif

namespace fs = std::filesystem;

namespace {
	fs::path logPath = logger::LOG_FILE;
	bool failureReported = false;

	std::tm localNow() {
		const std::time_t now = std::time(nullptr);
		std::tm local{};
#ifdef _WIN32
		localtime_s(&local, &now);
#else
		localtime_r(&now, &local);
#endif
		return local;
	}

	std::string typeName(const std::exception& error) {
		std::string name = typeid(error).name();
#ifdef POLYCLINIC_HAS_CXXABI
		int status = 0;
		char* demangled = abi::__cxa_demangle(name.c_str(), nullptr, nullptr, &status);
		if (status == 0 && demangled)
			name = demangled;
		std::free(demangled);
#endif
		for (const std::string_view prefix : { "class ", "struct " })
			if (name.starts_with(prefix))
				name.erase(0, prefix.size());
		return name;
	}

	std::string makeEntry(std::string_view level, std::string_view event, std::string_view exceptionType, std::string_view message) {
		const std::tm now = localNow();
		std::ostringstream entry;
		entry << "  {\"date\": \"" << std::put_time(&now, "%Y-%m-%d")
			<< "\", \"time\": \"" << std::put_time(&now, "%H:%M:%S")
			<< "\", \"level\": \"" << level
			<< "\", \"event\": \"" << logger::escapeJson(event) << '"';
		if (!exceptionType.empty())
			entry << ", \"exception\": \"" << logger::escapeJson(exceptionType)
				<< "\", \"message\": \"" << logger::escapeJson(message) << '"';
		entry << '}';
		return entry.str();
	}

	void createNew(const std::string& entry) {
		std::ofstream out(logPath, std::ios::binary | std::ios::trunc);
		if (!out.is_open())
			throw FileException("cannot open log file for writing", logPath.string());
		out << "[\n" << entry << "\n]\n";
		out.flush();
		if (!out)
			throw FileException("write error in log file", logPath.string());
	}

	bool appendToExisting(const std::string& entry, std::streamoff size) {
		std::fstream file(logPath, std::ios::in | std::ios::out | std::ios::binary);
		if (!file.is_open())
			throw FileException("cannot open log file for writing", logPath.string());

		const std::streamoff tailSize = std::min<std::streamoff>(size, 64);
		const std::streamoff tailStart = size - tailSize;
		std::string tail(static_cast<std::size_t>(tailSize), '\0');
		file.seekg(tailStart);
		file.read(tail.data(), tailSize);
		if (file.gcount() != tailSize)
			throw FileException("read error in log file", logPath.string());

		const auto closing = tail.find_last_not_of(" \t\r\n");
		if (closing == std::string::npos || tail[closing] != ']' || closing == 0)
			return false;
		const auto previous = tail.find_last_not_of(" \t\r\n", closing - 1);
		if (previous == std::string::npos)
			return false;
		const bool emptyArray = tail[previous] == '[';

		file.clear();
		file.seekp(tailStart + static_cast<std::streamoff>(previous) + 1);
		file << (emptyArray ? "\n" : ",\n") << entry << "\n]\n";
		file.flush();
		if (!file)
			throw FileException("write error in log file", logPath.string());
		return true;
	}

	void append(const std::string& entry) {
		std::error_code ec;
		const auto size = fs::exists(logPath, ec) ? fs::file_size(logPath, ec) : 0;
		if (!ec && size > 0) {
			if (appendToExisting(entry, static_cast<std::streamoff>(size)))
				return;
			fs::path broken = logPath;
			broken += ".broken";
			fs::rename(logPath, broken, ec);
			if (ec)
				throw FileException("log file is damaged and cannot be moved aside", logPath.string());
		}
		createNew(entry);
	}

	void write(std::string_view level, std::string_view event, std::string_view exceptionType = {}, std::string_view message = {}) {
		try {
			append(makeEntry(level, event, exceptionType, message));
			failureReported = false;
		}
		catch (const std::exception& error) {
			if (!failureReported)
				std::cerr << "Warning: the log file is not available: " << error.what() << '\n';
			failureReported = true;
		}
	}
}

namespace logger {
	void setFile(const fs::path& path) {
		logPath = path;
		failureReported = false;
	}

	const fs::path& getFile() {
		return logPath;
	}

	void info(std::string_view event) {
		write("INFO", event);
	}

	void warning(std::string_view event) {
		write("WARNING", event);
	}

	void error(std::string_view event) {
		write("ERROR", event);
	}

	void exception(const std::exception& error) {
		write("ERROR", "Exception caught", typeName(error), error.what());
	}

	std::string timestamp() {
		const std::tm now = localNow();
		std::ostringstream text;
		text << std::put_time(&now, "%Y-%m-%d %H:%M:%S");
		return text.str();
	}

	std::string escapeJson(std::string_view text) {
		std::string result;
		result.reserve(text.size());
		for (const unsigned char symbol : text) {
			switch (symbol) {
			case '"':  result += "\\\""; break;
			case '\\': result += "\\\\"; break;
			case '\n': result += "\\n"; break;
			case '\r': result += "\\r"; break;
			case '\t': result += "\\t"; break;
			case '\b': result += "\\b"; break;
			case '\f': result += "\\f"; break;
			default:
				if (symbol < 0x20)
					result += std::format("\\u{:04x}", static_cast<unsigned>(symbol));
				else
					result += static_cast<char>(symbol);
			}
		}
		return result;
	}
}
