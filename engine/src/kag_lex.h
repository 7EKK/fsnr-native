#pragma once
#include <string>
// A closing bracket in a quoted attribute is data, not the end of a KAG tag.
inline size_t kagTagEnd(const std::string& s, size_t p) {
    char quote = 0;
    bool value = false;
    for (; p < s.size(); ++p) {
        char c = s[p];
        if (quote) {
            if (c == quote) quote = 0;
            continue;
        }
        if (c == ']') return p;
        if (value && (c == ' ' || c == '\t')) continue;
        if (value && (c == '"' || c == '\'')) { quote = c; value = false; continue; }
        value = c == '=';
    }
    return std::string::npos;
}
