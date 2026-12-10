#include "images/jpeg_codec.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include <Magick++.h>
#include <gtest/gtest.h>

#include "archives/zip_archive.hpp"
#include "errors/comic_error.hpp"
#include "errors/decode_error.hpp"
#include "images/image.hpp"
#include "images/image_info.hpp"
#include "images/pixel_format.hpp"
#include "test_helpers.hpp"
#include "utils/bytes.hpp"

namespace {

Bytes readSample(const std::string& archiveName, const std::string& entryName) {
	ZipArchive archive;
	archive.open(samplePath(archiveName));
	return archive.readEntry(entryName);
}

// None of the samples is greyscale, so build an 8×8 mid-grey JPEG with Magick++.
Bytes createGrayJpeg() {
	Magick::InitializeMagick(nullptr);

	Magick::Image image(Magick::Geometry(8, 8), Magick::Color("gray50"));
	image.type(Magick::GrayscaleType);
	image.magick("JPEG");
	image.quality(100);

	Magick::Blob blob;
	image.write(&blob);

	const auto* bytes = static_cast<const uint8_t*>(blob.data());
	return Bytes(bytes, bytes + blob.length());
}

} // namespace

TEST(JpegCodecIdentification, HasExpectedName) {
	JpegCodec codec;

	EXPECT_EQ(codec.name(), "JPEG");
}

TEST(JpegCodecIdentification, HasExpectedExtensions) {
	JpegCodec codec;

	EXPECT_EQ(codec.extensions(), (std::vector<std::string>{".jpg", ".jpeg"}));
}

TEST(JpegCodecIdentification, RecognizesJpegSignature) {
	JpegCodec codec;

	Bytes header = {0xFF, 0xD8, 0xFF, 0xE0, 0x00, 0x10};

	EXPECT_TRUE(codec.canDecode(header));
}

TEST(JpegCodecIdentification, RecognizesSampleHeader) {
	JpegCodec codec;

	EXPECT_TRUE(codec.canDecode(readSample("basic.cbz", "01.jpg")));
}

TEST(JpegCodecIdentification, RejectsInvalidSignatures) {
	JpegCodec codec;

	Bytes emptyHeader = {};
	Bytes twoByteHeader = {0xFF, 0xD8};
	Bytes pngHeader = {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A};
	Bytes bmpHeader = {0x42, 0x4D, 0x00, 0x00};

	EXPECT_FALSE(codec.canDecode(emptyHeader));
	EXPECT_FALSE(codec.canDecode(twoByteHeader));
	EXPECT_FALSE(codec.canDecode(pngHeader));
	EXPECT_FALSE(codec.canDecode(bmpHeader));
}

TEST(JpegCodecProbe, ReturnsDimensionsOfDifferentSizes) {
	JpegCodec codec;

	ImageInfo info02 = codec.probe(readSample("different_sizes.cbz", "02.jpg"));
	ImageInfo info05 = codec.probe(readSample("different_sizes.cbz", "05.jpg"));

	EXPECT_EQ(info02.width, 800);
	EXPECT_EQ(info02.height, 768);
	EXPECT_EQ(info05.width, 1024);
	EXPECT_EQ(info05.height, 768);
}

TEST(JpegCodecProbe, ReturnsRgb8AndCodecName) {
	JpegCodec codec;

	ImageInfo info = codec.probe(readSample("basic.cbz", "01.jpg"));

	EXPECT_EQ(info.format, PixelFormat::RGB8);
	EXPECT_EQ(info.codecName, "JPEG");
}

TEST(JpegCodecDecode, DecodesColorPageFromCbz) {
	JpegCodec codec;

	Image image = codec.decode(readSample("basic.cbz", "01.jpg"));

	EXPECT_EQ(image.width(), 1000);
	EXPECT_EQ(image.height(), 1540);
	EXPECT_EQ(image.format(), PixelFormat::RGB8);
	EXPECT_EQ(image.byteSize(), static_cast<size_t>(1000 * 1540 * 3));
}

TEST(JpegCodecGray, ProbeReturnsGray8) {
	JpegCodec codec;

	ImageInfo info = codec.probe(createGrayJpeg());

	EXPECT_EQ(info.width, 8);
	EXPECT_EQ(info.height, 8);
	EXPECT_EQ(info.format, PixelFormat::Gray8);
}

TEST(JpegCodecGray, DecodesToGray8) {
	JpegCodec codec;

	Image image = codec.decode(createGrayJpeg());

	ASSERT_EQ(image.format(), PixelFormat::Gray8);
	ASSERT_EQ(image.byteSize(), static_cast<size_t>(8 * 8));

	// JPEG is lossy: allow a small difference from the original grey level (50% = 128).
	for (size_t i = 0; i < image.byteSize(); ++i) {
		EXPECT_LE(std::abs(static_cast<int>(image.data()[i]) - 128), 2) << "Grey level mismatch at byte index " << i;
	}
}

TEST(JpegCodecErrors, ProbeRejectsEmptyData) {
	JpegCodec codec;
	Bytes data = {};

	EXPECT_THROW(codec.probe(data), DecodeError);
}

TEST(JpegCodecErrors, DecodeRejectsEmptyData) {
	JpegCodec codec;
	Bytes data = {};

	EXPECT_THROW(codec.decode(data), DecodeError);
}

TEST(JpegCodecErrors, DecodeRejectsTruncatedData) {
	JpegCodec codec;
	Bytes data = readSample("basic.cbz", "01.jpg");

	data.resize(data.size() / 2);

	EXPECT_THROW(codec.decode(data), DecodeError);
}

TEST(JpegCodecEncode, IsNotSupported) {
	JpegCodec codec;
	Image image(2, 2, PixelFormat::RGB8);

	EXPECT_FALSE(codec.canEncode());
	EXPECT_THROW(codec.encode(image, 90), ComicError);
}
