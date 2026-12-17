#include "lab.h"
#include <format>
#include <cctype>
#include "patient.h"
#include "doctor.h"
#include "nurse.h"
#include "appoint.h"
#include "collection.h"
#include "PolyclinicException.h"
#include "InvalidDataException.h"
#include "InvalidInputException.h"
#include "EndOfInputException.h"
#include "ObjectNotFoundException.h"
#include "DuplicateIdException.h"
#include "IndexOutOfRangeException.h"
#include "AppointmentOccupiedException.h"
#include "AppointmentOverlapException.h"
#include "BrokenLinkException.h"
#include "InvalidOperationException.h"
#include "IncomparableAppointmentsException.h"

namespace {
	int readInt() {
		int value = 0;
		if (!(std::cin >> value)) {
			if (std::cin.eof())
				throw EndOfInputException();
			std::cin.clear();
			std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
			throw InvalidInputException("a whole number was expected");
		}
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		return value;
	}

	std::string readLine() {
		std::string line;
		if (!std::getline(std::cin, line))
			throw EndOfInputException();
		return line;
	}

	int readListNumber(std::size_t size) {
		int number = readInt();
		if (number < 1 || number > static_cast<int>(size))
			throw IndexOutOfRangeException("List", number, size);
		return number - 1;
	}

	[[noreturn]] void badChoice(int choice) {
		throw InvalidDataException("menu choice", std::to_string(choice), "there is no such menu item");
	}

	template <typename Action>
	void guarded(Action&& action) {
		try {
			action();
		}
		catch (const InvalidInputException& error) {
			std::cout << std::format("Input error: {}. Please try again.\n", error.what());
		}
		catch (const InvalidDataException& error) {
			std::cout << std::format("Rejected: {}. Nothing was changed.\n", error.what());
		}
		catch (const ObjectNotFoundException& error) {
			std::cout << std::format("Not found: {}.\n", error.what());
		}
		catch (const DuplicateIdException& error) {
			std::cout << std::format("Duplicate: {}. Choose another ID (not {}).\n", error.what(), error.getId());
		}
		catch (const IndexOutOfRangeException& error) {
			if (error.getSize() == 0)
				std::cout << std::format("Out of range: {}. The list is empty.\n", error.what());
			else
				std::cout << std::format("Out of range: {}. Choose a number from 1 to {}.\n", error.what(), error.getSize());
		}
		catch (const AppointmentOccupiedException& error) {
			std::cout << std::format("Booking refused: {}.\n", error.what());
		}
		catch (const AppointmentOverlapException& error) {
			std::cout << std::format("Scheduling conflict: {}.\n", error.what());
		}
		catch (const BrokenLinkException& error) {
			std::cout << std::format("Operation blocked: {}.\n", error.what());
		}
		catch (const InvalidOperationException& error) {
			std::cout << std::format("Operation is not allowed: {}.\n", error.what());
		}
		catch (const IncomparableAppointmentsException& error) {
			std::cout << std::format("Comparison failed: {}.\n", error.what());
		}
		catch (const PolyclinicException& error) {
			std::cout << std::format("Error: {}.\n", error.what());
		}
	}

	template <typename Setter>
	void inputField(const std::string& prompt, Setter setter) {
		while (true) {
			std::cout << prompt;
			const std::string value = readLine();
			try {
				setter(value);
				return;
			}
			catch (const InvalidDataException& error) {
				std::cout << std::format("Rejected: {}. Please try again.\n", error.what());
			}
		}
	}
}

namespace {
	bool mainMenuStep(std::vector<std::shared_ptr<Patient>>& patients, std::vector<std::shared_ptr<Doctor>>& doctors, std::vector<std::shared_ptr<Appoint>>& appoints) {
		std::cout << "\t\tPolyclinic\n1 - sign in as patient\n2 - sign in as doctor\n3 - sign in as admin\n4 - polymorphism demo\n5 - collection demo\n6 - exception demo\n7 - quit program\n";
		switch (const int choice = readInt()) {
		case 1:
			patientMenu();
			return false;
		case 2:
			doctorMenu();
			return false;
		case 3:
			adminMenu(patients, doctors, appoints);
			return false;
		case 4:
			polymorphismDemo();
			return false;
		case 5:
			collectionDemo();
			return false;
		case 6:
			exceptionDemo();
			return false;
		case 7:
			return true;
		default:
			badChoice(choice);
		}
	}
}

