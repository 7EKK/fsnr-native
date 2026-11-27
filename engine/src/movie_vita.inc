// PS Vita: OP / logo movies through the hardware H.264 decoder (SceAvPlayer). tools/mkvita.py writes them
// as <data>/movie/<stem>.mp4 (960x540, no audio); the .fcd soundtrack still goes through the mixer.
#include <psp2/avplayer.h>
#include <psp2/sysmodule.h>
#include <psp2/kernel/sysmem.h>
#include <malloc.h>
#include <algorithm>
#include <cstring>

namespace {
void* avAlloc(void*, uint32_t align, uint32_t size) { return memalign(std::max<uint32_t>(align, 64), size); }
void avFree(void*, void* p) { free(p); }
// decoded frames: physically contiguous, uncached (the codec engine writes them; we read them once per frame)
struct Block { void* p; SceUID uid; };
std::vector<Block> g_blocks;
void* avAllocFrame(void*, uint32_t align, uint32_t size) {
    uint32_t sz = (size + align + 0xFFFFF) & ~0xFFFFFu;
    SceUID uid = sceKernelAllocMemBlock("fsnr_avframe", SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_NC_RW, sz, nullptr);
    if (uid < 0) { LOGE("avplayer frame alloc %u: 0x%08X", size, (unsigned)uid); return nullptr; }
    void* base = nullptr; sceKernelGetMemBlockBase(uid, &base);
    void* p = (void*)(((uintptr_t)base + align - 1) & ~(uintptr_t)(align - 1));
    g_blocks.push_back({p, uid});
    return p;
}
void avFreeFrame(void*, void* p) {
    for (size_t i = 0; i < g_blocks.size(); i++) if (g_blocks[i].p == p) { sceKernelFreeMemBlock(g_blocks[i].uid); g_blocks.erase(g_blocks.begin() + i); return; }
}
std::string baseName(const std::string& stem) { size_t s = stem.rfind('/'); return s == std::string::npos ? stem : stem.substr(s + 1); }
}

struct MovieImpl {
    SceAvPlayerHandle h = 0;
    bool hasAudio = false, got = false;
    SceAvPlayerFrameInfo fr{};
};

Movie::~Movie() { close(); }

bool Movie::open(const std::string& stem) {
    close();
    static bool loaded = false;
    if (!loaded) { sceSysmoduleLoadModule(SCE_SYSMODULE_AVPLAYER); loaded = true; }
    std::string path = g_vfs.root + "/movie/" + baseName(stem) + ".mp4";
    SceAvPlayerInitData init{};
    init.memoryReplacement.allocate = avAlloc; init.memoryReplacement.deallocate = avFree;
    init.memoryReplacement.allocateTexture = avAllocFrame; init.memoryReplacement.deallocateTexture = avFreeFrame;
    init.basePriority = 0xA0;
    init.numOutputVideoFrameBuffers = 2;
    init.autoStart = SCE_TRUE;
    auto* m = new MovieImpl;
    m->h = sceAvPlayerInit(&init);
    // the handle is a pointer (often >= 0x80000000, i.e. negative as an int); SCE errors are 0x80xxxxxx
    auto isErr = [](int r) { return ((unsigned)r >> 24) == 0x80; };
    int src = 0;
    if (m->h == 0 || isErr(m->h) || (src = sceAvPlayerAddSource(m->h, path.c_str())) < 0) {
        LOGE("movie %s: cannot open (init 0x%08X, add source 0x%08X)", path.c_str(), (unsigned)m->h, (unsigned)src);
        if (m->h != 0 && !isErr(m->h)) sceAvPlayerClose(m->h);
        delete m; return false;
    }
    LOGI("movie %s (avplayer)", path.c_str());
    m->hasAudio = g_audio.playFile(stem + ".fcd");
    impl = m;
    return true;
}

bool Movie::update(float) {
    if (!impl) return false;
    SceAvPlayerFrameInfo f{};
    if (sceAvPlayerGetVideoData(impl->h, &f)) { impl->fr = f; impl->got = true; }
    return sceAvPlayerIsActive(impl->h) == SCE_TRUE;
}

void Movie::draw() {
    const float W = (float)Gfx::W, H = (float)Gfx::H;
    g_gfx.fillRectF(0, 0, W, H, Rgba{0, 0, 0, 1});
    if (!impl || !impl->got || !impl->fr.pData) return;
    const int w = (int)impl->fr.details.video.width, h = (int)impl->fr.details.video.height;
    const int stride = (w + 15) & ~15, rows = (h + 15) & ~15;    // decoder buffers are macroblock aligned
    const int vis = h == 544 ? 540 : h;                           // mkvita encodes 960x540 (one padded macroblock row)
    const float s = std::min(W / w, H / vis), dw = w * s, dh = vis * s;
    g_gfx.drawNV12(impl->fr.pData, impl->fr.pData + (size_t)stride * rows, stride, rows, w, vis, SDL_FRect{(W - dw) / 2, (H - dh) / 2, dw, dh});
}

void Movie::close() {
    if (!impl) return;
    if (impl->hasAudio) g_audio.stopBgm(0);
    sceAvPlayerStop(impl->h);
    sceAvPlayerClose(impl->h);
    delete impl; impl = nullptr;
}

// gallery buttons: mkvita.py stores the PC's 20 s frame as <stem>.thumb.png (design size 1280x720)
TexPtr Movie::frameAt(const std::string& stem, float) { return g_gfx.vfsImage(stem + ".thumb.png"); }
