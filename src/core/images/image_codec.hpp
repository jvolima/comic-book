#pragma once

#include <string>
#include <vector>

#include "images/image.hpp"
#include "images/image_info.hpp"
#include "utils/bytes.hpp"

class ImageCodec {
public:
	ImageCodec() = default;
	virtual ~ImageCodec() = default;
	virtual std::string name() const = 0;
	virtual std::vector<std::string> extensions() const = 0;
	virtual bool canDecode(const Bytes& header) const = 0;
	virtual ImageInfo probe(const Bytes& data) const;
	virtual Image decode(const Bytes& data) const;
	virtual bool canEncode() const;
	virtual Bytes encode(const Image& image, int quality) const;
};
