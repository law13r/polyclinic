#pragma once
#include "PolyclinicException.h"

class BrokenLinkException : public PolyclinicException {
public:
	using PolyclinicException::PolyclinicException;
};
