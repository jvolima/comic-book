#pragma once

#include <string>

// Orders names the way a human expects, so "2.jpg" comes before "10.jpg".
// - Runs of digits are compared by numeric value, without ever converting them to an integer, so very long numbers
//   cannot overflow.
// - Everything else is compared one character at a time, ignoring ASCII case.
// - The whole string is compared, so a full path such as "subfolder/page_05.jpg" is treated as plain text.
// - Names that only differ by leading zeros ("1" vs "01") or by case ("PAGE" vs "page") still get a fixed order: fewer
//   leading zeros first, then a plain byte comparison. It is a strict weak ordering, usable with std::sort.
bool naturalLess(const std::string& a, const std::string& b);
