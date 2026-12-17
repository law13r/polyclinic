#include "appoint.h"
#include <array>
#include "InvalidDataException.h"
#include "ObjectNotFoundException.h"

namespace {
	using TimeKey = std::array<int, 5>;

	void checkSchedule(const std::string& date, const std::string& time) {
		if (!dateisValid(date))
			throw InvalidDataException("date", date, "expected an existing date in the format dd.mm.yyyy");
		if (!timeisValid(time))
			throw InvalidDataException("time", time, "expected a time in the format hh:mm");
	}

	void checkDoctor(const std::shared_ptr<Doctor>& doctor) {
		if (!doctor)
			throw ObjectNotFoundException("Doctor of the appointment is not specified");
	}

	TimeKey makeTimeKey(const std::string& date, const std::string& time) {
		std::istringstream dateStream{ date };
		std::istringstream timeStream{ time };
		if (auto [day, month, year, hour, minute, dot1, dot2, colon] = std::tuple<int, int, int, int, int, char, char, char>{}; dateStream >> day >> dot1 >> month >> dot2 >> year && dot1 == '.' && dot2 == '.' && dateStream.eof()
			&& timeStream >> hour >> colon >> minute && colon == ':' && timeStream.eof())
			return { year, month, day, hour, minute };
		constexpr int last = std::numeric_limits<int>::max();
		return { last, last, last, last, last };
	}
}

Appoint::Appoint(std::shared_ptr<Doctor> doctor, std::shared_ptr<Patient> patient, const std::string& date, const std::string& time) : date(date), time(time), doctor(doctor), patient(patient) {
	checkDoctor(doctor);
	checkSchedule(date, time);
}

Appoint::Appoint(std::shared_ptr<Doctor> doctor, const std::string& date, const std::string& time) : date(date), time(time), doctor(doctor) {
	checkDoctor(doctor);
	checkSchedule(date, time);
}

Appoint::Appoint(std::shared_ptr<Doctor> doctor) : date("default"), time("default"), doctor(doctor) {
	checkDoctor(doctor);
}

std::shared_ptr<Doctor> Appoint::getDoctor() const {
	return doctor.lock();
}

std::shared_ptr<Patient> Appoint::getPatient() const {
	return patient.lock();
}

std::string Appoint::getDate() const {
	return date;
}

std::string Appoint::getTime() const {
	return time;
}

void Appoint::setDoctor(std::shared_ptr<Doctor> doc) {
	checkDoctor(doc);
	doctor = doc;
	return;
}

void Appoint::setPatient(std::shared_ptr<Patient> pat) {
	patient = pat;
	return;
}

void Appoint::setDate(std::string_view dateNew) {
	if (!dateisValid(std::string(dateNew)))
		throw InvalidDataException("date", std::string(dateNew), "expected an existing date in the format dd.mm.yyyy");
	date = dateNew;
	return;
}

void Appoint::setTime(std::string_view timeNew) {
	if (!timeisValid(std::string(timeNew)))
		throw InvalidDataException("time", std::string(timeNew), "expected a time in the format hh:mm");
	time = timeNew;
	return;
}

bool Appoint::hasPatient() const {
	return !patient.expired();
}

std::strong_ordering Appoint::compareByTime(const Appoint& other) const {
	return makeTimeKey(date, time) <=> makeTimeKey(other.date, other.time);
}

bool Appoint::sameParticipants(const Appoint& other) const {
	return doctor.lock() == other.doctor.lock() && patient.lock() == other.patient.lock();
}