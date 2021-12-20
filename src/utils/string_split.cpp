#include "string_split.h"

using k_SPwLO::StringSplit;

std::vector<std::string> StringSplit::split(const std::string& string_to_split, const std::string& delim)
{
    std::vector<std::string> result;
    std::string token;
    size_t pos_start { 0 }, pos_end { 0 }, delim_len { delim.length() };
    while ((pos_end = string_to_split.find(delim, pos_start)) != std::string::npos) {
        token = string_to_split.substr(pos_start, pos_end - pos_start);
        pos_start = pos_end + delim_len;
        result.push_back(token);
    }
    result.push_back(string_to_split.substr(pos_start));
    return result;
}