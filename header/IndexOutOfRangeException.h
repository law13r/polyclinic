#pragma once
#include "PolyclinicException.h"

class IndexOutOfRangeException : public PolyclinicException {
private:
	long long index;
	std::size_t size;
public:
	IndexOutOfRangeException(const std::string& where, long long index, std::size_t size)
		: PolyclinicException(where + ": index " + std::to_string(index) + " is out of range (size " + std::to_string(size) + ")"), index(index), size(size) {}

	long long getIndex() const noexcept { return index; }
	std::size_t getSize() const noexcept { return size; }
};
