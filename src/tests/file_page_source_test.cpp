#include "book/file_page_source.hpp"

#include <filesystem>
#include <fstream>
#include <ios>
#include <memory>
#include <string>
#include <system_error>

#include <gtest/gtest.h>

#include "archives/zip_archive.hpp"
#include "book/page.hpp"
#include "errors/comic_error.hpp"
#include "errors/io_error.hpp"
#include "images/image.hpp"
#include "images/image_codec_factory.hpp"
#include "test_helpers.hpp"
#include "utils/bytes.hpp"

namespace fs = std::filesystem;

namespace {

void writeFile(const fs::path& path, const Bytes& bytes) {
	std::ofstream file(path, std::ios::binary);
	file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
}

class FilePageSourceTest : public ::testing::Test {
protected:
	void SetUp() override {
		const ::testing::TestInfo* info = ::testing::UnitTest::GetInstance()->current_test_info();
		m_dir = fs::temp_directory_path() /
		        (std::string("comic_file_page_source_") + info->test_suite_name() + "_" + info->name());
		fs::remove_all(m_dir);
		fs::create_directories(m_dir);
		ImageCodecFactory::instance().clear();
		registerBuiltinCodecs();
	}

	void TearDown() override {
		ImageCodecFactory::instance().clear();
		std::error_code ignored;
		fs::remove_all(m_dir, ignored);
	}

	std::string pathFor(const std::string& fileName) const {
		return (m_dir / fileName).string();
	}

	fs::path m_dir;
};

} // namespace

TEST_F(FilePageSourceTest, NameIsFileNameAndPathIsFull) {
	const std::string path = pathFor("01.jpg");
	FilePageSource source(path);

	EXPECT_EQ(source.name(), "01.jpg");
	EXPECT_EQ(source.path(), path);
}

TEST_F(FilePageSourceTest, ConstructionDoesNotTouchDisk) {
	EXPECT_NO_THROW(FilePageSource(pathFor("does_not_exist.jpg")));
}

TEST_F(FilePageSourceTest, ReadsWholeFile) {
	const Bytes bytes = {0x00, 0xFF, 0x10, 0x0A, 0x0D, 0x1A, 0x42};
	writeFile(m_dir / "page.bin", bytes);
	FilePageSource source(pathFor("page.bin"));

	EXPECT_EQ(source.readBytes(), bytes);
}

TEST_F(FilePageSourceTest, ReadsEmptyFileAsEmptyBytes) {
	writeFile(m_dir / "empty.jpg", Bytes{});
	FilePageSource source(pathFor("empty.jpg"));

	EXPECT_TRUE(source.readBytes().empty());
}

TEST_F(FilePageSourceTest, MissingFileThrowsIoError) {
	FilePageSource source(pathFor("does_not_exist.jpg"));

	EXPECT_THROW(source.readBytes(), IoError);
	EXPECT_THROW(source.readBytes(), ComicError);
}

TEST_F(FilePageSourceTest, DirectoryThrowsIoError) {
	fs::create_directories(m_dir / "folder.jpg");
	FilePageSource source(pathFor("folder.jpg"));

	EXPECT_THROW(source.readBytes(), IoError);
}

TEST_F(FilePageSourceTest, PageOverFileSourceDecodesJpeg) {
	ZipArchive archive;
	archive.open(samplePath("basic.cbz"));
	writeFile(m_dir / "01.jpg", archive.readEntry("01.jpg"));
	Page page(0, std::make_shared<FilePageSource>(pathFor("01.jpg")));

	Image image = page.decode();

	EXPECT_EQ(page.name(), "01.jpg");
	EXPECT_EQ(image.width(), 1000);
	EXPECT_EQ(image.height(), 1540);
}
