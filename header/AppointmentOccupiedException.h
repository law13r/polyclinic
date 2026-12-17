#pragma once
#include "PolyclinicException.h"

class AppointmentOccupiedException : public PolyclinicException {
public:
	AppointmentOccupiedException(std::size_t position, const std::string& date, const std::string& time)
		: PolyclinicException("Appointment " + std::to_string(position) + " (" + date + ' ' + time + ") already has a patient") {}
};
