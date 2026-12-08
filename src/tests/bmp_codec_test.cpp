#include "images/bmp_codec.hpp"

#include <Magick++.h>
#include <gtest/gtest.h>

#include "archives/zip_archive.hpp"
#include "bytes.hpp"
#include "errors/decode_error.hpp"
#include "test_helpers.hpp"

namespace {

Bytes createTestBmp() {
	return {
	  // BITMAPFILEHEADER (14 bytes)
	  0x42, 0x4D,             // Signature: BM
	  0x46, 0x00, 0x00, 0x00, // File size: 70 bytes
	  0x00, 0x00,             // Reserved
	  0x00, 0x00,             // Reserved
	  0x36, 0x00, 0x00, 0x00, // Pixel data offset: 54

		// BITMAPINFOHEADER (40 bytes)
	  0x28, 0x00, 0x00, 0x00, // Header size: 40
	  0x02, 0x00, 0x00, 0x00, // Width: 2
	  0x02, 0x00, 0x00, 0x00, // Height: 2
	  0x01, 0x00,             // Color planes: 1
	  0x18, 0x00,             // Bits per pixel: 24
	  0x00, 0x00, 0x00, 0x00, // Compression: BI_RGB
	  0x10, 0x00, 0x00, 0x00, // Image size: 16 bytes
	  0x13, 0x0B, 0x00, 0x00, // Horizontal resolution
	  0x13, 0x0B, 0x00, 0x00, // Vertical resolution
	  0x00, 0x00, 0x00, 0x00, // Colors in palette
	  0x00, 0x00, 0x00, 0x00, // Important colors

		// Pixel data (bottom row first, BGR)
	  0xFF, 0x00, 0x00, // Blue
	  0xFF, 0xFF, 0xFF, // White
	  0x00, 0x00,       // Padding

	  0x00, 0x00, 0xFF, // Red
	  0x00, 0xFF, 0x00, // Green
	  0x00, 0x00        // Padding
	};
}

Bytes createTestBmp32() {
	return {
	  // BITMAPFILEHEADER (14 bytes)
	  0x42, 0x4D,             // Signature: BM
	  0x46, 0x00, 0x00, 0x00, // File size: 70 bytes
	  0x00, 0x00,             // Reserved
	  0x00, 0x00,             // Reserved
	  0x36, 0x00, 0x00, 0x00, // Pixel data offset: 54

		// BITMAPINFOHEADER (40 bytes)
	  0x28, 0x00, 0x00, 0x00, // Header size: 40
	  0x02, 0x00, 0x00, 0x00, // Width: 2
	  0x02, 0x00, 0x00, 0x00, // Height: 2
	  0x01, 0x00,             // Color planes: 1
	  0x20, 0x00,             // Bits per pixel: 32
	  0x00, 0x00, 0x00, 0x00, // Compression: BI_RGB
	  0x10, 0x00, 0x00, 0x00, // Image size: 16 bytes
	  0x13, 0x0B, 0x00, 0x00, // Horizontal resolution
	  0x13, 0x0B, 0x00, 0x00, // Vertical resolution
	  0x00, 0x00, 0x00, 0x00, // Colors in palette
	  0x00, 0x00, 0x00, 0x00, // Important colors

		// Pixel data (bottom row first, BGRA-like bytes)
	  0xFF, 0x00, 0x00, 0xFF, // Blue
	  0xFF, 0xFF, 0xFF, 0xFF, // White

		// Top row
	  0x00, 0x00, 0xFF, 0xFF, // Red
	  0x00, 0xFF, 0x00, 0xFF  // Green
	};
}

Bytes createTestBmpTopDown() {
	Bytes data = createTestBmp();

	// Set height to -2 (top-down).
	data[22] = 0xFE;
	data[23] = 0xFF;
	data[24] = 0xFF;
	data[25] = 0xFF;

	// Swap the two pixel rows.
	for (size_t i = 0; i < 8; ++i) {
		std::swap(data[54 + i], data[54 + 8 + i]);
	}

	return data;
}

} // namespace

TEST(BmpCodecIdentification, HasExpectedName) {
	BmpCodec codec;

	EXPECT_EQ(codec.name(), "BMP");
}

TEST(BmpCodecIdentification, HasExpectedExtension) {
	BmpCodec codec;

	EXPECT_EQ(codec.extensions(), (std::vector<std::string>{".bmp"}));
}

TEST(BmpCodecIdentification, RecognizesBmpSignature) {
	BmpCodec codec;

	Bytes header = {0x42, 0x4D, 0x00, 0x00, 0x00, 0x00};

	EXPECT_TRUE(codec.canDecode(header));
}

TEST(BmpCodecIdentification, RejectsInvalidSignatures) {
	BmpCodec codec;

	Bytes emptyHeader = {};
	Bytes oneByteHeader = {0x42};
	Bytes invalidHeader = {0x50, 0x4E, 0x47, 0x00};

	EXPECT_FALSE(codec.canDecode(emptyHeader));
	EXPECT_FALSE(codec.canDecode(oneByteHeader));
	EXPECT_FALSE(codec.canDecode(invalidHeader));
}

