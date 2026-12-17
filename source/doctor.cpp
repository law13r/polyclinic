#include "doctor.h"
#include "appoint.h"
#include <format>
#include "InvalidDataException.h"
#include "IndexOutOfRangeException.h"
#include "ObjectNotFoundException.h"
#include "AppointmentOccupiedException.h"

Doctor::Doctor(int id, const std::string& name, const std::string& speciality, const std::string& office, std::string_view phone, const std::vector<std::shared_ptr<Appoint>>& appoints) : Person(id, name, phone, appoints), speciality(speciality), office(office) {
}

Doctor::Doctor(int id, const std::string& name, const std::string& speciality, const std::string& office, std::string_view phone) : Person(id, name, phone), speciality(speciality), office(office) {
}

Doctor::Doctor(int id) : Person(id, "default", "default"), speciality("default"), office("default") {
}

std::string Doctor::getSpec() const {
	return speciality;
}

std::string Doctor::getOffice() const {
	return office;
}

void Doctor::setSpec(std::string_view spec) {
	if (isBlank(spec))
		throw InvalidDataException("speciality", std::string(spec), "speciality must not be empty");
	speciality = spec;
	return;
}

void Doctor::setOffice(std::string_view nOffice) {
	if (isBlank(nOffice))
		throw InvalidDataException("office", std::string(nOffice), "office must not be empty");
	office = nOffice;
	return;
}

std::string Doctor::getType() const {
	return "Doctor";
}

void Doctor::printInfo(std::ostream& os) const {
	Person::printInfo(os);
	os << "    speciality: " << speciality << ", office: " << office << '\n';
}

int Doctor::calculateBusyMinutes() const {
	return static_cast<int>(bookedAppointsCount()) * CONSULTATION_MINUTES;
}

bool Doctor::hasPatient(const int& num) {
	if (num < 0 || num >= static_cast<int>(appoints.size()))
		throw IndexOutOfRangeException(std::format("Appointments of {}", getName()), static_cast<long long>(num) + 1, appoints.size());
	if (appoints[num]->hasPatient())
		return true;
	return false;
}

void Doctor::setPatient(const int& num, std::shared_ptr<Patient> patient) {
	if (!patient)
		throw ObjectNotFoundException("Patient is not specified");
	if (num < 0 || num >= static_cast<int>(appoints.size()))
		throw IndexOutOfRangeException(std::format("Appointments of {}", getName()), static_cast<long long>(num) + 1, appoints.size());
	if (appoints[num]->hasPatient())
		throw AppointmentOccupiedException(static_cast<std::size_t>(num) + 1, appoints[num]->getDate(), appoints[num]->getTime());
	appoints[num]->setPatient(patient);
	return;
}