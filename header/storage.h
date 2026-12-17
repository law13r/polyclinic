#pragma once
#include <filesystem>
#include "lab.h"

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

	void validate(const SystemState& state);

	void save(const SystemState& state, const std::filesystem::path& path);

	SystemState load(const std::filesystem::path& path);

	void writeReport(const SystemState& state, const std::filesystem::path& path);

	bool backupBrokenFile(const std::filesystem::path& path);
}
