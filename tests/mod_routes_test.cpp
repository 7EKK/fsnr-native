// Standalone: c++ -std=c++17 -Wall -Wextra tests/mod_routes_test.cpp -o /tmp/mod_routes_test && /tmp/mod_routes_test
#include "../engine/src/mod_routes.h"
#include <cassert>
#include <filesystem>
#include <chrono>
int main() {
    namespace fs = std::filesystem;
    auto d = fs::temp_directory_path() / ("fsnr-routes-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directory(d);
    auto put = [&](const char* file, const char* s) { std::ofstream(d / file) << s; };
    ModRoutes r;
    assert(r.load(d.string()) && !r.enabled);
    assert(r.resolve("pack/fileinfo_patch.txt") == "pack/fileinfo_patch.txt");
    for (int a=0;a<2;a++) for (int v=0;v<2;v++) for (int t=0;t<3;t++) for (int n=0;n<3;n++)
        assert(ModRoutes::profileId(a,v,t,n) == 12*n + 6*a + 3*v + t);
    put("fsnr-mod.ini", "edition=1\ntranslation=1\nname=0\nviolence=0\nmusic=2\n");
    put("fsnr-mod-routes.tsv",
        "profile\tpath\ttarget\n"
        "7\troot/data/kag/test.ks\troot/data/options/a/test.ks\n"
        "7\tpack/cg_bellandy/fileinfo_patch.txt\tpack/options/a/fileinfo_patch.txt\n"
        "music:2\tpack/options/a/fileinfo_patch.txt\tpack/options/b/fileinfo_patch.txt\n"
        "music:2\tpack/saber.dat\tpack/options/a/saber.dat\n"
        "8\troot/data/kag/test.ks\troot/data/options/b/test.ks\n");
    assert(r.load(d.string()) && r.enabled && r.profile == 7);
    assert(r.resolve("root/data/kag/test.ks") == "root/data/options/a/test.ks");
    assert(r.resolve("pack/fileinfo_patch.txt") == "pack/options/b/fileinfo_patch.txt");
    assert(r.resolve("pack/saber.dat") == "pack/options/a/saber.dat");
    assert(r.resolve("root/data/kag/unchanged.ks") == "root/data/kag/unchanged.ks");
    assert(ModRoutes::hidden("root/data/options/a/test.ks"));
    assert(ModRoutes::hidden("pack/options/a/fileinfo_patch.txt"));
    assert(!ModRoutes::hidden("root/data/kag/test.ks"));
    put("fsnr-mod.ini", "edition=0\ntranslation=1\nname=0\nviolence=0\nmusic=0\n");
    assert(r.load(d.string()) && r.profile == 7 && r.music.empty());
    assert(r.resolve("pack/fileinfo_patch.txt") == "pack/fileinfo_patch.txt");
    assert(r.resolve("root/data/kag/test.ks") == "root/data/options/a/test.ks");
    put("fsnr-mod.ini", "edition=4\nmusic=2\n");
    assert(!r.load(d.string()));
    fs::remove_all(d);
}
