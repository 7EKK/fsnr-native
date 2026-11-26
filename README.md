# fsnr-native

A from-scratch, native reimplementation of the *Fate/stay night REMASTERED* engine for **Android** and
**PS Vita** (plus Linux for development). It plays **your own, legally purchased copy** of the Steam release:
the original data archives are read directly, with no game code, Steam, Wine or emulation used at runtime.

> **No game files are included or distributed — not in this repository, not in the releases.**
> You need your own copy of *Fate/stay night REMASTERED* (Steam). Please support the official release.
> No keys are included either: the decryption tables are read on your PC from your own installed copy by
> `tools/genkeys.py`. The app icons are original placeholder art; the achievement icons are not included.
> The screenshots below show the engine running the author's own copy.
>
> This is an unofficial fan project, not affiliated with or endorsed by TYPE-MOON or the publishers.
> *Fate/stay night* and all related assets are the property of their respective owners.

The engine was written by studying the file formats and the PC version's behaviour, and is compared
against the running PC game. It is a reimplementation, not a decompilation: none of the original
program code is included.

## Screenshots

Linux build, 1920x1080 (the Android build looks the same):

| | |
|---|---|
| ![Title](docs/screenshots/title.jpg) | ![Prologue](docs/screenshots/prologue_saber.jpg) |
| ![Text](docs/screenshots/prologue_text.jpg) | ![Menu](docs/screenshots/menu.jpg) |
| ![Save](docs/screenshots/save.jpg) | ![Config](docs/screenshots/config.jpg) |
| ![Gallery](docs/screenshots/gallery.jpg) | ![Flowchart](docs/screenshots/flowchart.jpg) |

## Status

### Android: playable

| Area | State |
|---|---|
| Archives (FPD), inner packs, text tables (JP / EN / ZH), voice and music | done, bit-exact with the original |
| Scenario interpreter, flowcharts, choices, flags, route branching | playable start to finish |
| Text window (normal / interlude / Tiger Dojo layouts), read-text dimming, click-wait glyphs | done, compared with PC captures |
| Backgrounds, sprites, CGs, transitions, rule masks, camera moves, shakes, `@move` paths | done |
| Screen filters (sepia, monochrome, negative, colour, contrast, blur, cinescope, flicker, haze, noise), time-of-day tint | done; sunset / moonlit tint close to PC but not exact |
| Date cards, spline / combo moves, heart-tone and other effect commands | done (a few `*combo` / `defocus` effects are approximations) |
| Original GUI (`.gut` layouts): title, system menu, save / load with thumbnails, backlog, config, flowchart | done |
| Gallery: pictures, movies, music, flowchart replay, servants, weapons, library, ending list, achievements | done (achievement icons are not included: plain tiles) |
| Opening movies, title attract movie | done |
| Autosave, continue, skip / auto modes, previous page / rewind | done |
| Touch (tap, hold to fast-forward, left edge to rewind, swipes), game controllers | done; the analogue-stick cursor is untested on hardware |

Known gaps: CG variant picker in the picture gallery, some PC timing values are estimates (rewind
hold, release-build skip speed), not every effect is pixel-identical to the PC.

### PS Vita: **experimental, not yet confirmed on hardware**

The Vita build compiles and packages, and its data path (half-resolution assets, reduced render targets)
is verified on Linux to look the same as the full-resolution game at the Vita's resolution. It has **not
yet been run on a real console**; graphics start-up, the H.264 movie player and performance are untested.
Vita3K cannot run it: the build uses the PVR_PSP2 GLES2 driver, which Vita3K does not emulate.

| Area | State |
|---|---|
| VitaSDK build (SDL2 + PVR_PSP2 OpenGL ES 2), VPK with LiveArea | builds (driver supplied by the user) |
| `vita.pak`: images pre-scaled to the 960x544 screen, decrypted, one file (4.6 GB) | built and checked on Linux |
| Render targets at 960x540 instead of 1920x1080 | checked on Linux (same image at Vita resolution) |
| Movies: 960x540 H.264 through the hardware decoder (SceAvPlayer) | written, untested |
| Controls: buttons, front touch | untested |

### Linux

Used for development and testing; same feature set as Android.

## What you need

From your Steam installation of *Fate/stay night REMASTERED*
(`Steam/steamapps/common/<game folder>`):

| File | Used for |
|---|---|
| `boot.dat`, `smashboot.dat`, `pldep.dat` | game data |
| `obb/pack00d.bin`, `pack00m.bin`, `pack01d.bin`, `pack10d.bin`, `pack11d.bin`, `pack12d.bin`, `patch00d.bin`, `patch00m.bin`, `patch01d.bin` | game data (≈8.2 GB) |
| `fsn2-win64vc14-release.exe`, `fzmedia-win64vc14-release-dynamic.dll` | only read on your PC by `genkeys.py` to produce `fsnr.keys`; never copied to the device |

On a PC with Python 3 (plus `numpy`; for the Vita also `Pillow` and `ffmpeg`), generate the keys once:

```sh
pip install numpy
python3 tools/genkeys.py "<game folder>"          # -> fsnr.keys (run the tools from the repo root, next to it)
```

## Install: Android

1. Download `fsnr-native-android-<version>.apk` from [Releases](../../releases) and install it
   (allow installing from unknown sources). arm64 devices, Android 7+.
