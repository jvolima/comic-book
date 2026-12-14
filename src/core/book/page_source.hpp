#pragma once

#include <string>

#include "utils/bytes.hpp"

class PageSource {
public:
	PageSource() = default;
	PageSource(const PageSource&) = delete;
	PageSource& operator=(const PageSource&) = delete;
	virtual ~PageSource() = default;
	virtual std::string name() const = 0;
	virtual Bytes readBytes() const = 0;
};
