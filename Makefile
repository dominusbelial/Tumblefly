# SPDX-License-Identifier: GPL-3.0-or-later
CC = gcc
CFLAGS ?= -O3 -fno-math-errno
WARN = -std=c11 -Wall -Wextra -ffp-contract=off
ENGINE = $(wildcard src/engine/*.c)
APP = src/main.c $(ENGINE) $(wildcard src/platform/*.c src/ui/*.c)
HEADERS = $(wildcard src/*/*.h) src/engine/soundpack.inc
OUT ?= build/tumblefly

$(OUT): $(APP) $(HEADERS) Makefile
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -o $@ $(APP) -lSDL2 -lm

.PHONY: test sanitize levels build/levels
levels: build/levels
build/levels: tools/levels.c $(ENGINE) $(HEADERS) Makefile
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o $@ tools/levels.c $(ENGINE) -lm

ZUMBA_SONGS = zumba seis-derecho gaban zumba-start

test: codec-drc-test usb-test zumba-test llanos-test kellner-test vertige-test rameau-test fugue-test horn-rondo-test goldberg-test courante-test winter-test capacity-test struck-test wind-test bow-test amp-test baroque-test metal-test vary-test pack-check transfer-test build/levels tutorial-test tutorial2-test tutorial3-test tutorial4-test battle-test machines-test games-test nature-test gamemusic-test weather-test dna-test
	./build/levels --check --kits
	sh tests/mixer.sh
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -Wl,--wrap=fsync,--wrap=rename -o build/tests tests/test.c $(ENGINE) -pthread -lm
	./build/tests
	$(CC) $(CFLAGS) $(WARN) -o build/view-test tests/view.c src/ui/view.c -lm
	./build/view-test
	$(CC) $(CFLAGS) $(WARN) -o build/midi-out tests/midi_out.c $(ENGINE) -lm
	./build/midi-out
	$(CC) $(CFLAGS) $(WARN) -o build/harmony tests/harmony.c $(ENGINE) -lm
	./build/harmony
	$(CC) $(CFLAGS) $(WARN) -o build/tuning tests/tuning.c $(ENGINE) -lm
	./build/tuning
	$(CC) $(CFLAGS) $(WARN) -o build/rhythm tests/rhythm.c $(ENGINE) -lm
	./build/rhythm
	$(CC) $(CFLAGS) $(WARN) -o build/ratchets tests/ratchets.c $(ENGINE) -lm
	./build/ratchets
	$(CC) $(CFLAGS) $(WARN) -o build/arrangement tests/arrangement.c $(ENGINE) -lm
	./build/arrangement
	$(CC) $(CFLAGS) $(WARN) -o build/looptest tests/loop.c $(ENGINE) -lm
	./build/looptest
	$(CC) $(CFLAGS) $(WARN) -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free,--wrap=pthread_mutex_lock -o build/looper-test tests/looper.c $(ENGINE) -pthread -lm
	./build/looper-test
	$(CC) $(CFLAGS) $(WARN) -Wl,--wrap=generate_note -o build/sourcetest tests/sources.c $(ENGINE) -lm
	./build/sourcetest
	mkdir -p build/presets
	$(CC) $(CFLAGS) $(WARN) -o build/soundtest tests/sounds.c $(ENGINE) -lm
	./build/soundtest
	$(CC) $(CFLAGS) $(WARN) -o build/performance tests/performance.c $(ENGINE) -lm
	./build/performance
	$(CC) $(CFLAGS) $(WARN) -o build/sticks tests/sticks.c $(ENGINE) -lm
	./build/sticks
	$(CC) $(CFLAGS) $(WARN) -o build/master tests/master.c $(ENGINE) -lm
	./build/master
	mkdir -p build/record-fixture
	$(CC) $(CFLAGS) $(WARN) -o build/record tests/record.c $(ENGINE) -lm
	./build/record
	$(CC) $(CFLAGS) $(WARN) -o build/budget tests/budget.c $(ENGINE) -pthread -lm
	./build/budget
	$(CC) $(CFLAGS) $(WARN) -o build/arpeggiator tests/arpeggiator.c $(ENGINE) -lm
	./build/arpeggiator
	$(CC) $(CFLAGS) $(WARN) -o build/my-sounds tests/my_sounds.c src/ui/my_sounds.c $(ENGINE) -lm
	./build/my-sounds
	$(CC) $(CFLAGS) $(WARN) -o build/auto-sample tests/auto_sample.c src/ui/my_sounds.c $(ENGINE) -lm
	./build/auto-sample

.PHONY: codec-drc-test
codec-drc-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/codec-drc-test tests/codec_drc.c
	./build/codec-drc-test

.PHONY: usb-test
usb-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -Wl,--wrap=renameat2,--wrap=fstatvfs -o build/usb-test tests/usb.c $(ENGINE) -lm
	./build/usb-test

TRANSFER_SRC = src/ui/dhcp.c src/ui/http.c src/ui/transfer.c src/ui/qr.c src/ui/my_sounds.c
.PHONY: transfer-test
transfer-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -DTRANSFER_TEST -Wl,--wrap=fstatvfs -o build/transfer-test tests/transfer.c $(TRANSFER_SRC) $(ENGINE) -pthread -lm
	./build/transfer-test
	python3 tests/transfer.py

# GCC 10 libasan can crash before main with a randomized PIE load address.
# Keep release builds PIE. The sanitizer targets share a fixed test image.
SANFLAGS = -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -fno-pie -no-pie
sanitize: fuzz-test
	$(MAKE) test CFLAGS="$(SANFLAGS)"

