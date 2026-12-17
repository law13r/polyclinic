#pragma once
#include "PolyclinicException.h"

class ObjectNotFoundException : public PolyclinicException {
public:
	explicit ObjectNotFoundException(const std::string& message) : PolyclinicException(message) {}
	ObjectNotFoundException(const std::string& entity, int id)
		: PolyclinicException(entity + " with ID " + std::to_string(id) + " was not found") {}
};
