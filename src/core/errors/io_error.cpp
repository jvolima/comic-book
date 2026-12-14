#include "errors/io_error.hpp"

IoError::IoError(const std::string& message) : ComicError(message) {}
