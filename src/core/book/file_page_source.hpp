#pragma once

#include <string>

#include "book/page_source.hpp"
#include "utils/bytes.hpp"

class FilePageSource : public PageSource {
private:
	std::string m_path;
public:
	explicit FilePageSource(std::string path);
	std::string name() const override;
	std::string path() const;
	Bytes readBytes() const override;
};
