#pragma once

#include "images/image_codec.hpp"

class JpegCodec : public ImageCodec {
public:
	std::string name() const override;
	std::vector<std::string> extensions() const override;
	bool canDecode(const Bytes& header) const override;
};
