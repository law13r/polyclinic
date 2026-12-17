#pragma once
#include "PolyclinicException.h"

class DuplicateIdException : public PolyclinicException {
private:
	int id;
public:
	DuplicateIdException(const std::string& entity, int id)
		: PolyclinicException(std::format("{} with ID {} already exists", entity, id)), id(id) {}

	int getId() const noexcept { return id; }
};
