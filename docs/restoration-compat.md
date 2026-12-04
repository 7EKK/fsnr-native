# Experimental restoration resource compatibility (Android/Linux)

This branch is a data-only compatibility layer for the restoration DLL's local
resource tables. It does not load the Windows DLL, contain proprietary assets, or
claim full behavioral parity. Use your own installed game and mod data. The
unmodified engine is used when no restoration DLL or profile is present.

## Android: no Python preparation

Build with the Android GitHub Actions workflow or the existing build script.
Install the APK and copy your own game files into Download/fsnr (or another
supported game data directory). Include:

- boot.dat, smashboot.dat, pldep.dat and all required obb archives, including
  the mod's replacement archives (extract downloads first; do not copy .7z).
- The mod's WINMM.dll, not the stock Windows multimedia library.
- Either existing fsnr.keys **or** your original
  fsn2-win64vc14-release.exe and fzmedia-win64vc14-release-dynamic.dll.

The APK derives the necessary asset tables in memory if fsnr.keys is absent.
It recognizes the mod by the embedded FSN_CONTENT_ROUTES resource, parses its
PE resource directory without executing Windows code, and displays configuration
dialogs at startup. The selected options are saved as fsnr-mod.ini by the app.
No Python, manually generated route TSVs or PC configuration steps are required.
On subsequent launches choose saved settings or configure again.
Changing profiles requires a restart and uses isolated saves.

Older pre-extracted TSVs and fsnr-mod.ini are still supported. Linux headless
tests can use FSNR_MOD_NO_PROMPT=1 with an existing config. To use vanilla,
use a separate stock data directory without the mod DLL, config or modified archives.

## Configuration

Menu IDs verified from the DLL's static preference-name arrays:

| Setting | 0 | 1 | 2 | 3 |
| --- | --- | --- | --- | --- |
| edition | Original | Bellandy | Bishopcruz | Off |
| translation | Remastered | Mirror Moon | Hybrid | — |
| name | Unchanged | Artoria | Arturia | — |
| violence | Off | On | — | — |
| music | Remastered | Original | PS2 | Remixed |

The content table uses
3 * (2 * (edition != 3) + violence) + translation + 12 * name.
Music 0 deliberately applies no separate music mappings. Defaults for the
three optional CLI flags (translation/name/violence) are 0. The startup dialog writes these IDs; manual editing is optional.

## Implemented

- Import of all route records and local custom message/repair tables.
- SHA-256-checked alternate artwork repair locations in pack/patch.dat, based on the DLL table. Fail closed on missing or mismatched media.
- Startup profile selection and one-stage content then music routing.
- Logical VFS lookup, existence and enumeration, including new logical entries.
- Two-phase mounting for alternate asset catalogs and data containers; range
  checks and explicit missing-resource failures.
- Optional English custom-message fallbacks, without overriding selected EPKs.
- Original mounting path unchanged when compatibility is disabled.

## Not yet verified / missing

The supplied modified patch00m.bin was inspected: 10,801 entries, all within archive bounds. All 3,783 text/script/image routing destinations were present (3,593 EPK, 186 KS and 4 WebP). The other 52 destinations (51 catalogs and one data container) were not present in that archive; the large companion archive remains unavailable. Catalog
precedence, content/music/CG routing, and custom message behavior need real
asset tests. The CG repair locations and encoded SHA-256 checks are implemented but not yet verified against the real patched media container. The Windows mod's additional domain-specific checks, runtime script transformations, extended gallery/flowchart behavior and history/audio corrections need separate work.
Vita prebuilt packs are not supported. Profile selection is available at startup; no live in-game switching yet. The Android
APK has not been tested on hardware; this is a partial compatibility branch,
not a complete release.

## Tests

    c++ -std=c++17 -Wall -Wextra tests/mod_routes_test.cpp -o /tmp/mod_routes_test
    /tmp/mod_routes_test
    c++ -std=c++17 -Wall -Wextra tests/mod_cg_test.cpp -o /tmp/mod_cg_test
    /tmp/mod_cg_test

For real data, check the startup log for the selected profile, catalog routes,
and missing assets. Compare story, soundtrack, CGs, gallery and saves against the
Windows mod with matching options. Test vanilla again without fsnr-mod.ini.
