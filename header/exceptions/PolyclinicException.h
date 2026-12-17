#pragma once
#include <format>
#include <stdexcept>
#include <string>

class PolyclinicException : public std::runtime_error {
public:
	using std::runtime_error::runtime_error;
};
