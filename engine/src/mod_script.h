#pragma once
#include "mod_routes.h"
#include "mod_gallery.h"
#include <string>
#include <vector>

namespace mod_script {
inline std::string basename(const std::string& path) {
    size_t p = path.find_last_of("/\\");
    return p == std::string::npos ? path : path.substr(p+1);
}
inline std::string lowerASCII(std::string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return s;
}
// Apply the DLL's command/attribute-specific substitutions to parsed KAG commands.
// Never inject custom English text into the script: TextDb resolves its fallback
// labels after the chosen locale, preserving message IDs, voice and read tracking.
inline std::string replaceListItem(const std::string& value, const char* source, const char* target) {
    std::string out;
    size_t pos = 0;
    while (pos <= value.size()) {
        auto comma = value.find(',', pos);
        auto end = comma == std::string::npos ? value.size() : comma;
        auto item = value.substr(pos, end-pos);
        auto a = item.find_first_not_of(" \t"), b = item.find_last_not_of(" \t");
        if (a != std::string::npos && lowerASCII(item.substr(a,b-a+1)) == lowerASCII(source))
            item.replace(a,b-a+1,target);
        if (pos) out.push_back(',');
        out += item;
        if (comma == std::string::npos) break;
        pos = comma + 1;
    }
    return out;
}
template<class Script>
void apply(const ModRoutes& mod, Script& sc) {
    if (!mod.enabled || mod.violence == 0) return;
    for (const auto& remap : kModViolenceRemaps) {
        if (basename(sc.name) != remap.script ||
            !sc.labels.count("*page" + std::to_string(remap.page))) continue;
        for (auto& cmd : sc.cmds) {
            for (const auto& role : kModRoleArguments) {
                if (cmd.name != role.command) continue;
                auto it = cmd.a.find(role.attribute);
                if (it != cmd.a.end()) it->second = replaceListItem(it->second, remap.source, modGalleryName(remap.id));
            }
        }
    }
}
} // namespace mod_script
