#include "logger.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <typeinfo>
#include "FileException.h"
#include "CorruptedFileException.h"
#include "AppointmentOccupiedException.h"
#include "AppointmentOverlapException.h"
#include "BrokenLinkException.h"
#include "DuplicateIdException.h"
#include "IncomparableAppointmentsException.h"
#include "IndexOutOfRangeException.h"
#include "InvalidDataException.h"
#include "InvalidInputException.h"
#include "InvalidOperationException.h"
#include "ObjectNotFoundException.h"
#include "EndOfInputException.h"

namespace fs = std::filesystem;

namespace {
	struct LogState {
		fs::path path = logger::LOG_FILE;
		bool failureReported = false;
		// A deque: a new action is added at the end, the oldest one is dropped at the front, both in O(1).
		std::deque<std::string> recent;
	};

	// The only mutable data of the module, reachable through this function instead of a global variable.
	LogState& state() {
		static LogState instance;
		return instance;
	}

	std::string now(const char* pattern) {
		const auto moment = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
		const std::chrono::zoned_time local{ std::chrono::current_zone(), moment };
		return std::vformat(pattern, std::make_format_args(local));
	}

	template <typename T>
	bool is(const std::exception& error) {
		return dynamic_cast<const T*>(&error) != nullptr;
	}

	// Readable class name of the exception (typeid().name() is compiler-specific, e.g. mangled in GCC).
	std::string typeName(const std::exception& error) {
		if (is<CorruptedFileException>(error)) return "CorruptedFileException";
		if (is<FileException>(error)) return "FileException";
		if (is<AppointmentOccupiedException>(error)) return "AppointmentOccupiedException";
		if (is<AppointmentOverlapException>(error)) return "AppointmentOverlapException";
		if (is<BrokenLinkException>(error)) return "BrokenLinkException";
		if (is<DuplicateIdException>(error)) return "DuplicateIdException";
		if (is<IncomparableAppointmentsException>(error)) return "IncomparableAppointmentsException";
		if (is<IndexOutOfRangeException>(error)) return "IndexOutOfRangeException";
		if (is<InvalidDataException>(error)) return "InvalidDataException";
		if (is<InvalidInputException>(error)) return "InvalidInputException";
		if (is<InvalidOperationException>(error)) return "InvalidOperationException";
		if (is<ObjectNotFoundException>(error)) return "ObjectNotFoundException";
		if (is<PolyclinicException>(error)) return "PolyclinicException";
		if (is<EndOfInputException>(error)) return "EndOfInputException";
		std::string name = typeid(error).name();
		for (const std::string_view prefix : { "class ", "struct " })
			if (name.starts_with(prefix))
				name.erase(0, prefix.size());
		return name;
	}

	std::string makeEntry(std::string_view level, std::string_view event, std::string_view exceptionType, std::string_view message) {
		std::string entry = R"(  {"date": ")" + now("{:%Y-%m-%d}")
			+ R"(", "time": ")" + now("{:%H:%M:%S}")
			+ R"(", "level": ")" + std::string(level)
			+ R"(", "event": ")" + logger::escapeJson(event) + '"';
		if (!exceptionType.empty())
			entry += R"(, "exception": ")" + logger::escapeJson(exceptionType)
				+ R"(", "message": ")" + logger::escapeJson(message) + '"';
		entry += '}';
		return entry;
	}

	void createNew(const std::string& entry) {
		const fs::path& path = state().path;
		std::ofstream out(path, std::ios::binary | std::ios::trunc);
		if (!out.is_open())
			throw FileException("cannot open log file for writing", path.string());
		out << "[\n" << entry << "\n]\n";
		out.flush();
		if (!out)
			throw FileException("write error in log file", path.string());
	}

	// Adds the record before the closing bracket of the existing array.
	// Only the tail of the file is read; the old records are not touched.
	// Returns false if the file is not a JSON array (nothing is changed then).
	bool appendToExisting(const std::string& entry, std::streamoff size) {
		const fs::path& path = state().path;
		std::fstream file(path, std::ios::in | std::ios::out | std::ios::binary);
		if (!file.is_open())
			throw FileException("cannot open log file for writing", path.string());

		const std::streamoff tailSize = std::min<std::streamoff>(size, 64);
		const std::streamoff tailStart = size - tailSize;
		std::string tail(static_cast<std::size_t>(tailSize), '\0');
		file.seekg(tailStart);
		file.read(tail.data(), tailSize);
		if (file.gcount() != tailSize)
			throw FileException("read error in log file", path.string());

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
			throw FileException("write error in log file", path.string());
		return true;
	}

	void append(const std::string& entry) {
		const fs::path& path = state().path;
		std::error_code ec;
		if (const auto size = fs::exists(path, ec) ? fs::file_size(path, ec) : 0; !ec && size > 0) {
			if (appendToExisting(entry, static_cast<std::streamoff>(size)))
				return;
			// not a JSON array: keep the old file for the user and start a new journal
			fs::path broken = path;
			broken += ".broken";
			fs::rename(path, broken, ec);
			if (ec)
				throw FileException("log file is damaged and cannot be moved aside", path.string());
		}
		createNew(entry);
	}

	void write(std::string_view level, std::string_view event, std::string_view exceptionType = {}, std::string_view message = {}) {
		LogState& current = state();
		std::string shortText = now("{:%Y-%m-%d %H:%M:%S}") + " [" + std::string(level) + "] " + std::string(event);
		if (!exceptionType.empty())
			shortText += ": " + std::string(exceptionType) + ": " + std::string(message);
		current.recent.push_back(std::move(shortText));
		if (current.recent.size() > logger::MAX_RECENT)
			current.recent.pop_front();
		try {
			append(makeEntry(level, event, exceptionType, message));
			current.failureReported = false;
		}
		catch (const FileException& error) {
			if (!current.failureReported)
				std::cerr << "Warning: the log file is not available: " << error.what() << '\n';
			current.failureReported = true;
		}
	}
}

namespace logger {
	void setFile(const fs::path& path) {
		state().path = path;
		state().failureReported = false;
	}

	const fs::path& getFile() {
		return state().path;
	}

	const std::deque<std::string>& recentEvents() {
		return state().recent;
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
		return now("{:%Y-%m-%d %H:%M:%S}");
	}

	std::string escapeJson(std::string_view text) {
		std::string result;
		result.reserve(text.size());
		for (const unsigned char symbol : text) {
			switch (symbol) {
			case '"':  result += R"(\")"; break;
			case '\\': result += R"(\\)"; break;
			case '\n': result += R"(\n)"; break;
			case '\r': result += R"(\r)"; break;
			case '\t': result += R"(\t)"; break;
			case '\b': result += R"(\b)"; break;
			case '\f': result += R"(\f)"; break;
			default:
				if (symbol < 0x20)
					result += std::format(R"(\u{:04x})", static_cast<unsigned>(symbol));
				else
					result += static_cast<char>(symbol);
			}
		}
		return result;
	}
}
