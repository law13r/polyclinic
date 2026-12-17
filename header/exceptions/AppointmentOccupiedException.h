#pragma once
#include <string_view>
#include "PolyclinicException.h"

class AppointmentOccupiedException : public PolyclinicException {
public:
	AppointmentOccupiedException(std::size_t position, std::string_view date, std::string_view time)
		: PolyclinicException(std::format("Appointment {} ({} {}) already has a patient", position, date, time)) {}
};
