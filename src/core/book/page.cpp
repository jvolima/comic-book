#include "book/page.hpp"

#include <stdexcept>
#include <utility>

#include "errors/decode_error.hpp"
#include "images/image_codec.hpp"
#include "images/image_codec_factory.hpp"

Page::Page(int index, PageSourcePtr source) : m_index(index), m_source(std::move(source)) {
	if (m_index < 0) {
		throw std::invalid_argument("Page index cannot be negative");
	}
	if (!m_source) {
		throw std::invalid_argument("Page source cannot be null");
	}
}

int Page::index() const {
	return m_index;
}

std::string Page::name() const {
	return m_source->name();
}

Bytes Page::readBytes() const {
	return m_source->readBytes();
}

Image Page::decode(const Bytes& data) const {
	const ImageCodec* codec = ImageCodecFactory::instance().codecFor(data);
	if (!codec) {
		throw DecodeError("No image codec recognises page '" + name() + "'");
	}

	try {
		return codec->decode(data);
	} catch (const DecodeError& error) {
		throw DecodeError("Failed to decode page '" + name() + "': " + error.what());
	}
}

Image Page::decode() const {
	return decode(readBytes());
}

bool Page::hasInfo() const {
	std::lock_guard<std::mutex> lock(m_infoMutex);
	return m_info.has_value();
}

ImageInfo Page::info() const {
	std::lock_guard<std::mutex> lock(m_infoMutex);
	if (!m_info) {
		throw std::logic_error("Page '" + name() + "' has not been probed yet");
	}
	return *m_info;
}

void Page::setInfo(const ImageInfo& info) {
	std::lock_guard<std::mutex> lock(m_infoMutex);
	m_info = info;
}

PageState Page::state() const {
	return m_state.load();
}

void Page::setState(PageState state) {
	m_state.store(state);
}
