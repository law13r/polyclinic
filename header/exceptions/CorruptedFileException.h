#pragma once
#include <cstddef>
#include <string_view>
#include "PolyclinicException.h"

// The file was opened, but its contents are not a valid saved state.
// line == 0 means that the problem is not tied to one line (for example a broken link between objects).
class CorruptedFileException : public PolyclinicException {
private:
	std::size_t line;
public:
	CorruptedFileException(std::string_view path, std::size_t line, std::string_view reason)
		: PolyclinicException(line == 0
			? std::format("File \"{}\" is corrupted: {}", path, reason)
			: std::format("File \"{}\" is corrupted, line {}: {}", path, line, reason)), line(line) {}

	std::size_t getLine() const noexcept { return line; }
};
