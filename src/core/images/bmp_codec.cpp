#include "images/bmp_codec.hpp"

std::string BmpCodec::name() const {
	return "BMP";
}

std::vector<std::string> BmpCodec::extensions() const {
	return {".bmp"};
}

bool BmpCodec::canDecode(const Bytes& header) const {
	return header.size() >= 2 && header[0] == 0x42 && header[1] == 0x4D;
}
