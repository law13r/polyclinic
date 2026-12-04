#pragma once
#include "lab.h"
#include "patient.h"
#include "doctor.h"
#include "incomparableAppointmentsException.h"

class Appoint {
private:
	std::string date;
	std::string time;
	// weak_ptr: the appointment only refers to the doctor and the patient, it does not own them.
	// Doctor/Patient own their appointments (shared_ptr), so shared_ptr here would create
	// a reference cycle and the objects would never be destroyed.
	std::weak_ptr<Doctor> doctor;
	std::weak_ptr<Patient> patient;

	bool sameParticipants(const Appoint& other) const;
public:
	Appoint(std::shared_ptr<Doctor>, std::shared_ptr<Patient>, const std::string&, const std::string&);
	Appoint(std::shared_ptr<Doctor>, const std::string&, const std::string&);
	explicit Appoint(std::shared_ptr<Doctor>);

	std::shared_ptr<Doctor> getDoctor() const;
	std::shared_ptr<Patient> getPatient() const;
	std::string getDate() const;
	std::string getTime() const;

	void setDoctor(std::shared_ptr<Doctor>);
	void setPatient(std::shared_ptr<Patient>);
	void setDate(std::string_view);
	void setTime(std::string_view);

	bool hasPatient() const;

	// Chronological comparison by date and time only, participants are ignored.
	// Unlike operator<=> it never throws; a date/time that cannot be parsed goes after all valid ones.
	std::strong_ordering compareByTime(const Appoint& other) const;
	
	friend std::ostream& operator<<(std::ostream& os, const Appoint& appoint) {
		os << appoint.date << ' ' << appoint.time;
		return os;
	}

	friend std::istream& operator>>(std::istream& is, Appoint& appoint) {
		is >> appoint.date >> appoint.time;
		return is;
	}

	auto operator<=>(const Appoint& other) const {
		if (!sameParticipants(other))
			throw IncomparableAppointmentsException("Nothing to compare\n");
		if (auto cmp = date <=> other.date; cmp != 0)
			return cmp;
		return time <=> other.time;
	}

	bool operator==(const Appoint& other) const {
		if (!sameParticipants(other) || date != other.date)
			return false;
		return time == other.time;
	}
};