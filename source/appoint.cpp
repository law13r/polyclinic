#include "appoint.h"
#include <array>

namespace {
	// {year, month, day, hour, minute}: comparing the arrays element by element gives chronological order.
	// (Comparing the "dd.mm.yyyy" strings as text would order by day first, then month, then year.)
	using TimeKey = std::array<int, 5>;

	TimeKey makeTimeKey(const std::string& date, const std::string& time) {
		std::istringstream dateStream{ date };
		std::istringstream timeStream{ time };
		int day = 0, month = 0, year = 0, hour = 0, minute = 0;
		char dot1 = 0, dot2 = 0, colon = 0;
		if (dateStream >> day >> dot1 >> month >> dot2 >> year && dot1 == '.' && dot2 == '.' && dateStream.eof()
			&& timeStream >> hour >> colon >> minute && colon == ':' && timeStream.eof())
			return { year, month, day, hour, minute };
		const int last = std::numeric_limits<int>::max();
		return { last, last, last, last, last };
	}
}

Appoint::Appoint(std::shared_ptr<Doctor> doctor, std::shared_ptr<Patient> patient, const std::string& date, const std::string& time) : date(date), time(time), doctor(doctor), patient(patient) {
}

Appoint::Appoint(std::shared_ptr<Doctor> doctor, const std::string& date, const std::string& time) : date(date), time(time), doctor(doctor) {
}

Appoint::Appoint(std::shared_ptr<Doctor> doctor) : date("default"), time("default"), doctor(doctor) {
	return;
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
	doctor = doc;
	return;
}

void Appoint::setPatient(std::shared_ptr<Patient> pat) {
	patient = pat;
	return;
}

void Appoint::setDate(std::string_view dateNew) {
	date = dateNew;
	return;
}

void Appoint::setTime(std::string_view timeNew) {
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