# SPDX-License-Identifier: GPL-3.0-or-later
CC = gcc
CFLAGS ?= -O2
WARN = -std=c11 -Wall -Wextra
ENGINE = $(wildcard src/engine/*.c)
APP = src/main.c $(ENGINE) $(wildcard src/platform/*.c src/ui/*.c)
HEADERS = $(wildcard src/*/*.h)
OUT ?= build/bricksynth

$(OUT): $(APP) $(HEADERS) Makefile
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -o $@ $(APP) -lSDL2 -lm

.PHONY: test sanitize
test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/tests tests/test.c $(ENGINE) -pthread -lm
	./build/tests

sanitize:
	$(MAKE) test CFLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all"

.PHONY: ui-test
ui-test:
	mkdir -p build/ui-fixture/songs
	$(CC) $(CFLAGS) $(WARN) -o build/ui-test tests/ui.c src/platform/input.c src/ui/*.c $(ENGINE) -lSDL2 -lm
	SDL_VIDEODRIVER=dummy ./build/ui-test

# Keep songs and user samples across rebuilds.
.PHONY: clean
clean:
	$(RM) build/bricksynth build/BrickSynth/bricksynth build/desktop/bricksynth build/tests build/ui-test
