// Headless ROM runner: drives the real CPU core without SDL video/audio and
// dumps registers plus an ASCII screen so test ROM results can be reviewed
// from a log file.
//
// Usage: rom_runner ROM [--frames N] [--poke ADDR=VAL] [--key K:FROM-TO]...
//   --frames N        60 Hz frames to run (default 600)
//   --poke ADDR=VAL   write a byte after loading, e.g. 0x1FF=1 to skip menus
//   --key K:FROM-TO   hold CHIP-8 key K (hex) from frame FROM until frame TO

#include "chip8.h"
#include "memory.h"
#include "timer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Same pacing as main.c: 500 instructions per second, timers at 60 Hz.
#define CPU_HZ 500
#define TIMER_HZ 60
#define MAX_KEY_EVENTS 16

typedef struct {
  uint8_t key;
  long from, to;
} key_event_t;

static chip8_t chip8;
static long frame;
static long cycles;

// Audio stubs: the core calls these, the runner has no audio device.
int initializeAudio(void) { return 0; }
void playSound(void) {}
void stopSound(void) {}
void cleanupAudio(void) {}
bool isSoundPlaying(void) { return false; }

static void dumpState(void) {
  printf("\n== Final state (frame %ld, %ld cycles) ==\n", frame, cycles);
  printf("PC=0x%04X I=0x%04X SP=%u DT=%u ST=%u opcode=0x%04X\n", chip8.PC,
         chip8.I, chip8.SP, chip8.delay_timer, chip8.sound_timer,
         chip8.opcode);
  for (int i = 0; i < CHIP8_REGISTER_COUNT; i++) {
    printf("V%X=%02X%s", i, chip8.V[i], i % 8 == 7 ? "\n" : " ");
  }

  printf("\n+");
  for (int x = 0; x < CHIP8_DISPLAY_WIDTH; x++) putchar('-');
  printf("+\n");
  for (int y = 0; y < CHIP8_DISPLAY_HEIGHT; y++) {
    putchar('|');
    for (int x = 0; x < CHIP8_DISPLAY_WIDTH; x++) {
      putchar(chip8.display[y * CHIP8_DISPLAY_WIDTH + x] ? '#' : ' ');
    }
    printf("|\n");
  }
  putchar('+');
  for (int x = 0; x < CHIP8_DISPLAY_WIDTH; x++) putchar('-');
  printf("+\n");
  fflush(stdout);
}

static void usage(const char *prog) {
  fprintf(stderr,
          "Usage: %s ROM [--frames N] [--poke ADDR=VAL] [--key K:FROM-TO]...\n",
          prog);
  exit(2);
}

int main(int argc, char **argv) {
  if (argc < 2) usage(argv[0]);

  const char *romPath = argv[1];
  long frames = 600;
  key_event_t keys[MAX_KEY_EVENTS];
  int keyCount = 0;
  unsigned pokeAddr[MAX_KEY_EVENTS], pokeVal[MAX_KEY_EVENTS];
  int pokeCount = 0;

  for (int i = 2; i < argc; i++) {
    if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
      frames = strtol(argv[++i], NULL, 0);
    } else if (strcmp(argv[i], "--poke") == 0 && i + 1 < argc &&
               pokeCount < MAX_KEY_EVENTS) {
      if (sscanf(argv[++i], "%i=%i", &pokeAddr[pokeCount],
                 &pokeVal[pokeCount]) != 2 ||
          pokeAddr[pokeCount] >= CHIP8_MEMORY_SIZE) {
        usage(argv[0]);
      }
      pokeCount++;
    } else if (strcmp(argv[i], "--key") == 0 && i + 1 < argc &&
               keyCount < MAX_KEY_EVENTS) {
      unsigned k;
      if (sscanf(argv[++i], "%x:%ld-%ld", &k, &keys[keyCount].from,
                 &keys[keyCount].to) != 3 ||
          k >= CHIP8_KEYPAD_SIZE) {
        usage(argv[0]);
      }
      keys[keyCount++].key = (uint8_t)k;
    } else {
      usage(argv[0]);
    }
  }

  initializeCPU(&chip8);
  if (loadROM(&chip8, romPath) != 0) return 1;
  for (int i = 0; i < pokeCount; i++) {
    chip8.memory[pokeAddr[i]] = (uint8_t)pokeVal[i];
    printf("poke 0x%03X = 0x%02X\n", pokeAddr[i], pokeVal[i]);
  }

  // cpuFault() and unknown opcodes call exit(); still dump what we have.
  atexit(dumpState);

  printf("ROM: %s\nPacing: %d Hz CPU, %d Hz timers, %ld frames\n", romPath,
         CPU_HZ, TIMER_HZ, frames);

  bool soundOn = false;
  long cycleBudget = 0;
  for (frame = 0; frame < frames; frame++) {
    for (int k = 0; k < keyCount; k++) {
      bool held = frame >= keys[k].from && frame < keys[k].to;
      if (held != chip8.keypad[keys[k].key]) {
        printf("frame %ld: key %X %s\n", frame, keys[k].key,
               held ? "down" : "up");
      }
      chip8.keypad[keys[k].key] = held;
    }

    updateTimers(&chip8);
    if ((chip8.sound_timer > 0) != soundOn) {
      soundOn = !soundOn;
      printf("frame %ld: sound %s\n", frame, soundOn ? "on" : "off");
    }

    // Spread CPU_HZ cycles evenly over TIMER_HZ frames.
    cycleBudget += CPU_HZ;
    while (cycleBudget >= TIMER_HZ) {
      cycleBudget -= TIMER_HZ;
      uint16_t pc = chip8.PC;
      executeCycle(&chip8);
      cycles++;
      if ((chip8.opcode & 0xF000) == 0x1000 && (chip8.opcode & 0x0FFF) == pc) {
        bool keysPending = false;
        for (int k = 0; k < keyCount; k++) keysPending |= keys[k].to > frame;
        if (!keysPending) {
          printf("frame %ld: halted (1NNN self-jump at 0x%04X)\n", frame, pc);
          return 0;
        }
      }
    }
  }
  printf("frame %ld: frame limit reached\n", frame);
  return 0;
}
