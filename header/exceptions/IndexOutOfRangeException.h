#pragma once
#include <string_view>
#include "PolyclinicException.h"

class IndexOutOfRangeException : public PolyclinicException {
private:
	long long index;
	std::size_t size;
public:
	IndexOutOfRangeException(std::string_view where, long long index, std::size_t size)
		: PolyclinicException(std::format("{}: index {} is out of range (size {})", where, index, size)), index(index), size(size) {}

	long long getIndex() const noexcept { return index; }
	std::size_t getSize() const noexcept { return size; }
};
