CC ?= aarch64-linux-gnu-gcc
CFLAGS += -O2 -Wall -Wextra $(shell pkg-config --cflags sdl2 SDL2_ttf)
LDLIBS += $(shell pkg-config --libs sdl2 SDL2_ttf) -lm

build/butterfly: butterfly.c
	mkdir -p build
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
