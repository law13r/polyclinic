#pragma once
#include "PolyclinicException.h"

class DuplicateIdException : public PolyclinicException {
private:
	int id;
public:
	DuplicateIdException(const std::string& entity, int id)
		: PolyclinicException(entity + " with ID " + std::to_string(id) + " already exists"), id(id) {}

	int getId() const noexcept { return id; }
};
