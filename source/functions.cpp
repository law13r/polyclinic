#include "lab.h"
#include "patient.h"
#include "doctor.h"
#include "nurse.h"
#include "appoint.h"
#include "collection.h"

void mainMenu(std::vector<std::shared_ptr<Patient>>& patients, std::vector<std::shared_ptr<Doctor>>& doctors, std::vector<std::shared_ptr<Appoint>>& appoints) {
	int choice;
	while (true) {
		std::cout << "\t\tPolyclinic\n1 - sign in as patient\n2 - sign in as doctor\n3 - sign in as admin\n4 - polymorphism demo\n5 - collection demo\n6 - quit program\n";
		std::cin >> choice;
		switch (choice) {
		case 1:
			patientMenu();
			break;
		case 2:
			doctorMenu();
			break;
		case 3:
			adminMenu(patients, doctors, appoints);
			break;
		case 4:
			polymorphismDemo();
			break;
		case 5:
			collectionDemo();
			break;
		case 6:
			return;
		default:
			break;
		}
	}
}

void patientMenu() {
	std::cout << "In progress..." << '\n';
}

void doctorMenu() {
	std::cout << "In progress..." << '\n';
}

void adminMenu(std::vector<std::shared_ptr<Patient>> &patients, std::vector<std::shared_ptr<Doctor>> &doctors, std::vector<std::shared_ptr<Appoint>> &appoints) {
	int choice;
	while (true) {
		std::cout << "\t\tAdmin menu\n1 - display doctors list\n2 - display patients list\n3 - cancel\n";
		std::cin >> choice;
		switch (choice) {
		case 1:
			doctorsManagement(doctors, patients, appoints);
			break;
		case 2:
			patientsManagement(patients);
			break;
		case 3:
			return;
		default:
			break;
		}
	}
}
void doctorsManagement(std::vector<std::shared_ptr<Doctor>>& doctors, std::vector<std::shared_ptr<Patient>>& patients, std::vector<std::shared_ptr<Appoint>>& appoints) {
	int choice;
	int choice1;
	int index;
	auto docID = static_cast<int>(doctors.size());
	printDoctors(doctors);
	std::cout << "1 - create new object\n2 - edit existing object\n3 - delete object\n4 - show appointments to doctor\n5 - cancel\n";
	std::cin >> choice;
	switch (choice) {
	case 1: {
		auto docNew = std::make_shared<Doctor>(docID++);
		doctors.push_back(docNew);
		break;
	}
	case 2:
		do {
			std::cout << "Enter object number from the list: ";
			std::cin >> index;
		} while (index < 1 || index > static_cast<int>(doctors.size()));
		index--;
		do {
			std::cout << "Enter the whole profile or a single characteristic?\n1 - whole profile\n2 - single characteristic\n";
			std::cin >> choice1;
		} while (choice1 < 1 || choice1 > 2);
		if (choice1 == 1)
			enter(doctors[index]);
		else
			enter1(doctors[index]);
		break;
	case 3:
		do {
			std::cout << "Enter object number from the list: ";
			std::cin >> index;
		} while (index < 1 || index > static_cast<int>(doctors.size()));
		doctors.erase(doctors.begin() + --index);
		break;
	case 4:
		do {
			std::cout << "Enter object number from the list: ";
			std::cin >> index;
		} while (index < 1 || index > static_cast<int>(doctors.size()));
		docAppointManagement(doctors[--index], patients, appoints);
		break;
	case 5:
		break;
	default:
		break;
	}
}

