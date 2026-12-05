#include "../engine/src/mod_cg.h"
#include <cassert>
#include <filesystem>
#include <chrono>
int main() {
    using namespace mod_cg;
    assert(sha256(nullptr,0)=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    const std::string abc="abc";
    assert(sha256(reinterpret_cast<const uint8_t*>(abc.data()),abc.size())==
           "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    const std::string s="abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    assert(sha256(reinterpret_cast<const uint8_t*>(s.data()),s.size())==
           "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    const std::string million(1000000,'a');
    assert(sha256(reinterpret_cast<const uint8_t*>(million.data()),million.size())==
           "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
    uint64_t n;
    assert(integer("18446744073709551615",n)&&n==UINT64_MAX);
    assert(!integer("18446744073709551616",n));
    assert(!integer("-1",n));
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("fsnr-cg-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directory(dir);
    Repairs r;
    assert(r.load(dir.string(),0)&&r.records.empty());
    assert(!r.load(dir.string(),1));
    std::ofstream f(dir/"fsnr-mod-cg-repairs.tsv");
    f<<"edition\tlogical_name\textension\tflag0\tflag1\tflag2\tflag3\toffset\tsize\tmd5\tencoded_sha256\n"
     <<"bellandy\tTEST\twebp\t0\t1.0\t1\t0\t42\t100\tunused\t"<<std::string(64,'a')<<"\n"
     <<"bishopcruz\tTEST\twebp\t0\t1.0\t1\t0\t88\t200\tunused\t"<<std::string(64,'b')<<"\n";
    f.close();
    assert(r.load(dir.string(),1)&&r.records.size()==1&&r.records.at("test").off==42);
    assert(r.load(dir.string(),2)&&r.records.at("test").off==88);
    fs::remove_all(dir);
}
