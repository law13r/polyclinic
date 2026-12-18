#include "analytics.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <format>
#include <functional>
#include <iterator>
#include <numeric>
#include <unordered_map>
#include "patient.h"
#include "doctor.h"
#include "appoint.h"

namespace analytics {
	namespace {
		std::string lower(std::string_view text) {
			std::string result(text);
			std::ranges::transform(result, result.begin(), [](unsigned char symbol) { return static_cast<char>(std::tolower(symbol)); });
			return result;
		}

		// the needle must already be in lower case; an empty needle matches everything
		bool containsText(std::string_view haystack, const std::string& needle) {
			return needle.empty() || lower(haystack).find(needle) != std::string::npos;
		}

		bool sameWord(std::string_view value, const std::string& wanted) {
			return wanted.empty() || lower(value) == wanted;
		}

		std::optional<int> birthYear(std::string_view doB) {
			const int year = std::get<0>(dateKey(doB));
			return year == 0 ? std::nullopt : std::optional<int>(year);
		}

		bool inRange(int year, const PatientQuery& query) {
			return (!query.bornFrom || year >= *query.bornFrom) && (!query.bornTo || year <= *query.bornTo);
		}

		template <typename T, typename Projection>
		std::vector<std::shared_ptr<T>> sortedBy(const std::vector<std::shared_ptr<T>>& source, Projection projection, bool descending) {
			std::vector<std::shared_ptr<T>> result;
			result.reserve(source.size());
			std::ranges::copy(source, std::back_inserter(result));
			if (descending)
				std::ranges::stable_sort(result, std::greater<>{}, projection);
			else
				std::ranges::stable_sort(result, std::less<>{}, projection);
			return result;
		}

		std::unordered_map<const Patient*, std::size_t> visitsByPatient(const SystemState& state) {
			std::unordered_map<const Patient*, std::size_t> visits;
			std::ranges::for_each(state.appoints, [&visits](const std::shared_ptr<Appoint>& appoint) {
				if (const auto patient = appoint->getPatient())
					++visits[patient.get()];
				});
			return visits;
		}

		std::string who(const std::shared_ptr<Patient>& patient) {
			return patient ? std::format("{} (patient #{})", patient->getName(), patient->getID()) : "free";
		}
	}

	DateKey dateKey(std::string_view date) {
		std::array<int, 3> parts{};   // day, month, year
		std::size_t begin = 0;
		for (std::size_t index = 0; index < parts.size(); ++index) {
			const bool last = index + 1 == parts.size();
			const std::size_t end = date.find('.', begin);
			if (last != (end == std::string_view::npos))
				return {};
			const std::string_view text = date.substr(begin, last ? std::string_view::npos : end - begin);
			const auto [stop, error] = std::from_chars(text.data(), text.data() + text.size(), parts[index]);
			if (error != std::errc{} || stop != text.data() + text.size())
				return {};
			begin = end + 1;
		}
		return { parts[2], parts[1], parts[0] };
	}

	// ---- search ----

	DoctorList findDoctors(const SystemState& state, const DoctorQuery& query) {
		const std::string speciality = lower(query.speciality);
		const std::string namePart = lower(query.namePart);
		const std::string office = lower(query.office);
		DoctorList result;
		std::ranges::copy_if(state.doctors, std::back_inserter(result), [&](const std::shared_ptr<Doctor>& doctor) {
			return sameWord(doctor->getSpec(), speciality) && containsText(doctor->getName(), namePart) && sameWord(doctor->getOffice(), office);
			});
		return result;
	}

	PatientList findPatients(const SystemState& state, const PatientQuery& query) {
		const std::string namePart = lower(query.namePart);
		const bool byYear = query.bornFrom || query.bornTo;
		PatientList result;
		std::ranges::copy_if(state.patients, std::back_inserter(result), [&](const std::shared_ptr<Patient>& patient) {
			if (!containsText(patient->getName(), namePart))
				return false;
			if (!byYear)
				return true;
			const auto year = birthYear(patient->getDoB());
			return year && inRange(*year, query);
			});
		return result;
	}

