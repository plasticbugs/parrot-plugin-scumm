#!/bin/bash
# The MIDI's timing during dialogue (0.2.21: src/midiq.h, src/midistamp.h).
# Runs the engine (test/run.sh, SCUMM_MUSIC=mt32 with the speech on the PSG,
# as the cart with a computer on its USB port) with the engine kept away
# during dialogue, and measures each MIDI message's send time against the
# time it was meant for (its timer period): as 0.2.20 sent it, and as
# 0.2.21 does (scumm_host.cpp's SCUMM_MIDI_LEAD_MS has how each is modelled).
#
#   MI2=path/to/MONKEY2 FOA=path/to/ATLANTIS test/midisteady.sh
#
# MI2: Monkey Island 2, the campfire dialogue with music (165-275 s,
# test/mi2.script); FOA: Fate of Atlantis CD, its dialogue with music after
# the attic (235-300 s, test/foa.script). Either may be left out. Each runs:
#   none      no gaps
#   cart      the cart's time: each engine stretch's CPU time on the Mac,
#             SCUMM_CART_X times over (default 150: Fate of Atlantis's
#             longest is then about the 95 ms the console has shown)
#   gapN      the engine away N ms every EVERY ms through the dialogue
#             (40, 95, 140; and 200, more than the lead)
# Prints the jitter of each and writes $SCUMM_OUT/midisteady/summary.txt;
# each run's output is in $SCUMM_OUT/midisteady/<game>-<case>/
# (jitter.txt, midistamp.txt, midi-0.2.20.txt, midi-0.2.21.txt, run.log).
# Exit status 1 if 0.2.21 drops a message, or sends one more than 20 ms
# after its time and the lead (USB's bursts are a few ms) when the gaps are
# shorter than the lead.
set -e
here=$(cd "$(dirname "$0")" && pwd)
out=${SCUMM_OUT:-${TMPDIR:-/tmp}/scumm-test}
out=${out%/}
res=$out/midisteady
mkdir -p "$res"
X=${SCUMM_CART_X:-150}
SCUMM_OUT=$out BUILD_ONLY=1 "$here/run.sh" >/dev/null
fail=0
: > "$res/summary.txt"

one() {     # game_dir script name from to case [gap env]
    local dir=$1 script=$2 name=$3 from=$4 to=$5 case=$6
    shift 6
    local o=$res/runs
    rm -rf "$o"
    env SCUMM_OUT="$o" SCUMM_RATE=11025 SCUMM_MUSIC=mt32 SCUMM_PSG=1 SCUMM_SPEECH=1 SCUMM_FRAMELOG= SCUMM_STATELOG=1 \
        SCUMM_MIDI_WINDOW=$from-$to "$@" "$here/run.sh" "$dir" "$script" >/dev/null 2>&1 || true
    local run=$o/$(basename "$dir" | tr 'A-Z' 'a-z')
    rm -rf "$res/$name-$case"
    mv "$run" "$res/$name-$case"
    run=$res/$name-$case
    rm -f "$run"/*.png "$run"/psg.wav
    {
        echo "== $name, $case ($*)"
        grep -E "^(0\.2\.2|0\.2\.21's)" "$run/jitter.txt"
        grep -E "^the cart's time|^speech, the engine away" "$run/run.log" || true
    } | tee -a "$res/summary.txt"
    # with every gap shorter than the lead, 0.2.21 is on time and drops nothing
    if [ "$case" != gap200 ]; then
        awk '/^check:/ { if ($3 != 0 || $7 > 20000) bad = 1 } END { exit bad }' "$run/jitter.txt" || {
            echo "FAIL: $name $case: 0.2.21 late or dropped" | tee -a "$res/summary.txt"; fail=1; }
    fi
}

game() {    # dir script name from to
    local dir=$1 script=$2 name=$3 from=$4 to=$5
    [ -d "$dir" ] || { echo "no $name folder ($dir): left out"; return; }
    local len=$((to - from)) g=$((from - 5000))
    one "$dir" "$script" "$name" "$from" "$to" none
    one "$dir" "$script" "$name" "$from" "$to" cart SCUMM_CART_X=$X SCUMM_CART_FROM=$g
    one "$dir" "$script" "$name" "$from" "$to" gap40 SCUMM_GAPS=$g,200,40,$((len / 200 + 25))
    one "$dir" "$script" "$name" "$from" "$to" gap95 SCUMM_GAPS=$g,250,95,$((len / 250 + 20))
    one "$dir" "$script" "$name" "$from" "$to" gap140 SCUMM_GAPS=$g,300,140,$((len / 300 + 17))
    one "$dir" "$script" "$name" "$from" "$to" gap200 SCUMM_GAPS=$g,400,200,$((len / 400 + 13))
}

[ -n "$MI2" ] && game "$MI2" "$here/mi2.script" mi2 165000 275000
[ -n "$FOA" ] && game "$FOA" "$here/foa.script" foa 235000 300000
[ -z "$MI2$FOA" ] && { echo "give MI2= and/or FOA= (the game folders)"; exit 2; }
echo "summary: $res/summary.txt"
exit $fail
