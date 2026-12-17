#pragma once
#include <exception>
#include <filesystem>
#include <string>
#include <string_view>

namespace logger {
	inline constexpr const char* LOG_FILE = "polyclinic_log.json";

	void setFile(const std::filesystem::path& path);
	const std::filesystem::path& getFile();

	void info(std::string_view event);
	void warning(std::string_view event);
	void error(std::string_view event);
	void exception(const std::exception& error);

	std::string timestamp();
	std::string escapeJson(std::string_view text);
}
