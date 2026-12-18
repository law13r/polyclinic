#include "storage.h"
#include <array>
#include <charconv>
#include <fstream>
#include <iterator>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <system_error>
#include <unordered_map>
#include <unordered_set>
#include "patient.h"
#include "doctor.h"
#include "nurse.h"
#include "appoint.h"
#include "logger.h"
#include "InvalidDataException.h"
#include "DuplicateIdException.h"
#include "ObjectNotFoundException.h"
#include "BrokenLinkException.h"
#include "AppointmentOverlapException.h"
#include "FileException.h"
#include "CorruptedFileException.h"

// ---------------------------------------------------------------------------
// File format (text, one record per line, strings in double quotes):
//
//   POLYCLINIC-STATE 1
//   COUNTS <patients> <doctors> <nurses> <appointments>
//   PATIENT <id> "<name>" "<date of birth>" "<phone>"
//   DOCTOR  <id> "<name>" "<speciality>" "<office>" "<phone>"
//   NURSE   <id> "<name>" "<office>" "<phone>" <doctor id or -1>
//   APPOINT <id> <doctor id> <patient id or -1> "<date>" "<time>"
//   LINKS   <DOCTOR|PATIENT|NURSE> <owner id> <appointment id> <appointment id> ...
//   END
//
// The order of the sections is fixed (a record may refer only to the records above it).
// LINKS keeps the personal lists of appointments in their original order.
// ---------------------------------------------------------------------------

namespace fs = std::filesystem;

namespace {
	constexpr std::string_view FORMAT_NAME = "POLYCLINIC-STATE";
	constexpr int FORMAT_VERSION = 1;
	constexpr int NO_LINK = -1;
	// Value that the program itself puts into the fields of a freshly created object
	// (see Patient(int), Doctor(int), Nurse(int)); the empty date of birth plays the same role.
	constexpr std::string_view PLACEHOLDER = "default";

	// ----- checks of single objects -----

	void checkText(std::string_view field, std::string_view value) {
		if (value.find_first_of("\r\n") != std::string_view::npos)
			throw InvalidDataException(field, value, "line breaks cannot be stored in the file");
	}

	void checkNotBlank(std::string_view field, const std::string& value) {
		checkText(field, value);
		if (isBlank(value))
			throw InvalidDataException(field, value, std::format("{} must not be empty", field));
	}

	void checkPerson(const Person& person) {
		if (person.getID() < 0)
			throw InvalidDataException("ID", std::to_string(person.getID()), "ID must not be negative");
		checkNotBlank("name", person.getName());
		const std::string phone = person.getPhone();
		checkText("phone", phone);
		if (phone != PLACEHOLDER && !phoneisValid(phone))
			throw InvalidDataException("phone", phone, "expected 11 digits starting with 8");
	}

	void checkPatient(const Patient& patient) {
		checkPerson(patient);
		const std::string doB = patient.getDoB();
		checkText("date of birth", doB);
		if (!doB.empty() && !dateisValid(doB))
			throw InvalidDataException("date of birth", doB, "expected an existing date in the format dd.mm.yyyy");
	}

	void checkDoctor(const Doctor& doctor) {
		checkPerson(doctor);
		checkNotBlank("speciality", doctor.getSpec());
		checkNotBlank("office", doctor.getOffice());
	}

	void checkNurse(const Nurse& nurse) {
		checkPerson(nurse);
		checkNotBlank("office", nurse.getOffice());
	}

	void checkAppoint(const Appoint& appoint) {
		const std::string date = appoint.getDate();
		const std::string time = appoint.getTime();
		if (!dateisValid(date))
			throw InvalidDataException("date", date, "expected an existing date in the format dd.mm.yyyy");
		if (!timeisValid(time))
			throw InvalidDataException("time", time, "expected a time in the format hh:mm");
	}

