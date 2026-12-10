#include "utils/natural_sort.hpp"

#include <algorithm>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "archives/archive_entry.hpp"
#include "archives/zip_archive.hpp"
#include "test_helpers.hpp"

namespace {

// Names of the pages in `natural_sort.cbz`: files only, without the `__MACOSX/` metadata.
std::vector<std::string> naturalSortPageNames() {
	ZipArchive archive;
	archive.open(samplePath("natural_sort.cbz"));
	std::vector<std::string> names;
	for (const ArchiveEntry& entry : archive.listEntries()) {
		if (!entry.isDirectory && entry.name.rfind("__MACOSX/", 0) != 0) {
			names.push_back(entry.name);
		}
	}
	return names;
}

} // namespace

TEST(NaturalLess, SortsSamplePagesInNumericOrder) {
	std::vector<std::string> names = naturalSortPageNames();
	std::sort(names.begin(), names.end(), naturalLess);

	const std::vector<std::string> expected{"1.jpg", "2.jpg", "3.jpg", "4.jpg",  "5.jpg",  "6.jpg",
	                                        "7.jpg", "8.jpg", "9.jpg", "10.jpg", "11.jpg", "12.jpg"};
	EXPECT_EQ(names, expected);
}

TEST(NaturalLess, ComparesNumbersByValue) {
	EXPECT_TRUE(naturalLess("page2", "page10"));
	EXPECT_FALSE(naturalLess("page10", "page2"));
}

TEST(NaturalLess, IgnoresCase) {
	EXPECT_TRUE(naturalLess("Page_01.jpg", "page_02.jpg"));
	EXPECT_FALSE(naturalLess("page_02.jpg", "Page_01.jpg"));
}

TEST(NaturalLess, ComparesFullPath) {
	EXPECT_TRUE(naturalLess("page_04.bmp", "subfolder/page_05.jpg"));
	EXPECT_FALSE(naturalLess("subfolder/page_05.jpg", "page_04.bmp"));
}

TEST(NaturalLess, IgnoresLeadingZerosWhenValuesDiffer) {
	EXPECT_TRUE(naturalLess("01", "2"));
	EXPECT_TRUE(naturalLess("001.jpg", "2.jpg"));
	EXPECT_FALSE(naturalLess("2.jpg", "001.jpg"));
}

TEST(NaturalLess, BreaksLeadingZerosTieWithFewerZerosFirst) {
	EXPECT_TRUE(naturalLess("1", "01"));
	EXPECT_FALSE(naturalLess("01", "1"));
	EXPECT_TRUE(naturalLess("1.jpg", "01.jpg"));
	EXPECT_FALSE(naturalLess("01.jpg", "1.jpg"));
}

TEST(NaturalLess, LeadingZerosTieComesAfterTheRestOfTheName) {
	EXPECT_TRUE(naturalLess("01a", "1b"));
	EXPECT_FALSE(naturalLess("1b", "01a"));
}

TEST(NaturalLess, ComparesNumbersLongerThanAnInteger) {
	EXPECT_TRUE(naturalLess("p99999999999999999999999", "p100000000000000000000000"));
	EXPECT_FALSE(naturalLess("p100000000000000000000000", "p99999999999999999999999"));
	EXPECT_TRUE(naturalLess("p123456789012345678901234567890", "p123456789012345678901234567891"));
	EXPECT_TRUE(naturalLess("123456789012345678901234567890a", "123456789012345678901234567890b"));
}

TEST(NaturalLess, ComparesEachNumberInTheName) {
	EXPECT_TRUE(naturalLess("ch2_p10", "ch10_p2"));
	EXPECT_TRUE(naturalLess("ch2_p2", "ch2_p10"));
	EXPECT_FALSE(naturalLess("ch2_p10", "ch2_p2"));
}

TEST(NaturalLess, PutsPrefixFirst) {
	EXPECT_TRUE(naturalLess("page", "page1"));
	EXPECT_FALSE(naturalLess("page1", "page"));
	EXPECT_TRUE(naturalLess("", "a"));
	EXPECT_FALSE(naturalLess("a", ""));
}

TEST(NaturalLess, IsIrreflexive) {
	for (const std::string name : {"", "a", "page10.jpg", "01", "subfolder/page_05.jpg"}) {
		EXPECT_FALSE(naturalLess(name, name)) << name;
	}
}

TEST(NaturalLess, OrdersCaseOnlyDifferenceDeterministically) {
	EXPECT_NE(naturalLess("PAGE.jpg", "page.jpg"), naturalLess("page.jpg", "PAGE.jpg"));
}