void mainMenu(std::vector<std::shared_ptr<Patient>>& patients, std::vector<std::shared_ptr<Doctor>>& doctors, std::vector<std::shared_ptr<Appoint>>& appoints) {
	bool finished = false;
	while (!finished)
		guarded([&finished, &patients, &doctors, &appoints] { finished = mainMenuStep(patients, doctors, appoints); });
}

void patientMenu() {
	std::cout << "In progress..." << '\n';
}

void doctorMenu() {
	std::cout << "In progress..." << '\n';
}

namespace {
	bool adminMenuStep(std::vector<std::shared_ptr<Patient>>& patients, std::vector<std::shared_ptr<Doctor>>& doctors, std::vector<std::shared_ptr<Appoint>>& appoints) {
		std::cout << "\t\tAdmin menu\n1 - display doctors list\n2 - display patients list\n3 - cancel\n";
		switch (const int choice = readInt()) {
		case 1:
			doctorsManagement(doctors, patients, appoints);
			return false;
		case 2:
			patientsManagement(patients, appoints);
			return false;
		case 3:
			return true;
		default:
			badChoice(choice);
		}
	}
}

void adminMenu(std::vector<std::shared_ptr<Patient>>& patients, std::vector<std::shared_ptr<Doctor>>& doctors, std::vector<std::shared_ptr<Appoint>>& appoints) {
	bool finished = false;
	while (!finished)
		guarded([&finished, &patients, &doctors, &appoints] { finished = adminMenuStep(patients, doctors, appoints); });
}

void doctorsManagement(std::vector<std::shared_ptr<Doctor>>& doctors, std::vector<std::shared_ptr<Patient>>& patients, std::vector<std::shared_ptr<Appoint>>& appoints) {
	printDoctors(doctors);
	std::cout << "1 - create new object\n2 - edit existing object\n3 - delete object\n4 - show appointments to doctor\n5 - cancel\n";
	switch (const int choice = readInt()) {
	case 1:
		std::cout << "Enter ID of the new doctor: ";
		createDoctor(doctors, readInt());
		break;
	case 2: {
		std::cout << "Enter object number from the list: ";
		const int index = readListNumber(doctors.size());
		std::cout << "Enter the whole profile or a single characteristic?\n1 - whole profile\n2 - single characteristic\n";
		const int mode = readInt();
		if (mode == 1)
			enter(doctors[index]);
		else if (mode == 2)
			enter1(doctors[index]);
		else
			badChoice(mode);
		break;
	}
	case 3:
		std::cout << "Enter object number from the list: ";
		removeDoctor(doctors, readListNumber(doctors.size()));
		break;
	case 4:
		std::cout << "Enter object number from the list: ";
		docAppointManagement(doctors[readListNumber(doctors.size())], patients, appoints);
		break;
	case 5:
		break;
	default:
		badChoice(choice);
	}
}

void patientsManagement(std::vector<std::shared_ptr<Patient>>& patients, std::vector<std::shared_ptr<Appoint>>& appoints) {
	printPatients(patients);
	std::cout << "1 - create new object\n2 - edit existing object\n3 - delete object\n4 - cancel\n";
	switch (const int choice = readInt()) {
	case 1:
		std::cout << "Enter ID of the new patient: ";
		createPatient(patients, readInt());
		break;
	case 2: {
		std::cout << "Enter object number from the list: ";
		const int index = readListNumber(patients.size());
		std::cout << "Enter the whole profile or a single characteristic?\n1 - whole profile\n2 - single characteristic\n";
		const int mode = readInt();
		if (mode == 1)
			enter(patients[index]);
		else if (mode == 2)
			enter1(patients[index]);
		else
			badChoice(mode);
		break;
	}
	case 3:
		std::cout << "Enter object number from the list: ";
		removePatient(patients, appoints, readListNumber(patients.size()));
		break;
	case 4:
		break;
	default:
		badChoice(choice);
	}
}

