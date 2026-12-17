#pragma once
#include "PolyclinicException.h"

class AppointmentOverlapException : public PolyclinicException {
public:
	AppointmentOverlapException(const std::string& doctorName, const std::string& date, const std::string& time)
		: PolyclinicException("Doctor " + doctorName + " already has an appointment at " + date + ' ' + time) {}
};
