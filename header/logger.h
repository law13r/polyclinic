#pragma once
#include <deque>
#include <exception>
#include <filesystem>
#include <string>
#include <string_view>

// Journal of the program: a JSON file that contains an array of records
//   {"date": "2026-12-17", "time": "14:03:22", "level": "INFO", "event": "..."}
// A record of a caught exception also has the fields "exception" (class name) and "message".
// Logging never throws: if the journal cannot be written, a warning is printed once and the program goes on.
namespace logger {
	inline constexpr const char* LOG_FILE = "polyclinic_log.json";

	void setFile(const std::filesystem::path& path);
	const std::filesystem::path& getFile();

	void info(std::string_view event);
	void warning(std::string_view event);
	void error(std::string_view event);
	void exception(const std::exception& error);

	// The last actions of this run (at most MAX_RECENT), oldest first.
	inline constexpr std::size_t MAX_RECENT = 10;
	const std::deque<std::string>& recentEvents();

	// "YYYY-MM-DD HH:MM:SS" in local time (also used in the text report)
	std::string timestamp();
	std::string escapeJson(std::string_view text);
}
