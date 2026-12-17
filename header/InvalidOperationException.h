#pragma once
#include "PolyclinicException.h"

class InvalidOperationException : public PolyclinicException {
public:
	explicit InvalidOperationException(const std::string& message) : PolyclinicException(message) {}
};
