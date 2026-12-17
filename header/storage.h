#pragma once
#include <filesystem>
#include "lab.h"

// Everything the program keeps between two launches.
struct SystemState {
	std::vector<std::shared_ptr<Patient>> patients;
	std::vector<std::shared_ptr<Doctor>> doctors;
	std::vector<std::shared_ptr<Nurse>> nurses;
	std::vector<std::shared_ptr<Appoint>> appoints;
};

namespace storage {
	inline constexpr const char* STATE_FILE = "polyclinic.dat";
	inline constexpr const char* REPORT_FILE = "polyclinic_report.txt";

	bool fileExists(const std::filesystem::path& path);

	// Checks identifiers, fields, links between objects and the rules of the subject area.
	// Throws the exception of the first violated rule.
	void validate(const SystemState& state);

	// Validates the state and replaces the file (the old file stays intact if anything fails).
	void save(const SystemState& state, const std::filesystem::path& path);

	// Reads the whole file into a NEW state; the caller's state is touched only after full success.
	SystemState load(const std::filesystem::path& path);

	// Text report on the data of the system.
	void writeReport(const SystemState& state, const std::filesystem::path& path);

	// Copies an unreadable state file to "<name>.corrupt" so that it is not lost. Returns false on failure.
	bool backupBrokenFile(const std::filesystem::path& path);
}
