#!/bin/bash
# Runs the REAL (SDL2-ported, localized) game engine on a Linux PC without a window, with scripted input.
#   usage:  run_host_test.sh /path/to/app/src/main/assets/game/data
# Needs: g++, SDL2 headers+lib, libpng dev, python3 + Pillow with raqm (Arabic shaping stand-in for Android's text engine).
# SDL_image / SDL_mixer are replaced by tiny stubs (no audio), so this checks video, input, game logic, saves,
# autosave, translations (English / Russian / Arabic), the new Port screens and the missing-data error path.
# It does NOT test audio, the Android layer (touch, gamepad, JNI) or performance.
#   SDL2_INCLUDE=/path/to/SDL2/include  SDL2_LIB="-lSDL2"   (override if SDL2 is not in the default paths)
set -e
DATA="${1:?usage: $0 /path/to/data}"
HERE="$(cd "$(dirname "$0")" && pwd)"
ENGINE="$HERE/../../app/src/main/cpp/engine"
SDLINC="${SDL2_INCLUDE:-/usr/include/SDL2}"
SDLLIB="${SDL2_LIB:--lSDL2}"
g++ -std=gnu++14 -w -O1 -fsigned-char -fpermissive -I "$HERE/inc" -I "$ENGINE" -I "$SDLINC" \
    "$ENGINE"/*.cpp "$HERE/harness.cpp" "$HERE/imgstub.cpp" -o "$HERE/ztest" $SDLLIB -lpng -lz -ldl
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ARSERVER="$HERE/arserver.py" LANG=en_US.UTF-8

run() {   # scenario, language setting (0 auto,1 en,2 ru,3 ar), output dir
    local R="$HERE/out/$3"; rm -rf "$R"; mkdir -p "$R/data/save"
    for d in images map music sound lang; do ln -s "$DATA/$d" "$R/data/$d"; done
    printf "lang=$2\ntouch=1\nalpha=75\nscale=100\nhaptics=1\nhidepad=1\n" > "$R/data/save/port.cfg"
    ( cd "$R" && ZSCENARIO=$1 ../../ztest 2>&1 | grep -E "harness:|ERROR" )
}
rm -rf "$HERE/out"; mkdir -p "$HERE/out"
echo "== 1) title -> player select -> options -> PORT -> Port Settings -> language/touch options -> credits -> edit layout"
for L in 1 2 3; do run ui $L ui_lang$L; done
echo "== 2) new game, dialogs and status menu, per language"
for L in 1 2 3; do run play $L play_lang$L; done
echo "== 3) long multi-line text pages (intro)"
for L in 2 3; do run intro $L intro_lang$L; done
echo "== 4) direct touch: menu rows, sliders, settings rows, Esc prompt options, inventory cell"
for L in 1 2 3; do run touch $L touch_lang$L; done
for L in 1 3; do PY=184 run prompt $L prompt_continue_lang$L; done      # tap CONTINUE
PY=216 run prompt 1 prompt_quit_lang1                                    # tap QUIT WITHOUT SAVING
run invmenu 1 invmenu_lang1
echo "Screenshots (320x240 .bmp) are in $HERE/out/*/"

echo "== 5) regression test for the Android launch crash: data NOT found must be a clean error"
rm -rf "$HERE/empty" && mkdir -p "$HERE/empty/data/save"
set +e
( cd "$HERE/empty" && ../ztest ) 2>&1 | tail -2
CODE=${PIPESTATUS[0]}
set -e
if [ "$CODE" = "1" ]; then echo "OK: clean exit (1) with a message naming the missing file"
else echo "FAIL: exit code $CODE (139 would be the old NULL-pointer crash)"; exit 1; fi
