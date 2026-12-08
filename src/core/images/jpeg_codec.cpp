#include "images/jpeg_codec.hpp"

std::string JpegCodec::name() const {
	return "JPEG";
}

std::vector<std::string> JpegCodec::extensions() const {
	return {".jpg", ".jpeg"};
}

bool JpegCodec::canDecode(const Bytes& header) const {
	return header.size() >= 3 && header[0] == 0xFF && header[1] == 0xD8 && header[2] == 0xFF;
}
