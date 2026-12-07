#pragma once

#include <string>
#include <vector>

#include "bytes.hpp"
#include "images/image.hpp"
#include "images/image_info.hpp"

class ImageCodec {
public:
	ImageCodec() = default;
	virtual ~ImageCodec() = default;
    virtual std::string name() const = 0;
    virtual std::vector<std::string> extensions() const = 0;
    virtual bool canDecode(const Bytes& header) const = 0;
    virtual ImageInfo probe(const Bytes& data);
    virtual Image decode(const Bytes& data);
    virtual bool canEncode() const;
    virtual Bytes encode(const Image& image, int quality);
};
