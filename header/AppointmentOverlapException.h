#pragma once
#include "PolyclinicException.h"

class AppointmentOverlapException : public PolyclinicException {
public:
	AppointmentOverlapException(const std::string& doctorName, const std::string& date, const std::string& time)
		: PolyclinicException(std::format("Doctor {} already has an appointment at {} {}", doctorName, date, time)) {}
};
