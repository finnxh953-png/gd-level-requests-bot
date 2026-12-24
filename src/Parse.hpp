#pragma once
#include <regex>
#include <string>
#include <vector>

// Finds level IDs such as 123456789 or 123,456,789
inline std::vector<int> findLevelIDs(std::string const& text) {
    static const std::regex pattern(R"(\d{1,3}(?:,\d{3})+(?!\d)|\d+)");
    std::vector<int> ids;
    for (std::sregex_iterator it(text.begin(), text.end(), pattern), end; it != end; ++it) {
        std::string digits;
        for (char c : it->str()) if (c != ',') digits += c;
        if (digits.size() < 5 || digits.size() > 10) continue;
        long long value = std::stoll(digits);
        if (value <= 2147483647LL) ids.push_back(static_cast<int>(value));
    }
    return ids;
}

// Accepts watch?v=, youtu.be/, /live/ links, or a bare 11 character video ID
inline std::string findVideoID(std::string const& link) {
    static const std::regex url(R"((?:v=|youtu\.be/|/live/)([A-Za-z0-9_-]{11}))");
    static const std::regex bare(R"([A-Za-z0-9_-]{11})");
    std::smatch m;
    if (std::regex_search(link, m, url)) return m[1].str();
    if (std::regex_match(link, bare)) return link;
    return "";
}
