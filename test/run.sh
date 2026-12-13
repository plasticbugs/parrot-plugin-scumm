#!/bin/bash
# The vendored frank-quest/ScummVM core and SCUMM engine on the Mac: builds
# scumm_host from vendor/frank-quest (vendor/frank-quest-sources.txt) with the Mac's clang,
# then runs a game from its folder, headless, on a virtual clock, with an
# input script. Game data is read where it is and never copied.
#
#   test/run.sh GAME_DIR [script]       the script defaults to test/mi1.script
#   SCUMM_MUSIC=psg test/run.sh ATLANTIS test/foa.script
#                                     Fate of Atlantis on the console's PSG (foa.script)
#   BUILD_ONLY=1 test/run.sh          just build
#   SAN=1 test/run.sh ...             with the address and undefined-behaviour sanitizers
#   SCUMM_OUT=dir test/run.sh ...     where builds and runs go (default $TMPDIR/scumm-test)
#
# Everything scumm_host reads from the environment passes through (see the top
# of scumm_host.cpp): SCUMM_RUN_MS, SCUMM_SHOTS, SCUMM_SHOT_EVERY,
# SCUMM_FRAMELOG, SCUMM_FRAMELOG_MS, SCUMM_MUSIC, SCUMM_WAV, ... The script's defaults
# below can be overridden the same way.
#
# Output: <out>/<game>/ with the PNGs, frames.bin.gz (frame log), midi.txt,
# pcjr.txt (SCUMM_MUSIC=pcjr), saves/, and run.log (the host's output,
# ending in a summary).
set -e
here=$(cd "$(dirname "$0")" && pwd)
v=$here/../vendor/frank-quest
srcdir=$here/../src
out=${SCUMM_OUT:-${TMPDIR:-/tmp}/scumm-test}
out=${out%/}
build=$out/build
flags="-O2 -g -DNDEBUG"
if [ -n "$SAN" ]; then
    build=$out/build-san
    flags="-O1 -g -fsanitize=address,undefined -fno-sanitize=vptr,function -fno-omit-frame-pointer"
fi
mkdir -p "$build/obj"

# frank-quest's compile definitions (CMakeLists.txt, target frank-quest),
# less the Pico/board ones; config.h stands in for __RP2350__ (endianness).
defs="-DHAVE_CONFIG_H -DCABAL_HAVE_STDINT_H=1 -DENABLE_SCUMM=1 -DCABAL_LOW_MEMORY=1 \
-DDISABLE_GUI=1 -DDISABLE_DEFAULT_AUDIOCD_MANAGER=1 -DCABAL_MINIMAL_AUDIO=1 \
-DCABAL_SCREEN_WIDTH=320 -DCABAL_SCREEN_HEIGHT=200 -DCABAL_VERSION=\\\"frank-quest-949301b\\\""
incs="-I$here -I$v/src -I$v/src/engines"
# The Pico SDK builds C++ without exceptions or RTTI; so does this.
cxx="c++ -std=gnu++17 -fno-exceptions -fno-rtti $flags $defs $incs"

