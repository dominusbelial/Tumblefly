// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/platform/devices.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The real ALSA config parser reads this private file. No audio driver starts.
static int opens;
static const char *driver="alsa", *expected;
const char *__wrap_SDL_GetCurrentAudioDriver(void) { return driver; }

SDL_AudioDeviceID __wrap_SDL_OpenAudioDevice(const char *name, int capture, const SDL_AudioSpec *want,
                                             SDL_AudioSpec *have, int changes) {
    (void)capture; (void)want; (void)have; (void)changes;
    assert(!name);
    opens++;
    if (opens==1) {
        SDL_SetError("first open failed");
        return 0;
    }
    assert(expected && getenv("AUDIODEV") && !strcmp(getenv("AUDIODEV"),expected));
    return 42;
}

static void attempt(int capture, const char *pcm) {
    expected=pcm;
    opens=0;
    assert(open_default_audio(capture,NULL,NULL)==(pcm ? 42u : 0u));
    assert(opens==(pcm ? 2 : 1));
    if (!pcm) assert(!strcmp(SDL_GetError(),"first open failed"));
}

int main(void) {
    assert(!setenv("ALSA_CONFIG_PATH","build/alsa-test.conf",1));
    unsetenv("AUDIODEV");
    FILE *f=fopen("build/alsa-test.conf","w");
    assert(f);
    fputs("pcm.Playback { type null }\n",f);
    assert(!fclose(f));
    attempt(1,NULL);
    attempt(0,"Playback");
    assert(!getenv("AUDIODEV"));
    driver="dummy";
    attempt(0,NULL);
    driver="alsa";
    assert(!setenv("AUDIODEV","mine",1));
    attempt(0,NULL);
    assert(!strcmp(getenv("AUDIODEV"),"mine"));
    SDL_Quit();
    puts("ALSA named PCM present/absent, NULL default, driver and user override passed");
}