void patientsManagement(std::vector<std::shared_ptr<Patient>>& patients) {
	int choice;
	int choice1;
	int index;
	auto patID = static_cast<int>(patients.size());
	printPatients(patients);
	std::cout << "1 - create new object\n2 - edit existing object\n3 - delete object\n4 - cancel\n";
	do {
		std::cin >> choice;
	} while (choice < 1 || choice > 4);
	switch (choice) {
	case 1: {
		auto patNew = std::make_shared<Patient>(patID++);
		patients.push_back(patNew);
		break;
	}
	case 2:
		do {
			std::cout << "Enter object number from the list: ";
			std::cin >> index;
		} while (index < 1 || index > static_cast<int>(patients.size()));
		index--;
		do {
			std::cout << "Enter the whole profile or a single characteristic?\n1 - whole profile\n2 - single characteristic\n";
			std::cin >> choice1;
		} while (choice1 < 1 || choice1 > 2);
		if (choice1 == 1)
			enter(patients[index]);
		else
			enter1(patients[index]);
		break;
	case 3:
		do {
			std::cout << "Enter object number from the list: ";
			std::cin >> index;
		} while (index < 1 || index > static_cast<int>(patients.size()));
		patients.erase(patients.begin() + --index);
		break;
	case 4:
		break;
	default:
		break;
	}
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

void write1(const std::shared_ptr<Patient>& patient) {
	int choice;
	std::cout << "Which characteristic to display?" << '\n';
	std::cout << "1 - display name" << '\n';
	std::cout << "2 - display date of birth" << '\n';
	std::cout << "3 - display phone number" << '\n';
	std::cout << "4 - cancel" << '\n';
	std::cin >> choice;
	switch (choice) {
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
		break;
	}
	return;
}

void write1(const std::shared_ptr<Doctor>& doctor) {
	int choice;
	std::cout << "Which characteristic to display?" << '\n';
	std::cout << "1 - display name" << '\n';
	std::cout << "2 - display speciality" << '\n';
	std::cout << "3 - display office" << '\n';
	std::cout << "4 - cancel" << '\n';
	std::cin >> choice;
	switch (choice) {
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
		break;
	}
	return;
}

void enter1(std::shared_ptr<Patient>& patient) {
	int choice;
	std::string name;
	std::string date;
	std::string phone;
	std::cout << "Which characteristic to enter?" << '\n';
	std::cout << "1 - enter name" << '\n';
	std::cout << "2 - enter date of birth" << '\n';
	std::cout << "3 - enter phone number" << '\n';
	std::cout << "4 - cancel" << '\n';
	std::cin >> choice;
	switch (choice) {
	case 1:
		std::cout << "Enter patient name: ";
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::getline(std::cin, name);
		patient->setName(name);
		break;
	case 2:
		do {
			std::cout << "Enter date of birth (dd.mm.yyyy): ";
			std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
			std::getline(std::cin, date);
		} while (!dateisValid(date));
		patient->setDoB(date);
		break;
	case 3:
		do {
			std::cout << "Entere phone number (8XXXXXXXXXX): ";
			std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
			std::getline(std::cin, phone);
		} while (!phoneisValid(phone));
		patient->setPhone(phone);
		break;
	case 4:
		return;
	default:
		break;
	}
	return;
}

void enter1(const std::shared_ptr<Doctor>& doctor) {
	int choice;
	std::string buffer;
	std::cout << "Which characteristic to enter?" << '\n';
	std::cout << "1 - enter name" << '\n';
	std::cout << "2 - enter speciality" << '\n';
	std::cout << "3 - enter office" << '\n';
	std::cout << "4 - cancel" << '\n';
	do {
		std::cin >> choice;
	} while (choice < 1 || choice > 4);
	switch (choice) {
	case 1:
		std::cout << "Enter doctor name: ";
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::getline(std::cin, buffer);
		doctor->setName(buffer);
		break;
	case 2:
		std::cout << "Enter speciality: ";
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::getline(std::cin, buffer);
		doctor->setSpec(buffer);
		break;
	case 3:
		std::cout << "Enter office: ";
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::getline(std::cin, buffer);
		doctor->setOffice(buffer);
		break;
	case 4:
		return;
	default:
		break;
	}
	return;
}

void enter(std::shared_ptr<Patient>& patient) {
	std::string name;
	std::string date;
	std::string phone;
	std::cout << "Enter patient name: ";
	std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
	std::getline(std::cin, name);
	patient->setName(name);
	do {
		std::cout << "Enter date of birth (dd.mm.yyyy): ";
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::getline(std::cin, date);
	} while (!dateisValid(date));
	patient->setDoB(date);
	do {
		std::cout << "Enter phone number (8XXXXXXXXXX): ";
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::getline(std::cin, phone);
	} while (!phoneisValid(phone));
	patient->setPhone(phone);
	return;
}

void enter(const std::shared_ptr<Doctor>& doctor) {
	std::string buffer;
	std::cout << "Enter doctor name: ";
	std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
	std::getline(std::cin, buffer);
	doctor->setName(buffer);
	std::cout << "Enter speciality: ";
	std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
	std::getline(std::cin, buffer);
	doctor->setSpec(buffer);
	std::cout << "Enter office: ";
	std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
	std::getline(std::cin, buffer);
	doctor->setOffice(buffer);
}

void docAppointManagement(std::shared_ptr<Doctor>& doctor, std::vector<std::shared_ptr<Patient>>& patients, std::vector<std::shared_ptr<Appoint>>& appoints) {
	if (!doctor) return;
	int choice;
	int num;
	int patID;
	while (true) {
		if (doctor->hasNoAppoints())
			std::cout << "This doctor does not have appointments." << '\n';
		else
			doctor->writeAppoints();
		std::cout << "1 - add appointment\n2 - add patient to appointment\n3 - delete appointment\n4 - sort appointments\n5 - cancel\n";
		std::cin >> choice;
		switch (choice) {
		case 1: {
			auto newAppoint = std::make_shared<Appoint>(addAppoint(doctor));
			appoints.push_back(newAppoint);
			*doctor += newAppoint;
			break;
		}
		case 2:
			do {
				std::cout << "Enter number of the appointment from the list: ";
				std::cin >> num;
			} while (num < 1 || num >= appoints.size());
			num--;
			if (doctor->hasPatient(num)) {
				std::cout << "This appointment is occupied.\n";
				break;
			}
			do {
				std::cout << "Enter patient ID: ";
				std::cin >> patID;
			} while (!patientExist(patients, patID));
			if (auto patientPtr = findPatient(patients, patID))
				doctor->setPatient(num, patientPtr);
			else
				std::cout << "Unexpected error: user with such ID does not exist.\n";
			break;
		case 3:
			do {
				std::cout << "Enter number of the appointment from the list: ";
				std::cin >> num;
			} while (num < 1 || num >= appoints.size());
			num--;
			doctor->delAppoint(appoints, num);
			break;
		case 4:
			doctor->sortAppoints();
			break;
		case 5:
			return;
		default:
			break;
		}
	}
}

Appoint addAppoint(std::shared_ptr<Doctor>& doctor) {
	Appoint newAppoint{ doctor };
	std::cin.ignore(std::numeric_limits < std::streamsize>::max(), '\n');
	while (true) {
		std::cout << "Enter date (dd.mm.yyyy) and time (hh:mm) of the appointment: ";
		std::cin >> newAppoint;
		if (std::cin.fail()) {
			std::cin.ignore(std::numeric_limits < std::streamsize>::max(), '\n');
			std::cin.clear();
			continue;
		}
		if (!dateisValid(newAppoint.getDate()) || !timeisValid(newAppoint.getTime())) {
			std::cout << "Invalid date or time\n";
			continue;
		}
		if (appointsOverlap(newAppoint, doctor->getAppoints())) {
			std::cout << "Appointment to this time already exists\n";
			continue;
		}
		break;
	};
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
	return nullptr;
}

bool phoneisValid(std::string_view phone) {
	if (phone.length() != 12)
		return false;
	if (phone[0] != '8')
		return false;
	return true;
}

bool appointsOverlap(const Appoint& needle, const std::vector<std::shared_ptr<Appoint>>& haystack) {
	return std::ranges::any_of(haystack, [&](const auto& ptr) {return needle == *ptr; });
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
		return std::stoi(dob.substr(dob.rfind('.') + 1));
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
		catch (const std::out_of_range& error) {
			std::cout << "doctors.at(10): " << error.what() << '\n';
		}

		if (const auto* found = doctors.findByKey(2, &Doctor::getID))
			std::cout << "key ID = 2: " << (*found)->getName() << '\n';
		std::cout << "key ID = 99: " << (doctors.findByKey(99, &Doctor::getID) ? "found" : "not found") << '\n';

		const auto isTherapist = [](const std::shared_ptr<Doctor>& doctor) { return doctor->getSpec() == "therapist"; };
		if (const auto index = doctors.indexIf(isTherapist))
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
		const auto bornBefore2000 = countIf(patients, [&](const std::shared_ptr<Patient>& patient) { return year(patient) < 2000; });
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
		if (const auto index = words.indexOf("nurse"))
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
