#pragma once

#include "archives/archive.hpp"
#include "archives/archive_handle.hpp"
#include "utils/bytes.hpp"

class RarArchive : public Archive {
private:
	bool m_solid;
	mutable ArchiveHandle m_archive;
	std::string m_path;

	void initializeReader() const;
	bool nextHeader(struct archive_entry*& entry) const;
	static std::string getEntryName(struct archive_entry* entry);
	void skipEntry(const std::string& name) const;
	Bytes readEntryData(const std::string& name) const;
public:
	RarArchive();
	~RarArchive() = default;
	static bool matches(const Bytes& header);
	void open(const std::string& path) override;
	void close() override;
	bool isOpen() const override;
	std::vector<ArchiveEntry> listEntries() const override;
	Bytes readEntry(const std::string& name) const override;
	void readAll(const EntryVisitor& visitor) const override;
	bool isRandomAccess() const override;
	std::string formatName() const override;
};
