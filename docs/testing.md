# Testing with ROMs

The emulator is checked against the Timendus CHIP-8 test suite
(https://github.com/Timendus/chip8-test-suite). The ROMs are not part of this
repository: clone them into the gitignored `roms/` folder.

```
git clone https://github.com/Timendus/chip8-test-suite.git roms/chip8-test-suite
make test-roms
```

Logs go to the gitignored `logs/roms/` folder, one file per test run.

## Headless runner (`tests/rom_runner.c`)

The runner links the real CPU core (`chip8.o`, `memory.o`, `timer.o`,
`logger.o`) but not graphics, input or audio. It stubs the audio functions
that `timer.c` and FX18 call, so no SDL window or audio device opens. The core
still links against SDL because `waitForKeyPress` lives in `chip8.c`; the runner
never calls it.

Pacing matches `main.c`: 500 instructions per second and 60 Hz timers. Each
60 Hz frame first applies scripted key state, then ticks the timers, then runs
500/60 instructions (a running budget spreads the remainder, so every 60
frames run exactly 500 instructions).

Options:

- `--frames N`: number of 60 Hz frames to run (default 600).
- `--poke ADDR=VAL`: write a byte after the ROM loads. The quirks, keypad and
  scrolling tests read `0x1FF` to skip their menu.
- `--key K:FROM-TO`: hold CHIP-8 key `K` (hex) from frame `FROM` up to, but not
  including, frame `TO`. Up to 16 key events and 16 pokes.

Output (stdout):

- Key down/up and sound on/off transitions, with the frame number.
- The stop reason: a `1NNN` jump to itself (the suite's "done" loop), or the
  frame limit. A self-jump does not stop the run while scripted keys are still
  pending, because the keypad tests idle in such loops between inputs.
- The final registers and an ASCII dump of the 64x32 display.

`cpuFault()` and unknown opcodes call `exit()`. The runner registers its dump
with `atexit`, so a faulting ROM still logs its last state; the fault message
itself goes to stderr, which `tests/run_roms.sh` sends to the same log.

## Suite script (`tests/run_roms.sh`)

Runs every suite ROM with fixed inputs. Override paths with `RUNNER`,
`ROM_DIR` and `LOG_DIR`. Keypad runs hold keys 1 and 6 for EX9E/EXA1, and press
then release key A for FX0A so that both `NOT HALTING` and `NOT RELEASED` can
show up. The quirks run selects the CHIP-8 target (`0x1FF=1`).

Results are read from the ASCII screen and compared with the reference images
in `roms/chip8-test-suite/pictures/`.
