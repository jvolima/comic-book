#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "archives/archive_entry.hpp"
#include "utils/bytes.hpp"

std::string samplePath(const std::string& fileName);

// The first `count` bytes of the file at `path` (fewer if the file is shorter).
Bytes readHeader(const std::string& path, std::size_t count = 8);

// The entry called `name`, or nullptr when there is none.
const ArchiveEntry* findEntry(const std::vector<ArchiveEntry>& entries, const std::string& name);
