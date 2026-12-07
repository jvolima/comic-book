#include "test_helpers.hpp"

#include <algorithm>
#include <fstream>
#include <ios>

std::string samplePath(const std::string& fileName) {
	return std::string(SAMPLES_DIR) + "/" + fileName;
}

Bytes readHeader(const std::string& path, std::size_t count) {
	std::ifstream file(path, std::ios::binary);
	Bytes header(count);
	file.read(reinterpret_cast<char*>(header.data()), static_cast<std::streamsize>(count));
	header.resize(static_cast<std::size_t>(file.gcount()));
	return header;
}

const ArchiveEntry* findEntry(const std::vector<ArchiveEntry>& entries, const std::string& name) {
	auto it = std::find_if(entries.begin(), entries.end(), [&](const ArchiveEntry& entry) { return entry.name == name; });
	return it == entries.end() ? nullptr : &*it;
}
