/* SPDX-License-Identifier: LGPL-2.1-or-later  (SDL 1.2 drivers for xsdk) */
/* SDL 1.2 events for xsdk: there's no keyboard or mouse; controllers are read by the joystick driver,
   which SDL_PumpEvents updates itself. The weak hook lets the program do its own per-frame work
   (network log, watchdogs), as the LibXenon build's xenon_pump_hook does.
   Clicking the right stick toggles smooth / sharp scaling (the game doesn't use that button). */
#include "SDL.h"
#include "../SDL_sysvideo.h"
#include "xsdk/kernel.h"

void xenon_pump_hook(void) __attribute__((weak));
void xsdk_video_toggle_smooth(SDL_VideoDevice *this);
void xsdk_video_keep_alive(SDL_VideoDevice *this);

void xsdk_pump_events(SDL_VideoDevice *this)
{
    static int was_down = 0;
    INPUT_STATE in;
    SDL_memset(&in, 0, sizeof in);
    if (XamInputGetState(0, 0, &in) == ERROR_SUCCESS) {
        int down = (in.gamepad.buttons & INPUT_GAMEPAD_RIGHT_THUMB) != 0;
        if (down && !was_down) xsdk_video_toggle_smooth(this);
        was_down = down;
    }
    xsdk_video_keep_alive(this);
    if (xenon_pump_hook) xenon_pump_hook();
}