std::shared_ptr<Patient> createPatient(std::vector<std::shared_ptr<Patient>>& patients, int id) {
	if (id < 0)
		throw InvalidDataException("ID", std::to_string(id), "ID must not be negative");
	if (patientExist(patients, id))
		throw DuplicateIdException("Patient", id);
	auto created = std::make_shared<Patient>(id);
	patients.push_back(created);
	return created;
}

std::shared_ptr<Doctor> createDoctor(std::vector<std::shared_ptr<Doctor>>& doctors, int id) {
	if (id < 0)
		throw InvalidDataException("ID", std::to_string(id), "ID must not be negative");
	if (std::ranges::any_of(doctors, [id](const std::shared_ptr<Doctor>& doctor) { return doctor && doctor->getID() == id; }))
		throw DuplicateIdException("Doctor", id);
	auto created = std::make_shared<Doctor>(id);
	doctors.push_back(created);
	return created;
}

void removePatient(std::vector<std::shared_ptr<Patient>>& patients, const std::vector<std::shared_ptr<Appoint>>& appoints, int index) {
	if (index < 0 || index >= static_cast<int>(patients.size()))
		throw IndexOutOfRangeException("Patients list", static_cast<long long>(index) + 1, patients.size());
	const auto target = patients[index];
	if (std::ranges::any_of(appoints, [&target](const std::shared_ptr<Appoint>& appoint) { return appoint && appoint->getPatient() == target; }))
		throw BrokenLinkException(std::format("Patient {} (ID {}) cannot be deleted: there are appointments booked by this patient", target->getName(), target->getID()));
	patients.erase(patients.begin() + index);
}

void removeDoctor(std::vector<std::shared_ptr<Doctor>>& doctors, int index) {
	if (index < 0 || index >= static_cast<int>(doctors.size()))
		throw IndexOutOfRangeException("Doctors list", static_cast<long long>(index) + 1, doctors.size());
	const auto target = doctors[index];
	if (!target->hasNoAppoints())
		throw BrokenLinkException(std::format("Doctor {} (ID {}) cannot be deleted: the doctor still has appointments", target->getName(), target->getID()));
	doctors.erase(doctors.begin() + index);
}

void printPatients(const std::vector<std::shared_ptr<Patient>>& patients) {
	int i = 0;
	if (patients.empty()) {
		std::cout << "List is empty..." << '\n';
	}
	else {
		for (; i < patients.size(); i++) {
			std::cout << i + 1 << ". ";
			std::cout << "Patient name: " << patients[i]->getName() << '\n';
			std::cout << "Date of birth: " << patients[i]->getDoB() << '\n';
			std::cout << "Phone number: " << patients[i]->getPhone() << '\n';
		}
	}
	return;
}

void printDoctors(const std::vector<std::shared_ptr<Doctor>>& doctors) {
	int i = 0;
	if (doctors.empty()) {
		std::cout << "List is empty..." << '\n';
	}
	else {
		for (; i < doctors.size(); i++) {
			std::cout << i + 1 << ". ";
			std::cout << "Doctor name: " << doctors[i]->getName() << '\n';
			std::cout << "Speciality: " << doctors[i]->getSpec() << '\n';
			std::cout << "Office " << doctors[i]->getOffice() << '\n';
		}
	}
	return;
}

bool dateisValid(const std::string& date) {
	std::istringstream str{ date };
	std::chrono::year_month_day ymd;
	str >> std::chrono::parse("%d.%m.%Y", ymd);
	return !str.fail() && str.eof() && ymd.ok();
}

bool timeisValid(const std::string& time) {
	std::istringstream str{ time };
	int h = 0;
	int m = 0;
	if (char c = 0; str >> h >> c >> m && c == ':' && str.eof())
		return h >= 0 && h < 24 && m >= 0 && m < 60;
	return false;
}

bool isBlank(std::string_view text) {
	return std::ranges::all_of(text, [](unsigned char symbol) { return std::isspace(symbol) != 0; });
}

