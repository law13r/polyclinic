#pragma once
#include "PolyclinicException.h"

class InvalidDataException : public PolyclinicException {
private:
	std::string field;
	std::string value;
public:
	InvalidDataException(const std::string& field, const std::string& value, const std::string& reason)
		: PolyclinicException(std::format("Invalid {} \"{}\": {}", field, value, reason)), field(field), value(value) {}

	const std::string& getField() const noexcept { return field; }
	const std::string& getValue() const noexcept { return value; }
};
