#include <gtest/gtest.h>

#include <fstream>
#include <algorithm>
#include <vector>

#include "archives/rar_archive.hpp"
#include "errors/archive_error.hpp"

namespace {
	std::string samplePath(const std::string& fileName) {
		return std::string(SAMPLES_DIR) + "/" + fileName;
	}

	Bytes readHeader(const std::string& path, std::size_t count = 8) {
		std::ifstream file(path, std::ios::binary);
		Bytes header(count);
		file.read(reinterpret_cast<char*>(header.data()), static_cast<std::streamsize>(count));
		header.resize(static_cast<std::size_t>(file.gcount()));
		return header;
	}

	const ArchiveEntry* findEntry(const std::vector<ArchiveEntry>& entries, const std::string& name) {
		auto it = std::find_if(
			entries.begin(), entries.end(), [&](const ArchiveEntry& entry) 
			{ return entry.name == name; }
		);
		return it == entries.end() ? nullptr : &*it;
	}
}

TEST(RarArchiveMatches, AcceptsRar4Signature) {
    EXPECT_TRUE(RarArchive::matches({
        0x52, 0x61, 0x72, 0x21, 0x1A, 0x07, 0x00
    }));
}

TEST(RarArchiveMatches, AcceptsRar5Signature) {
    EXPECT_TRUE(RarArchive::matches({
        0x52, 0x61, 0x72, 0x21, 0x1A, 0x07, 0x01, 0x00
    }));
}

TEST(RarArchiveMatches, AcceptsRar4SignatureWithAdditionalBytes) {
    EXPECT_TRUE(RarArchive::matches({
        0x52, 0x61, 0x72, 0x21, 0x1A, 0x07, 0x00, 0x00
    }));
}

TEST(RarArchiveMatches, RejectsZipSignature) {
    EXPECT_FALSE(RarArchive::matches({
        0x50, 0x4B, 0x03, 0x04
    }));
}

TEST(RarArchiveMatches, RejectsHeaderShorterThanSignature) {
    EXPECT_FALSE(RarArchive::matches({0x52, 0x61, 0x72}));
    EXPECT_FALSE(RarArchive::matches({}));
}

TEST(RarArchiveMatches, DetectsRarByContentNotExtension) {
    EXPECT_TRUE(RarArchive::matches(readHeader(samplePath("basic.cbr"))));
    EXPECT_FALSE(RarArchive::matches(readHeader(samplePath("fake_extension.cbr"))));
}

TEST(RarArchiveOpen, OpensValidRar) {
    RarArchive archive;

    EXPECT_NO_THROW(archive.open(samplePath("basic.cbr")));
    EXPECT_TRUE(archive.isOpen());
}

TEST(RarArchiveOpen, FailsOnZipFile) {
    RarArchive archive;

    EXPECT_THROW(archive.open(samplePath("basic.cbz")), ArchiveError);
    EXPECT_FALSE(archive.isOpen());
}

TEST(RarArchiveOpen, FailsOnMissingFile) {
    RarArchive archive;

    EXPECT_THROW(archive.open(samplePath("does_not_exist.cbr")), ArchiveError);
    EXPECT_FALSE(archive.isOpen());
}

TEST(RarArchiveOpen, CloseIsSafeToCallTwice) {
    RarArchive archive;
    ASSERT_NO_THROW(archive.open(samplePath("basic.cbr")));

    archive.close();
    archive.close();

    EXPECT_FALSE(archive.isOpen());
}

TEST(RarArchiveOpen, OpenReplacesPreviouslyOpenedArchive) {
    RarArchive archive;
    ASSERT_NO_THROW(archive.open(samplePath("basic.cbr")));

    ASSERT_NO_THROW(archive.open(samplePath("basic.cbr")));

    EXPECT_TRUE(archive.isOpen());
}

TEST(RarArchiveOpen, FailedOpenClosesPreviousArchive) {
    RarArchive archive;
    ASSERT_NO_THROW(archive.open(samplePath("basic.cbr")));

    EXPECT_THROW(
        archive.open(samplePath("does_not_exist.cbr")),
        ArchiveError
    );

    EXPECT_FALSE(archive.isOpen());
    EXPECT_THROW(archive.listEntries(), ArchiveError);
}

TEST(RarArchiveOpen, ReopensAfterClose) {
    RarArchive archive;
    ASSERT_NO_THROW(archive.open(samplePath("basic.cbr")));

    archive.close();

    EXPECT_NO_THROW(archive.open(samplePath("basic.cbr")));
    EXPECT_TRUE(archive.isOpen());
}

class RarArchiveTest : public ::testing::Test {
    protected:
        void SetUp() override {
            ASSERT_NO_THROW(m_archive.open(samplePath("basic.cbr")));
        }

        RarArchive m_archive;
};

TEST_F(RarArchiveTest, ListsEveryRawEntry) {
    EXPECT_EQ(m_archive.listEntries().size(), 5u);
}

