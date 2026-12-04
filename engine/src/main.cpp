#include <algorithm>
#include "epk.h"
#include <unistd.h>
#include <sys/stat.h>
#include <vector>
#ifdef __ANDROID__
#include <jni.h>
#endif
// Fate/stay night REMASTERED - native reimplementation (no Steam / no original executable needed at runtime)
#include "game.h"
#include "keys.h"
#include "vfs.h"
#include "audio.h"
#include <SDL_main.h>
#include <SDL_ttf.h>

#ifdef __ANDROID__
static std::vector<std::string> androidDataCandidates() {
    std::vector<std::string> result;
    auto append = [&](const std::string& p) {
        if (!p.empty() && std::find(result.begin(), result.end(), p) == result.end())
            result.push_back(p);
    };
    auto* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    if (env) {
        auto activity = static_cast<jobject>(SDL_AndroidGetActivity());
        if (activity) {
            auto cls = env->GetObjectClass(activity);
            auto method = cls ? env->GetMethodID(cls, "getGameStorageCandidates", "()[Ljava/lang/String;") : nullptr;
            if (method && !env->ExceptionCheck()) {
                auto array = static_cast<jobjectArray>(env->CallObjectMethod(activity, method));
                if (!env->ExceptionCheck() && array) {
                    for (jsize i = 0; i < env->GetArrayLength(array); ++i) {
                        auto item = static_cast<jstring>(env->GetObjectArrayElement(array, i));
                        if (!item) continue;
                        const char* path = env->GetStringUTFChars(item, nullptr);
                        if (path) { append(path); env->ReleaseStringUTFChars(item, path); }
                        env->DeleteLocalRef(item);
                        if (env->ExceptionCheck()) break;
                    }
                    env->DeleteLocalRef(array);
                }
            }
            if (env->ExceptionCheck()) { env->ExceptionClear(); LOGE("Android volume discovery failed; using legacy paths"); }
            if (cls) env->DeleteLocalRef(cls);
            env->DeleteLocalRef(activity);
        }
    }
    if (const char* ext = SDL_AndroidGetExternalStoragePath()) append(ext);
    for (const char* d : {"/storage/emulated/0/Download/fsnr", "/storage/emulated/0/Download",
                          "/storage/emulated/0/Documents/fsnr", "/storage/emulated/0/fsnr"}) append(d);
    return result;
}
#endif

static std::string findDataDir(int argc, char** argv) {
    if (argc > 1) return argv[1];
    if (const char* e = SDL_getenv("FSNR_DATA")) return e;
#ifdef __vita__
    return "ux0:data/fsnr";                // flat: *.dat/*.bin + fsnr.keys (copied over USB / FTP)
#endif
#ifdef __ANDROID__
    // Search complete installs first, with removable media ahead of internal
    // storage. Re-query volumes while waiting for mount/storage permission.
    auto has = [](const std::string& d) {
        auto readable=[&](const char* n){return access((d+"/"+n).c_str(),R_OK)==0;};
        return readable("boot.dat") && (readable("fsnr.keys") ||
            (readable("fsn2-win64vc14-release.exe") && readable("fzmedia-win64vc14-release-dynamic.dll")));
    };
    auto complete = [&](const std::string& d) {
        if (!has(d)) return false;
        for (const char* n : {"smashboot.dat", "pldep.dat"})
            if (access((d+"/"+n).c_str(), R_OK) != 0) return false;
        for (const char* n : {"pack00d.bin", "pack00m.bin", "pack01d.bin", "pack10d.bin", "pack11d.bin",
                              "pack12d.bin", "patch00d.bin", "patch00m.bin", "patch01d.bin"})
            if (access((d+"/obb/"+n).c_str(), R_OK) != 0 && access((d+"/"+n).c_str(), R_OK) != 0)
                return false;
        return true;
    };
    std::vector<std::string> cand;
    for (int tries = 0; tries < 600; tries++) {
        if (tries % 4 == 0) cand = androidDataCandidates();
        for (auto& d : cand) if (complete(d)) return d;
        // Preserve the upstream partial-data diagnostic path, but do not let
        // an incomplete old installation shadow a complete SD installation.
        if (tries >= 20) for (auto& d : cand) if (has(d)) return d;
        SDL_PumpEvents(); SDL_Delay(500);
    }
    return cand.empty() ? "." : cand[0];
#endif
    char* b = SDL_GetBasePath(); std::string r = b ? b : "."; SDL_free(b);
    return r;
}

