#include "images/image_codec_factory.hpp"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "archives/zip_archive.hpp"
#include "errors/decode_error.hpp"
#include "images/image.hpp"
#include "images/image_info.hpp"
#include "test_helpers.hpp"

namespace {
class FactoryTestCodec : public ImageCodec {
public:
	FactoryTestCodec(std::string codecName, std::vector<std::string> codecExtensions, uint8_t signature)
	    : m_name(std::move(codecName)), m_extensions(std::move(codecExtensions)), m_signature(signature) {}

	std::string name() const override {
		return m_name;
	}

	std::vector<std::string> extensions() const override {
		return m_extensions;
	}

	bool canDecode(const Bytes& header) const override {
		return !header.empty() && header.front() == m_signature;
	}

private:
	std::string m_name;
	std::vector<std::string> m_extensions;
	uint8_t m_signature;
};

std::unique_ptr<ImageCodec>
makeCodec(const std::string& name, std::vector<std::string> extensions, uint8_t signature = 0xA5) {
	return std::make_unique<FactoryTestCodec>(name, std::move(extensions), signature);
}

class ImageCodecFactoryTest : public ::testing::Test {
protected:
	void SetUp() override {
		ImageCodecFactory::instance().clear();
	}

	void TearDown() override {
		ImageCodecFactory::instance().clear();
	}
};
} // namespace

TEST_F(ImageCodecFactoryTest, SelectsCodecByContentAndReturnsNullWhenUnmatched) {
	ImageCodecFactory& factory = ImageCodecFactory::instance();
	factory.registerCodec(makeCodec("FACTORY_CONTENT_TEST", {".factory-content"}, 0xA1));

	const ImageCodec* matchingCodec = factory.codecFor(Bytes{0xA1, 0x00});
	ASSERT_NE(matchingCodec, nullptr);
	EXPECT_EQ(matchingCodec->name(), "FACTORY_CONTENT_TEST");
	EXPECT_EQ(factory.codecFor(Bytes{0xA2, 0x00}), nullptr);
}

TEST_F(ImageCodecFactoryTest, LooksUpCodecByNameAndThrowsForUnknownName) {
	ImageCodecFactory& factory = ImageCodecFactory::instance();
	factory.registerCodec(makeCodec("FACTORY_NAME_TEST", {".factory-name"}));

	EXPECT_EQ(factory.codecByName("FACTORY_NAME_TEST")->name(), "FACTORY_NAME_TEST");
	EXPECT_THROW(factory.codecByName("UNKNOWN_FACTORY_TEST"), DecodeError);
}

TEST_F(ImageCodecFactoryTest, RejectsNullAndDuplicateRegistrations) {
	ImageCodecFactory& factory = ImageCodecFactory::instance();

	EXPECT_THROW(factory.registerCodec(nullptr), DecodeError);

	factory.registerCodec(makeCodec("FACTORY_DUPLICATE_TEST", {".factory-duplicate"}));
	EXPECT_THROW(factory.registerCodec(makeCodec("FACTORY_DUPLICATE_TEST", {".other-extension"})), DecodeError);
}

TEST_F(ImageCodecFactoryTest, MatchesExtensionsCaseInsensitivelyAndListsThem) {
	ImageCodecFactory& factory = ImageCodecFactory::instance();
	factory.registerCodec(makeCodec("FACTORY_EXTENSION_TEST", {".factory-image", ".factory-alt"}));

	EXPECT_TRUE(factory.isImageName("/pages/001.FACTORY-IMAGE"));
	EXPECT_FALSE(factory.isImageName("/pages/001.factory-image.bak"));
	EXPECT_FALSE(factory.isImageName("/pages/.factory-image"));
	EXPECT_FALSE(factory.isImageName("/pages/001."));

	const std::vector<std::string> extensions = factory.supportedExtensions();
	EXPECT_NE(std::find(extensions.begin(), extensions.end(), ".factory-image"), extensions.end());
	EXPECT_NE(std::find(extensions.begin(), extensions.end(), ".factory-alt"), extensions.end());
}

TEST_F(ImageCodecFactoryTest, ClearRemovesAllRegisteredCodecs) {
	ImageCodecFactory& factory = ImageCodecFactory::instance();
	factory.registerCodec(makeCodec("FACTORY_CLEAR_TEST", {".factory-clear"}));

	factory.clear();

	EXPECT_EQ(factory.codecFor(Bytes{0xA5}), nullptr);
	EXPECT_THROW(factory.codecByName("FACTORY_CLEAR_TEST"), DecodeError);
	EXPECT_FALSE(factory.isImageName("page.factory-clear"));
	EXPECT_TRUE(factory.supportedExtensions().empty());
}

TEST_F(ImageCodecFactoryTest, RegistersBuiltinCodecsAndDetectsContentIndependentlyOfName) {
	registerBuiltinCodecs();

	ImageCodecFactory& factory = ImageCodecFactory::instance();
	EXPECT_EQ(factory.codecByName("BMP")->name(), "BMP");
	EXPECT_EQ(factory.codecByName("JPEG")->name(), "JPEG");
	const ImageCodec* bmpCodec = factory.codecFor(Bytes{0x42, 0x4D});
	ASSERT_NE(bmpCodec, nullptr);
	EXPECT_EQ(bmpCodec->name(), "BMP");

	const std::string misnamedFile = "page.bmp";
	const Bytes jpegBytes = {0xFF, 0xD8, 0xFF, 0xE0};
	ASSERT_NE(factory.codecFor(jpegBytes), nullptr);
	EXPECT_EQ(factory.codecFor(jpegBytes)->name(), "JPEG");
	EXPECT_TRUE(factory.isImageName(misnamedFile));
	EXPECT_TRUE(factory.isImageName("PAGE.JPG"));
	EXPECT_FALSE(factory.isImageName("info.xml"));
	EXPECT_EQ(factory.codecFor(Bytes{0x00, 0x01, 0x02}), nullptr);
}

TEST_F(ImageCodecFactoryTest, ProbesAndDecodesThroughTheConstCodecItReturns) {
	registerBuiltinCodecs();

	ZipArchive archive;
	archive.open(samplePath("basic.cbz"));
	const Bytes jpeg = archive.readEntry("01.jpg");

	const ImageCodec* codec = ImageCodecFactory::instance().codecFor(jpeg);
	ASSERT_NE(codec, nullptr);

	const ImageInfo info = codec->probe(jpeg);
	Image image = codec->decode(jpeg);
	EXPECT_EQ(info.width, 1000);
	EXPECT_EQ(info.height, 1540);
	EXPECT_EQ(image.width(), info.width);
	EXPECT_EQ(image.height(), info.height);
}
