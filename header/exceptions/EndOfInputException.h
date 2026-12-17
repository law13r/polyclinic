#pragma once
#include <stdexcept>

class EndOfInputException : public std::runtime_error {
public:
	EndOfInputException() : std::runtime_error("Input stream was closed") {}
};
