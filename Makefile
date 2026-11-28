# Makefile for CHIP-8 Emulator

CC = gcc
CFLAGS = -Wall -Wextra -O2 `sdl2-config --cflags` -Iinclude
LDFLAGS = `sdl2-config --libs` -lm
TARGET = chip8_emulator

SRCDIR = src
INCDIR = include
BUILDDIR = build

SRC = $(wildcard $(SRCDIR)/*.c)
OBJ = $(patsubst $(SRCDIR)/%.c, $(BUILDDIR)/%.o, $(SRC))
# One header dependency file per object
DEP = $(OBJ:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILDDIR)/%.o: $(SRCDIR)/%.c Makefile
	mkdir -p $(BUILDDIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

#Read header dependency after the first compile
-include $(DEP)

# Headless test ROM runner: CPU core only, no video/audio/input
RUNNER = $(BUILDDIR)/rom_runner
RUNNER_OBJ = $(addprefix $(BUILDDIR)/, chip8.o memory.o timer.o logger.o)

$(RUNNER): tests/rom_runner.c $(RUNNER_OBJ) Makefile
	$(CC) $(CFLAGS) -MMD -MP -o $@ tests/rom_runner.c $(RUNNER_OBJ) $(LDFLAGS)

-include $(RUNNER).d

test-roms: $(RUNNER)
	tests/run_roms.sh

clean:
	rm -rf $(BUILDDIR) $(TARGET)

.PHONY: all clean test-roms