	template <typename T>
	void checkUniqueIds(const std::vector<std::shared_ptr<T>>& list, std::string_view entity) {
		std::set<int> ids;
		for (const auto& item : list) {
			if (!item)
				throw ObjectNotFoundException(std::format("{} list contains an empty element", entity));
			if (!ids.insert(item->getID()).second)
				throw DuplicateIdException(entity, item->getID());
		}
	}

	template <typename T>
	bool isListed(const std::vector<std::shared_ptr<T>>& list, const std::shared_ptr<T>& item) {
		return item && std::ranges::find(list, item) != list.end();
	}

	template <typename T>
	std::shared_ptr<T> findById(const std::vector<std::shared_ptr<T>>& list, int id, std::string_view entity) {
		const auto found = std::ranges::find_if(list, [id](const std::shared_ptr<T>& item) { return item->getID() == id; });
		if (found == list.end())
			throw ObjectNotFoundException(entity, id);
		return *found;
	}

	std::string describe(const Appoint& appoint) {
		return std::format("{} {}", appoint.getDate(), appoint.getTime());
	}

	// ----- writing files -----

	// The new content goes to "<name>.tmp" first and replaces the target only after a successful write,
	// so a failure in the middle never destroys the previous file.
	void writeFileAtomically(const fs::path& target, const std::string& content) {
		fs::path temporary = target;
		temporary += ".tmp";
		{
			std::ofstream out(temporary, std::ios::trunc);
			if (!out.is_open())
				throw FileException("cannot open the file for writing", temporary.string());
			out << content;
			out.flush();
			if (!out) {
				out.close();
				std::error_code ignored;
				fs::remove(temporary, ignored);
				throw FileException("write error in the file", temporary.string());
			}
		}
		std::error_code ec;
		fs::rename(temporary, target, ec);
		if (ec) {
			std::error_code ignored;
			fs::remove(temporary, ignored);
			throw FileException(std::format("cannot replace the file ({})", ec.message()), target.string());
		}
	}

	void writeState(std::ostream& out, const SystemState& state) {
		std::unordered_map<const Appoint*, std::size_t> appointId;
		for (std::size_t i = 0; i < state.appoints.size(); ++i)
			appointId.emplace(state.appoints[i].get(), i);

		out << FORMAT_NAME << ' ' << FORMAT_VERSION << '\n';
		out << "COUNTS " << state.patients.size() << ' ' << state.doctors.size() << ' '
			<< state.nurses.size() << ' ' << state.appoints.size() << '\n';

		for (const auto& patient : state.patients)
			out << "PATIENT " << patient->getID() << ' ' << std::quoted(patient->getName()) << ' '
				<< std::quoted(patient->getDoB()) << ' ' << std::quoted(patient->getPhone()) << '\n';

		for (const auto& doctor : state.doctors)
			out << "DOCTOR " << doctor->getID() << ' ' << std::quoted(doctor->getName()) << ' '
				<< std::quoted(doctor->getSpec()) << ' ' << std::quoted(doctor->getOffice()) << ' '
				<< std::quoted(doctor->getPhone()) << '\n';

		for (const auto& nurse : state.nurses) {
			const auto doctor = nurse->getDoctor();
			out << "NURSE " << nurse->getID() << ' ' << std::quoted(nurse->getName()) << ' '
				<< std::quoted(nurse->getOffice()) << ' ' << std::quoted(nurse->getPhone()) << ' '
				<< (doctor ? doctor->getID() : NO_LINK) << '\n';
		}

		for (const auto& appoint : state.appoints) {
			const auto patient = appoint->hasPatient() ? appoint->getPatient() : nullptr;
			out << "APPOINT " << appointId.at(appoint.get()) << ' ' << appoint->getDoctor()->getID() << ' '
				<< (patient ? patient->getID() : NO_LINK) << ' ' << std::quoted(appoint->getDate()) << ' '
				<< std::quoted(appoint->getTime()) << '\n';
		}

		const auto writeLinks = [&](std::string_view kind, const Person& owner) {
			const auto list = owner.getAppoints();
			if (list.empty())
				return;
			out << "LINKS " << kind << ' ' << owner.getID();
			for (const auto& appoint : list)
				out << ' ' << appointId.at(appoint.get());
			out << '\n';
		};
		for (const auto& doctor : state.doctors)
			writeLinks("DOCTOR", *doctor);
		for (const auto& patient : state.patients)
			writeLinks("PATIENT", *patient);
		for (const auto& nurse : state.nurses)
			writeLinks("NURSE", *nurse);

		out << "END\n";
	}

