#pragma once

#include "archives/archive_entry.hpp"
#include "images/image_codec_factory.hpp"

enum class ArchiveEntryClassification { Keep, Reject, CheckSignature };

class ArchiveEntryFilter {
private:
	const ImageCodecFactory& m_codecFactory;
public:
	explicit ArchiveEntryFilter(const ImageCodecFactory& codecFactory = ImageCodecFactory::instance());
	ArchiveEntryClassification classify(const ArchiveEntry& entry) const;
};
