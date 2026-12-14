#include "book/page.hpp"

#include <atomic>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "archives/zip_archive.hpp"
#include "book/page_source.hpp"
#include "book/page_state.hpp"
#include "errors/decode_error.hpp"
#include "errors/io_error.hpp"
#include "images/bmp_codec.hpp"
#include "images/image.hpp"
#include "images/image_codec_factory.hpp"
#include "images/image_info.hpp"
#include "images/pixel_format.hpp"
#include "test_helpers.hpp"
#include "utils/bytes.hpp"

namespace {

// In-memory source that counts how many times its bytes were read.
class MemoryPageSource : public PageSource {
private:
	std::string m_name;
	Bytes m_bytes;
	mutable std::atomic<int> m_readCount{0};
public:
	MemoryPageSource(std::string name, Bytes bytes) : m_name(std::move(name)), m_bytes(std::move(bytes)) {}

	std::string name() const override {
		return m_name;
	}

	Bytes readBytes() const override {
		++m_readCount;
		return m_bytes;
	}

	int readCount() const {
		return m_readCount.load();
	}
};

class FailingPageSource : public PageSource {
public:
	std::string name() const override {
		return "missing.jpg";
	}

	Bytes readBytes() const override {
		throw IoError("Cannot read missing.jpg");
	}
};

Bytes readSample(const std::string& archiveName, const std::string& entryName) {
	ZipArchive archive;
	archive.open(samplePath(archiveName));
	return archive.readEntry(entryName);
}

ImageInfo makeInfo(int width, int height) {
	ImageInfo info;
	info.width = width;
	info.height = height;
	info.format = PixelFormat::RGB8;
	info.codecName = "JPEG";
	return info;
}

class PageTest : public ::testing::Test {
protected:
	void SetUp() override {
		ImageCodecFactory::instance().clear();
		registerBuiltinCodecs();
	}

	void TearDown() override {
		ImageCodecFactory::instance().clear();
	}
};

} // namespace

TEST_F(PageTest, ExposesIndexAndSourceName) {
	Page page(3, std::make_shared<MemoryPageSource>("subfolder/page_05.jpg", Bytes{}));

	EXPECT_EQ(page.index(), 3);
	EXPECT_EQ(page.name(), "subfolder/page_05.jpg");
}

TEST_F(PageTest, DoesNotReadSourceUntilAsked) {
	const Bytes bytes = {0x01, 0x02, 0x03};
	auto source = std::make_shared<MemoryPageSource>("01.jpg", bytes);
	Page page(0, source);

	EXPECT_EQ(source->readCount(), 0);
	EXPECT_EQ(page.readBytes(), bytes);
	EXPECT_EQ(source->readCount(), 1);
}

TEST_F(PageTest, DecodeWithBytesDoesNotReadSource) {
	const Bytes jpeg = readSample("basic.cbz", "01.jpg");
	auto source = std::make_shared<MemoryPageSource>("01.jpg", jpeg);
	Page page(0, source);

	page.decode(jpeg);

	EXPECT_EQ(source->readCount(), 0);
}

TEST_F(PageTest, DecodesJpegPage) {
	auto source = std::make_shared<MemoryPageSource>("01.jpg", readSample("basic.cbz", "01.jpg"));
	Page page(0, source);

	Image image = page.decode();

	EXPECT_FALSE(image.isNull());
	EXPECT_EQ(image.width(), 1000);
	EXPECT_EQ(image.height(), 1540);
	EXPECT_EQ(image.format(), PixelFormat::RGB8);
	EXPECT_EQ(source->readCount(), 1);
}

TEST_F(PageTest, DecodesBmpPage) {
	const Bytes bmp = readSample("mixed.cbz", "page_03.bmp");
	const ImageInfo expected = BmpCodec().probe(bmp);
	Page page(2, std::make_shared<MemoryPageSource>("page_03.bmp", bmp));

	Image image = page.decode();

	EXPECT_FALSE(image.isNull());
	EXPECT_EQ(image.width(), expected.width);
	EXPECT_EQ(image.height(), expected.height);
	EXPECT_EQ(image.format(), expected.format);
}

TEST_F(PageTest, PicksCodecByContentNotByName) {
	Page page(0, std::make_shared<MemoryPageSource>("page.bmp", readSample("basic.cbz", "01.jpg")));

	Image image = page.decode();

	EXPECT_EQ(image.width(), 1000);
	EXPECT_EQ(image.height(), 1540);
}

