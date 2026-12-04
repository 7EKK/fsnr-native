#include "../engine/src/pe_data.h"
#include <cassert>
#include <iostream>
int main(int argc,char** argv){
    pe_data::Pe p;
    assert(!p.open("/no/such/file"));
    if(argc>1){
        assert(p.open(argv[1]));
        auto r=p.resources();
        assert(r.count("FSN_CONTENT_ROUTES"));
        assert(r.count("FSN_CUSTOM_MESSAGES"));
        assert(r.count("FSN_CG_PATCH_DOMAIN_REPAIRS"));
        for(auto& x:r)std::cout<<x.first<<" "<<x.second.size()<<"\n";
        if(argc>2)assert(p.open(argv[2])&&p.resources().empty());
    }
}