void write1(const std::shared_ptr<Patient>& patient) {
	if (!patient)
		throw ObjectNotFoundException("Patient is not specified");
	std::cout << "Which characteristic to display?" << '\n';
	std::cout << "1 - display name" << '\n';
	std::cout << "2 - display date of birth" << '\n';
	std::cout << "3 - display phone number" << '\n';
	std::cout << "4 - cancel" << '\n';
	switch (const int choice = readInt()) {
	case 1:
		std::cout << "Patient name: " << patient->getName() << '\n';
		break;
	case 2:
		std::cout << "Date of birth: " << patient->getDoB() << '\n';
		break;
	case 3:
		std::cout << "Phone number: " << patient->getPhone() << '\n';
		break;
	case 4:
		return;
	default:
		badChoice(choice);
	}
	return;
}

void write1(const std::shared_ptr<Doctor>& doctor) {
	if (!doctor)
		throw ObjectNotFoundException("Doctor is not specified");
	std::cout << "Which characteristic to display?" << '\n';
	std::cout << "1 - display name" << '\n';
	std::cout << "2 - display speciality" << '\n';
	std::cout << "3 - display office" << '\n';
	std::cout << "4 - cancel" << '\n';
	switch (const int choice = readInt()) {
	case 1:
		std::cout << "Doctor name: " << doctor->getName() << '\n';
		break;
	case 2:
		std::cout << "Speciality: " << doctor->getSpec() << '\n';
		break;
	case 3:
		std::cout << "Office " << doctor->getOffice() << '\n';
		break;
	case 4:
		return;
	default:
		badChoice(choice);
	}
	return;
}

void enter1(std::shared_ptr<Patient>& patient) {
	if (!patient)
		throw ObjectNotFoundException("Patient is not specified");
	std::cout << "Which characteristic to enter?" << '\n';
	std::cout << "1 - enter name" << '\n';
	std::cout << "2 - enter date of birth" << '\n';
	std::cout << "3 - enter phone number" << '\n';
	std::cout << "4 - cancel" << '\n';
	switch (const int choice = readInt()) {
	case 1:
		inputField("Enter patient name: ", [&patient](const std::string& value) { patient->setName(value); });
		break;
	case 2:
		inputField("Enter date of birth (dd.mm.yyyy): ", [&patient](const std::string& value) { patient->setDoB(value); });
		break;
	case 3:
		inputField("Enter phone number (8XXXXXXXXXX): ", [&patient](const std::string& value) { patient->setPhone(value); });
		break;
	case 4:
		return;
	default:
		badChoice(choice);
	}
	return;
}

void enter1(const std::shared_ptr<Doctor>& doctor) {
	if (!doctor)
		throw ObjectNotFoundException("Doctor is not specified");
	std::cout << "Which characteristic to enter?" << '\n';
	std::cout << "1 - enter name" << '\n';
	std::cout << "2 - enter speciality" << '\n';
	std::cout << "3 - enter office" << '\n';
	std::cout << "4 - cancel" << '\n';
	switch (const int choice = readInt()) {
	case 1:
		inputField("Enter doctor name: ", [&doctor](const std::string& value) { doctor->setName(value); });
		break;
	case 2:
		inputField("Enter speciality: ", [&doctor](const std::string& value) { doctor->setSpec(value); });
		break;
	case 3:
		inputField("Enter office: ", [&doctor](const std::string& value) { doctor->setOffice(value); });
		break;
	case 4:
		return;
	default:
		badChoice(choice);
	}
	return;
}

void enter(std::shared_ptr<Patient>& patient) {
	if (!patient)
		throw ObjectNotFoundException("Patient is not specified");
	inputField("Enter patient name: ", [&patient](const std::string& value) { patient->setName(value); });
	inputField("Enter date of birth (dd.mm.yyyy): ", [&patient](const std::string& value) { patient->setDoB(value); });
	inputField("Enter phone number (8XXXXXXXXXX): ", [&patient](const std::string& value) { patient->setPhone(value); });
	return;
}

void enter(const std::shared_ptr<Doctor>& doctor) {
	if (!doctor)
		throw ObjectNotFoundException("Doctor is not specified");
	inputField("Enter doctor name: ", [&doctor](const std::string& value) { doctor->setName(value); });
	inputField("Enter speciality: ", [&doctor](const std::string& value) { doctor->setSpec(value); });
	inputField("Enter office: ", [&doctor](const std::string& value) { doctor->setOffice(value); });
}

