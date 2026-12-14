/* SPDX-License-Identifier: GPL-2.0-or-later  (part of the ONScripter-EN Xbox 360 port) */
/* smpeg.h - stand-in for the SMPEG library on Xbox 360.
 *
 * ONScripter-EN uses SMPEG for MP3 music and MPEG movies. Neither is needed
 * for Tsukihime (its music is OGG), so instead of porting SMPEG every call
 * here fails cleanly: SMPEG_new_rwops returns NULL and SMPEG_error reports
 * "not supported". ONScripter already treats that as "file can't be played".
 * Types and signatures match the real smpeg.h.
 */
#ifndef XENON_SMPEG_STUB_H
#define XENON_SMPEG_STUB_H

#include <SDL.h>

typedef struct _SMPEG SMPEG;

typedef struct _SMPEG_Info {
    int has_audio;
    int has_video;
    int width;
    int height;
    int current_frame;
    double current_fps;
    char audio_string[80];
    int  audio_current_frame;
    Uint32 current_offset;
    Uint32 total_size;
    double current_time;
    double total_time;
} SMPEG_Info;

typedef enum {
    SMPEG_ERROR = -1,
    SMPEG_STOPPED,
    SMPEG_PLAYING
} SMPEGstatus;

typedef void (*SMPEG_DisplayCallback)(SDL_Surface* dst, int x, int y,
                                      unsigned int w, unsigned int h);

static inline SMPEG *SMPEG_new_rwops(SDL_RWops *src, SMPEG_Info *info, int)
{
    if (src) SDL_RWclose(src);
    if (info) SDL_memset(info, 0, sizeof(*info));
    return NULL;
}
static inline char *SMPEG_error(SMPEG *) { return (char *)"MP3/MPEG playback is not supported on Xbox 360"; }
static inline void SMPEG_getinfo(SMPEG *, SMPEG_Info *info) { if (info) SDL_memset(info, 0, sizeof(*info)); }
static inline void SMPEG_enableaudio(SMPEG *, int) {}
static inline void SMPEG_enablevideo(SMPEG *, int) {}
static inline void SMPEG_delete(SMPEG *) {}
static inline SMPEGstatus SMPEG_status(SMPEG *) { return SMPEG_ERROR; }
static inline void SMPEG_setvolume(SMPEG *, int) {}
static inline void SMPEG_setdisplay(SMPEG *, SDL_Surface *, SDL_mutex *, SMPEG_DisplayCallback) {}
static inline void SMPEG_loop(SMPEG *, int) {}
static inline void SMPEG_scaleXY(SMPEG *, int, int) {}
static inline void SMPEG_move(SMPEG *, int, int) {}
static inline void SMPEG_play(SMPEG *) {}
static inline void SMPEG_pause(SMPEG *) {}
static inline void SMPEG_stop(SMPEG *) {}
static inline int  SMPEG_playAudio(SMPEG *, Uint8 *, int) { return 0; }
static inline int  SMPEG_wantedSpec(SMPEG *, SDL_AudioSpec *) { return 0; }
static inline void SMPEG_actualSpec(SMPEG *, SDL_AudioSpec *) {}

#endif
