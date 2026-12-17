#include "lab.h"
#include "nurse.h"
#include "appoint.h"
#include <format>
#include "InvalidDataException.h"
#include "IndexOutOfRangeException.h"
#include "ObjectNotFoundException.h"
#include "AppointmentOccupiedException.h"

Nurse::Nurse(int id, std::string_view name, std::string_view office, std::string_view phone, std::shared_ptr<Doctor> connectedDoc, const std::vector<std::shared_ptr<Appoint>>&appoints) : Person(id, name, phone, appoints), office(office), connectedDoc(connectedDoc) {}

Nurse::Nurse(int id, std::string_view name, std::string_view office, std::string_view phone, std::shared_ptr<Doctor> connectedDoc) : Person(id, name, phone), office(office), connectedDoc(connectedDoc) {}

Nurse::Nurse(int id, std::string_view name, std::string_view office, std::string_view phone, const std::vector<std::shared_ptr<Appoint>>& appoints) : Person(id, name, phone, appoints), office(office) {}

Nurse::Nurse(int id, std::string_view name, std::string_view office, std::string_view phone) : Person(id, name, phone), office(office) {}

Nurse::Nurse(int id) : Person(id), office("default") {}

std::string Nurse::getOffice() const {
	return office;
}

std::shared_ptr<Doctor> Nurse::getDoctor() const {
	return connectedDoc.lock();
}

void Nurse::setOffice(std::string_view officeNew) {
	if (isBlank(officeNew))
		throw InvalidDataException("office", std::string_view(officeNew), "office must not be empty");
	office = officeNew;
	return;
}

void Nurse::setDoctor(std::shared_ptr<Doctor> doctor) {
	connectedDoc = doctor;
	return;
}

bool Nurse::hasDoctor() const {
	return !connectedDoc.expired();
}

std::string Nurse::getType() const {
	return "Nurse";
}

void Nurse::printInfo(std::ostream& os) const {
	Person::printInfo(os);
	os << "    office: " << office << ", doctor: ";
	if (auto doctor = connectedDoc.lock())
		os << doctor->getName() << '\n';
	else
		os << "none\n";
}

int Nurse::calculateBusyMinutes() const {
	int minutes = static_cast<int>(bookedAppointsCount()) * PROCEDURE_MINUTES;
	if (auto doctor = connectedDoc.lock())
		minutes += static_cast<int>(doctor->bookedAppointsCount()) * ASSIST_MINUTES;
	return minutes;
}

void Nurse::setPatient(const int& num, std::shared_ptr<Patient> patient) {
	if (!patient)
		throw ObjectNotFoundException("Patient is not specified");
	if (num < 0 || num >= static_cast<int>(appoints.size()))
		throw IndexOutOfRangeException(std::format("Appointments of {}", getName()), static_cast<long long>(num) + 1, appoints.size());
	if (appoints[num]->hasPatient())
		throw AppointmentOccupiedException(static_cast<std::size_t>(num) + 1, appoints[num]->getDate(), appoints[num]->getTime());
	appoints[num]->setPatient(patient);
	return;
}