	// ----- reading files -----

	class StateReader {
	private:
		enum Rank { Header, Counts, Patients, Doctors, Nurses, Appoints, Links, End };

		std::string fileName;
		std::size_t lineNo = 0;
		SystemState state;
		std::unordered_map<int, std::shared_ptr<Appoint>> appointById;
		std::set<std::pair<std::string, int>> linkedOwners;
		std::array<std::size_t, 4> expected{};
		int rank = Header;
		bool sawHeader = false;
		bool sawCounts = false;
		bool sawEnd = false;

		[[noreturn]] void fail(std::string_view reason) const {
			throw CorruptedFileException(fileName, lineNo, reason);
		}

		std::string word(std::istringstream& line, std::string_view what) const {
			std::string result;
			if (!(line >> result))
				fail(std::format("{} is missing", what));
			return result;
		}

		int integer(std::istringstream& line, std::string_view what) const {
			const std::string token = word(line, what);
			int value = 0;
			const auto [end, ec] = std::from_chars(token.data(), token.data() + token.size(), value);
			if (ec != std::errc{} || end != token.data() + token.size())
				fail(std::format("{} must be a whole number, found \"{}\"", what, token));
			return value;
		}

		std::string text(std::istringstream& line, std::string_view what) const {
			line >> std::ws;
			std::string value;
			if (line.peek() != '"' || !(line >> std::quoted(value)))
				fail(std::format("{} must be a string in double quotes", what));
			return value;
		}

		void endOfLine(std::istringstream& line) const {
			line >> std::ws;
			if (line.peek() != std::char_traits<char>::eof())
				fail("unexpected data at the end of the line");
		}

		static void checkId(int id) {
			if (id < 0)
				throw InvalidDataException("ID", std::to_string(id), "ID must not be negative");
		}

		void readHeader(std::istringstream& line, const std::string& keyword) {
			if (keyword != FORMAT_NAME)
				fail("this is not a polyclinic state file (the header is missing)");
			if (const int version = integer(line, "format version"); version != FORMAT_VERSION)
				fail(std::format("unsupported format version {} (expected {})", version, FORMAT_VERSION));
			endOfLine(line);
			sawHeader = true;
		}

		void readCounts(std::istringstream& line) {
			for (auto& count : expected) {
				const int value = integer(line, "record count");
				if (value < 0)
					fail("record count must not be negative");
				count = static_cast<std::size_t>(value);
			}
			endOfLine(line);
			sawCounts = true;
		}

		void readPatient(std::istringstream& line) {
			const int id = integer(line, "patient ID");
			const std::string name = text(line, "name");
			const std::string doB = text(line, "date of birth");
			const std::string phone = text(line, "phone");
			endOfLine(line);

			checkId(id);
			if (patientExist(state.patients, id))
				throw DuplicateIdException("Patient", id);
			auto patient = std::make_shared<Patient>(id);
			if (name != PLACEHOLDER)
				patient->setName(name);
			if (!doB.empty())
				patient->setDoB(doB);
			if (phone != PLACEHOLDER)
				patient->setPhone(phone);
			state.patients.push_back(patient);
		}