namespace {
	void bookPatient(const std::shared_ptr<Doctor>& doctor, std::vector<std::shared_ptr<Patient>>& patients) {
		std::cout << "Enter number of the appointment from the list: ";
		const int num = readListNumber(doctor->getAppoints().size());
		std::cout << "Enter patient ID: ";
		const int patID = readInt();
		doctor->setPatient(num, findPatient(patients, patID));
	}

	void cancelAppoint(const std::shared_ptr<Doctor>& doctor, std::vector<std::shared_ptr<Appoint>>& appoints) {
		std::cout << "Enter number of the appointment from the list: ";
		const int num = readListNumber(doctor->getAppoints().size());
		doctor->delAppoint(appoints, num);
	}

	void registerAppoint(std::shared_ptr<Doctor>& doctor, std::vector<std::shared_ptr<Appoint>>& appoints) {
		auto newAppoint = std::make_shared<Appoint>(addAppoint(doctor));
		*doctor += newAppoint;
		appoints.push_back(newAppoint);
	}

	bool docAppointStep(std::shared_ptr<Doctor>& doctor, std::vector<std::shared_ptr<Patient>>& patients, std::vector<std::shared_ptr<Appoint>>& appoints) {
		if (doctor->hasNoAppoints())
			std::cout << "This doctor does not have appointments." << '\n';
		else
			doctor->writeAppoints();
		std::cout << "1 - add appointment\n2 - add patient to appointment\n3 - delete appointment\n4 - sort appointments\n5 - cancel\n";
		switch (const int choice = readInt()) {
		case 1:
			registerAppoint(doctor, appoints);
			return false;
		case 2:
			bookPatient(doctor, patients);
			return false;
		case 3:
			cancelAppoint(doctor, appoints);
			return false;
		case 4:
			doctor->sortAppoints();
			return false;
		case 5:
			return true;
		default:
			badChoice(choice);
		}
	}
}

void docAppointManagement(std::shared_ptr<Doctor>& doctor, std::vector<std::shared_ptr<Patient>>& patients, std::vector<std::shared_ptr<Appoint>>& appoints) {
	if (!doctor)
		throw ObjectNotFoundException("Doctor is not specified");
	bool finished = false;
	while (!finished)
		guarded([&finished, &doctor, &patients, &appoints] { finished = docAppointStep(doctor, patients, appoints); });
}

Appoint addAppoint(std::shared_ptr<Doctor>& doctor) {
	if (!doctor)
		throw ObjectNotFoundException("Doctor is not specified");
	std::cout << "Enter date (dd.mm.yyyy) and time (hh:mm) of the appointment: ";
	std::istringstream line{ readLine() };
	std::string date;
	std::string time;
	std::string extra;
	if (!(line >> date >> time) || (line >> extra))
		throw InvalidInputException("expected exactly two values: date and time, for example 10.12.2026 09:30");
	return scheduleAppoint(doctor, date, time);
}

Appoint scheduleAppoint(const std::shared_ptr<Doctor>& doctor, const std::string& date, const std::string& time) {
	Appoint newAppoint{ doctor, date, time };
	if (appointsOverlap(newAppoint, doctor->getAppoints()))
		throw AppointmentOverlapException(doctor->getName(), date, time);
	return newAppoint;
}

bool patientExist(std::vector<std::shared_ptr<Patient>>& patients, int id) {
	if (auto target = std::ranges::find_if(patients, [id](const std::shared_ptr<Patient>& patient) {
		return patient && patient->getID() == id;
		}); target != patients.end())
		return true;
	return false;
}

std::shared_ptr<Patient> findPatient(std::vector<std::shared_ptr<Patient>>& patients, int id) {
	if (auto target = std::ranges::find_if(patients, [id](const std::shared_ptr<Patient>& patient) {
		return patient && patient->getID() == id;
		}); target != patients.end())
		return *target;
	throw ObjectNotFoundException("Patient", id);
}

bool phoneisValid(std::string_view phone) {
	if (phone.length() != 12)
		return false;
	if (phone[0] != '8')
		return false;
	return std::ranges::all_of(phone, [](unsigned char symbol) { return std::isdigit(symbol) != 0; });
}

bool appointsOverlap(const Appoint& needle, const std::vector<std::shared_ptr<Appoint>>& haystack) {
	return std::ranges::any_of(haystack, [&needle](const std::shared_ptr<Appoint>& ptr) {
		return ptr && ptr->getDoctor() == needle.getDoctor() && ptr->compareByTime(needle) == 0;
		});
}

