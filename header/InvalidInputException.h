#pragma once
#include "PolyclinicException.h"

class InvalidInputException : public PolyclinicException {
public:
	explicit InvalidInputException(const std::string& reason) : PolyclinicException(reason) {}
};
