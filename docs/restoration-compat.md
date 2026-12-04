# Experimental restoration resource compatibility (Android/Linux)

This branch is a data-only compatibility layer for the restoration DLL's local
resource tables. It does not load the Windows DLL, contain proprietary assets, or
claim full behavioral parity. Use your own installed game and mod data. The
unmodified engine is used when fsnr-mod.ini is absent.

## Prepare

1. Apply the Windows mod to your own Steam copy and keep all of its modified
   archives. Prepare fsnr.keys from your game with the existing genkeys tool.
2. Run the following on a PC (Python 3.8+), specifying the mod DLL and the folder
   that contains the game data:

       python tools/import_mod.py /path/to/WINMM.dll /path/to/fsnr --edition 3 --music 3

   The numbers above are example raw Windows menu IDs, not a recommended
   soundtrack. Consult your mod version's menu settings. The extractor reads
   named PE resources; it does not execute the DLL. No resource data is committed.
3. Build the APK with tools/build_android.sh. Copy the original required game
   files, modified obb archives, fsnr.keys, and the generated fsnr-mod*.tsv and
   fsnr-mod.ini files into the same Android fsnr data directory. Restart after
   any config changes. Keep backups; do not load vanilla saves into a modified
   script set.

## Configuration

Raw profile indices from the DLL: edition 1 = Bellandy catalog, 2 = Bishopcruz
catalog, 3 = standard catalog selection. The content table uses
3 * (2 * (edition != 3) + violence) + translation + 12 * name.
translation and name are raw indices 0-2, violence 0-1, music 1-3.
The exact menu labels and default values beyond the artwork catalog mapping need
verification against the installed mod. To disable, rename fsnr-mod.ini.

## Implemented

- Import of all route records and local custom message/repair tables.
- Startup profile selection and one-stage content then music routing.
- Logical VFS lookup, existence and enumeration, including new logical entries.
- Two-phase mounting for alternate asset catalogs and data containers; range
  checks and explicit missing-resource failures.
- Optional English custom-message fallbacks, without overriding selected EPKs.
- Original mounting path unchanged when compatibility is disabled.

## Not yet verified / missing

The full modified obb archives were not supplied during development. Catalog
precedence, content/music/CG routing, and custom message behavior need real
asset tests. The CG repair table is extracted but **not applied**: the Windows
mod's patch-domain repairs, hashes, runtime script transformations, extended
gallery/flowchart behavior and history/audio corrections need separate work.
Vita prebuilt packs are not supported. No in-game profile menu yet. The Android
APK has not been tested on hardware; this is a partial compatibility branch,
not a complete release.

## Tests

    c++ -std=c++17 -Wall -Wextra tests/mod_routes_test.cpp -o /tmp/mod_routes_test
    /tmp/mod_routes_test

For real data, check the startup log for the selected profile, catalog routes,
and missing assets. Compare story, soundtrack, CGs, gallery and saves against the
Windows mod with matching options. Test vanilla again without fsnr-mod.ini.
