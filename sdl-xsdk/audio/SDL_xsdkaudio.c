/* SPDX-License-Identifier: LGPL-2.1-or-later  (SDL 1.2 drivers for xsdk) */
/* SDL 1.2 audio driver for xsdk.
   The hardware format is fixed: 48 kHz, 16-bit big-endian stereo, 256 samples per callback, which is
   exactly one xsdk audio frame (256 samples x 6 channels of floats). SDL's own audio thread does the
   waiting and calls the program's callback with the mixer lock held; this driver only converts each
   buffer to floats and queues it. */
#include <string.h>

#include "SDL.h"
#include "SDL_audio.h"
#include "../SDL_audio_c.h"
#include "../SDL_audiomem.h"
#include "../SDL_sysaudio.h"

#include "xsdk/audio.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"

#define _THIS SDL_AudioDevice *this

struct SDL_PrivateAudioData {
    Uint8 *mixbuf;
    Uint32 mixlen;
    float *frame;     /* the xsdk frame being filled, NULL if none came free */
    int open;
    unsigned timeouts;
};

/* debug counters, as the LibXenon build's watchdog reads them */
volatile int xenon_audio_stage = 0;
volatile unsigned int xenon_audio_loops = 0;

static int Available(void) { return 1; }

static void WaitAudio(_THIS)
{
    struct SDL_PrivateAudioData *h = this->hidden;
    xenon_audio_stage = 1;
    h->frame = NULL;
    NTSTATUS st = xsdk_audio_next_frame(1000, &h->frame);
    if (!NT_SUCCESS(st)) {
        h->frame = NULL;
        if (h->timeouts++ < 5) xsdk_log_write("SDL xsdk audio: xsdk_audio_next_frame failed 0x%08X", (unsigned)st);
    }
    xenon_audio_stage = 2;
}

static Uint8 *GetAudioBuf(_THIS) { return this->hidden->mixbuf; }

static void PlayAudio(_THIS)
{
    struct SDL_PrivateAudioData *h = this->hidden;
    xenon_audio_stage = 3;
    if (h->frame) {
        const Sint16 *s = (const Sint16 *)h->mixbuf;
        float *left = h->frame + XSDK_AUDIO_FRONT_LEFT * XSDK_AUDIO_FRAME_SAMPLES;
        float *right = h->frame + XSDK_AUDIO_FRONT_RIGHT * XSDK_AUDIO_FRAME_SAMPLES;
        memset(h->frame, 0, XSDK_AUDIO_FRAME_FLOATS * sizeof(float));
        const float k = 1.0f / 32768.0f;
        if (this->spec.channels == 2) {
            for (int i = 0; i < XSDK_AUDIO_FRAME_SAMPLES; i++) { left[i] = s[2 * i] * k; right[i] = s[2 * i + 1] * k; }
        } else {
            for (int i = 0; i < XSDK_AUDIO_FRAME_SAMPLES; i++) left[i] = right[i] = s[i] * k;
        }
        xsdk_audio_queue_frame();
        h->frame = NULL;
    }
    xenon_audio_loops++;
    xenon_audio_stage = 4;
}

static int OpenAudio(_THIS, SDL_AudioSpec *spec)
{
    struct SDL_PrivateAudioData *h = this->hidden;
    spec->freq = XSDK_AUDIO_RATE_HZ;
    spec->format = AUDIO_S16MSB;
    if (spec->channels != 1) spec->channels = 2;
    spec->samples = XSDK_AUDIO_FRAME_SAMPLES;
    SDL_CalculateAudioSpec(spec);
    h->mixlen = spec->size;
    h->mixbuf = (Uint8 *)SDL_AllocAudioMem(h->mixlen);
    if (!h->mixbuf) { SDL_OutOfMemory(); return -1; }
    memset(h->mixbuf, spec->silence, h->mixlen);
    NTSTATUS st = xsdk_audio_open(0);
    if (!NT_SUCCESS(st)) { SDL_SetError("xsdk_audio_open failed: 0x%08X", (unsigned)st); return -1; }
    h->open = 1;
    xsdk_log_write("SDL xsdk audio: %d Hz, %d channels, %d samples per buffer", spec->freq, spec->channels, spec->samples);
    return 0;   /* 0: SDL starts its own audio thread */
}

static void CloseAudio(_THIS)
{
    struct SDL_PrivateAudioData *h = this->hidden;
    if (h->open) { xsdk_audio_close(); h->open = 0; }
    if (h->mixbuf) { SDL_FreeAudioMem(h->mixbuf); h->mixbuf = NULL; }
}

static void DeleteDevice(SDL_AudioDevice *device)
{
    SDL_free(device->hidden);
    SDL_free(device);
}

static SDL_AudioDevice *CreateDevice(int devindex)
{
    (void)devindex;
    SDL_AudioDevice *device = (SDL_AudioDevice *)SDL_calloc(1, sizeof(SDL_AudioDevice));
    if (!device || !(device->hidden = (struct SDL_PrivateAudioData *)SDL_calloc(1, sizeof(struct SDL_PrivateAudioData)))) {
        SDL_OutOfMemory();
        SDL_free(device);
        return NULL;
    }
    device->OpenAudio = OpenAudio;
    device->WaitAudio = WaitAudio;
    device->PlayAudio = PlayAudio;
    device->GetAudioBuf = GetAudioBuf;
    device->CloseAudio = CloseAudio;
    device->free = DeleteDevice;
    return device;
}

AudioBootStrap XENONAudio_bootstrap = { "xsdk", "Xbox 360 audio through xsdk", Available, CreateDevice };
