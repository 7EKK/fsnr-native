#pragma once
// Bounded, data-only PE reader. Never loads or executes Windows machine code.
#include <cstdint>
#include <fstream>
#include <vector>
#include <string>
#include <map>
#include <limits>
namespace pe_data {
inline uint16_t le16(const uint8_t* p) { return uint16_t(p[0]) | uint16_t(p[1])<<8; }
inline uint32_t le32(const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1])<<8 | uint32_t(p[2])<<16 | uint32_t(p[3])<<24; }
struct Pe {
    struct Section { uint32_t va, size, raw; };
    std::vector<uint8_t> bytes;
    std::vector<Section> sections;
    uint32_t resourceRva=0, resourceSize=0;
    bool range(size_t off,size_t n) const { return off<=bytes.size() && n<=bytes.size()-off; }
    const uint8_t* at(size_t off,size_t n) const { return range(off,n)?bytes.data()+off:nullptr; }
    const uint8_t* rva(uint32_t addr,size_t n) const {
        for(const auto& s:sections) {
            if(addr<s.va) continue;
            uint64_t d=uint64_t(addr)-s.va;
            if(d<=s.size && n<=s.size-d && uint64_t(s.raw)+d<=bytes.size())
                return at(size_t(s.raw)+size_t(d),n);
        }
        return nullptr;
    }
    bool open(const std::string& path) {
        *this=Pe{};
        std::ifstream in(path,std::ios::binary|std::ios::ate);
        if(!in)return false;
        auto length=in.tellg();
        if(length<64 || length>128*1024*1024)return false;
        bytes.resize(size_t(length));in.seekg(0);
        if(!in.read(reinterpret_cast<char*>(bytes.data()),length))return false;
        if(bytes[0]!='M'||bytes[1]!='Z')return false;
        size_t pe=le32(bytes.data()+0x3c);
        const auto* h=at(pe,24);
        if(!h||le32(h)!=0x4550)return false;
        uint16_t n=le16(h+6), os=le16(h+20);
        size_t opt=pe+24;
        const auto* o=at(opt,os);
        if(!o||os<2||n==0||n>96)return false;
        uint16_t magic=le16(o);
        size_t dd=magic==0x20b?112:magic==0x10b?96:0;
        if(!dd||os<dd)return false;
        if(os>=dd+24 && le32(o+dd-4)>=3){
            resourceRva=le32(o+dd+16);resourceSize=le32(o+dd+20);
        }
        const auto* sec=at(opt+os,size_t(n)*40);
        if(!sec)return false;
        for(unsigned i=0;i<n;i++){
            const auto* p=sec+40*i;
            Section s{le32(p+12),le32(p+16),le32(p+20)};
            if(!range(s.raw,s.size))return false;
            sections.push_back(s);
        }
        return true;
    }
    // RT_RCDATA -> named resource -> language -> IMAGE_RESOURCE_DATA_ENTRY.
    std::map<std::string,std::string> resources() const {
        std::map<std::string,std::string> result;
        if(!resourceRva||resourceSize<16||resourceSize>64*1024*1024)return result;
        const auto* base=rva(resourceRva,resourceSize);if(!base)return result;
        auto rel=[&](uint32_t off,size_t n)->const uint8_t*{
            return off<=resourceSize&&n<=resourceSize-off?base+off:nullptr;
        };
        struct Entry{uint32_t name,child;};
        auto entries=[&](uint32_t off){
            std::vector<Entry> out;auto h=rel(off,16);if(!h)return out;
            size_t n=size_t(le16(h+12))+le16(h+14);
            if(off>UINT32_MAX-16||n>8192)return out;
            auto p=rel(off+16,n*8);if(!p)return out;
            for(size_t i=0;i<n;i++)out.push_back({le32(p+8*i),le32(p+8*i+4)});
            return out;
        };
        constexpr uint32_t high=0x80000000u,mask=0x7fffffffu;
        for(auto type:entries(0)){
            if(type.name!=10||!(type.child&high))continue;
            for(auto name:entries(type.child&mask)){
                if(!(name.name&high)||!(name.child&high))continue;
                auto no=name.name&mask;auto len=rel(no,2);
                if(!len||no>UINT32_MAX-2)continue;
                unsigned n=le16(len);auto p=rel(no+2,n*2);
                if(!p||n>128)continue;
                std::string key;
                for(unsigned i=0;i<n;i++){auto c=le16(p+2*i);if(c>127){key.clear();break;}key+=char(c);}
                if(key!="FSN_CONTENT_ROUTES"&&key!="FSN_CUSTOM_MESSAGES"&&key!="FSN_CG_PATCH_DOMAIN_REPAIRS")continue;
                for(auto lang:entries(name.child&mask)){
                    if(lang.child&high)continue;
                    auto e=rel(lang.child,16);if(!e)continue;
                    auto nbytes=le32(e+4);if(nbytes>32*1024*1024)continue;
                    auto d=rva(le32(e),nbytes);if(!d)continue;
                    result.emplace(key,std::string(reinterpret_cast<const char*>(d),nbytes));
                }
            }
        }
        return result;
    }
};
inline std::map<std::string,std::string> modResources(const std::string& dir) {
    for(auto name:{"WINMM.dll","winmm.dll","restoration/WINMM.dll"}){
        Pe p;if(!p.open(dir+"/"+name))continue;
        auto r=p.resources();if(r.count("FSN_CONTENT_ROUTES"))return r;
    }
    return {};
}
} // namespace pe_data
