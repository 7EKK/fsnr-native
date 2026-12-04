#pragma once
// Data-only CG catalog corrections. The encoded file hash must match before
// an offset/size record can be used; no original engine code is executed.
#include "mod_routes.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>
#include <algorithm>

namespace mod_cg {
inline uint32_t rotr(uint32_t x, unsigned n) { return (x >> n) | (x << (32 - n)); }
inline std::string sha256(const uint8_t* data, size_t size) {
    static constexpr uint32_t k[] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };
    uint32_t h[] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                    0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    auto block = [&](const uint8_t* p) {
        uint32_t w[64];
        for (int i=0;i<16;i++) w[i] = (uint32_t(p[4*i])<<24) | (uint32_t(p[4*i+1])<<16) |
                                     (uint32_t(p[4*i+2])<<8) | uint32_t(p[4*i+3]);
        for (int i=16;i<64;i++) {
            auto x=w[i-15], y=w[i-2];
            w[i]=w[i-16]+(rotr(x,7)^rotr(x,18)^(x>>3))+w[i-7]+(rotr(y,17)^rotr(y,19)^(y>>10));
        }
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],j=h[7];
        for(int i=0;i<64;i++){
            uint32_t t1=j+(rotr(e,6)^rotr(e,11)^rotr(e,25))+((e&f)^(~e&g))+k[i]+w[i];
            uint32_t t2=(rotr(a,2)^rotr(a,13)^rotr(a,22))+((a&b)^(a&c)^(b&c));
            j=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;
        }
        h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=j;
    };
    size_t complete=size/64;
    for(size_t i=0;i<complete;i++)block(data+i*64);
    std::array<uint8_t,128> tail{};
    size_t rem=size%64;
    if(rem)std::copy_n(data+complete*64,rem,tail.begin());
    tail[rem]=0x80;
    size_t end=rem<56?64:128;
    uint64_t bits=uint64_t(size)*8;
    for(size_t i=0;i<8;i++)tail[end-1-i]=uint8_t(bits>>(i*8));
    block(tail.data());if(end==128)block(tail.data()+64);
    static constexpr char hex[]="0123456789abcdef";
    std::string out;out.reserve(64);
    for(auto x:h)for(int i=28;i>=0;i-=4)out+=hex[(x>>i)&15];
    return out;
}
inline bool integer(const std::string& s, uint64_t& x) {
    x=0;if(s.empty())return false;
    for(char c:s){
        if(c<'0'||c>'9'||x>(std::numeric_limits<uint64_t>::max()-uint64_t(c-'0'))/10)return false;
        x=x*10+uint64_t(c-'0');
    }
    return true;
}
inline std::string key(std::string name) {
    for(char& c:name)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
    return name;
}
struct Repair { uint64_t off=0,size=0; std::string hash; };
struct Repairs {
    std::map<std::string,Repair> records;
    std::string error;
    bool load(const std::string& root, int edition, const std::string& embedded = {}) {
        records.clear();error.clear();
        if(edition!=1&&edition!=2)return true;
        std::ifstream local;
        std::istringstream text(embedded);
        if(embedded.empty())local.open(root+"/fsnr-mod-cg-repairs.tsv",std::ios::binary);
        std::istream& in=embedded.empty()?static_cast<std::istream&>(local):static_cast<std::istream&>(text);
        std::string line;
        if(!std::getline(in,line)){error="Missing fsnr-mod-cg-repairs.tsv";return false;}
        ModRoutes::stripCR(line);
        if(line!="edition\tlogical_name\textension\tflag0\tflag1\tflag2\tflag3\toffset\tsize\tmd5\tencoded_sha256"){
            error="Invalid CG repair table header";return false;
        }
        std::string wanted=edition==1?"bellandy":"bishopcruz";
        while(std::getline(in,line)){
            ModRoutes::stripCR(line);if(line.empty())continue;
            std::vector<std::string> f;size_t p=0;
            while(true){auto q=line.find('\t',p);f.push_back(line.substr(p,q==std::string::npos?q:q-p));if(q==std::string::npos)break;p=q+1;}
            if(f.size()!=11){error="Malformed CG repair row";return false;}
            if(f[0]!=wanted)continue;
            Repair r;
            if(f[1].empty()||f[2]!="webp"||f[4]!="1.0"||
               !integer(f[7],r.off)||!integer(f[8],r.size)||r.size<12||r.size>32*1024*1024||
               f[10].size()!=64||f[10].find_first_not_of("0123456789abcdef")!=std::string::npos){
                error="Unsupported CG repair row: "+f[1];return false;
            }
            r.hash=f[10];
            if(!records.emplace(key(f[1]),r).second){error="Duplicate CG repair: "+f[1];return false;}
        }
        if(records.empty()){error="Selected CG repair edition is absent";return false;}
        return true;
    }
};
} // namespace mod_cg
