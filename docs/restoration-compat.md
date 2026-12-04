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

       python tools/import_mod.py /path/to/WINMM.dll /path/to/fsnr --edition 3 --music 0

   The example selects Off artwork and the Remastered soundtrack. See the
   verified menu values below. The extractor reads
   named PE resources; it does not execute the DLL. No resource data is committed.
3. Build the APK with tools/build_android.sh. Copy the original required game
   files, modified obb archives, fsnr.keys, and the generated fsnr-mod*.tsv and
   fsnr-mod.ini files into the same Android fsnr data directory. Restart after
   any config changes. The native engine automatically separates saves for
   each content/artwork/music combination to avoid invalid script positions.
   This intentionally differs from the Windows mod; keep backups.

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
three optional CLI flags (translation/name/violence) are 0. To disable the
compatibility layer, rename fsnr-mod.ini.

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

The full modified obb archives were not supplied during development. Catalog
precedence, content/music/CG routing, and custom message behavior need real
asset tests. The CG repair locations and encoded SHA-256 checks are implemented but not yet verified against the real patched media container. The Windows mod's additional domain-specific checks, runtime script transformations, extended gallery/flowchart behavior and history/audio corrections need separate work.
Vita prebuilt packs are not supported. No in-game profile menu yet. The Android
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