# Damaged songs and live edits with a fixed seed, about a minute.
FUZZ_SONGS = demo tools motion models forces dialogue sounds rameau tutorial2 zumba-start battle machines games nature game-menu game-hangar game-patrol game-battle weather dna
FUZZ_ROUNDS ?= 90
.PHONY: fuzz-test
fuzz-test:
	mkdir -p build
	$(CC) $(SANFLAGS) $(WARN) -o build/fuzz tests/fuzz.c $(ENGINE) -lm
	./build/fuzz build/fuzz.tfly 73 $(FUZZ_ROUNDS) $(FUZZ_SONGS:%=app/songs/%.tfly)

.PHONY: sanitize-ui
sanitize-ui:
	$(MAKE) ui-test CFLAGS="$(SANFLAGS)"

# Run after ./build.sh so the same Bullseye cross toolchain is available.
.PHONY: budget-aarch64
budget-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -mcpu=cortex-a53 -o build/budget-aarch64 tests/budget.c $(ENGINE) -pthread -lm

# Rebuild for the current libc when switching between host and desktop container.
.PHONY: readme-check readme-update build/readme-presets
# Discard instrument loaders so the catalogue only needs the preset tables and picker.
build/readme-presets: tools/readme_presets.c src/engine/presets.c $(HEADERS) Makefile
	mkdir -p build
	$(CC) $(WARN) -ffunction-sections -fdata-sections -Wl,--gc-sections -o $@ tools/readme_presets.c src/engine/presets.c

readme-check: build/readme-presets
	python3 tests/readme.py

readme-update: build/readme-presets
	python3 tests/readme.py --update

