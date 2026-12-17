#pragma once
#include "PolyclinicException.h"

class InvalidOperationException : public PolyclinicException {
public:
	using PolyclinicException::PolyclinicException;
};
