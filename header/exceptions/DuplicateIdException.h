#pragma once
#include <string_view>
#include "PolyclinicException.h"

class DuplicateIdException : public PolyclinicException {
private:
	int id;
public:
	DuplicateIdException(std::string_view entity, int id)
		: PolyclinicException(std::format("{} with ID {} already exists", entity, id)), id(id) {}

	int getId() const noexcept { return id; }
};
