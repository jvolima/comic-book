#include "book/file_page_source.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <system_error>
#include <utility>

#include "errors/io_error.hpp"

namespace fs = std::filesystem;

FilePageSource::FilePageSource(std::string path) : m_path(std::move(path)) {}

std::string FilePageSource::name() const {
	return fs::path(m_path).filename().string();
}

std::string FilePageSource::path() const {
	return m_path;
}

Bytes FilePageSource::readBytes() const {
	std::error_code error;
	if (!fs::is_regular_file(m_path, error)) {
		throw IoError("'" + m_path + "' is not a regular file");
	}

	const std::uintmax_t size = fs::file_size(m_path, error);
	if (error) {
		throw IoError("Failed to read the size of '" + m_path + "': " + error.message());
	}

	std::ifstream file(m_path, std::ios::binary);
	if (!file) {
		throw IoError("Failed to open '" + m_path + "'");
	}

	Bytes data(static_cast<std::size_t>(size));
	file.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
	if (file.bad() || static_cast<std::uintmax_t>(file.gcount()) != size) {
		throw IoError("Failed to read '" + m_path + "'");
	}

	return data;
}