#ifdef __ANDROID__
// The first launch sends the user to Settings for "All files access"; the data shows up as soon as it is
// granted, while we are still in the background with no native surface -> GL init would fail. Track it.
static volatile bool g_inBackground = false;
static int SDLCALL lifecycleWatch(void*, SDL_Event* e) {
    if (e->type == SDL_APP_WILLENTERBACKGROUND || e->type == SDL_APP_DIDENTERBACKGROUND) g_inBackground = true;
    else if (e->type == SDL_APP_DIDENTERFOREGROUND) g_inBackground = false;
    return 1;
}
#endif

#ifdef __vita__
void vitaPlatformInit();
void vitaLogMemory(const char* when);
#endif

static void fatal(const std::string& msg) {
    LOGE("%s", msg.c_str());
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "fsnr-native", msg.c_str(), nullptr);
}

// SDL's Android implementation displays these dialogs on the activity UI thread.
// The engine only mounts one profile per run, so changes never invalidate live
// script pointers, audio buffers, or cached textures.
static int modChoice(const char* title,const char* message,const std::vector<const char*>& options) {
    std::vector<SDL_MessageBoxButtonData> buttons;
    for(size_t i=0;i<options.size();i++)buttons.push_back({i==0?SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT:0u,int(i),options[i]});
    SDL_MessageBoxData box{SDL_MESSAGEBOX_INFORMATION,nullptr,title,message,int(buttons.size()),buttons.data(),nullptr};
    int answer=-1;
    if(SDL_ShowMessageBox(&box,&answer)!=0)return -1;
    return answer;
}
static bool configureMod(const std::string& dir) {
    // Legacy extracted tables still work. A genuine mod DLL is identified by
    // its named resources, not its filename (the stock multimedia DLL is ignored).
    auto r=pe_data::modResources(dir);
    if(r.empty())return true;
    bool existing=access((dir+"/fsnr-mod.ini").c_str(),R_OK)==0;
    int action=existing?modChoice("Restoration mod","Choose how to start.",{"Use saved settings","Configure mod"}):1;
    if(action==0)return true;
    if(action<0)return false;
    int edition=modChoice("Restoration: artwork","Select artwork edition.",{"Off","Original","Bellandy","Bishopcruz"});
    if(edition<0)return false;
    const int artIds[]={3,0,1,2};
    int translation=modChoice("Restoration: translation","Select translation.",{"Remastered","Mirror Moon","Hybrid"});
    if(translation<0)return false;
    int violence=modChoice("Restoration: violence","Use restored violent artwork?",{"Off","On"});
    if(violence<0)return false;
    int name=modChoice("Restoration: name","Select name spelling.",{"Unchanged","Artoria","Arturia"});
    if(name<0)return false;
    int music=modChoice("Restoration: soundtrack","Select music edition.",{"Remastered","Original","PS2","Remixed"});
    if(music<0)return false;
    std::string cfg="edition="+std::to_string(artIds[edition])+"\ntranslation="+std::to_string(translation)+
        "\nname="+std::to_string(name)+"\nviolence="+std::to_string(violence)+"\nmusic="+std::to_string(music)+"\n";
    if(!writeHostFile(dir+"/fsnr-mod.ini",cfg)){fatal("Cannot save restoration settings in "+dir);return false;}
    return true;
}

int main(int argc, char** argv) {
#ifdef __vita__
    vitaPlatformInit();
    if (!SDL_getenv("FSNR_LOGFILE")) SDL_setenv("FSNR_LOGFILE", "ux0:data/fsnr/fsnr.log", 1);   // no logcat on the Vita
#endif
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) { fatal(SDL_GetError()); return 1; }
#ifdef __ANDROID__
    SDL_AddEventWatch(lifecycleWatch, nullptr);