TEST_F(RarArchiveTest, ListedEntryHasNameSizeAndFileFlag) {
    std::vector<ArchiveEntry> entries = m_archive.listEntries();

    const ArchiveEntry* entry = findEntry(entries, "01.jpg");

    ASSERT_NE(entry, nullptr);
    EXPECT_EQ(entry->size, 143796u);
    EXPECT_FALSE(entry->isDirectory);
}

TEST_F(RarArchiveTest, ListsAllExpectedNames) {
    std::vector<ArchiveEntry> entries = m_archive.listEntries();

    std::vector<std::string> expectedNames = {
        "01.jpg",
        "02.jpg",
        "03.jpg",
        "04.jpg",
        "05.jpg"
    };

    ASSERT_EQ(entries.size(), expectedNames.size());

    for (std::size_t i = 0; i < expectedNames.size(); ++i) {
        EXPECT_EQ(entries[i].name, expectedNames[i]);
    }
}

TEST_F(RarArchiveTest, IsNotRandomAccess) {
    EXPECT_FALSE(m_archive.isRandomAccess());
}

TEST_F(RarArchiveTest, FormatNameIsRar) {
    EXPECT_EQ(m_archive.formatName(), "RAR");
}

TEST(RarArchiveClosed, ListEntriesThrowsWhenArchiveIsNotOpen) {
    RarArchive archive;
    EXPECT_THROW(archive.listEntries(), ArchiveError);
}

TEST_F(RarArchiveTest, ReadsDifferentEntriesSequentially) {
    Bytes first = m_archive.readEntry("01.jpg");
    Bytes second = m_archive.readEntry("02.jpg");

    EXPECT_FALSE(first.empty());
    EXPECT_FALSE(second.empty());
    EXPECT_NE(first, second);
}

TEST_F(RarArchiveTest, ReadsEntryAfterListingEntries) {
    m_archive.listEntries();

    Bytes data = m_archive.readEntry("01.jpg");

    EXPECT_EQ(data.size(), 143796u);
}

TEST_F(RarArchiveTest, ReadsExistingEntry) {
    Bytes data = m_archive.readEntry("01.jpg");

    EXPECT_EQ(data.size(), 143796u);
    EXPECT_FALSE(data.empty());
}

TEST_F(RarArchiveTest, ThrowsWhenEntryDoesNotExist) {
    EXPECT_THROW(m_archive.readEntry("nonexistent.jpg"), ArchiveError);
}

TEST_F(RarArchiveTest, ReadsAllEntries) {
    std::vector<std::string> names;

    m_archive.readAll(
        [&](const ArchiveEntry& entry, const Bytes& data) {
            names.push_back(entry.name);

            EXPECT_FALSE(data.empty());

            return true;
        }
    );

    EXPECT_EQ(names.size(), 5u);

    std::vector<std::string> expectedNames = {
        "01.jpg",
        "02.jpg",
        "03.jpg",
        "04.jpg",
        "05.jpg"
    };

    EXPECT_EQ(names, expectedNames);
}

TEST_F(RarArchiveTest, ReadAllProvidesCorrectEntryMetadata) {
    bool found = false;

    m_archive.readAll(
        [&](const ArchiveEntry& entry, const Bytes& data) {
            if (entry.name == "01.jpg") {
                found = true;

                EXPECT_EQ(entry.size, 143796u);
                EXPECT_EQ(data.size(), entry.size);
                EXPECT_FALSE(entry.isDirectory);
            }

            return true;
        }
    );

    EXPECT_TRUE(found);
}

TEST_F(RarArchiveTest, ReadAllStopsWhenVisitorReturnsFalse) {
    std::size_t count = 0;

    m_archive.readAll(
        [&](const ArchiveEntry& entry, const Bytes& data) {
            ++count;

            return count < 2;
        }
    );

    EXPECT_EQ(count, 2u);
}

TEST_F(RarArchiveTest, ReadAllWorksAfterReadingAnEntry) {
    m_archive.readEntry("01.jpg");

    std::size_t count = 0;

    m_archive.readAll(
        [&](const ArchiveEntry& entry, const Bytes& data) {
            ++count;
            return true;
        }
    );

    EXPECT_EQ(count, 5u);
}

TEST(RarArchiveClosed, ReadEntryThrowsWhenArchiveIsNotOpen) {
    RarArchive archive;

    EXPECT_THROW(archive.readEntry("01.jpg"), ArchiveError);
}

TEST(RarArchiveClosed, ReadAllThrowsWhenArchiveIsNotOpen) {
    RarArchive archive;

    EXPECT_THROW(
        archive.readAll(
            [](const ArchiveEntry& entry, const Bytes& data) {
                return true;
            }
        ),
        ArchiveError
    );
}

TEST_F(RarArchiveTest, ReadAllReturnsSameBytesAsReadEntry) {
    std::size_t count = 0;

    m_archive.readAll(
        [&](const ArchiveEntry& entry, const Bytes& readAllData) {
            Bytes readEntryData = m_archive.readEntry(entry.name);

            EXPECT_EQ(readAllData, readEntryData)
                << "Different content for entry: " << entry.name;

            ++count;
            return true;
        }
    );

    EXPECT_EQ(count, 5u);
}