TEST_F(PageTest, ThrowsDecodeErrorForCorruptBytes) {
	Bytes corrupt = {0xFF, 0xD8, 0xFF, 0xE0};
	corrupt.insert(corrupt.end(), 64, 0x5A);
	Page page(0, std::make_shared<MemoryPageSource>("corrupt.jpg", corrupt));

	EXPECT_THROW(page.decode(), DecodeError);
}

TEST_F(PageTest, ThrowsDecodeErrorWhenNoCodecMatches) {
	Page page(0, std::make_shared<MemoryPageSource>("unknown.jpg", Bytes{0x00, 0x01, 0x02, 0x03}));

	EXPECT_THROW(page.decode(), DecodeError);
	EXPECT_THROW(page.decode(Bytes{}), DecodeError);
}

TEST_F(PageTest, DecodeErrorMessageNamesThePage) {
	Page page(0, std::make_shared<MemoryPageSource>("nested/unknown.jpg", Bytes{0x00, 0x01}));

	try {
		page.decode();
		FAIL() << "decode() should have thrown";
	} catch (const DecodeError& error) {
		EXPECT_NE(std::string(error.what()).find("nested/unknown.jpg"), std::string::npos);
	}
}

TEST_F(PageTest, DecodeErrorLeavesStateUnchanged) {
	Page page(0, std::make_shared<MemoryPageSource>("unknown.jpg", Bytes{0x00, 0x01}));

	EXPECT_THROW(page.decode(), DecodeError);
	EXPECT_EQ(page.state(), PageState::Unknown);
	EXPECT_FALSE(page.hasInfo());
}

TEST_F(PageTest, PropagatesSourceErrors) {
	Page page(0, std::make_shared<FailingPageSource>());

	EXPECT_THROW(page.readBytes(), IoError);
	EXPECT_THROW(page.decode(), IoError);
}

TEST_F(PageTest, StartsUnknownWithoutInfo) {
	Page page(0, std::make_shared<MemoryPageSource>("01.jpg", Bytes{}));

	EXPECT_EQ(page.state(), PageState::Unknown);
	EXPECT_FALSE(page.hasInfo());
	EXPECT_THROW(page.info(), std::logic_error);
}

TEST_F(PageTest, StoresInfoAndState) {
	Page page(0, std::make_shared<MemoryPageSource>("01.jpg", Bytes{}));

	page.setInfo(makeInfo(800, 600));
	EXPECT_TRUE(page.hasInfo());
	const ImageInfo info = page.info();
	EXPECT_EQ(info.width, 800);
	EXPECT_EQ(info.height, 600);
	EXPECT_EQ(info.format, PixelFormat::RGB8);
	EXPECT_EQ(info.codecName, "JPEG");
	EXPECT_EQ(page.state(), PageState::Unknown);

	page.setState(PageState::Probed);
	EXPECT_EQ(page.state(), PageState::Probed);
	page.setState(PageState::Error);
	EXPECT_EQ(page.state(), PageState::Error);
}

TEST_F(PageTest, RejectsNullSourceAndNegativeIndex) {
	EXPECT_THROW(Page(0, nullptr), std::invalid_argument);
	EXPECT_THROW(Page(-1, std::make_shared<MemoryPageSource>("01.jpg", Bytes{})), std::invalid_argument);
}

TEST_F(PageTest, InfoAndStateAreSafeAcrossThreads) {
	Page page(0, std::make_shared<MemoryPageSource>("01.jpg", Bytes{}));
	constexpr int iterations = 1000;

	std::vector<std::thread> threads;
	for (int writer = 0; writer < 2; ++writer) {
		threads.emplace_back([&page, writer]() {
			for (int i = 0; i < iterations; ++i) {
				page.setInfo(makeInfo(100 + writer, 200 + writer));
				page.setState(writer == 0 ? PageState::Probed : PageState::Error);
			}
		});
	}
	threads.emplace_back([&page]() {
		for (int i = 0; i < iterations; ++i) {
			if (page.hasInfo()) {
				const ImageInfo info = page.info();
				EXPECT_EQ(info.height - info.width, 100);
			}
			(void)page.state();
		}
	});
	for (std::thread& thread : threads) {
		thread.join();
	}

	ASSERT_TRUE(page.hasInfo());
	const ImageInfo info = page.info();
	EXPECT_TRUE(info.width == 100 || info.width == 101);
	EXPECT_EQ(info.height - info.width, 100);
	EXPECT_NE(page.state(), PageState::Unknown);
}
