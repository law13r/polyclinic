#pragma once
#include "PolyclinicException.h"

class InvalidInputException : public PolyclinicException {
public:
	using PolyclinicException::PolyclinicException;
};
