#include "../engine/src/mod_gallery.h"
#include "../engine/src/cg_table.h"
#include <cassert>
#include <set>
#include <string>
int main() {
    assert(sizeof(kModGalleryPolicies) / sizeof(kModGalleryPolicies[0]) == 111);
    assert(sizeof(kModViolenceRemaps) / sizeof(kModViolenceRemaps[0]) == 6);
    int natural=0, violent=0, mode0=0, mode1=0; std::set<int> ids;
    for (const auto& p : kModGalleryPolicies) {
        assert(p.id >= 1 && p.id <= 111 && ids.insert(p.id).second);
        if (p.violent) ++violent; else ++natural;
        if (p.mode == 0) { ++mode0; assert(p.asset[0] && !p.script[0]); }
        else { ++mode1; assert(p.script[0] && p.page > 0); }
    }
    assert(natural == 105 && violent == 6 && mode0 == 22 && mode1 == 89);
    assert(modGalleryEntries().size() == 111);
    assert(isModViolenceCg("HCGV106") && isModViolenceCg("HCGV111"));
    assert(!isModViolenceCg("HCGV105"));
    for (int i=1;i<=111;i++) {
        assert(std::string(modGalleryName(i)).size()==7);
        bool found=false; for (const auto& e:modGalleryEntries()) if (std::string(e.name)==modGalleryName(i)) found=true;
        assert(found);
    }
}