		void readDoctor(std::istringstream& line) {
			const int id = integer(line, "doctor ID");
			const std::string name = text(line, "name");
			const std::string speciality = text(line, "speciality");
			const std::string office = text(line, "office");
			const std::string phone = text(line, "phone");
			endOfLine(line);

			checkId(id);
			if (std::ranges::any_of(state.doctors, [id](const auto& doctor) { return doctor->getID() == id; }))
				throw DuplicateIdException("Doctor", id);
			auto doctor = std::make_shared<Doctor>(id);
			if (name != PLACEHOLDER)
				doctor->setName(name);
			if (speciality != PLACEHOLDER)
				doctor->setSpec(speciality);
			if (office != PLACEHOLDER)
				doctor->setOffice(office);
			if (phone != PLACEHOLDER)
				doctor->setPhone(phone);
			state.doctors.push_back(doctor);
		}

		void readNurse(std::istringstream& line) {
			const int id = integer(line, "nurse ID");
			const std::string name = text(line, "name");
			const std::string office = text(line, "office");
			const std::string phone = text(line, "phone");
			const int doctorId = integer(line, "doctor ID");
			endOfLine(line);

			checkId(id);
			if (std::ranges::any_of(state.nurses, [id](const auto& nurse) { return nurse->getID() == id; }))
				throw DuplicateIdException("Nurse", id);
			if (doctorId < NO_LINK)
				throw InvalidDataException("doctor ID", std::to_string(doctorId), "use -1 for a nurse without a doctor");
			auto nurse = std::make_shared<Nurse>(id);
			if (name != PLACEHOLDER)
				nurse->setName(name);
			if (office != PLACEHOLDER)
				nurse->setOffice(office);
			if (phone != PLACEHOLDER)
				nurse->setPhone(phone);
			if (doctorId != NO_LINK)
				nurse->setDoctor(findById(state.doctors, doctorId, "Doctor"));
			state.nurses.push_back(nurse);
		}

		void readAppoint(std::istringstream& line) {
			const int id = integer(line, "appointment ID");
			const int doctorId = integer(line, "doctor ID");
			const int patientId = integer(line, "patient ID");
			const std::string date = text(line, "date");
			const std::string time = text(line, "time");
			endOfLine(line);

			checkId(id);
			if (appointById.contains(id))
				throw DuplicateIdException("Appointment", id);
			if (patientId < NO_LINK)
				throw InvalidDataException("patient ID", std::to_string(patientId), "use -1 for a free appointment");
			const auto doctor = findById(state.doctors, doctorId, "Doctor");
			const auto patient = patientId == NO_LINK ? nullptr : findById(state.patients, patientId, "Patient");
			// the constructor checks the date and the time
			auto appoint = patient ? std::make_shared<Appoint>(doctor, patient, date, time) : std::make_shared<Appoint>(doctor, date, time);
			if (appointsOverlap(*appoint, state.appoints))
				throw AppointmentOverlapException(doctor->getName(), date, time);
			appointById.try_emplace(id, appoint);
			state.appoints.push_back(appoint);
		}

		void readLinks(std::istringstream& line) {
			const std::string kind = word(line, "owner type");
			const int ownerId = integer(line, "owner ID");

			std::shared_ptr<Person> owner;
			if (kind == "DOCTOR")
				owner = findById(state.doctors, ownerId, "Doctor");
			else if (kind == "PATIENT")
				owner = findById(state.patients, ownerId, "Patient");
			else if (kind == "NURSE")
				owner = findById(state.nurses, ownerId, "Nurse");
			else
				fail(std::format("unknown owner type \"{}\"", kind));
			if (!linkedOwners.emplace(kind, ownerId).second)
				fail(std::format("the list of appointments of {} {} is given twice", kind, ownerId));

			std::vector<std::shared_ptr<Appoint>> list;
			line >> std::ws;
			while (line.peek() != std::char_traits<char>::eof()) {
				const int appointId = integer(line, "appointment ID");
				const auto found = appointById.find(appointId);
				if (found == appointById.end())
					throw ObjectNotFoundException("Appointment", appointId);
				list.push_back(found->second);
				line >> std::ws;
			}
			if (list.empty())
				fail("the list of appointments is empty");
			for (const auto& appoint : list)
				*owner += appoint;   // refuses a repeated appointment
		}