	// ---- sorting ----

	DoctorList sortedDoctors(const SystemState& state, DoctorSort field, bool descending) {
		switch (field) {
		case DoctorSort::Name:
			return sortedBy(state.doctors, [](const auto& doctor) { return lower(doctor->getName()); }, descending);
		case DoctorSort::Speciality:
			return sortedBy(state.doctors, [](const auto& doctor) { return lower(doctor->getSpec()); }, descending);
		case DoctorSort::Office:
			return sortedBy(state.doctors, [](const auto& doctor) { return lower(doctor->getOffice()); }, descending);
		case DoctorSort::BusyTime:
			return sortedBy(state.doctors, [](const auto& doctor) { return doctor->calculateBusyMinutes(); }, descending);
		case DoctorSort::Id:
			break;
		}
		return sortedBy(state.doctors, [](const auto& doctor) { return doctor->getID(); }, descending);
	}

	PatientList sortedPatients(const SystemState& state, PatientSort field, bool descending) {
		switch (field) {
		case PatientSort::Name:
			return sortedBy(state.patients, [](const auto& patient) { return lower(patient->getName()); }, descending);
		case PatientSort::BirthDate:
			return sortedBy(state.patients, [](const auto& patient) { return dateKey(patient->getDoB()); }, descending);
		case PatientSort::Id:
			break;
		}
		return sortedBy(state.patients, [](const auto& patient) { return patient->getID(); }, descending);
	}

	// ---- minimum and maximum ----

	PatientExtremes patientExtremes(const SystemState& state) {
		PatientList dated;
		std::ranges::copy_if(state.patients, std::back_inserter(dated), [](const auto& patient) { return !patient->getDoB().empty(); });
		if (dated.empty())
			return {};
		const auto [oldest, youngest] = std::ranges::minmax_element(dated, {}, [](const auto& patient) { return dateKey(patient->getDoB()); });
		return { *oldest, *youngest };
	}

	DoctorExtremes doctorExtremes(const SystemState& state) {
		if (state.doctors.empty())
			return {};
		const auto busyTime = [](const auto& doctor) { return doctor->calculateBusyMinutes(); };
		return { *std::ranges::max_element(state.doctors, {}, busyTime), *std::ranges::min_element(state.doctors, {}, busyTime) };
	}

	// ---- counting ----

	Counts countObjects(const SystemState& state) {
		const auto visits = visitsByPatient(state);
		Counts counts;
		counts.appointments = state.appoints.size();
		counts.booked = static_cast<std::size_t>(std::ranges::count_if(state.appoints, [](const auto& appoint) { return appoint->hasPatient(); }));
		counts.free = static_cast<std::size_t>(std::ranges::count_if(state.appoints, [](const auto& appoint) { return !appoint->hasPatient(); }));
		counts.doctorsWithoutAppoints = static_cast<std::size_t>(std::ranges::count_if(state.doctors, [](const auto& doctor) { return doctor->hasNoAppoints(); }));
		counts.patientsWithoutVisits = static_cast<std::size_t>(std::ranges::count_if(state.patients, [&visits](const auto& patient) { return !visits.contains(patient.get()); }));
		return counts;
	}

	// ---- grouping ----

	std::set<std::string> specialities(const SystemState& state) {
		std::set<std::string> result;
		std::ranges::transform(state.doctors, std::inserter(result, result.end()), [](const auto& doctor) { return doctor->getSpec(); });
		return result;
	}

	std::map<std::string, DoctorList, std::less<>> doctorsBySpeciality(const SystemState& state) {
		std::map<std::string, DoctorList, std::less<>> groups;
		std::ranges::for_each(state.doctors, [&groups](const std::shared_ptr<Doctor>& doctor) { groups[doctor->getSpec()].push_back(doctor); });
		return groups;
	}

