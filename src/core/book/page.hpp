#pragma once

#include <atomic>
#include <mutex>
#include <optional>
#include <string>

#include "book/page_source_ptr.hpp"
#include "book/page_state.hpp"
#include "images/image.hpp"
#include "images/image_info.hpp"
#include "utils/bytes.hpp"

class Page {
private:
	int m_index;
	PageSourcePtr m_source;
	mutable std::mutex m_infoMutex;
	std::optional<ImageInfo> m_info;
	std::atomic<PageState> m_state{PageState::Unknown};
public:
	Page(int index, PageSourcePtr source);
	Page(const Page&) = delete;
	Page& operator=(const Page&) = delete;
	int index() const;
	std::string name() const;
	Bytes readBytes() const;
	Image decode(const Bytes& data) const;
	Image decode() const;
	bool hasInfo() const;
	ImageInfo info() const;
	void setInfo(const ImageInfo& info);
	PageState state() const;
	void setState(PageState state);
};