2. Copy the game data and `fsnr.keys` into **one folder** on the phone. Any of these works:
   `Download/fsnr/`, `Documents/fsnr/`, `fsnr/` on internal storage, or the app folder
   `Android/data/org.fsnr.port/files/` (adb only). Layout:
   ```
   fsnr/fsnr.keys  boot.dat  smashboot.dat  pldep.dat  pack00d.bin … patch01d.bin
   ```
   (the `obb/` subfolder may be kept or flattened). With adb: `tools/push_android.sh "<game folder>" fsnr.keys`.
3. Start the app and grant **All files access** when asked. Saves go to `fsnr-saves/` next to the data,
   so they survive reinstalling the app.

Touch: tap = advance, hold = fast-forward read text, tap / hold the left edge = previous page / rewind,
swipe down = menu, swipe up = hide the text window, two-finger tap = backlog.
Controllers follow the PC button guide.

## Install: PS Vita (experimental)

Requirements: a Vita on HENkaku / Ensō with VitaShell, ≈5 GB free on `ux0:`.

1. Build the Vita data on your PC (≈10 minutes, needs ≈13 GB of temporary space):
   ```sh
   python3 tools/extract_all.py "<game folder>" extract          # decrypt your archives
   python3 tools/mkvita.py extract vita-data                     # -> vita-data/vita.pak + vita-data/movie/
   ```
2. Copy to the Vita (VitaShell USB mode is much faster than FTP):
   ```
   ux0:data/fsnr/vita.pak
   ux0:data/fsnr/movie/op01.mp4 op02.mp4 op03.mp4 logomv_h.mp4
   ux0:data/fsnr/fsnr.keys
   ux0:data/fsnr/module/*.suprx        (step 3)
   ```
3. Get the GPU driver: download `PSVita_Release.zip` from the official
   [PVR_PSP2 releases](https://github.com/GrapheneCt/PVR_PSP2/releases) (it is not redistributed here) and copy
   `libgpu_es4_ext.suprx`, `libIMGEGL.suprx`, `libGLESv1_CM.suprx`, `libGLESv2.suprx` and `libpvrPSP2_WSEGL.suprx` to
   `ux0:data/fsnr/module/`.
4. Install `fsnr-native-vita-<version>.vpk` from [Releases](../../releases) with VitaShell.
   Saves go to `ux0:data/fsnr/saves/`, a log to `ux0:data/fsnr/fsnr.log` (please attach it to bug reports).

## Building

```sh
tools/fetch_deps.sh                                   # SDL2, SDL_image/mixer/ttf, libtheora -> engine/third_party
```

**Linux**: `cmake -S engine -B build-linux && cmake --build build-linux -j`, then
`build-linux/fsnr <data folder>` (folder with the game files and `fsnr.keys`).
Enter / Space / click advance, Ctrl skip, A auto, Esc / right-click menu.

**Android** (SDK, NDK r28, JDK 21): `cd android && ./gradlew assembleRelease`
(`-Pabis=arm64-v8a,x86_64` for emulators).

**PS Vita** ([VitaSDK](https://vitasdk.org)):
1. Install [PVR_PSP2](https://github.com/GrapheneCt/PVR_PSP2/releases): copy its `include/` into
   `$VITASDK/arm-vita-eabi/include`, the `vitasdk_stubs.zip` libraries into `$VITASDK/arm-vita-eabi/lib`, and
   unpack `PSVita_Release.zip` somewhere (only needed for `-DFSNR_BUNDLE_PVR=ON`).
2. Build zlib for the Vita into `$VITASDK/arm-vita-eabi` (`libz.a`, `zlib.h`, `zconf.h`).
3. ```sh
   cmake -S engine -B build-vita -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake \
         -DZLIB_LIBRARY=$VITASDK/arm-vita-eabi/lib/libz.a \
         -DZLIB_INCLUDE_DIR=$VITASDK/arm-vita-eabi/include
   cmake --build build-vita -j                       # -> build-vita/fsnr.vpk
   ```
   The driver modules are loaded from `ux0:data/fsnr/module/`. For a personal build you can pack them into the VPK
   with `-DFSNR_BUNDLE_PVR=ON` (do not distribute such a VPK).

## Tools

| Tool | Purpose |
|---|---|
| `genkeys.py` | derive the archive / text / audio tables from your installed exe + fzmedia dll |
| `extract_all.py`, `fpd.py` | extract the FPD archives |
| `mkvita.py` | build the Vita data set (`vita.pak`, H.264 movies) |
| `epk.py`, `fcd.py`, `getasset.py`, `gutdump.py` | decrypt text tables / audio, extract named assets, dump GUI layouts |
| `push_android.sh` | copy data + keys to a phone over adb |
| `mkicons.py` | regenerate the project's own placeholder app icons |

File format notes: [docs/FORMATS.md](docs/FORMATS.md).

## Credits

- [SDL2](https://libsdl.org) and SDL_image / SDL_mixer / SDL_ttf (zlib licence), libtheora / libogg (BSD), stb_vorbis,
  libwebp, FreeType, zlib.
- Cantarell font (SIL OFL) for the achievements page.
- PS Vita: [VitaSDK](https://vitasdk.org), [PVR_PSP2](https://github.com/GrapheneCt/PVR_PSP2) by GrapheneCt
  (GLES2 driver; not bundled, downloaded by the user).
