#include "archives/archive_entry_filter.hpp"

#include <algorithm>
#include <vector>

#include <gtest/gtest.h>

#include "archives/zip_archive.hpp"
#include "images/image_codec_factory.hpp"
#include "test_helpers.hpp"

class ArchiveEntryFilterTest : public ::testing::Test {
protected:
	void SetUp() override {
		ImageCodecFactory::instance().clear();
		registerBuiltinCodecs();
	}

	void TearDown() override {
		ImageCodecFactory::instance().clear();
	}

	ArchiveEntryFilter m_filter;
};

TEST_F(ArchiveEntryFilterTest, RejectsDirectoriesAndOperatingSystemMetadata) {
	EXPECT_EQ(m_filter.classify({"pages/", 0, true}), ArchiveEntryClassification::Reject);
	EXPECT_EQ(m_filter.classify({"__MACOSX/._01.jpg", 0, false}), ArchiveEntryClassification::Reject);
	EXPECT_EQ(m_filter.classify({"nested/__MACOSX/page.jpg", 0, false}), ArchiveEntryClassification::Reject);
	EXPECT_EQ(m_filter.classify({"nested/._page.jpg", 0, false}), ArchiveEntryClassification::Reject);
	EXPECT_EQ(m_filter.classify({"nested/.DS_Store", 0, false}), ArchiveEntryClassification::Reject);
	EXPECT_EQ(m_filter.classify({"Thumbs.db", 0, false}), ArchiveEntryClassification::Reject);
	EXPECT_EQ(m_filter.classify({"nested/desktop.ini", 0, false}), ArchiveEntryClassification::Reject);
	EXPECT_EQ(m_filter.classify({"ComicInfo.xml", 0, false}), ArchiveEntryClassification::Reject);
	EXPECT_EQ(m_filter.classify({"nested/TOC.XML", 0, false}), ArchiveEntryClassification::Reject);
}

TEST_F(ArchiveEntryFilterTest, KeepsKnownImageNamesAndRejectsUnsupportedExtensions) {
	EXPECT_EQ(m_filter.classify({"page.jpg", 0, false}), ArchiveEntryClassification::Keep);
	EXPECT_EQ(m_filter.classify({"nested/page.BMP", 0, false}), ArchiveEntryClassification::Keep);
	EXPECT_EQ(m_filter.classify({"notes.txt", 0, false}), ArchiveEntryClassification::Reject);
}

TEST_F(ArchiveEntryFilterTest, MarksExtensionlessEntriesForSignatureInspection) {
	EXPECT_EQ(m_filter.classify({"page", 0, false}), ArchiveEntryClassification::CheckSignature);
	EXPECT_EQ(m_filter.classify({"nested/page", 0, false}), ArchiveEntryClassification::CheckSignature);
	EXPECT_EQ(m_filter.classify({"folder.with.dots/page", 0, false}), ArchiveEntryClassification::CheckSignature);
}

TEST_F(ArchiveEntryFilterTest, FiltersSampleArchiveEntriesWithoutChangingRawInventory) {
	ZipArchive archive;
	archive.open(samplePath("basic.cbz"));
	const std::vector<ArchiveEntry> basicEntries = archive.listEntries();

	ASSERT_EQ(basicEntries.size(), 10u);
	EXPECT_EQ(
	  std::count_if(
	    basicEntries.begin(), basicEntries.end(),
	    [this](const ArchiveEntry& entry) { return m_filter.classify(entry) == ArchiveEntryClassification::Keep; }
	  ),
	  5
	);

	archive.close();
	archive.open(samplePath("mixed.cbz"));
	const std::vector<ArchiveEntry> mixedEntries = archive.listEntries();

	ASSERT_EQ(mixedEntries.size(), 9u);
	EXPECT_EQ(
	  std::count_if(
	    mixedEntries.begin(), mixedEntries.end(),
	    [this](const ArchiveEntry& entry) { return m_filter.classify(entry) == ArchiveEntryClassification::Keep; }
	  ),
	  6
	);
	EXPECT_EQ(m_filter.classify({"subfolder/", 0, true}), ArchiveEntryClassification::Reject);
	EXPECT_EQ(m_filter.classify({"subfolder/page_05.jpg", 0, false}), ArchiveEntryClassification::Keep);
}
