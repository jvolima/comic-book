#include "images/image_codec_factory.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

#include "errors/decode_error.hpp"
#include "images/bmp_codec.hpp"
#include "images/jpeg_codec.hpp"

namespace {
std::string lowercase(std::string value) {
	std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
		return static_cast<char>(std::tolower(character));
	});
	return value;
}

std::string normalizedExtension(std::string extension) {
	if (!extension.empty() && extension.front() == '.') {
		extension.erase(extension.begin());
	}
	return lowercase(std::move(extension));
}
} // namespace

ImageCodecFactory& ImageCodecFactory::instance() {
	static ImageCodecFactory factory;
	return factory;
}

void registerBuiltinCodecs() {
	ImageCodecFactory& factory = ImageCodecFactory::instance();
	factory.registerCodec(std::make_unique<BmpCodec>());
	factory.registerCodec(std::make_unique<JpegCodec>());
}

void ImageCodecFactory::registerCodec(std::unique_ptr<ImageCodec> codec) {
	if (!codec) {
		throw DecodeError("Cannot register a null image codec");
	}

	const std::string codecName = codec->name();
	for (const CodecPtr& registeredCodec : m_codecs) {
		if (registeredCodec->name() == codecName) {
			throw DecodeError("Image codec '" + codecName + "' is already registered");
		}
	}

	m_codecs.push_back(std::move(codec));
}

void ImageCodecFactory::clear() {
	m_codecs.clear();
}

const ImageCodec* ImageCodecFactory::codecFor(const Bytes& data) const {
	for (const CodecPtr& codec : m_codecs) {
		if (codec->canDecode(data)) {
			return codec.get();
		}
	}
	return nullptr;
}

const ImageCodec* ImageCodecFactory::codecByName(const std::string& name) const {
	for (const CodecPtr& codec : m_codecs) {
		if (codec->name() == name) {
			return codec.get();
		}
	}
	throw DecodeError("Image codec '" + name + "' is not registered");
}

bool ImageCodecFactory::isImageName(const std::string& fileName) const {
	const std::size_t separator = fileName.find_last_of("/\\");
	const std::size_t baseNameStart = separator == std::string::npos ? 0 : separator + 1;
	const std::size_t dot = fileName.find_last_of('.');
	if (dot == std::string::npos || dot < baseNameStart || dot == baseNameStart || dot + 1 == fileName.size()) {
		return false;
	}

	const std::string extension = lowercase(fileName.substr(dot + 1));
	for (const CodecPtr& codec : m_codecs) {
		for (const std::string& supportedExtension : codec->extensions()) {
			if (normalizedExtension(supportedExtension) == extension) {
				return true;
			}
		}
	}
	return false;
}

std::vector<std::string> ImageCodecFactory::supportedExtensions() const {
	std::vector<std::string> extensions;
	for (const CodecPtr& codec : m_codecs) {
		const std::vector<std::string> codecExtensions = codec->extensions();
		extensions.insert(extensions.end(), codecExtensions.begin(), codecExtensions.end());
	}
	return extensions;
}
