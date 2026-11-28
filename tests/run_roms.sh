#!/usr/bin/env bash
# Runs the Timendus CHIP-8 test suite headlessly; one log per test in logs/roms/.
# Clone first: git clone https://github.com/Timendus/chip8-test-suite.git roms/chip8-test-suite
set -u
RUNNER=${RUNNER:-build/rom_runner}
BIN=${ROM_DIR:-roms/chip8-test-suite/bin}
OUT=${LOG_DIR:-logs/roms}
mkdir -p "$OUT"

run() {
  local name=$1; shift
  "$RUNNER" "$@" >"$OUT/$name.log" 2>&1
  echo "$name: exit $? -> $OUT/$name.log"
}

run 1-chip8-logo   "$BIN/1-chip8-logo.ch8" --frames 300
run 2-ibm-logo     "$BIN/2-ibm-logo.ch8"   --frames 300
run 3-corax+       "$BIN/3-corax+.ch8"     --frames 600
run 4-flags        "$BIN/4-flags.ch8"      --frames 600
run 5-quirks       "$BIN/5-quirks.ch8"     --frames 900 --poke 0x1FF=1
# Keys 1 and 6 held: EX9E lights held keys, EXA1 lights released keys.
run 6-keypad-ex9e  "$BIN/6-keypad.ch8"     --frames 300 --poke 0x1FF=1 --key 1:60-300 --key 6:60-300
run 6-keypad-exa1  "$BIN/6-keypad.ch8"     --frames 300 --poke 0x1FF=2 --key 1:60-300 --key 6:60-300
# Press key A for 30 frames, then release, to probe halting and release behaviour.
run 6-keypad-fx0a  "$BIN/6-keypad.ch8"     --frames 300 --poke 0x1FF=3 --key A:120-150
run 7-beep         "$BIN/7-beep.ch8"       --frames 600
