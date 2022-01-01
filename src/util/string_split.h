#pragma once

#include <string>
#include <vector>

namespace k_SPwLO {
class StringSplit {
public:
    // 以delim作为分割符分割string to split。
    static std::vector<std::string> split(const std::string& string_to_split, const std::string& delim);
};
}