namespace {
	void showInfo(const Person& person) {
		person.printInfo(std::cout);
	}

	std::vector<std::shared_ptr<Person>> createDemoPeople() {
		auto bykov = std::make_shared<Doctor>(1, "Bykov Andrei Evgenievich", "therapist", "67", "80298870994");
		auto lobanov = std::make_shared<Doctor>(2, "Lobanov Semyon Semyonovich", "surgeon", "42", "80333333333");
		auto nurse = std::make_shared<Nurse>(3, "Ivanova Anna Petrovna", "67", "80291112233", bykov);
		auto oleg = std::make_shared<Patient>(4, "Mongol Oleg Vitalievich", "12.02.2009", "80293336769");
		auto valerii = std::make_shared<Patient>(5, "Zhmyshenko Valerii Albertovich", "04.05.1945", "80331422888");

		auto a1 = std::make_shared<Appoint>(bykov, oleg, "10.12.2026", "09:00");
		auto a2 = std::make_shared<Appoint>(bykov, valerii, "10.12.2026", "09:30");
		auto a3 = std::make_shared<Appoint>(bykov, "10.12.2026", "10:00");
		*bykov += a1;
		*bykov += a2;
		*bykov += a3;
		*oleg += a1;
		*valerii += a2;

		auto a4 = std::make_shared<Appoint>(lobanov, valerii, "11.12.2026", "12:00");
		*lobanov += a4;
		*valerii += a4;

		auto a5 = std::make_shared<Appoint>(bykov, oleg, "10.12.2026", "10:30");
		*nurse += a5;
		*oleg += a5;

		return { bykov, oleg, nurse, lobanov, valerii };
	}
}

void polymorphismDemo() {
	static_assert(std::is_abstract_v<Person>, "Person must be abstract");
	static_assert(std::has_virtual_destructor_v<Person>, "Person must have a virtual destructor");
	std::cout << "\n\t\tPolymorphism demo\n";
	std::vector<std::weak_ptr<Person>> observers;
	{
		std::vector<std::shared_ptr<Person>> people = createDemoPeople();
		observers.assign(people.begin(), people.end());
		for (const auto& person : people) {
			const int minutes = person->calculateBusyMinutes();
			std::cout << std::format("{:<9}{:<34}busy: {:>3} min\n", person->getType(), person->getName(), minutes);
		}
	}
}

namespace {
	void printTitle(const std::string& title) {
		std::cout << "\n\t" << title << '\n';
	}

	int birthYear(const Patient& patient) {
		const std::string dob = patient.getDoB();
		try {
			return std::stoi(dob.substr(dob.rfind('.') + 1));
		}
		catch (const std::logic_error&) {
			throw InvalidDataException("date of birth", dob, "the year cannot be read");
		}
	}

	void doctorsCollectionDemo() {
		printTitle("Collection<std::shared_ptr<Doctor>>: whole interface");
		Collection<std::shared_ptr<Doctor>> doctors;
		doctors.add(std::make_shared<Doctor>(0, "Kupitman Ivan Natanovich", "venereologist", "69", "80442282828"));
		doctors.add(std::make_shared<Doctor>(1, "Bykov Andrei Evgenievich", "therapist", "67", "80298870994"));
		const auto lobanov = doctors.add(std::make_shared<Doctor>(2, "Lobanov Semyon Semyonovich", "therapist", "42", "80333333333"));

		std::cout << "size: " << doctors.size() << ", empty: " << (doctors.empty() ? "yes" : "no") << '\n';
		doctors.print();

		std::cout << "doctors[1]: " << doctors[1]->getName() << '\n';
		try {
			doctors.at(10);
		}
		catch (const IndexOutOfRangeException& error) {
			std::cout << "doctors.at(10): " << error.what() << '\n';
		}

		if (const auto* found = doctors.findByKey(2, &Doctor::getID))
			std::cout << "key ID = 2: " << (*found)->getName() << '\n';
		std::cout << "key ID = 99: " << (doctors.findByKey(99, &Doctor::getID) ? "found" : "not found") << '\n';

		const auto isTherapist = [](const std::shared_ptr<Doctor>& doctor) { return doctor->getSpec() == "therapist"; };
		if (const auto index = doctors.indexIf(isTherapist); index.has_value())
			std::cout << "first therapist is at index " << *index << '\n';

		const auto therapists = filter(doctors, isTherapist);
		std::cout << "therapists: " << therapists.size() << " (custom printer)\n";
		therapists.print(std::cout, [](std::ostream& os, const std::shared_ptr<Doctor>& doctor) {
			os << doctor->getName() << ", office " << doctor->getOffice();
		});

		doctors.removeAt(0);
		std::cout << "removeAt(0), left: " << doctors.size() << '\n';
		const bool removedFirst = doctors.remove(lobanov);
		const bool removedAgain = doctors.remove(lobanov);
		std::cout << "remove(Lobanov): " << (removedFirst ? "removed" : "not found") << ", second try: " << (removedAgain ? "removed" : "not found") << '\n';

		doctors.clear();
		std::cout << "clear(), size: " << doctors.size() << '\n';
		doctors.print();
	}

