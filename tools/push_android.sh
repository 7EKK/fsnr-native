#!/bin/sh
# Copy your game data + generated keys to a connected Android device (adb).
#   tools/push_android.sh "<Fate stay night REMASTERED install dir>" [fsnr.keys]
set -e
GAME="$1"; KEYS="${2:-fsnr.keys}"
DST=/sdcard/Android/data/org.fsnr.port/files
[ -f "$GAME/boot.dat" ] || { echo "usage: $0 <game dir> [fsnr.keys]"; exit 1; }
[ -f "$KEYS" ] || python3 "$(dirname "$0")/genkeys.py" "$GAME" "$KEYS"
adb shell mkdir -p "$DST/obb"
adb shell chmod 777 "$DST" "$DST/obb" || true   # shell-created dirs are otherwise not readable by the app
adb push "$KEYS" "$DST/fsnr.keys"
for f in boot.dat smashboot.dat pldep.dat; do adb push "$GAME/$f" "$DST/$f"; done
for f in "$GAME"/obb/*.bin; do adb push "$f" "$DST/obb/"; done
# User-generated mod tables are optional. Do not copy or execute the DLL.
if [ -f "$GAME/fsnr-mod.ini" ]; then
    [ -f "$GAME/fsnr-mod-routes.tsv" ] || { echo "missing fsnr-mod-routes.tsv"; exit 1; }
    for f in fsnr-mod.ini fsnr-mod-routes.tsv fsnr-mod-messages.tsv fsnr-mod-cg-repairs.tsv; do
        if [ -f "$GAME/$f" ]; then adb push "$GAME/$f" "$DST/$f"; else adb shell rm -f "$DST/$f"; fi
    done
else
    # Avoid applying stale profile settings to a vanilla transfer.
    adb shell rm -f "$DST/fsnr-mod.ini"
fi
echo "done - launch 'fsnr-native' on the device"
