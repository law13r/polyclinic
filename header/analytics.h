#pragma once
#include <map>
#include <memory>
#include <optional>
#include <ostream>
#include <set>
#include <string>
#include <tuple>
#include <vector>
#include "storage.h"

// Search, sorting, extreme values, counting, grouping and statistics over the data of the system.
//
// Why these containers:
//   std::vector                        the main lists (patients, doctors, appointments) and every result list:
//                                      the order of creation is the order the user sees, items are picked by the
//                                      number in a menu (random access), scanning is sequential, push_back is cheap.
//   std::map<std::string, ...>         doctors by speciality: keys are unique and come out in alphabetical order.
//   std::map<DateKey, ...>             appointments by day: the tuple (year, month, day) makes the days come out
//                                      in chronological order (a plain "dd.mm.yyyy" string would not).
//   std::set<std::string>              distinct specialities: uniqueness and sorting without extra code.
//   std::unordered_map<const Patient*> number of visits per patient: only "find by key" and "count" are needed,
//                                      the order is not, so hashing (O(1)) is the better fit than a tree.
//   std::deque<std::string>            (in logger) the last actions: items are added at the end and the oldest one
//                                      is dropped from the front, both ends in O(1).
namespace analytics {
	using DoctorList = std::vector<std::shared_ptr<Doctor>>;
	using PatientList = std::vector<std::shared_ptr<Patient>>;
	using AppointList = std::vector<std::shared_ptr<Appoint>>;
	using DateKey = std::tuple<int, int, int>;   // year, month, day; {0, 0, 0} if the text is not a date

	// An empty criterion is ignored, the others are combined with "and". Text is compared without regard to case.
	struct DoctorQuery {
		std::string speciality;   // whole word
		std::string namePart;     // part of the name
		std::string office;       // whole word
	};

	struct PatientQuery {
		std::string namePart;
		std::optional<int> bornFrom;   // year of birth, inclusive
		std::optional<int> bornTo;
	};

	enum class DoctorSort { Id, Name, Speciality, Office, BusyTime };
	enum class PatientSort { Id, Name, BirthDate };

	struct PatientExtremes {
		std::shared_ptr<Patient> oldest;
		std::shared_ptr<Patient> youngest;
	};

	struct DoctorExtremes {
		std::shared_ptr<Doctor> busiest;
		std::shared_ptr<Doctor> leastBusy;
	};

	struct Counts {
		std::size_t appointments = 0;
		std::size_t booked = 0;
		std::size_t free = 0;
		std::size_t doctorsWithoutAppoints = 0;
		std::size_t patientsWithoutVisits = 0;
	};

	DateKey dateKey(std::string_view date);

	DoctorList findDoctors(const SystemState& state, const DoctorQuery& query);
	PatientList findPatients(const SystemState& state, const PatientQuery& query);

	// The lists of the system are not changed: the result is a sorted copy.
	DoctorList sortedDoctors(const SystemState& state, DoctorSort field, bool descending);
	PatientList sortedPatients(const SystemState& state, PatientSort field, bool descending);

	PatientExtremes patientExtremes(const SystemState& state);   // empty pointers if no patient has a date of birth
	DoctorExtremes doctorExtremes(const SystemState& state);     // empty pointers if there are no doctors

	Counts countObjects(const SystemState& state);

	std::set<std::string> specialities(const SystemState& state);
	std::map<std::string, DoctorList, std::less<>> doctorsBySpeciality(const SystemState& state);
	std::map<DateKey, AppointList> appointmentsByDate(const SystemState& state);

	void listDoctors(std::ostream& out, const DoctorList& doctors);
	void listPatients(std::ostream& out, const PatientList& patients);
	void printExtremes(std::ostream& out, const SystemState& state);
	void printCounts(std::ostream& out, const Counts& counts);
	void printDoctorGroups(std::ostream& out, const std::map<std::string, DoctorList, std::less<>>& groups);
	void printAppointmentGroups(std::ostream& out, const std::map<DateKey, AppointList>& groups);
	void writeStatistics(std::ostream& out, const SystemState& state);
}
