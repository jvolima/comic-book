#include "archives/rar_archive.hpp"

#include <archive_entry.h>

#include "errors/archive_error.hpp"

RarArchive::RarArchive() : m_archive(nullptr, archive_read_free), m_path("") {}

bool RarArchive::matches(const Bytes& header) {
	if (header.size() >= 8 &&
	    header[0] == 0x52 && header[1] == 0x61 &&
	    header[2] == 0x72 && header[3] == 0x21 &&
	    header[4] == 0x1A && header[5] == 0x07 &&
	    header[6] == 0x01 && header[7] == 0x00) {
		return true;
	}

	if (header.size() >= 7 &&
	    header[0] == 0x52 && header[1] == 0x61 &&
	    header[2] == 0x72 && header[3] == 0x21 &&
	    header[4] == 0x1A && header[5] == 0x07 &&
	    header[6] == 0x00) {
		return true;
	}
	return false;
}

void RarArchive::initializeReader() const {
	if (this->m_path.empty()) {
        throw ArchiveError("Path not defined");
    }
	
    this->m_archive.reset(archive_read_new());

    if (!this->m_archive) {
        throw ArchiveError("Failed to create RAR archive reader");
    }

    if (archive_read_support_format_rar(this->m_archive.get()) != ARCHIVE_OK || archive_read_support_format_rar5(this->m_archive.get()) != ARCHIVE_OK) {

        const char* error = archive_error_string(this->m_archive.get());
        std::string message = "Failed to enable RAR format support";

        if (error) {
            message += ": ";
            message += error;
        }

        this->m_archive.reset();
        throw ArchiveError(message);
    }

    if (archive_read_open_filename(this->m_archive.get(), this->m_path.c_str(), 10240) != ARCHIVE_OK) {
        const char* error = archive_error_string(this->m_archive.get());
        std::string message = "Failed to open RAR archive '" + this->m_path + "'";

        if (error) {
            message += ": ";
            message += error;
        }

        this->m_archive.reset();
        throw ArchiveError(message);
    }
}

bool RarArchive::nextHeader(struct archive_entry*& entry) const {
    int result = archive_read_next_header(this->m_archive.get(), &entry);

    if (result == ARCHIVE_EOF) {
        return false;
    }

    if (result != ARCHIVE_OK) {
        const char* error = archive_error_string(this->m_archive.get());
        std::string message = "Failed to read RAR archive entries";

        if (error) {
            message += ": ";
            message += error;
        }

        throw ArchiveError(message);
    }
    return true;
}

std::string RarArchive::getEntryName(struct archive_entry* entry) {
    const char* pathname = archive_entry_pathname(entry);

    if (!pathname) {
        return "";
    }

    std::string entryPath = pathname;

    if (!entryPath.empty() && entryPath.back() == '/') {
        entryPath.pop_back();
    }
    return entryPath.substr(entryPath.find_last_of('/') + 1);
}

void RarArchive::skipEntry(const std::string& name) const {
    if (archive_read_data_skip(this->m_archive.get()) != ARCHIVE_OK) {
        const char* error = archive_error_string(this->m_archive.get());
        std::string message = "Failed to skip RAR archive entry '" + name + "'";

        if (error) {
            message += ": ";
            message += error;
        }
        throw ArchiveError(message);
    }
}

Bytes RarArchive::readEntryData(const std::string& name) const {
    Bytes data;
    std::uint8_t buffer[10240];

    while (true) {
        la_ssize_t bytesRead = archive_read_data(this->m_archive.get(), buffer, sizeof(buffer));

        if (bytesRead == 0) {
            break;
        }

        if (bytesRead < 0) {
            const char* error = archive_error_string(this->m_archive.get());
            std::string message = "Failed to read RAR entry '" + name + "'";

            if (error) {
                message += ": ";
                message += error;
            }

            throw ArchiveError(message);
        }
        data.insert(data.end(), buffer, buffer + bytesRead);
    }
    return data;
}

void RarArchive::open(const std::string& path) {
    close();

    if (path.empty()) {
        throw ArchiveError("Path not defined");
    }
    this->m_path = path;

    try {
        initializeReader();
    } catch (...) {
        close();
        throw;
    }
}

void RarArchive::close() {
	if (this->m_archive) {
		archive_read_close(this->m_archive.get());
		this->m_archive.reset();
	}
	this->m_path.clear();
}

bool RarArchive::isOpen() const {
	return this->m_archive != nullptr;
}

std::vector<ArchiveEntry> RarArchive::listEntries() const {
    if (!isOpen()) {
        throw ArchiveError("Cannot list entries: archive is not open");
    }
    initializeReader();

    std::vector<ArchiveEntry> entries;
    struct archive_entry* entry;

    while (nextHeader(entry)) {
        ArchiveEntry aux;

        aux.name = getEntryName(entry);
        aux.size = archive_entry_size(entry);
        aux.isDirectory = (archive_entry_filetype(entry) == AE_IFDIR);

        skipEntry(aux.name);

        entries.push_back(aux);
    }
    return entries;
}

bool RarArchive::isRandomAccess() const {
	return false;
}

std::string RarArchive::formatName() const {
	return "RAR";
}

Bytes RarArchive::readEntry(const std::string& name) const {
    if (!isOpen()) {
        throw ArchiveError("Cannot read archive: archive is not open");
    }
    initializeReader();

    struct archive_entry* entry;

    while (nextHeader(entry)) {
        if (archive_entry_filetype(entry) == AE_IFDIR) {
            skipEntry(getEntryName(entry));
            continue;
        }

        std::string entryName = getEntryName(entry);

        if (entryName != name) {
            skipEntry(entryName);
            continue;
        }
        return readEntryData(entryName);
    }
    throw ArchiveError("RAR entry not found: " + name);
}

void RarArchive::readAll(const EntryVisitor& visitor) const {
    if (!isOpen()) {
        throw ArchiveError("Cannot read archive: archive is not open");
    }
    initializeReader();

    struct archive_entry* entry;

    while (nextHeader(entry)) {
        if (archive_entry_filetype(entry) == AE_IFDIR) {
            skipEntry(getEntryName(entry));
            continue;
        }

        ArchiveEntry aux;

        aux.name = getEntryName(entry);
        aux.size = archive_entry_size(entry);
        aux.isDirectory = false;

        Bytes data = readEntryData(aux.name);

        if (!visitor(aux, data)) {
            break;
        }
    }
}
