#!/bin/sh
app=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 1
export HOME=/mnt/SDCARD/RetroArch
cd "$HOME" || exit 1
exec ./retroarch -L "$app/pocketstudio_libretro.so" "$app/Studio.wav"
