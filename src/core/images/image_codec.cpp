#include "images/image_codec.hpp"

#include <limits>

#include <Magick++.h>

#include "errors/decode_error.hpp"

namespace {
void initializeMagick() {
	static const bool initialized = []() {
		Magick::InitializeMagick(nullptr);
		return true;
	}();

	(void)initialized;
}

void validateDimensions(size_t width, size_t height) {
	if (
	  width == 0 || height == 0 || width > static_cast<size_t>(std::numeric_limits<int>::max()) ||
	  height > static_cast<size_t>(std::numeric_limits<int>::max())
	) {
		throw DecodeError("Invalid image dimensions");
	}
}

void validateImageSize(size_t width, size_t height, PixelFormat format) {
	validateDimensions(width, height);

	size_t bpp = bytesPerPixel(format);
	size_t maxInt = static_cast<size_t>(std::numeric_limits<int>::max());

	if (width > maxInt / bpp || height > maxInt / (width * bpp)) {
		throw DecodeError("Image dimensions are too large");
	}
}

PixelFormat getPixelFormat(const Magick::Image& image) {
	return image.alpha() ? PixelFormat::RGBA8 : PixelFormat::RGB8;
}
} // namespace

ImageInfo ImageCodec::probe(const Bytes& data) {
	if (data.empty()) {
		throw DecodeError("Cannot probe an empty image");
	}

	try {
		initializeMagick();
		
		Magick::Blob blob(data.data(), data.size());

		Magick::Image image;
		image.ping(blob);

		size_t width = image.columns();
		size_t height = image.rows();

		validateDimensions(width, height);

		ImageInfo ret;
		ret.codecName = name();
		ret.width = static_cast<int>(width);
		ret.height = static_cast<int>(height);
		ret.format = getPixelFormat(image);

		return ret;

	} catch (const Magick::Exception& error) {
		throw DecodeError(std::string("Failed to probe image: ") + error.what());
	}
}

Image ImageCodec::decode(const Bytes& data) {
	if (data.empty()) {
		throw DecodeError("Cannot decode an empty image");
	}

	try {
		initializeMagick();

		Magick::Blob blob(data.data(), data.size());

		Magick::Image magickImage;
		magickImage.read(blob);

		size_t width = magickImage.columns();
		size_t height = magickImage.rows();

		PixelFormat format = getPixelFormat(magickImage);

		validateImageSize(width, height, format);

		Image image(static_cast<int>(width), static_cast<int>(height), format);

		const char* map = format == PixelFormat::RGBA8 ? "RGBA" : "RGB";

		magickImage.write(0, 0, width, height, map, Magick::CharPixel, image.data());

		return image;

	} catch (const Magick::Exception& error) {
		throw DecodeError(std::string("Failed to decode image: ") + error.what());
	}
}

bool ImageCodec::canEncode() const {
	return false;
}

Bytes ImageCodec::encode(const Image& image, int quality) {}