		void readEnd(std::istringstream& line) {
			endOfLine(line);
			if (const std::array<std::size_t, 4> found{ state.patients.size(), state.doctors.size(), state.nurses.size(), state.appoints.size() }; found != expected)
				fail(std::format("COUNTS says {}/{}/{}/{} (patients/doctors/nurses/appointments), but the file holds {}/{}/{}/{}",
					expected[0], expected[1], expected[2], expected[3], found[0], found[1], found[2], found[3]));
			sawEnd = true;
		}

		void handleLine(const std::string& rawLine) {
			std::istringstream line(rawLine);
			std::string keyword;
			if (!(line >> keyword) || keyword.front() == '#')
				return;   // blank line or comment
			if (sawEnd)
				fail("data after the END record");
			if (!sawHeader) {
				readHeader(line, keyword);
				return;
			}

			static const std::map<std::string, Rank, std::less<>> ranks{
				{ "COUNTS", Counts }, { "PATIENT", Patients }, { "DOCTOR", Doctors }, { "NURSE", Nurses },
				{ "APPOINT", Appoints }, { "LINKS", Links }, { "END", End } };
			const auto known = ranks.find(keyword);
			if (known == ranks.end())
				fail(std::format("unknown record type \"{}\"", keyword));
			if (known->second < rank)
				fail(std::format("record {} is out of order", keyword));
			if (!sawCounts && known->second != Counts)
				fail("the COUNTS record must follow the header");
			if (sawCounts && known->second == Counts)
				fail("the COUNTS record is given twice");
			rank = known->second;

			switch (known->second) {
			case Counts:   readCounts(line); break;
			case Patients: readPatient(line); break;
			case Doctors:  readDoctor(line); break;
			case Nurses:   readNurse(line); break;
			case Appoints: readAppoint(line); break;
			case Links:    readLinks(line); break;
			case End:      readEnd(line); break;
			default:       fail("unexpected record");
			}
		}
	public:
		explicit StateReader(std::string name) : fileName(std::move(name)) {}

		SystemState read(std::istream& in) {
			std::string line;
			while (std::getline(in, line)) {
				++lineNo;
				if (!line.empty() && line.back() == '\r')
					line.pop_back();
				try {
					handleLine(line);
				}
				catch (const CorruptedFileException&) {
					throw;
				}
				catch (const PolyclinicException& error) {
					fail(error.what());
				}
			}
			if (in.bad() || !in.eof())
				throw FileException("read error in the file", fileName);
			if (!sawHeader)
				fail("the file is empty");
			if (!sawEnd)
				fail("the END record is missing (the file is cut off)");

			lineNo = 0;
			try {
				storage::validate(state);
			}
			catch (const PolyclinicException& error) {
				fail(error.what());
			}
			return std::move(state);
		}
	};
}

// ---------------------------------------------------------------------------
// Report
// ---------------------------------------------------------------------------

namespace {
	using AppointList = std::vector<std::shared_ptr<Appoint>>;

	AppointList sortedByTime(AppointList list) {
		std::ranges::stable_sort(list, [](const std::shared_ptr<Appoint>& a, const std::shared_ptr<Appoint>& b) {
			return a->compareByTime(*b) < 0;
			});
		return list;
	}

	std::string patientLabel(const std::shared_ptr<Patient>& patient) {
		return patient ? std::format("{} (patient #{})", patient->getName(), patient->getID()) : "free";
	}

	void writeSummary(std::ostream& out, const SystemState& state) {
		const auto booked = static_cast<std::size_t>(std::ranges::count_if(state.appoints, [](const auto& appoint) { return appoint->hasPatient(); }));
		out << "1. SUMMARY\n";
		out << std::format("   Patients:      {}\n", state.patients.size());
		out << std::format("   Doctors:       {}\n", state.doctors.size());
		out << std::format("   Nurses:        {}\n", state.nurses.size());
		out << std::format("   Appointments:  {} (booked: {}, free: {})\n\n", state.appoints.size(), booked, state.appoints.size() - booked);
	}

