#pragma once
#include <string_view>
#include "PolyclinicException.h"

class ObjectNotFoundException : public PolyclinicException {
public:
	using PolyclinicException::PolyclinicException;

	ObjectNotFoundException(std::string_view entity, int id)
		: PolyclinicException(std::format("{} with ID {} was not found", entity, id)) {}
};