TEST(BmpCodecProbe, ReturnsCorrectDimensions) {
	BmpCodec codec;
	Bytes data = createTestBmp();

	ImageInfo info = codec.probe(data);

	EXPECT_EQ(info.width, 2);
	EXPECT_EQ(info.height, 2);
}

TEST(BmpCodecProbe, ReturnsCorrectPixelFormat) {
	BmpCodec codec;
	Bytes data = createTestBmp();

	ImageInfo info = codec.probe(data);

	EXPECT_EQ(info.format, PixelFormat::RGB8);
}

TEST(BmpCodecProbe, ReturnsCorrectCodecName) {
	BmpCodec codec;
	Bytes data = createTestBmp();

	ImageInfo info = codec.probe(data);

	EXPECT_EQ(info.codecName, "BMP");
}

TEST(BmpCodecDecode, ReturnsCorrectDimensions) {
	BmpCodec codec;
	Bytes data = createTestBmp();

	Image image = codec.decode(data);

	EXPECT_EQ(image.width(), 2);
	EXPECT_EQ(image.height(), 2);
}

TEST(BmpCodecDecode, ReturnsCorrectPixelFormat) {
	BmpCodec codec;
	Bytes data = createTestBmp();

	Image image = codec.decode(data);

	EXPECT_EQ(image.format(), PixelFormat::RGB8);
}

TEST(BmpCodecDecode, ReturnsCorrectPixelData) {
	BmpCodec codec;
	Bytes data = createTestBmp();

	Image image = codec.decode(data);

	const uint8_t expected[] = {
	  // Top row: red, green
	  255, 0, 0, 0, 255, 0,

	  // Bottom row: blue, white
	  0, 0, 255, 255, 255, 255
	};

	ASSERT_EQ(image.byteSize(), sizeof(expected));

	for (size_t i = 0; i < sizeof(expected); ++i) {
		EXPECT_EQ(image.data()[i], expected[i]) << "Pixel data mismatch at byte index " << i;
	}
}

TEST(BmpCodecErrors, ProbeRejectsEmptyData) {
	BmpCodec codec;
	Bytes data = {};

	EXPECT_THROW(codec.probe(data), DecodeError);
}

TEST(BmpCodecErrors, DecodeRejectsEmptyData) {
	BmpCodec codec;
	Bytes data = {};

	EXPECT_THROW(codec.decode(data), DecodeError);
}

TEST(BmpCodecErrors, DecodeRejectsTruncatedData) {
	BmpCodec codec;
	Bytes data = createTestBmp();

	// Remove the last 4 bytes of the BMP file.
	data.resize(data.size() - 4);

	EXPECT_THROW(codec.decode(data), DecodeError);
}

TEST(BmpCodecIntegration, DecodesImageFromCbzArchive) {
	ZipArchive archive;
	archive.open(samplePath("mixed.cbz"));

	Bytes data = archive.readEntry("page_03.bmp");

	ASSERT_FALSE(data.empty());

	BmpCodec codec;
	Image image = codec.decode(data);

	EXPECT_EQ(image.width(), 1000);
	EXPECT_EQ(image.height(), 1540);
	EXPECT_EQ(image.format(), PixelFormat::RGB8);
}

TEST(BmpCodecDecode, ReturnsRgba8For32BitBmp) {
	BmpCodec codec;
	Bytes data = createTestBmp32();

	Image image = codec.decode(data);

	EXPECT_EQ(image.width(), 2);
	EXPECT_EQ(image.height(), 2);
	EXPECT_EQ(image.format(), PixelFormat::RGBA8);
}

TEST(BmpCodecDecode, ReturnsCorrectPixelDataFor32BitBmp) {
	BmpCodec codec;
	Bytes data = createTestBmp32();

	Image image = codec.decode(data);

	const uint8_t expected[] = {
	  // Top row: red, green
	  255, 0, 0, 255, 0, 255, 0, 255,

	  // Bottom row: blue, white
	  0, 0, 255, 255, 255, 255, 255, 255
	};

	ASSERT_EQ(image.byteSize(), sizeof(expected));

	for (size_t i = 0; i < sizeof(expected); ++i) {
		EXPECT_EQ(image.data()[i], expected[i]) << "Pixel data mismatch at byte index " << i;
	}
}

TEST(BmpCodecDecode, HandlesTopDownBmp) {
	BmpCodec codec;
	Bytes data = createTestBmpTopDown();

	Image image = codec.decode(data);
	const uint8_t expected[] = {
	  // Top row: red, green
	  255, 0, 0, 0, 255, 0,

	  // Bottom row: blue, white
	  0, 0, 255, 255, 255, 255
	};

	ASSERT_EQ(image.width(), 2);
	ASSERT_EQ(image.height(), 2);
	ASSERT_EQ(image.byteSize(), sizeof(expected));

	for (size_t i = 0; i < sizeof(expected); ++i) {
		EXPECT_EQ(image.data()[i], expected[i]) << "Pixel data mismatch at byte index " << i;
	}
}
