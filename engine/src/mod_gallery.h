#pragma once
// Gallery progression and violent-CG data recovered from the supplied DLL and picture_data.epk.
#include <array>
#include <cstdio>
#include <cstring>
#include <vector>
struct ModGalleryEntry { int tab; const char* name; bool violent; };
struct ModGalleryPolicy { int id; bool violent; int mode; const char* asset; const char* script; int page; };
static constexpr ModGalleryPolicy kModGalleryPolicies[] = {
    {1, false, 1, "", "桜ルート八日目-15.ks", 48},
    {2, false, 1, "", "桜ルート七日目-21.ks", 59},
    {3, false, 0, "a29", "", 0}, {4, false, 0, "a29b", "", 0}, {5, false, 0, "a29c", "", 0},
    {6, false, 0, "a34", "", 0}, {7, false, 0, "a34(long)", "", 0}, {8, false, 0, "a34b", "", 0}, {9, false, 0, "a34c", "", 0},
    {10, false, 1, "", "セイバールート十一日目-18.ks", 222}, {11, false, 1, "", "セイバールート十一日目-18.ks", 222},
    {12, false, 1, "", "セイバールート十一日目-18.ks", 222}, {13, false, 1, "", "セイバールート十一日目-18.ks", 222},
    {14, false, 1, "", "セイバールート十一日目-18.ks", 222}, {15, false, 1, "", "セイバールート十一日目-18.ks", 222},
    {16, false, 1, "", "セイバールート十一日目-18.ks", 222}, {17, false, 1, "", "セイバールート十一日目-18.ks", 222},
    {18, false, 1, "", "セイバールート十一日目-18.ks", 222}, {19, false, 1, "", "セイバールート十一日目-18.ks", 222},
    {20, false, 1, "", "セイバールート十四日目-11.ks", 281}, {21, false, 1, "", "セイバールート十四日目-11.ks", 281},
    {22, false, 1, "", "セイバールート十四日目-11.ks", 281}, {23, false, 1, "", "セイバールート十四日目-11.ks", 281},
    {24, false, 1, "", "セイバールート十四日目-11.ks", 281}, {25, false, 1, "", "セイバールート十四日目-11.ks", 281},
    {26, false, 1, "", "セイバールート十四日目-11.ks", 281}, {27, false, 1, "", "セイバールート十四日目-11.ks", 281},
    {28, false, 1, "", "セイバールート十四日目-11.ks", 281}, {29, false, 1, "", "セイバールート十四日目-11.ks", 281},
    {30, false, 1, "", "セイバールート十四日目-11.ks", 281}, {31, false, 1, "", "セイバールート十四日目-11.ks", 281},
    {32, false, 1, "", "セイバールート十四日目-11.ks", 281}, {33, false, 1, "", "セイバールート十四日目-11.ks", 281},
    {34, false, 1, "", "セイバールート十四日目-11.ks", 281}, {35, false, 1, "", "セイバールート十四日目-11.ks", 281},
    {36, false, 1, "", "セイバールート十四日目-11.ks", 281},
    {37, false, 0, "bh01", "", 0}, {38, false, 0, "bh01b", "", 0}, {39, false, 0, "bh01c", "", 0},
    {40, false, 1, "", "凛ルート十四日目-08.ks", 288}, {41, false, 1, "", "凛ルート十四日目-08.ks", 288},
    {42, false, 1, "", "凛ルート十四日目-08.ks", 288}, {43, false, 1, "", "凛ルート十四日目-08.ks", 288},
    {44, false, 1, "", "凛ルート十四日目-08.ks", 288}, {45, false, 1, "", "凛ルート十四日目-08.ks", 288},
    {46, false, 1, "", "凛ルート十四日目-08.ks", 288}, {47, false, 1, "", "凛ルート十四日目-08.ks", 288},
    {48, false, 1, "", "凛ルート十四日目-08.ks", 288}, {49, false, 1, "", "凛ルート十四日目-08.ks", 288},
    {50, false, 1, "", "凛ルート十四日目-08.ks", 288}, {51, false, 1, "", "凛ルート十四日目-08.ks", 288},
    {52, false, 1, "", "凛ルート十四日目-08.ks", 288}, {53, false, 1, "", "凛ルート十四日目-08.ks", 288},
    {54, false, 1, "", "凛ルート十四日目-08.ks", 288}, {55, false, 1, "", "凛ルート十四日目-08.ks", 288},
    {56, false, 1, "", "凛ルート十四日目-08.ks", 288}, {57, false, 1, "", "凛ルート十四日目-08.ks", 288},
    {58, false, 1, "", "凛ルート十四日目-08.ks", 288}, {59, false, 1, "", "凛ルート十四日目-08.ks", 288},
    {60, false, 1, "", "凛ルート十四日目-08.ks", 288}, {61, false, 1, "", "凛ルート十四日目-08.ks", 288},
    {62, false, 1, "", "凛ルート十四日目-08.ks", 288}, {63, false, 1, "", "凛ルート十四日目-08.ks", 288},
    {64, false, 1, "", "桜ルート五日目-17.ks", 93}, {65, false, 1, "", "桜ルート五日目-17.ks", 93},
    {66, false, 1, "", "桜ルート五日目-17.ks", 93}, {67, false, 1, "", "桜ルート五日目-17.ks", 93},
    {68, false, 1, "", "桜ルート五日目-17.ks", 93}, {69, false, 1, "", "桜ルート五日目-17.ks", 93},
    {70, false, 1, "", "桜ルート五日目-17.ks", 93}, {71, false, 1, "", "桜ルート五日目-17.ks", 93},
    {72, false, 0, "c27", "", 0}, {73, false, 0, "c27b", "", 0},
    {74, false, 1, "", "桜ルート九日目-30.ks", 143}, {75, false, 1, "", "桜ルート九日目-30.ks", 143},
    {76, false, 1, "", "桜ルート九日目-30.ks", 143}, {77, false, 1, "", "桜ルート九日目-30.ks", 143},
    {78, false, 1, "", "桜ルート九日目-30.ks", 143}, {79, false, 1, "", "桜ルート九日目-30.ks", 143},
    {80, false, 1, "", "桜ルート九日目-30.ks", 143}, {81, false, 1, "", "桜ルート九日目-30.ks", 143},
    {82, false, 1, "", "桜ルート九日目-30.ks", 143}, {83, false, 1, "", "桜ルート九日目-30.ks", 143},
    {84, false, 1, "", "桜ルート九日目-30.ks", 143}, {85, false, 1, "", "桜ルート九日目-30.ks", 143},
    {86, false, 1, "", "桜ルート十二日目-13.ks", 39}, {87, false, 1, "", "桜ルート十二日目-13.ks", 39},
    {88, false, 1, "", "桜ルート十一日目-15.ks", 127}, {89, false, 1, "", "桜ルート十一日目-15.ks", 127},
    {90, false, 1, "", "桜ルート十一日目-15.ks", 127}, {91, false, 1, "", "桜ルート十一日目-15.ks", 127},
    {92, false, 1, "", "桜ルート十一日目-15.ks", 127}, {93, false, 1, "", "桜ルート十一日目-15.ks", 127},
    {94, false, 1, "", "桜ルート十二日目-13.ks", 39}, {95, false, 1, "", "桜ルート十一日目-15.ks", 127},
    {96, false, 0, "温泉a_a", "", 0}, {97, false, 0, "温泉a_b", "", 0}, {98, false, 0, "温泉a_c", "", 0},
    {99, false, 0, "温泉b_a", "", 0}, {100, false, 0, "温泉b_b", "", 0}, {101, false, 0, "温泉b_c", "", 0},
    {102, false, 0, "温泉c_a", "", 0}, {103, false, 0, "温泉c_b", "", 0}, {104, false, 0, "温泉c_c", "", 0},
    {105, false, 0, "温泉d_a", "", 0},
    {106, true, 1, "", "セイバールート十一日目-14.ks", 45},
    {107, true, 1, "", "セイバールート十五日目-04.ks", 12},
    {108, true, 1, "", "桜ルート十日目-13.ks", 30},
    {109, true, 1, "", "セイバールート十五日目-14.ks", 29},
    {110, true, 1, "", "セイバールート十五日目-14.ks", 29},
    {111, true, 1, "", "桜ルート五日目-21.ks", 41},
};
struct ModViolenceRemap { int id; const char* script; const char* source; int page; };
static constexpr ModViolenceRemap kModViolenceRemaps[] = {
    {106, "セイバールート十一日目-14.ks", "A23e", 45},
    {107, "セイバールート十五日目-04.ks", "A33", 12},
    {108, "桜ルート十日目-13.ks", "26汎用真アサシン", 30},
    {109, "セイバールート十五日目-14.ks", "A33b", 29},
    {110, "セイバールート十五日目-14.ks", "A33c", 29},
    {111, "桜ルート五日目-21.ks", "キャスター04c(遠)", 41},
};
struct ModRoleArgument { const char* command; const char* attribute; };
static constexpr ModRoleArgument kModRoleArguments[] = {
    {"touchimages", "storages"}, {"fadein", "file"}, {"bg", "file"}, {"dashcomboT", "storage"},
    {"splinemovecomboT", "storage"}, {"ld", "file"}, {"ld_notrans", "file"}, {"ldall", "l"},
    {"ldall", "r"}, {"rep", "bg"},
};
inline const std::array<std::array<char, 8>, 111>& modGalleryNames() {
    static const std::array<std::array<char, 8>, 111> names = [] {
        std::array<std::array<char, 8>, 111> a{};
        for (int i = 1; i <= 111; ++i) std::snprintf(a[(size_t)i - 1].data(), 8, "HCGV%03d", i);
        return a;
    }();
    return names;
}
inline const char* modGalleryName(int id) { return id >= 1 && id <= 111 ? modGalleryNames()[(size_t)id - 1].data() : ""; }
inline int modGalleryTab(int id) {
    if (id <= 2) return 2;
    if (id <= 36) return 0;
    if (id <= 63) return 1;
    if (id <= 95) return 2;
    if (id <= 105) return 5;
    if (id == 108) return 5;
    if (id == 111) return 2;
    return 0;
}
inline bool isModViolenceCg(const char* name) {
    if (!name || std::strncmp(name, "HCGV", 4) != 0 || std::strlen(name) != 7) return false;
    int id = (name[4]-'0')*100 + (name[5]-'0')*10 + (name[6]-'0');
    return id >= 106 && id <= 111;
}
inline const std::vector<ModGalleryEntry>& modGalleryEntries() {
    static const std::vector<ModGalleryEntry> entries = [] {
        std::vector<ModGalleryEntry> v; v.reserve(111);
        for (int i = 1; i <= 111; ++i) v.push_back({modGalleryTab(i), modGalleryName(i), i >= 106});
        return v;
    }();
    return entries;
}
