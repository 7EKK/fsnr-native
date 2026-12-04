#pragma once
#include "mod_routes.h"
#include "mod_gallery.h"
#include <algorithm>
#include <cctype>
#include <string>
#include <vector>
namespace mod_script {
inline bool customToken(const std::string& s, size_t p) {
    static const char prefix[] = "$$$message_10000_";
    if (p + 29 > s.size() || s.compare(p, 17, prefix, 17) != 0) return false;
    for (size_t i = 17; i < 21; ++i) if (s[p+i] < '0' || s[p+i] > '9') return false;
    if (s[p+21] != '_') return false;
    for (size_t i = 22; i < 26; ++i) if (s[p+i] < '0' || s[p+i] > '9') return false;
    return s.compare(p+26, 3, "$$$") == 0;
}
inline std::string replaceCustomMessages(const ModRoutes& mod, const std::string& src) {
    if (mod.customMessages.empty()) return src;
    static const std::string prefix = "$$$message_10000_";
    std::string out; out.reserve(src.size()); size_t pos = 0;
    while (pos < src.size()) {
        size_t p = src.find(prefix, pos);
        if (p == std::string::npos) { out.append(src, pos, std::string::npos); break; }
        out.append(src, pos, p-pos);
        if (customToken(src, p)) {
            std::string token = src.substr(p, 29);
            auto it = mod.customMessages.find(token);
            out += it == mod.customMessages.end() ? token : it->second;
            pos = p + 29;
        } else { out.push_back(src[p]); pos = p + 1; }
    }
    return out;
}
inline std::string replaceListItem(const std::string& value, const char* source, const char* target, bool& changed) {
    std::string out; size_t pos = 0;
    while (pos <= value.size()) {
        size_t comma = value.find(',', pos), end = comma == std::string::npos ? value.size() : comma;
        std::string item = value.substr(pos, end-pos);
        if (item == source) { item = target; changed = true; }
        if (!out.empty() || pos != 0) out.push_back(',');
        out += item;
        if (comma == std::string::npos) break;
        pos = comma + 1;
    }
    return out;
}
inline void rewriteCommandLine(std::string& line, const ModViolenceRemap& remap) {
    size_t first = line.find_first_not_of(" \t");
    if (first == std::string::npos || line[first] == ';') return;
    size_t pos = first;
    while (pos < line.size()) {
        size_t marker = line.find_first_of("@[", pos);
        if (marker == std::string::npos) break;
        if (line[marker] == '@' && marker != first && !std::isspace((unsigned char)line[marker-1])) { pos = marker + 1; continue; }
        const bool bracket = line[marker] == '[';
        size_t cmdStart = marker + 1, cmdEnd = cmdStart;
        while (cmdEnd < line.size() && (std::isalnum((unsigned char)line[cmdEnd]) || line[cmdEnd] == '_')) ++cmdEnd;
        if (cmdEnd == cmdStart) { pos = marker + 1; continue; }
        std::string command = line.substr(cmdStart, cmdEnd-cmdStart);
        size_t segmentEnd = bracket ? line.find(']', cmdEnd) : line.size();
        if (segmentEnd == std::string::npos) segmentEnd = line.size();
        if (!bracket) { size_t comment = line.find(';', cmdEnd); if (comment != std::string::npos) segmentEnd = std::min(segmentEnd, comment); }
        for (const auto& role : kModRoleArguments) {
            if (command != role.command) continue;
            size_t search = cmdEnd;
            while (search < segmentEnd) {
                size_t key = line.find(role.attribute, search);
                if (key == std::string::npos || key >= segmentEnd) break;
                bool boundary = key == cmdEnd || std::isspace((unsigned char)line[key-1]);
                size_t eq = key + std::strlen(role.attribute);
                if (!boundary || eq >= segmentEnd || line[eq] != '=') { search = key + 1; continue; }
                size_t valueStart = eq + 1, valueEnd = valueStart; char quote = 0;
                if (valueStart < segmentEnd && (line[valueStart] == '"' || line[valueStart] == '\'')) {
                    quote = line[valueStart++]; valueEnd = line.find(quote, valueStart);
                    if (valueEnd == std::string::npos || valueEnd > segmentEnd) { search = eq + 1; continue; }
                } else {
                    while (valueEnd < segmentEnd && !std::isspace((unsigned char)line[valueEnd]) &&
                           line[valueEnd] != ']' && line[valueEnd] != ';' && line[valueEnd] != '\r') ++valueEnd;
                }
                bool changed = false;
                std::string oldValue = line.substr(valueStart, valueEnd-valueStart);
                std::string newValue = replaceListItem(oldValue, remap.source, modGalleryName(remap.id), changed);
                if (changed) {
                    line.replace(valueStart, valueEnd-valueStart, newValue);
                    segmentEnd = segmentEnd - oldValue.size() + newValue.size();
                    search = valueStart + newValue.size();
                } else search = valueEnd + 1;
            }
        }
        pos = segmentEnd + 1;
    }
}
inline std::string basename(const std::string& path) {
    size_t p = path.find_last_of("/\\");
    return p == std::string::npos ? path : path.substr(p+1);
}
inline std::string transform(const ModRoutes& mod, const std::string& logicalPath, const std::string& src) {
    std::string out = replaceCustomMessages(mod, src);
    if (!mod.enabled || mod.violence == 0) return out;
    const std::string file = basename(logicalPath);
    std::vector<const ModViolenceRemap*> maps;
    for (const auto& r : kModViolenceRemaps)
        if (file == r.script && out.find("*page" + std::to_string(r.page) + "|") != std::string::npos) maps.push_back(&r);
    if (maps.empty()) return out;
    std::string rewritten; rewritten.reserve(out.size() + 128); size_t pos = 0;
    while (pos < out.size()) {
        size_t end = out.find('\n', pos); if (end == std::string::npos) end = out.size();
        std::string line = out.substr(pos, end-pos);
        for (const auto* r : maps) rewriteCommandLine(line, *r);
        rewritten += line; if (end < out.size()) rewritten.push_back('\n'); pos = end + 1;
    }
    return rewritten;
}
} // namespace mod_script
