#pragma once

#include <memory>
#include <string>
#include <vector>

#include "images/codec_ptr.hpp"
#include "images/image_codec.hpp"
#include "utils/bytes.hpp"

class ImageCodecFactory {
private:
	ImageCodecFactory() = default;
	std::vector<CodecPtr> m_codecs;

public:
	static ImageCodecFactory& instance();
	ImageCodecFactory(const ImageCodecFactory&) = delete;
	ImageCodecFactory& operator=(const ImageCodecFactory&) = delete;

	void registerCodec(std::unique_ptr<ImageCodec> codec);
	void clear();
	const ImageCodec* codecFor(const Bytes& data) const;
	const ImageCodec* codecByName(const std::string& name) const;
	bool isImageName(const std::string& fileName) const;
	std::vector<std::string> supportedExtensions() const;
};

void registerBuiltinCodecs();
