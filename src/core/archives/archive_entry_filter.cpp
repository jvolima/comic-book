#include "archives/archive_entry_filter.hpp"

#include <algorithm>
#include <cctype>
#include <string>

namespace {
bool equalsIgnoreCase(const std::string& value, const std::string& expected) {
	if (value.size() != expected.size()) {
		return false;
	}

	return std::equal(value.begin(), value.end(), expected.begin(), [](unsigned char left, unsigned char right) {
		return std::tolower(left) == std::tolower(right);
	});
}

std::size_t baseNameStart(const std::string& name) {
	const std::size_t separator = name.find_last_of("/\\");
	return separator == std::string::npos ? 0 : separator + 1;
}

bool isUnderMacOsx(const std::string& name) {
	std::size_t componentStart = 0;
	while (componentStart < name.size()) {
		const std::size_t separator = name.find_first_of("/\\", componentStart);
		const std::size_t componentEnd = separator == std::string::npos ? name.size() : separator;
		if (
		  separator != std::string::npos &&
		  equalsIgnoreCase(name.substr(componentStart, componentEnd - componentStart), "__MACOSX")
		) {
			return true;
		}
		if (separator == std::string::npos) {
			break;
		}
		componentStart = separator + 1;
	}
	return false;
}

bool hasExtension(const std::string& name, std::size_t fileNameStart) {
	const std::size_t dot = name.find_last_of('.');
	return dot != std::string::npos && dot > fileNameStart && dot + 1 < name.size();
}

bool hasExtension(const std::string& name, const std::string& extension) {
	const std::size_t dot = name.find_last_of('.');
	return dot != std::string::npos && equalsIgnoreCase(name.substr(dot + 1), extension);
}
} // namespace

ArchiveEntryFilter::ArchiveEntryFilter(const ImageCodecFactory& codecFactory) : m_codecFactory(codecFactory) {}

ArchiveEntryClassification ArchiveEntryFilter::classify(const ArchiveEntry& entry) const {
	if (entry.isDirectory || entry.name.empty() || isUnderMacOsx(entry.name)) {
		return ArchiveEntryClassification::Reject;
	}

	const std::size_t fileNameStart = baseNameStart(entry.name);
	const std::string baseName = entry.name.substr(fileNameStart);
	if (
	  baseName.empty() || baseName.front() == '.' || equalsIgnoreCase(baseName, "Thumbs.db") ||
	  equalsIgnoreCase(baseName, "desktop.ini") || hasExtension(entry.name, "xml")
	) {
		return ArchiveEntryClassification::Reject;
	}

	if (m_codecFactory.isImageName(entry.name)) {
		return ArchiveEntryClassification::Keep;
	}

	if (!hasExtension(entry.name, fileNameStart)) {
		return ArchiveEntryClassification::CheckSignature;
	}

	return ArchiveEntryClassification::Reject;
}
