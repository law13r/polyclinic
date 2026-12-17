#pragma once
#include "PolyclinicException.h"

class IncomparableAppointmentsException : public PolyclinicException {
public:
	using PolyclinicException::PolyclinicException;
};
