#pragma once
// Optional data-only resource profiles. No Windows code or game assets are loaded.
#include <fstream>
#include <map>
#include <string>
#include <cctype>
#include <cstdio>
#include <sstream>
#include "pe_data.h"

struct ModRoutes {
    using Table = std::map<std::string, std::string>;
    Table content, music;
    std::string messages, repairs;
    std::map<std::string, std::string> customMessages;
    bool enabled = false;
    int edition = 0, translation = 0, name = 0, violence = 0, profile = 0, musicEdition = 0;
    int pendingEdition = 0, pendingTranslation = 0, pendingName = 0, pendingViolence = 0, pendingMusic = 0;
    std::string error;

    static bool number(const std::string& s, int max, int& n) {
        if (s.empty() || s.size() > 2) return false;
        n = 0;
        for (char c : s) {
            if (c < '0' || c > '9') return false;
            n = n * 10 + c - '0';
        }
        return n <= max;
    }
    static void stripCR(std::string& s) { if (!s.empty() && s.back() == '\r') s.pop_back(); }
    void parseCustomMessages() {
        customMessages.clear(); std::istringstream in(messages); std::string line;
        while (std::getline(in, line)) { stripCR(line); size_t tab = line.find('\t');
            if (tab != std::string::npos && tab != 0) customMessages.emplace(line.substr(0, tab), line.substr(tab + 1));
        }
    }
    static bool pathOK(const std::string& p) {
        return (p.compare(0, 5, "pack/") == 0 || p.compare(0, 10, "root/data/") == 0)
            && p.find("..") == std::string::npos && p.find('\\') == std::string::npos
            && p.find('\0') == std::string::npos && p.size() < 2048;
    }
    static int profileId(bool alternative, bool violence, int translation, int name) {
        return 3 * (2 * int(alternative) + int(violence)) + translation + 12 * name;
    }
    bool load(const std::string& dir) {
        *this = ModRoutes{};
        std::ifstream cfg(dir + "/fsnr-mod.ini", std::ios::binary);
        if (!cfg) return true;
        enabled = true;
        std::string line; translation = name = violence = 0;
        bool haveEdition = false, haveMusic = false;
        while (std::getline(cfg, line)) {
            stripCR(line);
            if (line.empty() || line[0] == '#') continue;
            auto eq = line.find('=');
            if (eq == std::string::npos) { error = "Invalid fsnr-mod.ini line"; return false; }
            auto k = line.substr(0, eq), v = line.substr(eq + 1);
            bool ok = false;
            if (k == "edition") { ok = number(v, 3, edition); haveEdition = ok; }
            else if (k == "translation") ok = number(v, 2, translation);
            else if (k == "name") ok = number(v, 2, name);
            else if (k == "violence") ok = number(v, 1, violence);
            else if (k == "music") { ok = number(v, 3, musicEdition); haveMusic = ok; }
            if (!ok) { error = "Invalid mod option: " + k; return false; }
        }
        if (!haveEdition || !haveMusic) { error = "Set edition and music (0-3) in fsnr-mod.ini"; return false; }
        profile = profileId(edition != 3, violence != 0, translation, name);
        pendingEdition = edition; pendingTranslation = translation; pendingName = name;
        pendingViolence = violence; pendingMusic = musicEdition;
        auto embedded = pe_data::modResources(dir);
        std::ifstream localRoutes;
        std::istringstream embeddedRoutes;
        std::istream* input = nullptr;
        if (!embedded.empty()) {
            embeddedRoutes.str(std::move(embedded["FSN_CONTENT_ROUTES"]));
            messages = std::move(embedded["FSN_CUSTOM_MESSAGES"]);
            repairs = std::move(embedded["FSN_CG_PATCH_DOMAIN_REPAIRS"]);
            input = &embeddedRoutes;
        } else {
            localRoutes.open(dir + "/fsnr-mod-routes.tsv", std::ios::binary); input = &localRoutes;
            std::ifstream localMessages(dir + "/fsnr-mod-messages.tsv", std::ios::binary);
            if (localMessages) { std::ostringstream ss; ss << localMessages.rdbuf(); messages = ss.str(); }
            std::ifstream localRepairs(dir + "/fsnr-mod-cg-repairs.tsv", std::ios::binary);
            if (localRepairs) { std::ostringstream ss; ss << localRepairs.rdbuf(); repairs = ss.str(); }
        }
        parseCustomMessages();
        auto& tsv = *input;
        if (!std::getline(tsv, line)) { error = "Missing restoration WINMM.dll or fsnr-mod-routes.tsv"; return false; }
        stripCR(line);
        if (line != "profile\tpath\ttarget") { error = "Invalid routing table header"; return false; }
        auto cp = std::to_string(profile), mp = "music:" + std::to_string(musicEdition);
        while (std::getline(tsv, line)) {
            stripCR(line); if (line.empty()) continue;
            auto a = line.find('\t');
            auto b = a == std::string::npos ? a : line.find('\t', a + 1);
            if (b == std::string::npos || line.find('\t', b + 1) != std::string::npos) {
                error = "Malformed routing row"; return false;
            }
            auto id = line.substr(0, a);
            if (id != cp && id != mp) continue;
            auto from = line.substr(a + 1, b - a - 1), to = line.substr(b + 1);
            if (!pathOK(from) || !pathOK(to)) { error = "Invalid internal resource path"; return false; }
            auto& table = id == cp ? content : music;
            if (!table.emplace(from, to).second) { error = "Duplicate route: " + from; return false; }
        }
        if (content.empty() || (musicEdition != 0 && music.empty())) { error = "Selected mod profile is absent"; return false; }
        return true;
    }
    bool savePreference(const std::string& dir, const std::string& key, int value) {
        if (!enabled) return false;
        int e = pendingEdition, t = pendingTranslation, n = pendingName, v = pendingViolence, m = pendingMusic;
        if (key == "edition" && value >= 0 && value <= 3) e = value;
        else if (key == "translation" && value >= 0 && value <= 2) t = value;
        else if (key == "name" && value >= 0 && value <= 2) n = value;
        else if (key == "violence" && value >= 0 && value <= 1) v = value;
        else if (key == "music" && value >= 0 && value <= 3) m = value;
        else return false;
        const std::string tmp = dir + "/fsnr-mod.ini.tmp", dst = dir + "/fsnr-mod.ini";
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc); if (!out) return false;
        out << "edition=" << e << "\ntranslation=" << t << "\nname=" << n << "\nviolence=" << v << "\nmusic=" << m << "\n";
        out.close();
        if (!out || std::rename(tmp.c_str(), dst.c_str()) != 0) { std::remove(tmp.c_str()); return false; }
        pendingEdition = e; pendingTranslation = t; pendingName = n; pendingViolence = v; pendingMusic = m;
        return true;
    }
    std::string resolve(const std::string& logical) const {
        if (!enabled) return logical;
        std::string p = logical;
        // The Windows DLL redirects the two artwork catalogs before applying
        // the content profile, then selects the music-specific catalog variant.
        if ((edition == 1 || edition == 2) && (p == "pack/fileinfo_patch.txt" || p == "pack/fileinfo_ex_pack.txt")) {
            p = std::string("pack/") + (edition == 1 ? "cg_bellandy/" : "cg_bishopcruz/") + p.substr(5);
        }
        auto c = content.find(p);
        if (c != content.end()) p = c->second;
        auto m = music.find(p);
        if (m != music.end()) p = m->second;
        return p;
    }
    static bool hidden(const std::string& p) {
        return p.compare(0, 13, "pack/options/") == 0 ||
               p.compare(0, 18, "root/data/options/") == 0 ||
               p.compare(0, 8, "pack/cg_") == 0;
    }
};
