#pragma once
#include <string_view>
#include "PolyclinicException.h"

class AppointmentOverlapException : public PolyclinicException {
public:
	AppointmentOverlapException(std::string_view doctorName, std::string_view date, std::string_view time)
		: PolyclinicException(std::format("Doctor {} already has an appointment at {} {}", doctorName, date, time)) {}
};
