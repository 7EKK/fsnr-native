#include "keys.h"
#include "util.h"
#include <cstring>
#include "pe_data.h"
#include "md5.h"
Keys g_keys;
bool Keys::load(const std::string& path) {
    Bytes d;
    if (!readHostFile(path, d) || d.size() != 8 + 65536 + 2 * 1042 * 4 + 0x4000 || memcmp(d.data(), "FSNRKEY2", 8)) return false;
    memcpy(fpd, d.data() + 8, 65536);
    const uint8_t* p = d.data() + 8 + 65536;
    for (int i = 0; i < 1042; i++) bf[i] = (uint32_t)p[4*i] << 24 | (uint32_t)p[4*i+1] << 16 | (uint32_t)p[4*i+2] << 8 | p[4*i+3];
    p += 1042 * 4;
    for (int i = 0; i < 1042; i++) fcdBf[i] = (uint32_t)p[4*i] << 24 | (uint32_t)p[4*i+1] << 16 | (uint32_t)p[4*i+2] << 8 | p[4*i+3];
    p += 1042 * 4;
    memcpy(fcdSalt, p, 0x4000);
    loaded = true; return true;
}

// Same data-table derivation as tools/genkeys.py, without a desktop Python
// dependency. Only the user's local original game files are read.
bool Keys::derive(const std::string& dir) {
    loaded = false;
    pe_data::Pe game,media;
    if(!game.open(dir+"/fsn2-win64vc14-release.exe") ||
       !media.open(dir+"/fzmedia-win64vc14-release-dynamic.dll")) return false;
    auto crc=game.rva(0x9f9f60,1024), table=game.rva(0xbce950,65536);
    auto pw=game.rva(0x9e4670,32), epk=game.rva(0xa02ea0,1042*4);
    auto fcd=media.rva(0x404d60,1042*4), salt=media.rva(0x41b030,0x4000);
    if(!crc||!table||!pw||!epk||!fcd||!salt||pe_data::le32(crc+4)!=0x77073096)return false;
    for(int i=0;i<32;i++)if(!((pw[i]>='0'&&pw[i]<='9')||(pw[i]>='a'&&pw[i]<='f')))return false;
    memcpy(fpd,table,sizeof fpd);
    auto C=[&](uint32_t i){return pe_data::le32(crc+4*i);};
    for(uint32_t u=0;u<4096;u++){
        uint32_t t=C(((u>>24)&255)^0x41)^0x8c0434;
        uint32_t a=(t>>8)^C(((u>>16)^t)&255);
        a=(a>>8)^C(((u>>8)^a)&255);
        uint32_t c=~((a>>8)^C((a^u)&255));
        uint8_t be[]={uint8_t(c>>24),uint8_t(c>>16),uint8_t(c>>8),uint8_t(c)};
        Md5 h;h.update(pw,32);h.update(be,4);uint8_t digest[16];h.final(digest);
        for(int i=0;i<16;i++)fpd[u*16+i]^=digest[i];
    }
    // genkeys.py swaps the little-endian words before serializing.
    auto BE=[](const uint8_t* p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];};
    for(int i=0;i<1042;i++){bf[i]=BE(epk+4*i);fcdBf[i]=BE(fcd+4*i);}
    memcpy(fcdSalt,salt,sizeof fcdSalt);
    std::ifstream boot(dir+"/boot.dat",std::ios::binary);
    uint8_t head[0x58];
    if(!boot.read(reinterpret_cast<char*>(head),sizeof head)||memcmp(head,"FPD\0",4))return false;
    for(int i=0;i<32;i++)head[0x38+i]^=fpd[i];
    auto B64=[](const uint8_t* p){uint64_t v=0;for(int i=0;i<8;i++)v=(v<<8)|p[i];return v;};
    uint64_t size=B64(head+0x48);
    if(B64(head+0x38)||B64(head+0x40)||!size||size>=(1ull<<30))return false;
    loaded=true;
    LOGI("Derived game asset tables from local original executable and media DLL");
    return true;
}
