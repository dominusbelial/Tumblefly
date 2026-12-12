# BrickSynth (working title)

A synthesizer and music tracker for Linux handhelds, starting with the TrimUI Brick Pro.
Written in C with SDL2. The final name is still to be chosen.

Status: hello-synth prototype (one voice, five waveforms, ADSR, played from the face buttons).

## Build (TrimUI Brick Pro, aarch64)

Requires Docker.

    docker build -t bricksynth-toolchain docker/
    ./build.sh

The app folder is staged in `build/BrickSynth/`. Copy it to `Apps/` on the device's SD card.

## License

GPL-3.0-or-later; see `LICENSE`. The bundled DejaVu Sans Mono font has its own free license,
see `app/fonts/DejaVu-LICENSE.txt`.
