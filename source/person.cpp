#include "lab.h"
#include "person.h"
#include "appoint.h"
#include <format>
#include "InvalidDataException.h"
#include "IndexOutOfRangeException.h"
#include "ObjectNotFoundException.h"
#include "InvalidOperationException.h"
#include "BrokenLinkException.h"

Person::Person(int id, std::string_view name, std::string_view phone, const std::vector<std::shared_ptr<Appoint>>& appoints) : id(id), name(name), phone(phone), appoints(appoints) {}

Person::Person(int id, std::string_view name, std::string_view phone) : id(id), name(name), phone(phone) {}

Person::Person(int id) : id(id), name("default"), phone("default") {}

int Person::getID() const {
	return id;
}

std::string Person::getName() const {
	return name;
}

std::string Person::getPhone() const {
	return phone;
}

std::vector<std::shared_ptr<Appoint>> Person::getAppoints() const {
	return appoints;
}

void Person::setID(const int& idNew) {
	if (idNew < 0)
		throw InvalidDataException("ID", std::to_string(idNew), "ID must not be negative");
	id = idNew;
	return;
}

void Person::setName(std::string_view nameNew) {
	if (isBlank(nameNew))
		throw InvalidDataException("name", std::string_view(nameNew), "name must not be empty");
	name = nameNew;
	return;
}

void Person::setPhone(std::string_view phoneNew) {
	if (!phoneisValid(phoneNew))
		throw InvalidDataException("phone", std::string_view(phoneNew), "expected 11 digits starting with 8");
	phone = phoneNew;
	return;
}

void Person::setAppoints(std::vector<std::shared_ptr<Appoint>>& appointsNew) {
	if (std::ranges::any_of(appointsNew, [](const std::shared_ptr<Appoint>& appoint) { return appoint == nullptr; }))
		throw InvalidDataException("appointments", "null element", "the list contains an empty appointment");
	appoints = appointsNew;
	return;
}

void Person::printInfo(std::ostream& os) const {
	os << '[' << getType() << "] #" << id << ' ' << name << '\n';
	os << "    phone: " << phone << '\n';
	os << "    appointments: " << appoints.size() << " (booked: " << bookedAppointsCount() << ")\n";
}

std::size_t Person::bookedAppointsCount() const {
	return static_cast<std::size_t>(std::ranges::count_if(appoints, [](const std::shared_ptr<Appoint>& appoint) {
		return appoint && appoint->hasPatient();
		}));
}

bool Person::hasNoAppoints() const {
	if (appoints.empty())
		return true;
	return false;
}

void Person::writeAppoints() const {
	if (appoints.empty())
		return;
	for (int i = 0; i < appoints.size(); ++i)
		std::cout << i + 1 << ") " << *appoints[i] << '\n';
	return;
}

void Person::delAppoint(std::vector<std::shared_ptr<Appoint>>& list, int num) {
	if (num < 0 || num >= static_cast<int>(appoints.size()))
		throw IndexOutOfRangeException(std::format("Appointments of {}", name), static_cast<long long>(num) + 1, appoints.size());
	auto target = appoints[num];
	auto it = std::ranges::find(list, target);
	if (it == list.end())
		throw BrokenLinkException(std::format("Appointment {} of {} is not registered in the common appointment list", num + 1, name));
	appoints.erase(appoints.begin() + num);
	list.erase(it);
	return;
}

void Person::sortAppoints() {
	std::ranges::stable_sort(appoints, [](const std::shared_ptr<Appoint>& a, const std::shared_ptr<Appoint>& b) {
		return a->compareByTime(*b) < 0;
		}
	);
}

Person& Person::operator+=(std::shared_ptr<Appoint> appoint) {
	if (appoint == nullptr)
		throw ObjectNotFoundException("Appointment is not specified");
	if (std::ranges::find(appoints, appoint) != appoints.end())
		throw InvalidOperationException(std::format("This appointment is already assigned to {}", name));
	appoints.push_back(appoint);
	return *this;
}

Person& Person::operator-=(std::shared_ptr<Appoint> appoint) {
	if (std::ranges::find(appoints, appoint) == appoints.end())
		throw ObjectNotFoundException(std::format("Appointment was not found in the list of {}", name));
	std::erase(appoints, appoint);
	return *this;
}