	std::map<DateKey, AppointList> appointmentsByDate(const SystemState& state) {
		std::map<DateKey, AppointList> groups;
		std::ranges::for_each(state.appoints, [&groups](const std::shared_ptr<Appoint>& appoint) { groups[dateKey(appoint->getDate())].push_back(appoint); });
		std::ranges::for_each(groups, [](auto& group) {
			std::ranges::stable_sort(group.second, [](const auto& a, const auto& b) { return a->compareByTime(*b) < 0; });
			});
		return groups;
	}

	// ---- output ----

	void listDoctors(std::ostream& out, const DoctorList& doctors) {
		if (doctors.empty()) {
			out << "   (nothing found)\n";
			return;
		}
		std::size_t number = 0;
		std::ranges::for_each(doctors, [&out, &number](const std::shared_ptr<Doctor>& doctor) {
			out << std::format("   {}. [#{}] {} | {} | office {} | {} | busy {} min\n", ++number, doctor->getID(), doctor->getName(),
				doctor->getSpec(), doctor->getOffice(), doctor->getPhone(), doctor->calculateBusyMinutes());
			});
	}

	void listPatients(std::ostream& out, const PatientList& patients) {
		if (patients.empty()) {
			out << "   (nothing found)\n";
			return;
		}
		std::size_t number = 0;
		std::ranges::for_each(patients, [&out, &number](const std::shared_ptr<Patient>& patient) {
			const std::string doB = patient->getDoB();
			out << std::format("   {}. [#{}] {} | born {} | {}\n", ++number, patient->getID(), patient->getName(),
				doB.empty() ? "not set" : doB, patient->getPhone());
			});
	}

	void printExtremes(std::ostream& out, const SystemState& state) {
		const auto [oldest, youngest] = patientExtremes(state);
		const auto [busiest, leastBusy] = doctorExtremes(state);
		out << "   Oldest patient:    " << (oldest ? std::format("{} (born {})", oldest->getName(), oldest->getDoB()) : "no data") << '\n';
		out << "   Youngest patient:  " << (youngest ? std::format("{} (born {})", youngest->getName(), youngest->getDoB()) : "no data") << '\n';
		out << "   Busiest doctor:    " << (busiest ? std::format("{} ({} min)", busiest->getName(), busiest->calculateBusyMinutes()) : "no data") << '\n';
		out << "   Least busy doctor: " << (leastBusy ? std::format("{} ({} min)", leastBusy->getName(), leastBusy->calculateBusyMinutes()) : "no data") << '\n';
	}

	void printCounts(std::ostream& out, const Counts& counts) {
		out << std::format("   Appointments: {} (booked: {}, free: {})\n", counts.appointments, counts.booked, counts.free);
		out << std::format("   Doctors without appointments: {}\n", counts.doctorsWithoutAppoints);
		out << std::format("   Patients without visits: {}\n", counts.patientsWithoutVisits);
	}

	void printDoctorGroups(std::ostream& out, const std::map<std::string, DoctorList, std::less<>>& groups) {
		if (groups.empty())
			out << "   (no doctors)\n";
		std::ranges::for_each(groups, [&out](const auto& group) {
			out << std::format("   {} ({}):\n", group.first, group.second.size());
			std::ranges::for_each(group.second, [&out](const std::shared_ptr<Doctor>& doctor) {
				out << std::format("      [#{}] {}, office {}\n", doctor->getID(), doctor->getName(), doctor->getOffice());
				});
			});
	}

	void printAppointmentGroups(std::ostream& out, const std::map<DateKey, AppointList>& groups) {
		if (groups.empty())
			out << "   (no appointments)\n";
		std::ranges::for_each(groups, [&out](const auto& group) {
			out << std::format("   {} ({}):\n", group.second.front()->getDate(), group.second.size());
			std::ranges::for_each(group.second, [&out](const std::shared_ptr<Appoint>& appoint) {
				out << std::format("      {}  Dr. {} - {}\n", appoint->getTime(), appoint->getDoctor()->getName(),
					who(appoint->hasPatient() ? appoint->getPatient() : nullptr));
				});
			});
	}

