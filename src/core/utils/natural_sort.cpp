#include "utils/natural_sort.hpp"

#include <cctype>
#include <cstddef>

namespace {

bool isDigit(char c) {
	return c >= '0' && c <= '9';
}

int lower(char c) {
	return std::tolower(static_cast<unsigned char>(c));
}

// End of the run of digits that starts at `start`.
std::size_t digitRunEnd(const std::string& text, std::size_t start) {
	std::size_t end = start;
	while (end < text.size() && isDigit(text[end])) {
		++end;
	}
	return end;
}

// First position in [start, end) that is not a leading zero.
std::size_t skipLeadingZeros(const std::string& text, std::size_t start, std::size_t end) {
	while (start < end && text[start] == '0') {
		++start;
	}
	return start;
}

// Compares the numbers a[aStart, aEnd) and b[bStart, bEnd), which have no leading zeros: a longer number is bigger,
// numbers of the same length are compared digit by digit. Returns <0, 0 or >0.
int compareNumbers(
  const std::string& a, std::size_t aStart, std::size_t aEnd, const std::string& b, std::size_t bStart, std::size_t bEnd
) {
	const std::size_t aLength = aEnd - aStart;
	const std::size_t bLength = bEnd - bStart;
	if (aLength != bLength) {
		return aLength < bLength ? -1 : 1;
	}
	for (std::size_t k = 0; k < aLength; ++k) {
		if (a[aStart + k] != b[bStart + k]) {
			return a[aStart + k] < b[bStart + k] ? -1 : 1;
		}
	}
	return 0;
}

} // namespace

bool naturalLess(const std::string& a, const std::string& b) {
	std::size_t i = 0;
	std::size_t j = 0;

	// Set by the first pair of equal numbers written with a different count of leading zeros ("1" vs "01").
	int leadingZerosTieBreak = 0;

	while (i < a.size() && j < b.size()) {
		if (isDigit(a[i]) && isDigit(b[j])) {
			const std::size_t aEnd = digitRunEnd(a, i);
			const std::size_t bEnd = digitRunEnd(b, j);
			const int order = compareNumbers(a, skipLeadingZeros(a, i, aEnd), aEnd, b, skipLeadingZeros(b, j, bEnd), bEnd);
			if (order != 0) {
				return order < 0;
			}
			const std::size_t aLength = aEnd - i;
			const std::size_t bLength = bEnd - j;
			if (leadingZerosTieBreak == 0 && aLength != bLength) {
				leadingZerosTieBreak = aLength < bLength ? -1 : 1;
			}
			i = aEnd;
			j = bEnd;
			continue;
		}

		const int aChar = lower(a[i]);
		const int bChar = lower(b[j]);
		if (aChar != bChar) {
			return aChar < bChar;
		}
		++i;
		++j;
	}

	const bool aEnded = i == a.size();
	const bool bEnded = j == b.size();
	if (aEnded != bEnded) {
		return aEnded;
	}
	if (leadingZerosTieBreak != 0) {
		return leadingZerosTieBreak < 0;
	}
	return a < b;
}