	void writeDoctor(std::ostream& out, const Doctor& doctor) {
		const auto list = doctor.getAppoints();
		out << std::format("   [#{}] {}\n", doctor.getID(), doctor.getName());
		out << std::format("        speciality: {}, office: {}, phone: {}\n", doctor.getSpec(), doctor.getOffice(), doctor.getPhone());
		out << std::format("        appointments: {} (booked: {}), busy time: {} min\n", list.size(), doctor.bookedAppointsCount(), doctor.calculateBusyMinutes());
		for (const auto& appoint : sortedByTime(list))
			out << std::format("          {}  {}\n", describe(*appoint), patientLabel(appoint->hasPatient() ? appoint->getPatient() : nullptr));
	}

	void writePatient(std::ostream& out, const SystemState& state, const std::shared_ptr<Patient>& patient) {
		AppointList visits;
		std::ranges::copy_if(state.appoints, std::back_inserter(visits), [&patient](const auto& appoint) { return appoint->getPatient() == patient; });
		const std::string doB = patient->getDoB();
		out << std::format("   [#{}] {}\n", patient->getID(), patient->getName());
		out << std::format("        date of birth: {}, phone: {}\n", doB.empty() ? "not set" : doB, patient->getPhone());
		out << std::format("        booked appointments: {}\n", visits.size());
		for (const auto& appoint : sortedByTime(visits)) {
			const auto doctor = appoint->getDoctor();
			out << std::format("          {}  Dr. {} ({}, office {})\n", describe(*appoint), doctor->getName(), doctor->getSpec(), doctor->getOffice());
		}
	}

	void writeNurse(std::ostream& out, const Nurse& nurse) {
		const auto doctor = nurse.getDoctor();
		out << std::format("   [#{}] {}\n", nurse.getID(), nurse.getName());
		out << std::format("        office: {}, phone: {}, doctor: {}\n", nurse.getOffice(), nurse.getPhone(), doctor ? doctor->getName() : "none");
		out << std::format("        busy time: {} min\n", nurse.calculateBusyMinutes());
	}

	template <typename T, typename Writer>
	void writeSection(std::ostream& out, std::string_view title, const std::vector<std::shared_ptr<T>>& items, Writer writer) {
		out << title << '\n';
		if (items.empty())
			out << "   (none)\n";
		for (const auto& item : items)
			writer(out, item);
	}

	void writeSpecialityStatistics(std::ostream& out, const SystemState& state) {
		struct Row { std::size_t doctors = 0; std::size_t appoints = 0; std::size_t booked = 0; };
		std::map<std::string, Row, std::less<>> bySpeciality;
		for (const auto& doctor : state.doctors) {
			Row& row = bySpeciality[doctor->getSpec()];
			++row.doctors;
			row.appoints += doctor->getAppoints().size();
			row.booked += doctor->bookedAppointsCount();
		}
		out << "   By speciality:\n";
		if (bySpeciality.empty())
			out << "     (no data)\n";
		for (const auto& [speciality, row] : bySpeciality)
			out << std::format("     {:<20} doctors: {}, appointments: {}, booked: {}\n", speciality, row.doctors, row.appoints, row.booked);
	}

	void writeBusiestDoctor(std::ostream& out, const SystemState& state) {
		if (const auto busiest = std::ranges::max_element(state.doctors, {}, [](const auto& doctor) { return doctor->calculateBusyMinutes(); });
			busiest != state.doctors.end() && (*busiest)->calculateBusyMinutes() > 0)
			out << std::format("   Busiest doctor: {} ({} min)\n", (*busiest)->getName(), (*busiest)->calculateBusyMinutes());
		else
			out << "   Busiest doctor: none (no booked appointments)\n";
	}

	void writeMostVisits(std::ostream& out, const SystemState& state) {
		std::map<int, std::size_t> visitsByPatient;
		for (const auto& appoint : state.appoints)
			if (const auto patient = appoint->getPatient())
				++visitsByPatient[patient->getID()];
		if (const auto most = std::ranges::max_element(visitsByPatient, {}, [](const auto& entry) { return entry.second; }); most != visitsByPatient.end())
			out << std::format("   Most visits: {} ({} visits)\n", findById(state.patients, most->first, "Patient")->getName(), most->second);
		else
			out << "   Most visits: none\n";
	}