	// ---- statistics ----

	namespace {
		void writeAverages(std::ostream& out, const SystemState& state) {
			if (state.doctors.empty()) {
				out << "   Average per doctor: no data\n";
				return;
			}
			const auto doctors = static_cast<double>(state.doctors.size());
			const auto appoints = std::accumulate(state.doctors.begin(), state.doctors.end(), std::size_t{ 0 },
				[](std::size_t sum, const auto& doctor) { return sum + doctor->getAppoints().size(); });
			const auto minutes = std::accumulate(state.doctors.begin(), state.doctors.end(), 0,
				[](int sum, const auto& doctor) { return sum + doctor->calculateBusyMinutes(); });
			out << std::format("   Average per doctor: {:.1f} appointments, {:.1f} min of busy time\n", static_cast<double>(appoints) / doctors, minutes / doctors);
		}

		void writeSpecialities(std::ostream& out, const SystemState& state) {
			out << "   By speciality:\n";
			const auto groups = doctorsBySpeciality(state);
			if (groups.empty())
				out << "     (no data)\n";
			std::ranges::for_each(groups, [&out](const auto& group) {
				const auto booked = std::accumulate(group.second.begin(), group.second.end(), std::size_t{ 0 },
					[](std::size_t sum, const auto& doctor) { return sum + doctor->bookedAppointsCount(); });
				const auto all = std::accumulate(group.second.begin(), group.second.end(), std::size_t{ 0 },
					[](std::size_t sum, const auto& doctor) { return sum + doctor->getAppoints().size(); });
				out << std::format("     {:<20} doctors: {}, appointments: {}, booked: {}\n", group.first, group.second.size(), all, booked);
				});

			std::vector<std::string> all;
			std::ranges::transform(state.doctors, std::back_inserter(all), [](const auto& doctor) { return doctor->getSpec(); });
			const auto distinct = specialities(state);
			if (const auto common = std::ranges::max_element(distinct, {}, [&all](const std::string& speciality) { return std::ranges::count(all, speciality); }); common != distinct.end())
				out << std::format("   Most common speciality: {} ({} doctors)\n", *common, std::ranges::count(all, *common));
		}

		void writeVisits(std::ostream& out, const SystemState& state) {
			const auto visits = visitsByPatient(state);
			const auto best = std::ranges::max_element(state.patients, {}, [&visits](const auto& patient) {
				const auto found = visits.find(patient.get());
				return found == visits.end() ? std::size_t{ 0 } : found->second;
				});
			if (best != state.patients.end() && visits.contains(best->get()))
				out << std::format("   Most visits: {} ({} visits)\n", (*best)->getName(), visits.at(best->get()));
			else
				out << "   Most visits: none\n";
		}

		void writeBusiestDay(std::ostream& out, const SystemState& state) {
			const auto days = appointmentsByDate(state);
			if (const auto busiest = std::ranges::max_element(days, {}, [](const auto& day) { return day.second.size(); }); busiest != days.end())
				out << std::format("   Busiest day: {} ({} appointments)\n", busiest->second.front()->getDate(), busiest->second.size());
			else
				out << "   Busiest day: none\n";
		}
	}

	void writeStatistics(std::ostream& out, const SystemState& state) {
		printCounts(out, countObjects(state));
		writeAverages(out, state);
		writeSpecialities(out, state);
		const auto [busiest, leastBusy] = doctorExtremes(state);
		if (busiest && busiest->calculateBusyMinutes() > 0)
			out << std::format("   Busiest doctor: {} ({} min)\n", busiest->getName(), busiest->calculateBusyMinutes());
		else
			out << "   Busiest doctor: none (no booked appointments)\n";
		writeVisits(out, state);
		const auto [oldest, youngest] = patientExtremes(state);
		if (oldest)
			out << std::format("   Oldest / youngest patient: {} / {}\n", oldest->getName(), youngest->getName());
		writeBusiestDay(out, state);
	}
}