#endif
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {           // no sound device: keep running silently
        LOGE("audio: %s - using dummy driver", SDL_GetError());
        SDL_SetHint(SDL_HINT_AUDIODRIVER, "dummy");
        SDL_InitSubSystem(SDL_INIT_AUDIO);
    }
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) LOGE("gamecontroller: %s", SDL_GetError());
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    std::string data = findDataDir(argc, argv);
    while (!data.empty() && (data.back() == '/' || data.back() == '\\')) data.pop_back();
    LOGI("data dir: %s", data.c_str());
    {   // debugging on a device: <data>/fsnr-debug.env holds KEY=VALUE test settings (e.g. FSNR_SAVES to keep real saves untouched)
        if (FILE* f = fopen((data + "/fsnr-debug.env").c_str(), "rb")) {
            char line[1024];
            while (fgets(line, sizeof line, f)) {
                std::string l = trim(line); size_t e = l.find('=');
                if (l.empty() || l[0] == '#' || e == std::string::npos) continue;
                SDL_setenv(l.substr(0, e).c_str(), l.substr(e + 1).c_str(), 1);
                LOGI("debug env: %s", l.c_str());
            }
            fclose(f);
        }
        if (const char* lf = SDL_getenv("FSNR_LOGFILE")) if (FILE* o = fopen(lf, "w")) {   // device logcat may be silenced
            SDL_LogSetOutputFunction([](void* u, int, SDL_LogPriority p, const char* m) { fprintf((FILE*)u, "%d %s\n", (int)p, m); fflush((FILE*)u); }, o);
            LOGI("log file: %s", lf);
        }
    }

    std::string keyPath = data + "/fsnr.keys";
    if (!g_keys.load(keyPath) && !g_keys.derive(data)) {
        fatal("Missing/invalid fsnr.keys and cannot derive keys locally.\nCopy the original fsn2-win64vc14-release.exe and fzmedia-win64vc14-release-dynamic.dll beside boot.dat, or supply an existing fsnr.keys.");
        return 1;
    }
#ifdef __vita__
    vitaLogMemory("start");
#endif
    bool gfxOk = false;
#ifdef __vita__
    const int kTries = 1;                                  // no surface to wait for; vitaGL can only be initialised once
#else
    const int kTries = 40;                                 // ~20 s of retries: surface may not exist yet
#endif
    for (int tries = 0; tries < kTries && !gfxOk; tries++) {
#ifdef __ANDROID__
        for (int w = 0; g_inBackground && w < 1200; w++) { SDL_PumpEvents(); SDL_Delay(500); }   // wait to be back in front
#endif
        gfxOk = g_gfx.init();
        if (!gfxOk) { LOGE("graphics init failed (try %d), retrying", tries + 1); g_gfx.shutdown(); SDL_PumpEvents(); SDL_Delay(500); }
    }
#ifdef __vita__
    if (gfxOk) vitaLogMemory("gfx ok");
#endif
    if (!gfxOk) { fatal("graphics init failed"); return 1; }
    if (!SDL_getenv("FSNR_MOD_NO_PROMPT") && !configureMod(data)) return 1;
    if (!g_vfs.mount(data)) {
        if (!g_vfs.mountError().empty()) { fatal(g_vfs.mountError()); return 1; }
        fatal("Game data not found in " + data + "\nCopy boot.dat, smashboot.dat, pldep.dat and the obb/ folder from your Fate/stay night REMASTERED installation.");
        return 1;
    }
    if (const char* q = SDL_getenv("FSNR_GREP")) {   // debug: archive files whose bytes contain q
        std::string needle = q;
        for (auto& f : g_vfs.list("", "")) {
            static const char* ext = SDL_getenv("FSNR_GREP_EXT");
            if (ext && !endsWith(f, ext)) continue;
            if (endsWith(f, ".png") || endsWith(f, ".ogv") || endsWith(f, ".fcd") || endsWith(f, ".avif")) continue;
            Bytes b; if (!g_vfs.read(f, b)) continue;
            if (endsWith(f, ".epk")) epkDecrypt(basenameNoExt(f), b);
            if (std::search(b.begin(), b.end(), needle.begin(), needle.end()) != b.end()) printf("%s\n", f.c_str());
        }
        return 0;
    }
    if (const char* q = SDL_getenv("FSNR_FIND")) { for (auto& p : g_vfs.search(q)) printf("%s\n", p.c_str()); return 0; }
    if (const char* q = SDL_getenv("FSNR_ASSET")) {   // debug: dump an inner-pack asset (image) to stdout
        const Asset* a = g_vfs.asset(q); Bytes b; if (!a || !g_vfs.readAsset(*a, b)) return 2;
        fwrite(b.data(), 1, b.size(), stdout); fflush(stdout); _exit(0);
    }
    if (const char* c = SDL_getenv("FSNR_CAT")) {   // debug: dump a VFS file to stdout and exit
        std::string q = c;
        if (!q.empty() && q.back() == '*') { for (auto& f : g_vfs.list(q.substr(0, q.size() - 1), "")) puts(f.c_str()); fflush(stdout); _exit(0); }
        Bytes b; if (!g_vfs.read(c, b)) return 2;
        if (endsWith(q, ".epk")) epkDecrypt(basenameNoExt(q), b);   // decrypted table
        fwrite(b.data(), 1, b.size(), stdout); fflush(stdout); _exit(0);
    }
    g_audio.init();
    char* pref = SDL_GetPrefPath("fsnr", "fsnr-port");
    std::string saves = pref ? pref : "./"; SDL_free(pref);