	void writeReportText(std::ostream& out, const SystemState& state) {
		out << "==================== POLYCLINIC REPORT ====================\n";
		out << "Generated: " << logger::timestamp() << "\n\n";
		writeSummary(out, state);
		writeSection(out, "2. DOCTORS", state.doctors, [](std::ostream& os, const auto& doctor) { writeDoctor(os, *doctor); });
		out << '\n';
		writeSection(out, "3. PATIENTS", state.patients, [&state](std::ostream& os, const auto& patient) { writePatient(os, state, patient); });
		out << '\n';
		writeSection(out, "4. NURSES", state.nurses, [](std::ostream& os, const auto& nurse) { writeNurse(os, *nurse); });
		out << "\n5. STATISTICS\n";
		writeSpecialityStatistics(out, state);
		writeBusiestDoctor(out, state);
		writeMostVisits(out, state);
		out << "\n================== END OF REPORT ==================\n";
	}
}

// ---------------------------------------------------------------------------
// Checks of the whole state (steps of storage::validate)
// ---------------------------------------------------------------------------

namespace {
	using Registered = std::unordered_set<const Appoint*>;

	void checkEntities(const SystemState& state) {
		checkUniqueIds(state.patients, "Patient");
		checkUniqueIds(state.doctors, "Doctor");
		checkUniqueIds(state.nurses, "Nurse");
		if (std::ranges::any_of(state.appoints, [](const auto& appoint) { return !appoint; }))
			throw ObjectNotFoundException("Appointment list contains an empty element");
		for (const auto& patient : state.patients)
			checkPatient(*patient);
		for (const auto& doctor : state.doctors)
			checkDoctor(*doctor);
		for (const auto& nurse : state.nurses)
			checkNurse(*nurse);
	}

	void checkAppointLinks(const SystemState& state, const Appoint& appoint) {
		if (!isListed(state.doctors, appoint.getDoctor()))
			throw BrokenLinkException(std::format("Appointment {} refers to a doctor that does not exist", describe(appoint)));
		if (appoint.hasPatient() && !isListed(state.patients, appoint.getPatient()))
			throw BrokenLinkException(std::format("Appointment {} refers to a patient that does not exist", describe(appoint)));
	}

	Registered checkAppoints(const SystemState& state) {
		Registered registered;
		for (const auto& appoint : state.appoints) {
			if (!registered.insert(appoint.get()).second)
				throw InvalidDataException("appointment", describe(*appoint), "the same appointment is registered twice");
			checkAppoint(*appoint);
			checkAppointLinks(state, *appoint);
		}
		return registered;
	}

	void checkNoOverlaps(const SystemState& state) {
		for (std::size_t i = 0; i < state.appoints.size(); ++i)
			for (std::size_t j = i + 1; j < state.appoints.size(); ++j)
				if (appointsOverlap(*state.appoints[i], { state.appoints[j] }))
					throw AppointmentOverlapException(state.appoints[i]->getDoctor()->getName(), state.appoints[i]->getDate(), state.appoints[i]->getTime());
	}

	void checkNurseLinks(const SystemState& state) {
		for (const auto& nurse : state.nurses)
			if (nurse->hasDoctor() && !isListed(state.doctors, nurse->getDoctor()))
				throw BrokenLinkException(std::format("Nurse {} (ID {}) refers to a doctor that does not exist", nurse->getName(), nurse->getID()));
	}