# A makefile, so rebuilding after an edit only compiles what changed.
mk=$build/Makefile
{
    objs=""
    while read -r src tag; do
        case $src in ''|'#'*) continue ;; esac
        o=$build/obj/$(echo "${src#src/}" | sed 's|/|__|g; s|\.cpp$|.o|')
        objs="$objs $o"
        extra=""
        [ "$tag" = "[host]" ] && extra="-DPOSIX"
        # Old ScummVM code: 'register', and plenty of warnings nobody fixed.
        printf '%s: %s\n\t%s -w -Wno-register %s -MMD -MP -c $< -o $@\n' "$o" "$v/$src" "$cxx" "$extra"
    done < <(cat "$here/../vendor/frank-quest-sources.txt"; printf '%s [host]\n' \
        src/backends/fs/posix/posix-fs-factory.cpp src/backends/fs/posix/posix-fs.cpp src/backends/fs/stdiostream.cpp)
    # the cart's file layer, for SCUMM_FATFS=image (test/diskio_image.c)
    for src in frank_quest_fs.c fatfs/ff.c fatfs/ffsystem.c fatfs/ffunicode.c; do
        o=$build/obj/fq__$(basename "${src%.c}").o
        objs="$objs $o"
        printf '%s: %s\n\tcc -std=gnu11 %s %s -w -MMD -MP -c $< -o $@\n' "$o" "$v/src/$src" "$flags" "$incs"
    done
    for src in backends/fs/rp2350/rp2350-fs.cpp backends/fs/rp2350/rp2350-fs-factory.cpp; do
        o=$build/obj/fq__$(basename "${src%.cpp}").o
        objs="$objs $o"
        # (its factory is built only for the RP2350: PICO_ON_DEVICE)
        printf '%s: %s\n\t%s -DPICO_ON_DEVICE=1 -w -Wno-register -MMD -MP -c $< -o $@\n' "$o" "$v/src/$src" "$cxx"
    done
    o=$build/obj/diskio_image.o
    objs="$objs $o"
    printf '%s: %s\n\tcc -std=gnu11 %s %s -Wall -MMD -MP -c $< -o $@\n' "$o" "$here/diskio_image.c" "$flags" "$incs"
    po=$build/obj/psgmix.o
    objs="$objs $po"
    printf '%s: %s\n\t%s -Wall -Wno-register -Wno-pragma-pack -MMD -MP -c $< -o $@\n' "$po" "$srcdir/psgmix.cpp" "$cxx"
    so=$build/obj/speechdac.o
    objs="$objs $so"
    printf '%s: %s\n\tcc -std=gnu11 %s -I%s -Wall -Wextra -MMD -MP -c $< -o $@\n' "$so" "$srcdir/speechdac.c" "$flags" "$srcdir"
    qo=$build/obj/psgq.o
    objs="$objs $qo"
    printf '%s: %s\n\tcc -std=gnu11 %s -I%s -Wall -Wextra -MMD -MP -c $< -o $@\n' "$qo" "$srcdir/psgq.c" "$flags" "$srcdir"
    mo=$build/obj/midiq.o
    objs="$objs $mo"
    printf '%s: %s\n\tcc -std=gnu11 %s -I%s -Wall -Wextra -MMD -MP -c $< -o $@\n' "$mo" "$srcdir/midiq.c" "$flags" "$srcdir"
    co=$build/obj/scummconf.o
    objs="$objs $co"
    printf '%s: %s\n\t%s -Wall -Wno-register -Wno-pragma-pack -MMD -MP -c $< -o $@\n' "$co" "$srcdir/scummconf.cpp" "$cxx"
    ho=$build/obj/scumm_host.o
    printf '%s: %s\n\t%s -Wall -Wno-register -Wno-undefined-var-template -Wno-pragma-pack -MMD -MP -c $< -o $@\n' "$ho" "$here/scumm_host.cpp" "$cxx"
    printf '%s: %s %s\n\t%s -o $@ $^ -lz\n' "$build/scumm_host" "$ho" "$objs" "c++ $flags"
    printf -- '-include %s/obj/*.d\n' "$build"
} > "$mk.new"
cmp -s "$mk.new" "$mk" || mv "$mk.new" "$mk"
rm -f "$mk.new"
make -s -f "$mk" -j"$(sysctl -n hw.ncpu)" "$build/scumm_host"
echo "built $build/scumm_host"
[ -n "$BUILD_ONLY" ] && exit 0

game=${1:?the game folder, e.g. test/run.sh path/to/MONKEY}
script=${2:-$here/mi1.script}
[ -d "$game" ] || { echo "no game folder $game"; exit 1; }
name=$(basename "$game" | tr 'A-Z' 'a-z')
run=$out/$name
rm -rf "${run:?}"
mkdir -p "$run"

export SCUMM_INPUT=${SCUMM_INPUT:-@$script}
# The frame log: gzipped, and by default only the part from the dock to the
# start of the LeChuck cutscene (about 4 minutes). SCUMM_FRAMELOG_MS= logs
# the whole run, SCUMM_FRAMELOG= none.
export SCUMM_FRAMELOG=${SCUMM_FRAMELOG-frames.bin.gz}
export SCUMM_FRAMELOG_MS=${SCUMM_FRAMELOG_MS-100000-330000}
export SCUMM_RUN_MS=${SCUMM_RUN_MS:-600000}   # a backstop; the script quits
echo "running $name (script ${SCUMM_INPUT#@}) into $run"
status=0
"$build/scumm_host" "$game" "$run" >"$run/run.log" 2>&1 || status=$?
sed -n '/^== summary/,$p' "$run/run.log"
[ $status = 0 ] || { echo "scumm_host exited $status; see $run/run.log"; tail -5 "$run/run.log"; }
echo "PNGs: $run/*.png"
exit $status