.PHONY: ui-test
ifeq ($(wildcard /usr/include/SDL2/SDL.h),)
ui-test:
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-desktop make ui-test CFLAGS="$(CFLAGS)"
else
ui-test: readme-check
	mkdir -p build/ui-fixture/songs build/ui-fixture/samples
	cp app/songs/sounds.tfly app/songs/tools.tfly app/songs/motion.tfly app/songs/models.tfly app/songs/forces.tfly app/songs/dialogue.tfly app/songs/tutorial.tfly app/songs/tutorial2.tfly app/songs/tutorial3.tfly app/songs/tutorial4.tfly app/songs/battle.tfly app/songs/machines.tfly app/songs/games.tfly app/songs/nature.tfly app/songs/game-menu.tfly app/songs/game-hangar.tfly app/songs/game-patrol.tfly app/songs/game-battle.tfly app/songs/weather.tfly app/songs/dna.tfly app/songs/kit-demo.tfly app/songs/bach.tfly app/songs/bach-wtc.tfly app/songs/bright-calls.tfly app/songs/winter.tfly app/songs/kellner.tfly app/songs/le-vertigo.tfly app/songs/rameau.tfly app/songs/bach-fugue.tfly app/songs/horn-rondo.tfly app/songs/goldberg-1.tfly app/songs/courante.tfly $(ZUMBA_SONGS:%=app/songs/%.tfly) build/ui-fixture/songs/
	$(CC) $(CFLAGS) $(WARN) -DTRANSFER_TEST -DUI_BOUNDS -DCODEC_DRC_TEST -Wl,--wrap=SDL_Delay,--wrap=SDL_GetTicks,--wrap=next_category,--wrap=preset_group -o build/ui-test tests/ui.c src/platform/codec_drc.c src/platform/input.c src/platform/setup.c src/platform/devices.c src/platform/midi_writer.c src/ui/*.c $(ENGINE) -lSDL2 -lm
	SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy TUMBLEFLY_MIDI_GLOB="midiC*D*" ./build/ui-test
	cmp app/songs/kit-demo.tfly build/ui-fixture/songs/kit-demo.tfly
	cmp app/songs/kellner.tfly build/ui-fixture/songs/kellner.tfly
	cmp app/songs/le-vertigo.tfly build/ui-fixture/songs/le-vertigo.tfly
	cmp app/songs/rameau.tfly build/ui-fixture/songs/rameau.tfly
	cmp app/songs/bach-fugue.tfly build/ui-fixture/songs/bach-fugue.tfly
	cmp app/songs/horn-rondo.tfly build/ui-fixture/songs/horn-rondo.tfly
	cmp app/songs/goldberg-1.tfly build/ui-fixture/songs/goldberg-1.tfly
	cmp app/songs/courante.tfly build/ui-fixture/songs/courante.tfly
	for name in $(ZUMBA_SONGS); do cmp app/songs/$$name.tfly build/ui-fixture/songs/$$name.tfly || exit 1; done
	cmp app/songs/winter.tfly build/ui-fixture/songs/winter.tfly
	cmp app/songs/bright-calls.tfly build/ui-fixture/songs/bright-calls.tfly
	cmp app/songs/bach.tfly build/ui-fixture/songs/bach.tfly
	cmp app/songs/bach-wtc.tfly build/ui-fixture/songs/bach-wtc.tfly
	cmp app/songs/tutorial.tfly build/ui-fixture/songs/tutorial.tfly
	cmp app/songs/tutorial2.tfly build/ui-fixture/songs/tutorial2.tfly
	cmp app/songs/tutorial3.tfly build/ui-fixture/songs/tutorial3.tfly
	cmp app/songs/tutorial4.tfly build/ui-fixture/songs/tutorial4.tfly
	cmp app/songs/battle.tfly build/ui-fixture/songs/battle.tfly
	cmp app/songs/machines.tfly build/ui-fixture/songs/machines.tfly
	cmp app/songs/games.tfly build/ui-fixture/songs/games.tfly
	cmp app/songs/nature.tfly build/ui-fixture/songs/nature.tfly
	cmp app/songs/weather.tfly build/ui-fixture/songs/weather.tfly
	cmp app/songs/dna.tfly build/ui-fixture/songs/dna.tfly
	for name in menu hangar patrol battle; do cmp app/songs/game-$$name.tfly build/ui-fixture/songs/game-$$name.tfly || exit 1; done
	python3 tests/screens.py
	$(CC) $(CFLAGS) $(WARN) -Wl,--wrap=SDL_OpenAudioDevice,--wrap=SDL_GetCurrentAudioDriver -o build/audio-test tests/audio.c src/platform/devices.c src/platform/midi_writer.c $(ENGINE) -lSDL2 -lm
	./build/audio-test
	$(CC) $(CFLAGS) $(WARN) -Wl,--wrap=write -o build/midi-device tests/midi_device.c src/platform/devices.c src/platform/midi_writer.c $(ENGINE) -lSDL2 -lm
	./build/midi-device
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui -o build/draw-calls tests/draw_calls.c src/platform/codec_drc.c src/platform/devices.c src/platform/midi_writer.c $(filter-out src/ui/draw.c,$(wildcard src/ui/*.c)) $(ENGINE) -lSDL2 -lm
	SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy TUMBLEFLY_MIDI_GLOB="midiC*D*" ./build/draw-calls
endif

# Keep songs and user samples across rebuilds.
.PHONY: clean
clean:
	$(RM) -r build/gamemusic build/gamemusic-songs
	$(RM) build/compose-weather build/weather-test build/weather-listen build/weather.tfly
	$(RM) build/compose-nature build/nature-test build/nature.tfly
	$(RM) build/compose-games build/games-test build/games.tfly
	$(RM) build/compose-machines build/machines-test build/machines.tfly
	$(RM) build/compose-battle build/battle-test build/battle/song.tfly build/battle/fake-cuts.txt build/battle/out.tfly
	$(RM) build/fuzz build/fuzz.tfly
	$(RM) build/codec-drc-test build/llanos-test build/llanos-budget build/llanos-budget-aarch64 build/llanos-listen build/extras-listen build/llanos.tfly
	$(RM) build/kellner build/kellner-test build/kellner-budget-aarch64 build/kellner.events build/kellner*.tfly
	$(RM) build/vertige build/vertige-test build/vertige-budget-aarch64 build/vertige.events build/vertige*.tfly
	$(RM) build/rameau build/rameau-test build/rameau-budget-aarch64 build/rameau.events build/rameau*.tfly
	$(RM) build/fugue build/fugue-test build/fugue-budget-aarch64 build/fugue-roundtrip.tfly build/bach-fugue.tfly
	$(RM) build/horn-rondo build/horn-rondo-test build/horn-rondo-budget-aarch64 build/horn-rondo.events build/horn-rondo*.tfly
	$(RM) build/goldberg build/goldberg-test build/goldberg-budget-aarch64 build/goldberg.events build/goldberg*.tfly
	$(RM) build/zumba build/zumba-test build/zumba-budget-aarch64 build/zumba.events $(ZUMBA_SONGS:%=build/%.tfly) $(ZUMBA_SONGS:%=build/%-roundtrip.tfly)
	$(RM) build/courante build/courante-test build/courante-budget-aarch64 build/courante.events build/courante*.tfly
	$(RM) build/winter build/winter-test build/winter-budget-aarch64 build/winter.events build/winter*.tfly build/werckmeister.tfly
	$(RM) build/struck-test build/struck-budget build/struck-budget-aarch64 build/struck-listen
	$(RM) build/readme-presets
	$(RM) build/wind-test build/wind-budget build/wind-budget-aarch64 build/wind-listen
	$(RM) build/capacity build/capacity-aarch64 build/capacity*.tfly build/capacity*.wav
	$(RM) build/amp-test build/amp-test-aarch64 build/brick-bench.tar.gz
	$(RM) build/compose-tutorial3 build/tutorial3-test build/compose-tutorial4 build/tutorial4-test build/tutorial4.tfly build/rime.tfly build/tutorial3.tfly build/tutorial3-roundtrip.tfly build/tutorial3-captions.txt
	$(RM) build/bach build/bach*.tfly build/baroque-test.tfly build/baroque
	$(RM) build/kitdemo build/kit-body.tfly build/kit-demo.tfly build/kit-roundtrip.tfly build/metal build/metal-budget build/metal-budget-aarch64 build/metal-listen build/rock-listen
	$(RM) build/vary build/vary-test build/compose-tutorial2 build/tutorial2-test build/low-water.tfly build/tutorial2.tfly build/tutorial2-roundtrip.tfly build/tutorial2-captions.txt build/compose-tutorial build/tutorial-test build/levels build/view-test build/transfer-test build/tumblefly build/auto-sample build/my-sounds build/Tumblefly/tumblefly build/desktop/tumblefly build/pack-test build/tests build/arpeggiator build/midi-out build/midi-device build/harmony build/tuning build/rhythm build/ratchets build/arrangement build/looptest build/looper-test build/sourcetest build/soundtest build/performance build/sticks build/master build/budget build/budget-aarch64 build/record build/ui-test build/draw-calls build/audio-test

# Run after ./build.sh and make ui-test (provides the PortMaster screenshot).
.PHONY: packages
packages:
	shellcheck packaging/run.sh packaging/nextui/launch.sh packaging/portmaster/Tumblefly.sh
	python3 tools/package.py
	python3 tests/packages.py

# Normal tests stay offline and also render the pack when it has been built.
.PHONY: soundpack soundpack-test pack-check build/pack-test
build/pack-test: tests/soundpack.c $(ENGINE) $(HEADERS) Makefile
	mkdir -p build/soundpack-preview
	$(CC) $(CFLAGS) $(WARN) -o $@ tests/soundpack.c $(ENGINE) -lm

pack-check: build/pack-test
	python3 tests/soundpack.py
	./build/pack-test

soundpack: build/pack-test build/levels
	python3 tools/soundpack.py
	./build/pack-test required
	./build/levels --check --require-pack

soundpack-test: soundpack
	python3 tests/soundpack.py --rebuild

.PHONY: tutorial-test
tutorial-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/compose-tutorial tools/tutorial.c $(ENGINE) -lm
	./build/compose-tutorial > build/tutorial.tfly
	cmp app/songs/tutorial.tfly build/tutorial.tfly
	$(CC) $(CFLAGS) $(WARN) -DTUTORIAL_TEST -o build/tutorial-test tests/tutorial.c $(ENGINE) -lm
	./build/tutorial-test

.PHONY: tutorial4-test
tutorial4-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/compose-tutorial4 tools/tutorial4.c $(ENGINE) -lm
	./build/compose-tutorial4 > build/tutorial4.tfly
	cmp app/songs/tutorial4.tfly build/tutorial4.tfly
	$(CC) $(CFLAGS) $(WARN) -DTUTORIAL_TEST -DTUTORIAL_WIDE -DTUTORIAL_PATH='"app/songs/tutorial4.tfly"' -o build/tutorial4-test tests/tutorial.c $(ENGINE) -lm
	./build/tutorial4-test

# The match of the example is invented by a seeded script.
.PHONY: battle-song battle-build battle-test
battle-build:
	mkdir -p build/battle
	$(CC) $(CFLAGS) $(WARN) -o build/compose-battle tools/battle.c $(ENGINE) -lm
	./build/compose-battle
	python3 tools/fake_battle.py build/battle/fake
	python3 tools/battle2tfly.py build/battle/fake --cuts build/battle/fake/cuts.txt --length 60 --into build/battle/song.tfly -o build/battle/out.tfly

battle-song: battle-build
	cp build/battle/out.tfly app/songs/battle.tfly

battle-test: battle-build
	cmp app/songs/battle.tfly build/battle/out.tfly
	python3 tests/battle.py
	$(CC) $(CFLAGS) $(WARN) -Wl,--wrap=generate_note -o build/battle-test tests/battle.c $(ENGINE) -lm
	./build/battle-test app/songs/battle.tfly

.PHONY: machines-song machines-build machines-test
machines-build:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/compose-machines tools/machines.c $(ENGINE) -lm
	./build/compose-machines

machines-song: machines-build
	cp build/machines.tfly app/songs/machines.tfly

machines-test: machines-build
	cmp app/songs/machines.tfly build/machines.tfly
	$(CC) $(CFLAGS) $(WARN) -Wl,--wrap=generate_note -o build/machines-test tests/machines.c $(ENGINE) -lm
	./build/machines-test app/songs/machines.tfly

.PHONY: games-song games-build games-test
games-build:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/compose-games tools/games.c $(ENGINE) -lm
	./build/compose-games

games-song: games-build
	cp build/games.tfly app/songs/games.tfly

games-test: games-build
	cmp app/songs/games.tfly build/games.tfly
	$(CC) $(CFLAGS) $(WARN) -Wl,--wrap=generate_note -o build/games-test tests/games.c $(ENGINE) -lm
	./build/games-test app/songs/games.tfly

.PHONY: nature-song nature-build nature-test
nature-build:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/compose-nature tools/nature.c $(ENGINE) -lm
	./build/compose-nature

nature-song: nature-build
	cp build/nature.tfly app/songs/nature.tfly

nature-test: nature-build
	cmp app/songs/nature.tfly build/nature.tfly
	$(CC) $(CFLAGS) $(WARN) -Wl,--wrap=generate_note -o build/nature-test tests/nature.c $(ENGINE) -lm
	./build/nature-test app/songs/nature.tfly

.PHONY: weather-song weather-build weather-test weather-listen
weather-build:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/compose-weather tools/weather.c $(ENGINE) -lm
	./build/compose-weather

weather-song: weather-build
	cp build/weather.tfly app/songs/weather.tfly

weather-test: weather-build
	cmp app/songs/weather.tfly build/weather.tfly
	$(CC) $(CFLAGS) $(WARN) -Wl,--wrap=generate_note -o build/weather-test tests/weather.c $(ENGINE) -lm
	./build/weather-test app/songs/weather.tfly

# One WAV for every sound: ./build/weather-listen FOLDER. Its cost: --cost.
weather-listen:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/weather-listen tools/weather_listen.c $(ENGINE) -lm

# The songs of the game AllegianceCore, without the parts that were recorded from another instrument.
.PHONY: gamemusic-songs gamemusic-build gamemusic-test
gamemusic-build:
	mkdir -p build/gamemusic-songs
	$(CC) $(CFLAGS) $(WARN) -o build/gamemusic tools/gamemusic.c $(ENGINE) -lm
	./build/gamemusic - build/gamemusic-songs

gamemusic-songs: gamemusic-build
	for name in menu hangar patrol battle; do cp build/gamemusic-songs/$$name.tfly app/songs/game-$$name.tfly || exit 1; done

gamemusic-test: gamemusic-build
	for name in menu hangar patrol battle; do cmp app/songs/game-$$name.tfly build/gamemusic-songs/$$name.tfly || exit 1; done

.PHONY: vary vary-gates
vary: build/vary
build/vary: tools/vary.c $(ENGINE) $(HEADERS) Makefile
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o $@ tools/vary.c $(ENGINE) -lm

vary-gates: tutorial-test
	@set -e; for seed in $$(seq 1 20); do ./build/tutorial-test $$seed; done

.PHONY: vary-test
vary-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/vary-test tests/vary.c $(ENGINE) -lm
	./build/vary-test app/songs/*.tfly tests/fixtures/*.tfly

.PHONY: tutorial2-test
tutorial2-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/compose-tutorial2 tools/tutorial2.c $(ENGINE) -lm
	./build/compose-tutorial2 > build/tutorial2.tfly
	cmp app/songs/tutorial2.tfly build/tutorial2.tfly
	grep '^#tf-caption ' build/tutorial2.tfly > build/tutorial2-captions.txt
	echo '34292a5595fb5f29c025fab32b103ada8bdf250be34c00d0f7449e53363f404d  build/tutorial2-captions.txt' | sha256sum -c -
	$(CC) $(CFLAGS) $(WARN) -DTUTORIAL_TEST -o build/tutorial2-test tests/tutorial2.c $(ENGINE) -lm
	./build/tutorial2-test

.PHONY: tutorial3-test
tutorial3-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/compose-tutorial3 tools/tutorial3.c $(ENGINE) -lm
	./build/compose-tutorial3 > build/tutorial3.tfly
	cmp app/songs/tutorial3.tfly build/tutorial3.tfly
	grep '^#tf-caption ' build/tutorial3.tfly > build/tutorial3-captions.txt
	echo '92672c6af76126c04e76646d1a81e5401f21f0fcaefcebab3ae741d09b04b315  build/tutorial3-captions.txt' | sha256sum -c -
	$(CC) $(CFLAGS) $(WARN) -DTUTORIAL_TEST -o build/tutorial3-test tests/tutorial3.c $(ENGINE) -lm
	./build/tutorial3-test

.PHONY: scope-gates
scope-gates: tutorial-test
	@set -e; for scope in track scene sound phrase; do \
	    for seed in $$(seq 1 10); do ./build/tutorial-test $$seed $$scope; done; done

.PHONY: metal-test
metal-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/kitdemo tools/kitdemo.c $(ENGINE) -lm
	./build/kitdemo > build/kit-demo.tfly
	cmp app/songs/kit-demo.tfly build/kit-demo.tfly
	$(CC) $(CFLAGS) $(WARN) -o build/metal tests/metal.c $(ENGINE) -lm
	./build/metal

.PHONY: metal-listen metal-budget metal-budget-aarch64
metal-listen:
	mkdir -p build/m52a
	$(CC) $(CFLAGS) $(WARN) -o build/metal-listen tools/metal_listen.c $(ENGINE) -lm
	./build/metal-listen >build/m52a/probes.tsv 2>build/m52a/stems.log
	python3 tests/metal_audio.py >build/m52a/check.log
	cp docs/reports/TF-M52a-LISTEN.md build/m52a/LISTEN.md

.PHONY: rock-listen
rock-listen:
	mkdir -p build/m53
	$(CC) $(CFLAGS) $(WARN) -o build/rock-listen tools/metal_listen.c $(ENGINE) -lm
	./build/rock-listen --rock >build/m53/probes.tsv 2>build/m53/stems.log
	cp docs/reports/TF-M53-LISTEN.md build/m53/LISTEN.md
	cd build/m53 && sha256sum *.wav >waves.sha256

metal-budget:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/metal-budget tests/metal_budget.c $(ENGINE) -lm
	./build/metal-budget

metal-budget-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -mcpu=cortex-a53 -o build/metal-budget-aarch64 tests/metal_budget.c $(ENGINE) -lm

.PHONY: baroque-test baroque-listen
baroque-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/bach tools/bach.c $(ENGINE) -lm
	./build/bach
	cmp app/songs/bach.tfly build/bach.tfly
	cmp app/songs/bach-wtc.tfly build/bach-wtc.tfly
	$(CC) $(CFLAGS) $(WARN) -o build/baroque tests/baroque.c $(ENGINE) -lm
	./build/baroque

baroque-listen: baroque-test
	mkdir -p build/m54
	cp docs/reports/TF-M54-LISTEN.md build/m54/LISTEN.md
	./build/baroque listen
	$(RM) build/m54/bach.wav build/m54/bach-T1.wav build/m54/bach-wtc.wav build/m54/bach-wtc-T1.wav build/m54/bach-wtc-T2.wav
	build/desktop/tumblefly --render app/songs/bach.tfly build/m54/bach.wav --stems
	build/desktop/tumblefly --render app/songs/bach-wtc.tfly build/m54/bach-wtc.wav --stems

# Unpack and run all probes from brick-bench/ on a writable volume.
.PHONY: brick-bench-pack
brick-bench-pack: llanos-budget-aarch64 capacity-aarch64 budget-aarch64 metal-budget-aarch64 bow-budget-aarch64 wind-budget-aarch64 struck-budget-aarch64 winter-budget-aarch64 kellner-budget-aarch64 vertige-budget-aarch64 rameau-budget-aarch64 fugue-budget-aarch64 horn-rondo-budget-aarch64 goldberg-budget-aarch64 courante-budget-aarch64 zumba-budget-aarch64
	mkdir -p build/record-fixture
	tar -czf build/brick-bench.tar.gz --no-recursion --transform='s,^,brick-bench/,' \
	    build/record-fixture build/m67a/corrido.tfly build/m67c/extras.tfly tests/fixtures/*.tfly app/samples/0[01].wav \
	    app/songs/kit-demo.tfly app/songs/tutorial*.tfly app/songs/winter.tfly app/songs/kellner.tfly app/songs/le-vertigo.tfly app/songs/rameau.tfly app/songs/bach-fugue.tfly app/songs/horn-rondo.tfly app/songs/goldberg-1.tfly app/songs/courante.tfly app/songs/zumba.tfly -C build llanos-budget-aarch64 capacity-aarch64 budget-aarch64 metal-budget-aarch64 bow-budget-aarch64 wind-budget-aarch64 struck-budget-aarch64 winter-budget-aarch64 kellner-budget-aarch64 vertige-budget-aarch64 rameau-budget-aarch64 fugue-budget-aarch64 horn-rondo-budget-aarch64 goldberg-budget-aarch64 courante-budget-aarch64 zumba-budget-aarch64

.PHONY: amp-test
amp-test:
	mkdir -p build/m55
	$(CC) $(CFLAGS) $(WARN) -Wl,--wrap=amp_tracks -o build/amp-test tests/amp.c $(ENGINE) -lm
	./build/amp-test

# Run with QEMU=/path/to/qemu-aarch64 if user-mode QEMU is outside PATH.
QEMU ?= qemu-aarch64
.PHONY: amp-cross
amp-cross: amp-test
	./build/amp-test build/m55/desktop.f32
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -mcpu=cortex-a53 -static -Wl,--wrap=amp_tracks -o build/amp-test-aarch64 tests/amp.c $(ENGINE) -lm
	mkdir -p build/m55/arm/build/m55
	cd build/m55/arm && $(if $(findstring /,$(QEMU)),$(abspath $(QEMU)),$(QEMU)) -cpu cortex-a53 ../../amp-test-aarch64 ../arm.f32
	python3 tests/amp_cross.py

.PHONY: bow-test bow-budget bow-budget-aarch64 bow-listen
bow-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/bow-test tests/bow.c $(ENGINE) -lm
	./build/bow-test

bow-budget:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/bow-budget tests/bow_budget.c $(ENGINE) -lm
	./build/bow-budget

bow-budget-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -mcpu=cortex-a53 -o build/bow-budget-aarch64 tests/bow_budget.c $(ENGINE) -lm

bow-listen:
	mkdir -p build/m56a
	$(CC) $(CFLAGS) $(WARN) -o build/bow-listen tools/bow_listen.c $(ENGINE) -lm
	./build/bow-listen >build/m56a/probes.tsv
	cp docs/reports/TF-M56a-LISTEN.md build/m56a/LISTEN.md
	cp CREDITS build/m56a/
	cd build/m56a && sha256sum *.wav >waves.sha256 && tar czf listen.tar.gz *.wav solo-line.tfly section-line.tfly winter-I-1-8.tfly rain-II.tfly group-B.tfly LISTEN.md CREDITS probes.tsv waves.sha256

.PHONY: capacity-test capacity-aarch64
capacity-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/capacity tests/capacity.c $(ENGINE) -lm
	./build/capacity
	cmp build/capacity.tfly build/capacity-copy.tfly

capacity-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -mcpu=cortex-a53 -o build/capacity-aarch64 tests/capacity.c $(ENGINE) -lm

.PHONY: wind-test wind-budget wind-budget-aarch64 wind-listen
wind-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/wind-test tests/wind.c $(ENGINE) -lm
	./build/wind-test
	(echo '# SPDX-License-Identifier: GPL-3.0-or-later'; cat build/bright-calls.tfly) | cmp app/songs/bright-calls.tfly -

wind-budget:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/wind-budget tests/wind_budget.c $(ENGINE) -lm
	./build/wind-budget

wind-budget-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -mcpu=cortex-a53 -o build/wind-budget-aarch64 tests/wind_budget.c $(ENGINE) -lm

wind-listen:
	mkdir -p build/m56b
	$(CC) $(CFLAGS) $(WARN) -o build/wind-listen tools/wind_listen.c $(ENGINE) -lm
	./build/wind-listen >build/m56b/probes.tsv
	cp docs/reports/TF-M56b-LISTEN.md build/m56b/LISTEN.md
	cp CREDITS build/m56b/
	cd build/m56b && sha256sum *.wav *.tfly >takes.sha256 && tar czf listen.tar.gz *.wav *.tfly LISTEN.md CREDITS probes.tsv takes.sha256

.PHONY: struck-test struck-budget struck-budget-aarch64 struck-listen
struck-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/struck-test tests/struck.c $(ENGINE) -lm
	./build/struck-test

struck-budget:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/struck-budget tests/struck_budget.c $(ENGINE) -lm
	./build/struck-budget

struck-budget-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -mcpu=cortex-a53 -o build/struck-budget-aarch64 tests/struck_budget.c $(ENGINE) -lm

struck-listen:
	mkdir -p build/m56c
	$(CC) $(CFLAGS) $(WARN) -o build/struck-listen tools/struck_listen.c $(ENGINE) -lm
	./build/struck-listen >build/m56c/probes.tsv
	cp docs/reports/TF-M56c-LISTEN.md build/m56c/LISTEN.md
	cp CREDITS build/m56c/
	cd build/m56c && sha256sum *.wav *.tfly >takes.sha256 && tar czf listen.tar.gz *.wav *.tfly LISTEN.md CREDITS probes.tsv takes.sha256

.PHONY: winter-test winter-listen winter-budget-aarch64
winter-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/winter tools/winter.c $(ENGINE) -lm
	./build/winter
	(echo '# SPDX-License-Identifier: GPL-3.0-or-later'; cat build/winter.tfly) | cmp app/songs/winter.tfly -
	$(CC) $(CFLAGS) $(WARN) -o build/winter-test tests/winter.c $(ENGINE) -lm
	./build/winter-test
	cmp build/winter.tfly build/winter-roundtrip.tfly

winter-listen: winter-test
	sh tools/winter_listen.sh

winter-budget-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -DWINTER_BENCH -mcpu=cortex-a53 -o build/winter-budget-aarch64 tests/winter.c $(ENGINE) -lm

.PHONY: kellner-test kellner-listen kellner-budget-aarch64
kellner-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/kellner tools/kellner.c $(ENGINE) -lm
	./build/kellner
	(echo '# SPDX-License-Identifier: GPL-3.0-or-later'; cat build/kellner.tfly) | cmp app/songs/kellner.tfly -
	$(CC) $(CFLAGS) $(WARN) -o build/kellner-test tests/kellner.c $(ENGINE) -lm
	./build/kellner-test
	cmp build/kellner.tfly build/kellner-roundtrip.tfly

kellner-listen: kellner-test
	sh tools/kellner_listen.sh

kellner-budget-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -DKELLNER_BENCH -mcpu=cortex-a53 -o build/kellner-budget-aarch64 tests/kellner.c $(ENGINE) -lm

.PHONY: vertige-test vertige-listen vertige-budget-aarch64
vertige-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/vertige tools/vertige.c $(ENGINE) -lm
	./build/vertige
	(echo '# SPDX-License-Identifier: GPL-3.0-or-later'; cat build/vertige.tfly) | cmp app/songs/le-vertigo.tfly -
	$(CC) $(CFLAGS) $(WARN) -o build/vertige-test tests/vertige.c $(ENGINE) -lm
	./build/vertige-test
	cmp build/vertige.tfly build/vertige-roundtrip.tfly

vertige-listen: vertige-test
	sh tools/vertige_listen.sh

vertige-budget-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -DVERTIGE_BENCH -mcpu=cortex-a53 -o build/vertige-budget-aarch64 tests/vertige.c $(ENGINE) -lm

.PHONY: rameau-test rameau-listen rameau-budget-aarch64
rameau-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/rameau tools/rameau.c $(ENGINE) -lm
	./build/rameau
	(echo '# SPDX-License-Identifier: GPL-3.0-or-later'; cat build/rameau.tfly) | cmp app/songs/rameau.tfly -
	$(CC) $(CFLAGS) $(WARN) -o build/rameau-test tests/rameau.c $(ENGINE) -lm
	./build/rameau-test
	cmp build/rameau.tfly build/rameau-roundtrip.tfly

rameau-listen: rameau-test
	sh tools/rameau_listen.sh

rameau-budget-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -DRAMEAU_BENCH -mcpu=cortex-a53 -o build/rameau-budget-aarch64 tests/rameau.c $(ENGINE) -lm

.PHONY: fugue-test fugue-listen fugue-budget-aarch64
fugue-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/fugue tools/fugue.c $(ENGINE) -lm
	./build/fugue
	(echo '# SPDX-License-Identifier: GPL-3.0-or-later'; cat build/bach-fugue.tfly) | cmp app/songs/bach-fugue.tfly -
	$(CC) $(CFLAGS) $(WARN) -o build/fugue-test tests/fugue.c $(ENGINE) -lm
	./build/fugue-test
	cmp build/bach-fugue.tfly build/fugue-roundtrip.tfly

fugue-listen: fugue-test
	sh tools/fugue_listen.sh

fugue-budget-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -DFUGUE_BENCH -mcpu=cortex-a53 -o build/fugue-budget-aarch64 tests/fugue.c $(ENGINE) -lm

.PHONY: horn-rondo-test horn-rondo-listen horn-rondo-budget-aarch64
horn-rondo-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/horn-rondo tools/horn_rondo.c $(ENGINE) -lm
	./build/horn-rondo
	(echo '# SPDX-License-Identifier: GPL-3.0-or-later'; cat build/horn-rondo.tfly) | cmp app/songs/horn-rondo.tfly -
	$(CC) $(CFLAGS) $(WARN) -o build/horn-rondo-test tests/horn_rondo.c $(ENGINE) -lm
	./build/horn-rondo-test
	cmp build/horn-rondo.tfly build/horn-rondo-roundtrip.tfly

horn-rondo-listen: horn-rondo-test
	sh tools/horn_rondo_listen.sh

horn-rondo-budget-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -DRONDO_BENCH -mcpu=cortex-a53 -o build/horn-rondo-budget-aarch64 tests/horn_rondo.c $(ENGINE) -lm

.PHONY: goldberg-test goldberg-listen goldberg-budget-aarch64
goldberg-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/goldberg tools/goldberg.c $(ENGINE) -lm
	./build/goldberg
	(echo '# SPDX-License-Identifier: GPL-3.0-or-later'; cat build/goldberg-1.tfly) | cmp app/songs/goldberg-1.tfly -
	$(CC) $(CFLAGS) $(WARN) -o build/goldberg-test tests/goldberg.c $(ENGINE) -lm
	./build/goldberg-test
	cmp build/goldberg-1.tfly build/goldberg-roundtrip.tfly

goldberg-listen: goldberg-test
	sh tools/goldberg_listen.sh

goldberg-budget-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -DGOLDBERG_BENCH -mcpu=cortex-a53 -o build/goldberg-budget-aarch64 tests/goldberg.c $(ENGINE) -lm

.PHONY: courante-test courante-listen courante-budget-aarch64
courante-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/courante tools/courante.c $(ENGINE) -lm
	./build/courante
	(echo '# SPDX-License-Identifier: GPL-3.0-or-later'; cat build/courante.tfly) | cmp app/songs/courante.tfly -
	$(CC) $(CFLAGS) $(WARN) -o build/courante-test tests/courante.c $(ENGINE) -lm
	./build/courante-test
	cmp build/courante.tfly build/courante-roundtrip.tfly

courante-listen: courante-test
	sh tools/courante_listen.sh

courante-budget-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -DCOURANTE_BENCH -mcpu=cortex-a53 -o build/courante-budget-aarch64 tests/courante.c $(ENGINE) -lm

.PHONY: llanos-test
llanos-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/llanos-test tests/llanos.c $(ENGINE) -lm
	./build/llanos-test

.PHONY: llanos-listen
llanos-listen:
	mkdir -p build/m67a
	$(CC) $(CFLAGS) $(WARN) -Wl,--wrap=sound_frame -o build/llanos-listen tools/llanos_listen.c $(ENGINE) -lm
	./build/llanos-listen >build/m67a/probes.tsv
	sed 's|](../../build/m67a/|](|g' docs/reports/TF-M67a-LISTEN.md >build/m67a/LISTEN.md
	cd build/m67a && sha256sum *.wav *.tfly >takes.sha256 && tar czf listen.tar.gz *.wav *.tfly LISTEN.md probes.tsv takes.sha256

.PHONY: llanos-budget llanos-budget-aarch64
llanos-budget: llanos-listen extras-listen
	$(CC) $(CFLAGS) $(WARN) -o build/llanos-budget tests/llanos_budget.c $(ENGINE) -lm
	./build/llanos-budget

llanos-budget-aarch64: llanos-listen extras-listen
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -mcpu=cortex-a53 -o build/llanos-budget-aarch64 tests/llanos_budget.c $(ENGINE) -lm

.PHONY: extras-listen
extras-listen:
	mkdir -p build/m67c
	$(CC) $(CFLAGS) $(WARN) -o build/extras-listen tools/llanos_extras.c $(ENGINE) -lm
	./build/extras-listen >build/m67c/probes.tsv
	sed 's|](../../build/m67c/|](|g' docs/reports/TF-M67c-LISTEN.md >build/m67c/LISTEN.md
	cd build/m67c && sha256sum *.wav *.tfly >takes.sha256 && tar czf listen.tar.gz *.wav *.tfly LISTEN.md probes.tsv takes.sha256

.PHONY: zumba-test zumba-listen zumba-budget-aarch64
zumba-test:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/zumba tools/zumba.c $(ENGINE) -lm
	./build/zumba
	$(CC) $(CFLAGS) $(WARN) -o build/zumba-test tests/zumba.c $(ENGINE) -lm
	./build/zumba-test
	set -e; for name in $(ZUMBA_SONGS); do \
	    (echo '# SPDX-License-Identifier: GPL-3.0-or-later'; cat build/$$name.tfly) | cmp app/songs/$$name.tfly -; \
	    cmp build/$$name.tfly build/$$name-roundtrip.tfly; \
	done

zumba-listen: zumba-test
	sh tools/zumba_listen.sh

zumba-budget-aarch64:
	mkdir -p build
	docker run --rm -u "$$(id -u):$$(id -g)" -v "$(CURDIR):/src" tumblefly-toolchain \
	    aarch64-linux-gnu-gcc $(CFLAGS) $(WARN) -DZUMBA_BENCH -mcpu=cortex-a53 -o build/zumba-budget-aarch64 tests/zumba.c $(ENGINE) -lm

# Run after ./build.sh desktop.
.PHONY: usb-cli-test
usb-cli-test:
	python3 tests/usb_cli.py

.PHONY: dna-build dna-song dna-listen dna-test
dna-build:
	mkdir -p build
	$(CC) $(CFLAGS) $(WARN) -o build/compose-dna tools/dna_song.c $(ENGINE) -lm
	./build/compose-dna
	sed -i '1i# SPDX-License-Identifier: GPL-3.0-or-later' build/dna.tfly

dna-song: dna-build
	cp build/dna.tfly app/songs/dna.tfly

dna-test: dna-build
	cmp app/songs/dna.tfly build/dna.tfly
	$(CC) $(CFLAGS) $(WARN) -o build/dna-test tests/dna.c $(ENGINE) -lm
	./build/dna-test

dna-listen: dna-build
	mkdir -p listen
	$(CC) $(CFLAGS) $(WARN) -Wl,--wrap=generate_note -o build/dna-listen tools/dna_listen.c $(ENGINE) -lm
	./build/dna-listen
