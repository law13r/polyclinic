#pragma once
#include <string_view>
#include "PolyclinicException.h"

// A file could not be opened, read, written or replaced.
class FileException : public PolyclinicException {
public:
	FileException(std::string_view action, std::string_view path)
		: PolyclinicException(std::format("File error: {} \"{}\"", action, path)) {}
};
