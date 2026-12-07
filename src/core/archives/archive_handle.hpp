#include <memory>

#include <archive.h>

using ArchiveHandle = std::unique_ptr<archive, decltype(&archive_read_free)>;
