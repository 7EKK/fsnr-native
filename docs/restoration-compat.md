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
On subsequent launches the saved options are used automatically; change them in the game's configuration menu.
Changing profiles requires a restart and uses isolated saves.

Older pre-extracted TSVs and fsnr-mod.ini are still supported. Linux headless
tests can use FSNR_MOD_NO_PROMPT=1 with an existing config. To use vanilla,
use a separate stock data directory without the mod DLL, config or modified archives.

## Removable microSD storage

Use a public folder named **fsnr** at the root of your microSD card
(\`/storage/<volume-id>/fsnr/\`), or Download/fsnr or Documents/fsnr on that
card. The APK automatically discovers mounted volumes and prefers complete
removable-card installs over internal storage. No UUID or ADB is needed.
The app-specific files directory on a removable card is also supported, but
Android can delete it on uninstall. Public folders require All files access
on Android 11+, as requested by the existing permission flow.

Keep boot.dat, the other required archives, the original executable/media DLL
(or fsnr.keys), and the mod DLL in the same selected directory. The obb
subdirectory and the flat archive layout both work. No data is copied to
internal storage. Mod configuration and saves (including gallery state,
thumbnails and isolated profile saves) live alongside the selected data.
The APK and Android-managed caches/preferences may still use internal storage.
Existing saves are not migrated automatically: copy fsnr-saves from your old
public data directory to the new one with the game closed. The legacy primary
app-private save location is unchanged. If the SD save directory cannot be
written, the app reports an error instead of silently creating internal saves.

Use exFAT or another Android-supported filesystem with files larger than 4 GiB:
FAT32 cannot hold the 9+ GB mod archive. Back up a card before formatting.
Do not eject the card during play. Hardware testing is still required.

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


## In-game restoration settings, gallery and scene compatibility

The five DLL settings are now bound to the modded config2_h.gut button sets (artwork, translation, violent CG, name spelling and soundtrack). The native options menu writes selections to fsnr-mod.ini on the selected game-data volume. The displayed selection updates immediately; resource-profile changes take effect after restarting, and a restart-required toast is shown. First-run setup dialogs are only shown when no preferences file exists.

The native gallery includes HCGV001-HCGV105 using the original picture_data.epk tab assignments and HCGV106-HCGV111 from the DLL's six violent-CG rows. The 105 natural-progression policies unlock on their specified source-image event or exact *pageN label in the named scenario. The six violent entries are shown only when violence is enabled and unlock at their story-page conditions. Existing source-image flags are migrated to the corresponding HCGV gallery IDs.

Script loading now performs the DLL's 29-byte $$$message_10000_####_####$$$ custom-message replacement from FSN_CUSTOM_MESSAGES, then applies the six violent-CG resource substitutions to their specified scenario scripts and KAG command/attribute pairs. Comments are ignored. The supplied modified scenario archive contains all 89 referenced natural/violent page labels; the six source images were found in the expected active command attributes.

The Windows flowchart-truncation and history-audio hooks are not copied as binary patches. They target Windows engine functions; fsnr-native has its own flowchart renderer and leaves backlog audio running, so there is no direct native hook to port. Revisit only if device testing exposes an equivalent native issue.

## Correctness fixes after inspecting the actual mod archives

The supplied mod's picture_data EPK was decoded for multiple profiles. Off has no HCGV restoration entries; enabled artwork profiles have 105, with replacement and ordering information. Gallery enumeration now follows the selected table rather than appending duplicate entries. Story-based unlocks are checked at scenario return/end: the recorded page numbers refer to the final non-dialogue cleanup page, so waiting for a text click there was incorrect. The violent-artwork mapping is applied to parsed command attributes instead of rewriting source strings. Custom dialogue remains label-based and is resolved through the localized TextDb, with English fallbacks only when the chosen EPK lacks a label. Quoted brackets are handled in inline commands, and flowchart hover text wraps. These changes preserve the original script IDs and normal read/backlog behavior.

The 9,639,104,447-byte companion archive was downloaded and its 76-entry outer FPD index decoded; all entry ranges are in bounds. Complete stock data archives are still required for end-to-end startup/playback testing. No hardware playthrough has been performed.
