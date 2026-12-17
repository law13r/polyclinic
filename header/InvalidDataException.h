#pragma once
#include <string_view>
#include "PolyclinicException.h"

class InvalidDataException : public PolyclinicException {
private:
	std::string field;
	std::string value;
public:
	InvalidDataException(std::string_view field, std::string_view value, std::string_view reason)
		: PolyclinicException(std::format("Invalid {} \"{}\": {}", field, value, reason)), field(field), value(value) {}

	const std::string& getField() const noexcept { return field; }
	const std::string& getValue() const noexcept { return value; }
};
