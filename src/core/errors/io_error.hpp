#pragma once

#include <string>

#include "errors/comic_error.hpp"

class IoError : public ComicError {
public:
	IoError(const std::string& message);
};
