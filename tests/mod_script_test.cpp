#include "../engine/src/mod_script.h"
#include <cassert>
int main() {
    ModRoutes mod; mod.enabled = true; mod.violence = 1;
    const std::string token = "$$$message_10000_0001_0001$$$";
    mod.customMessages[token] = "Restored dialogue";
    assert(mod_script::transform(mod, "root/data/kag/test.ks", token) == "Restored dialogue");
    const std::string sample = "*page45|\n@touchimages storages=A23,10ダメージ(血)c,A23e\n@fadein file=A23e\n;@fadein file=A23e\n@say storage=A23e\n";
    auto out = mod_script::transform(mod, "root/data/kag/セイバールート十一日目-14.ks", sample);
    assert(out.find("storages=A23,10ダメージ(血)c,HCGV106") != std::string::npos);
    assert(out.find("@fadein file=HCGV106") != std::string::npos);
    assert(out.find(";@fadein file=A23e") != std::string::npos);
    assert(out.find("@say storage=A23e") != std::string::npos);
    mod.violence = 0;
    assert(mod_script::transform(mod, "セイバールート十一日目-14.ks", sample).find("file=A23e") != std::string::npos);
    mod.violence = 1;
    assert(mod_script::transform(mod, "some-other.ks", sample).find("file=A23e") != std::string::npos);
    const std::string other = "@ld file=キャスター04c(遠)\n";
    auto hf = mod_script::transform(mod, "桜ルート五日目-21.ks", "*page41|\n" + other);
    assert(hf.find("@ld file=HCGV111") != std::string::npos);
    assert(mod_script::transform(mod, "桜ルート五日目-21.ks", other) == other);
    const std::string invalid = "$$$message_10000_abcd_0001$$$";
    assert(mod_script::transform(mod, "test.ks", invalid) == invalid);
}
