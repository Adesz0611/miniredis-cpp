#pragma once

/// @file
/// @brief Small string helpers.

#include <string>
#include <vector>

namespace miniredis {

/// @brief Converts ASCII letters to upper case.
/// @param s Input string.
/// @return The converted copy.
std::string toUpper(std::string s);

/// @brief Splits a line on whitespace; consecutive separators are collapsed.
/// @param line Input line.
/// @return The words; empty for a blank line.
std::vector<std::string> splitWords(const std::string& line);

}  // namespace miniredis
