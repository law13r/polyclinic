#include "patient.h"
#include "appoint.h"
#include "InvalidDataException.h"

Patient::Patient(int id, const std::string& name, const std::string& doB, std::string_view phone, const std::vector<std::shared_ptr<Appoint>>& appoints) : Person(id, name, phone, appoints), doB(doB) {
}

Patient::Patient(int id, const std::string& name, const std::string& doB, std::string_view phone) : Person(id, name, phone), doB(doB) {
}

Patient::Patient(int id) : Person(id) {
}

std::string Patient::getDoB() const {
	return doB;
}

std::string Patient::getType() const {
	return "Patient";
}

void Patient::printInfo(std::ostream& os) const {
	Person::printInfo(os);
	os << "    date of birth: " << doB << '\n';
}

int Patient::calculateBusyMinutes() const {
	return static_cast<int>(appoints.size()) * VISIT_MINUTES;
}

void Patient::setDoB(std::string_view nDoB) {
	if (!dateisValid(std::string(nDoB)))
		throw InvalidDataException("date of birth", std::string(nDoB), "expected an existing date in the format dd.mm.yyyy");
	doB = nDoB;
	return;
}