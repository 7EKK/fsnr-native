#include "../engine/src/mod_script.h"
#include "../engine/src/kag_lex.h"
#include <cassert>
#include <map>
struct Command { std::string name; std::map<std::string,std::string> a; };
struct Scenario { std::string name; std::map<std::string,int> labels; std::vector<Command> cmds; };
int main() {
    ModRoutes mod; mod.enabled = true; mod.violence = 1;
    Scenario sc{"セイバールート十一日目-14.ks",{{"*page45",2}},{
        {"touchimages",{{"storages","A23,10ダメージ(血)c,A23e"}}},
        {"fadein",{{"file","a23E"}}}, {"say",{{"storage","A23e"}}},
        {"",{{"text","$$$message_10000_0001_0001$$$"}}}}};
    auto original=sc;
    mod_script::apply(mod,sc);
    assert(sc.cmds[0].a["storages"]=="A23,10ダメージ(血)c,HCGV106");
    assert(sc.cmds[1].a["file"]=="HCGV106");
    assert(sc.cmds[2].a["storage"]=="A23e");
    assert(sc.cmds[3].a["text"]=="$$$message_10000_0001_0001$$$");
    mod.violence=0; sc=original; mod_script::apply(mod,sc); assert(sc.cmds[1].a["file"]=="a23E");
    mod.violence=1; sc.labels.clear(); mod_script::apply(mod,sc); assert(sc.cmds[1].a["file"]=="a23E");
    assert(mod_script::replaceListItem(", a23e ,A23e,,other","A23e","new")==", new ,new,,other");
    std::string tag="[eval exp=\"a[0] = 1\"]text";
    assert(kagTagEnd(tag,1)==tag.rfind(']'));
    tag="[tag value='x]y' another=1]"; assert(kagTagEnd(tag,1)==tag.rfind(']'));
    assert(kagTagEnd("[tag value='unterminated]",1)==std::string::npos);
}