	void patientsCollectionDemo() {
		printTitle("Collection<std::shared_ptr<Patient>>: the same template, another type");
		const Collection<std::shared_ptr<Patient>> patients{
			std::make_shared<Patient>(0, "Mongol Oleg Vitalievich", "12.02.2009", "80293336769"),
			std::make_shared<Patient>(1, "Zhmyshenko Valerii Albertovich", "04.05.1945", "80331422888"),
			std::make_shared<Patient>(2, "Tsal Vitalii Olegovich", "19.11.1991", "80447773456")
		};
		std::cout << patients;

		const auto year = [](const std::shared_ptr<Patient>& patient) { return birthYear(*patient); };
		const auto bornBefore2000 = countIf(patients, [&year](const std::shared_ptr<Patient>& patient) { return year(patient) < 2000; });
		std::cout << "born before 2000: " << bornBefore2000 << '\n';
		std::cout << "oldest: " << (*minBy(patients, year))->getName() << '\n';
		std::cout << "youngest: " << (*maxBy(patients, year))->getName() << '\n';
		std::cout << "mapTo(&Patient::getName) gives a Collection<std::string>:\n" << mapTo(patients, &Patient::getName);
	}

	void appointsCollectionDemo() {
		printTitle("Collection<Appoint>: elements stored by value");
		const auto doctor = std::make_shared<Doctor>(1, "Bykov Andrei Evgenievich", "therapist", "67", "80298870994");
		Collection<Appoint> schedule;
		schedule.emplace(doctor, "10.12.2026", "10:00");
		schedule.emplace(doctor, "10.12.2026", "09:00");
		schedule.add(Appoint{ doctor, "11.12.2026", "08:30" });

		std::ranges::sort(schedule, [](const Appoint& a, const Appoint& b) { return a.compareByTime(b) < 0; });
		std::cout << "sorted by time (Collection works with std algorithms):\n" << schedule;

		const Appoint probe{ doctor, "10.12.2026", "09:00" };
		std::cout << "contains 10.12.2026 09:00: " << (schedule.contains(probe) ? "yes" : "no") << '\n';
		schedule.remove(probe);
		std::cout << "after remove:\n" << schedule;
	}

	void peopleCollectionDemo() {
		printTitle("Collection<std::shared_ptr<Person>>: polymorphic elements");
		Collection<std::shared_ptr<Person>> people;
		for (const auto& person : createDemoPeople())
			people.add(person);

		people.print(std::cout, [](std::ostream& os, const std::shared_ptr<Person>& person) {
			os << std::format("{:<9}{:<34}busy: {:>3} min", person->getType(), person->getName(), person->calculateBusyMinutes());
			});
		const auto doctorsCount = countIf(people, [](const std::shared_ptr<Person>& person) { return person->getType() == "Doctor"; });
		std::cout << "doctors among them: " << doctorsCount << '\n';
		std::cout << "busiest: " << (*maxBy(people, &Person::calculateBusyMinutes))->getName() << '\n';
		std::cout << "least busy: " << (*minBy(people, &Person::calculateBusyMinutes))->getName() << '\n';
	}

