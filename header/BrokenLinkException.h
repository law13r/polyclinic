#pragma once
#include "PolyclinicException.h"

class BrokenLinkException : public PolyclinicException {
public:
	explicit BrokenLinkException(const std::string& message) : PolyclinicException(message) {}
};
