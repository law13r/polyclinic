#pragma once
#include <format>
#include <stdexcept>
#include <string>

class PolyclinicException : public std::runtime_error {
public:
	explicit PolyclinicException(const std::string& message) : std::runtime_error(message) {}
};