	void builtinCollectionsDemo() {
		printTitle("Collection<int> and Collection<std::string>: no domain at all");
		Collection<int> numbers{ 5, 12, 7, 20, 3, 18 };
		std::cout << numbers;
		std::cout << "greater than 6: " << countIf(numbers, [](int n) { return n > 6; }) << '\n';
		std::cout << "max: " << *maxBy(numbers, std::identity{}) << ", min: " << *minBy(numbers, std::identity{}) << '\n';
		std::cout << "even numbers:\n" << filter(numbers, [](int n) { return n % 2 == 0; });
		const auto removed = numbers.removeIf([](int n) { return n % 2 != 0; });
		std::cout << "removeIf(odd) removed " << removed << ", left " << numbers.size() << '\n';

		Collection<std::string> words{ "polyclinic", "doctor", "patient", "nurse", "appointment" };
		const auto longWords = countIf(words, [](const std::string& word) { return word.size() > 6; });
		std::cout << "words longer than 6 letters: " << longWords << '\n';
		std::cout << "longest word: " << *maxBy(words, [](const std::string& word) { return word.size(); }) << '\n';
		if (const auto index = words.indexOf("nurse"); index.has_value())
			std::cout << "\"nurse\" is at index " << *index << '\n';
	}
}

void collectionDemo() {
	std::cout << "\n\t\tCollection demo\n";
	doctorsCollectionDemo();
	patientsCollectionDemo();
	appointsCollectionDemo();
	peopleCollectionDemo();
	builtinCollectionsDemo();
}

void exceptionDemo() {
	std::cout << "\n\t\tException demo\n";
	auto doctor = std::make_shared<Doctor>(1, "Bykov Andrei Evgenievich", "therapist", "67", "80298870994");
	auto patient = std::make_shared<Patient>(1, "Mongol Oleg Vitalievich", "12.02.2009", "80293336769");
	std::vector<std::shared_ptr<Patient>> patients{ patient };
	std::vector<std::shared_ptr<Doctor>> doctors{ doctor };
	std::vector<std::shared_ptr<Appoint>> appoints;
	std::shared_ptr<Appoint> slot;

	guarded([&slot, &doctor, &appoints] {
		slot = std::make_shared<Appoint>(scheduleAppoint(doctor, "10.12.2026", "09:00"));
		*doctor += slot;
		appoints.push_back(slot);
		});

	std::cout << "\n1. Invalid data (phone number):\n";
	guarded([&patient] { patient->setPhone("123"); });

	std::cout << "\n2. Invalid data (date of the appointment):\n";
	guarded([&doctor] { Appoint broken{ doctor, "31.02.2026", "09:00" }; });

	std::cout << "\n3. Access to a non-existent object:\n";
	guarded([&patients] { findPatient(patients, 99); });

	std::cout << "\n4. Creating an object with an existing ID:\n";
	guarded([&patients] { createPatient(patients, 1); });

	std::cout << "\n5. Access outside the valid range:\n";
	guarded([&doctor] { doctor->hasPatient(5); });

	std::cout << "\n6. Booking an appointment that is already occupied:\n";
	guarded([&doctor, &patient] {
		doctor->setPatient(0, patient);
		std::cout << "First booking succeeded\n";
		doctor->setPatient(0, patient);
		});

	std::cout << "\n7. Violation of a restriction (two appointments at the same time):\n";
	guarded([&doctor] { scheduleAppoint(doctor, "10.12.2026", "09:00"); });

	std::cout << "\n8. Breaking a link between objects:\n";
	guarded([&doctors] { removeDoctor(doctors, 0); });
	guarded([&patients, &appoints] { removePatient(patients, appoints, 0); });

	std::cout << "\n9. Invalid operation on an object:\n";
	guarded([&doctor, &slot] { *doctor += slot; });

	std::cout << "\n10. Comparing incomparable appointments:\n";
	guarded([&doctor, &patient] {
		const Appoint first{ doctor, patient, "10.12.2026", "09:00" };
		const Appoint second{ doctor, "10.12.2026", "10:00" };
		const auto order = first <=> second;
		std::cout << (order < 0 ? "first is earlier\n" : "first is not earlier\n");
		});

	std::cout << "\nAll errors were handled, the program keeps running.\n";
}
