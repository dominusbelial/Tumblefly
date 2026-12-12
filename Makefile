# Cross-build for the TrimUI Brick Pro inside the bricksynth-toolchain Docker image.
CC ?= aarch64-linux-gnu-gcc
CFLAGS += -O2 -Wall -Wextra $(shell pkg-config --cflags sdl2 SDL2_ttf)
LDLIBS += $(shell pkg-config --libs sdl2 SDL2_ttf) -lm

build/bricksynth: src/main.c
	mkdir -p build
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -rf build