	// every entry of a personal list is registered and none is repeated
	void checkOwnedList(const Person& owner, const Registered& registered) {
		Registered seen;
		for (const auto& appoint : owner.getAppoints()) {
			if (!appoint)
				throw InvalidDataException("appointments", "null element", "the list contains an empty appointment");
			if (!registered.contains(appoint.get()))
				throw BrokenLinkException(std::format("{} {} (ID {}) has appointment {} that is not in the common list", owner.getType(), owner.getName(), owner.getID(), describe(*appoint)));
			if (!seen.insert(appoint.get()).second)
				throw InvalidDataException("appointments", describe(*appoint), std::format("repeated in the list of {} (ID {})", owner.getName(), owner.getID()));
		}
	}

	void checkPersonalLists(const SystemState& state, const Registered& registered) {
		for (const auto& doctor : state.doctors) {
			checkOwnedList(*doctor, registered);
			for (const auto& appoint : doctor->getAppoints())
				if (appoint->getDoctor() != doctor)
					throw BrokenLinkException(std::format("Appointment {} is in the schedule of doctor {} (ID {}), but belongs to another doctor", describe(*appoint), doctor->getName(), doctor->getID()));
		}
		for (const auto& patient : state.patients) {
			checkOwnedList(*patient, registered);
			for (const auto& appoint : patient->getAppoints())
				if (appoint->getPatient() != patient)
					throw BrokenLinkException(std::format("Appointment {} is in the list of patient {} (ID {}), but is booked by someone else", describe(*appoint), patient->getName(), patient->getID()));
		}
		for (const auto& nurse : state.nurses)
			checkOwnedList(*nurse, registered);
	}

	// every appointment is in the schedule of its doctor
	void checkSchedules(const SystemState& state) {
		for (const auto& appoint : state.appoints) {
			const auto schedule = appoint->getDoctor()->getAppoints();
			if (std::ranges::find(schedule, appoint) == schedule.end())
				throw BrokenLinkException(std::format("Appointment {} is missing in the schedule of doctor {} (ID {})", describe(*appoint), appoint->getDoctor()->getName(), appoint->getDoctor()->getID()));
		}
	}
}

// ---------------------------------------------------------------------------
// Public interface
// ---------------------------------------------------------------------------

namespace storage {
	bool fileExists(const fs::path& path) {
		std::error_code ec;
		return fs::exists(path, ec);
	}

	void validate(const SystemState& state) {
		checkEntities(state);
		const Registered registered = checkAppoints(state);
		checkNoOverlaps(state);
		checkNurseLinks(state);
		checkPersonalLists(state, registered);
		checkSchedules(state);
	}

	void save(const SystemState& state, const fs::path& path) {
		validate(state);
		std::ostringstream content;
		writeState(content, state);
		writeFileAtomically(path, content.str());
		logger::info(std::format("State saved to \"{}\": {} patients, {} doctors, {} nurses, {} appointments",
			path.string(), state.patients.size(), state.doctors.size(), state.nurses.size(), state.appoints.size()));
	}

	SystemState load(const fs::path& path) {
		if (!fileExists(path))
			throw FileException("file not found", path.string());
		std::ifstream in(path);
		if (!in.is_open())
			throw FileException("cannot open the file for reading", path.string());
		SystemState state = StateReader(path.string()).read(in);
		logger::info(std::format("State loaded from \"{}\": {} patients, {} doctors, {} nurses, {} appointments",
			path.string(), state.patients.size(), state.doctors.size(), state.nurses.size(), state.appoints.size()));
		return state;
	}

	void writeReport(const SystemState& state, const fs::path& path) {
		std::ostringstream content;
		writeReportText(content, state);
		writeFileAtomically(path, content.str());
		logger::info(std::format("Report written to \"{}\"", path.string()));
	}

	bool backupBrokenFile(const fs::path& path) {
		fs::path backup = path;
		backup += ".corrupt";
		std::error_code ec;
		fs::copy_file(path, backup, fs::copy_options::overwrite_existing, ec);
		if (ec) {
			logger::warning(std::format("Could not keep a copy of \"{}\": {}", path.string(), ec.message()));
			return false;
		}
		logger::info(std::format("The unreadable file was copied to \"{}\"", backup.string()));
		return true;
	}
}