#ifdef __ANDROID__
    // Keep the legacy primary app-private save location for existing users.
    // Public folders and secondary app-private folders always use adjacent
    // saves; do not silently fall back to internal storage if the card is
    // read-only or has lost permission.
    const char* primaryPrivate = SDL_AndroidGetExternalStoragePath();
    if (!primaryPrivate || data != primaryPrivate) {
        std::string sd = data + "/fsnr-saves";
        mkdir(sd.c_str(), 0775);
        struct stat st{};
        if (stat(sd.c_str(), &st) != 0 || !S_ISDIR(st.st_mode) || access(sd.c_str(), W_OK) != 0) {
            fatal("Cannot write saves to " + sd + "\nCheck that the storage is mounted read/write and grant All files access for a public folder.");
            return 1;
        }
        saves = sd + "/";
    }
#endif
#ifdef __vita__
    { std::string sd = data + "/saves"; mkdir(sd.c_str(), 0777); saves = sd + "/"; }
#endif
    // Script positions and gallery flags are profile-specific. Use a separate
    // directory rather than letting a modified scene overwrite vanilla saves.
    if (g_vfs.mod().enabled) {
        const auto& m = g_vfs.mod();
        std::string sd = saves + "mod-p" + std::to_string(m.profile) + "-e" +
            std::to_string(m.edition) + "-m" + std::to_string(m.musicEdition);
        mkdir(sd.c_str(), 0775);
        if (access(sd.c_str(), W_OK) != 0) { fatal("Cannot create mod save directory: " + sd); return 1; }
        saves = sd + "/";
    }
    if (const char* sd = SDL_getenv("FSNR_SAVES")) { saves = sd; if (!saves.empty() && saves.back() != '/') saves += '/'; }   // tests: isolated saves

    LOGI("save dir: %s", saves.c_str());
    Game game;
    if (!game.init(data, saves)) { fatal("init failed"); return 1; }
    Uint64 last = SDL_GetPerformanceCounter();
    int frame = 0; const char* maxf = SDL_getenv("FSNR_FRAMES");
    while (!game.quit) {
        if (maxf && frame >= atoi(maxf)) break;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            // mouse coordinates -> logical 1920x1080 space
            if (e.type == SDL_MOUSEMOTION) g_gfx.windowToLogical(e.motion.x, e.motion.y, e.motion.x, e.motion.y);
            else if (e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEBUTTONUP) g_gfx.windowToLogical(e.button.x, e.button.y, e.button.x, e.button.y);
            if (e.type >= SDL_CONTROLLERAXISMOTION && e.type <= SDL_CONTROLLERDEVICEREMAPPED) { game.padEvent(e); continue; }
            game.event(e);
        }
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = (float)(now - last) / (float)SDL_GetPerformanceFrequency(); last = now;
        if (dt > 0.1f) dt = 0.1f;
        static bool fixedDt = SDL_getenv("FSNR_FRAMES") != nullptr; if (fixedDt) dt = 1.f / 60;   // deterministic tests
        static float speed = SDL_getenv("FSNR_SPEED") ? (float)atof(SDL_getenv("FSNR_SPEED")) : 1.f;
        dt *= speed;
#ifdef __vita__
        { static float memT = 0; if ((memT += dt) > 60) { memT = 0; vitaLogMemory("tick"); } }
#endif
        game.padUpdate(dt);
        game.update(dt);
        game.render();
        game.padDraw();
        game.testHook(++frame);
        g_gfx.present();
    }
    game.saveGlobal();   // read lines / unlocks since the last save
    g_audio.shutdown();
    g_gfx.shutdown();
    TTF_Quit();
    SDL_Quit();
    return 0;
}
