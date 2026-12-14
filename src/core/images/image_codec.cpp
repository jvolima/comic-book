#include "images/image_codec.hpp"

#include <limits>

#include <Magick++.h>

#include "errors/comic_error.hpp"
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
	if (MagickCore::GetImageAlphaChannel(image.constImage()) == MagickCore::MagickTrue) {
		return PixelFormat::RGBA8;
	}
	if (image.colorSpace() == Magick::GRAYColorspace) {
		return PixelFormat::Gray8;
	}
	return PixelFormat::RGB8;
}

const char* getChannelMap(PixelFormat format) {
	switch (format) {
		case PixelFormat::Gray8:
			return "R";
		case PixelFormat::RGBA8:
			return "RGBA";
		case PixelFormat::RGB8:
			break;
	}
	return "RGB";
}
} // namespace

ImageInfo ImageCodec::probe(const Bytes& data) const {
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

Image ImageCodec::decode(const Bytes& data) const {
	if (data.empty()) {
		throw DecodeError("Cannot decode an empty image");
	}

	try {
		initializeMagick();

		Magick::Blob blob(data.data(), data.size());

		Magick::Image magickImage;
		magickImage.read(blob);

		Magick::ColorspaceType colorSpace = magickImage.colorSpace();
		if (
		  colorSpace != Magick::sRGBColorspace && colorSpace != Magick::RGBColorspace &&
		  colorSpace != Magick::GRAYColorspace
		) {
			magickImage.colorSpace(Magick::sRGBColorspace);
		}

		size_t width = magickImage.columns();
		size_t height = magickImage.rows();

		PixelFormat format = getPixelFormat(magickImage);

		validateImageSize(width, height, format);

		Image image(static_cast<int>(width), static_cast<int>(height), format);

		magickImage.write(0, 0, width, height, getChannelMap(format), Magick::CharPixel, image.data());

		return image;

	} catch (const Magick::Exception& error) {
		throw DecodeError(std::string("Failed to decode image: ") + error.what());
	}
}

bool ImageCodec::canEncode() const {
	return false;
}

Bytes ImageCodec::encode(const Image& image, int quality) const {
	throw ComicError(name() + " codec cannot encode images");
}
