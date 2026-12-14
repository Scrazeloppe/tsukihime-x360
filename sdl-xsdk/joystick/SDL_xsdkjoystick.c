/* SPDX-License-Identifier: LGPL-2.1-or-later  (SDL 1.2 drivers for xsdk) */
/* SDL 1.2 joystick driver for xsdk: up to 4 Xbox 360 controllers through XamInputGetState.
   Button, hat and axis numbers match libSDLXenon's driver, so programs keep their mappings:
   0 A, 1 B, 2 X, 3 Y, 4 LB, 5 RB, 6 left stick click, 7 right stick click, 8 Start, 9 Back,
   10 LT, 11 RT (pressed past 200); hat 0 = d-pad; axes 0/1 left stick, 2/3 right stick (y up = negative). */
#include "SDL.h"
#include "SDL_joystick.h"
#include "../SDL_sysjoystick.h"
#include "../SDL_joystick_c.h"

#include "xsdk/kernel.h"

#define MAX_PADS 4
#define DEAD_ZONE 14000

struct joystick_hwdata { int unused; };

int SDL_SYS_JoystickInit(void)
{
    SDL_numjoysticks = MAX_PADS;
    return SDL_numjoysticks;
}

const char *SDL_SYS_JoystickName(int index)
{
    static char name[32];
    SDL_snprintf(name, sizeof name, "Xbox 360 controller %d", index + 1);
    return name;
}

int SDL_SYS_JoystickOpen(SDL_Joystick *joystick)
{
    joystick->hwdata = (struct joystick_hwdata *)SDL_calloc(1, sizeof(struct joystick_hwdata));
    if (!joystick->hwdata) { SDL_OutOfMemory(); return -1; }
    joystick->nbuttons = 12;
    joystick->naxes = 4;
    joystick->nhats = 1;
    joystick->nballs = 0;
    return 0;
}

static void button(SDL_Joystick *j, int n, int down)
{
    if (!j->buttons[n] != !down) SDL_PrivateJoystickButton(j, (Uint8)n, down ? SDL_PRESSED : SDL_RELEASED);
}

static void axis(SDL_Joystick *j, int n, int value, int invert)
{
    if (value > -DEAD_ZONE && value < DEAD_ZONE) value = 0;
    if (invert) value = value == -32768 ? 32767 : -value;
    if (j->axes[n] != (Sint16)value) SDL_PrivateJoystickAxis(j, (Uint8)n, (Sint16)value);
}

void SDL_SYS_JoystickUpdate(SDL_Joystick *joystick)
{
    INPUT_STATE in;
    SDL_memset(&in, 0, sizeof in);
    if (XamInputGetState(joystick->index, 0, &in) != ERROR_SUCCESS) SDL_memset(&in, 0, sizeof in);
    const INPUT_GAMEPAD *p = &in.gamepad;
    const unsigned b = p->buttons;
    button(joystick, 0, b & INPUT_GAMEPAD_A);
    button(joystick, 1, b & INPUT_GAMEPAD_B);
    button(joystick, 2, b & INPUT_GAMEPAD_X);
    button(joystick, 3, b & INPUT_GAMEPAD_Y);
    button(joystick, 4, b & INPUT_GAMEPAD_LEFT_SHOULDER);
    button(joystick, 5, b & INPUT_GAMEPAD_RIGHT_SHOULDER);
    button(joystick, 6, b & INPUT_GAMEPAD_LEFT_THUMB);
    button(joystick, 7, b & INPUT_GAMEPAD_RIGHT_THUMB);
    button(joystick, 8, b & INPUT_GAMEPAD_START);
    button(joystick, 9, b & INPUT_GAMEPAD_BACK);
    button(joystick, 10, p->left_trigger > 200);
    button(joystick, 11, p->right_trigger > 200);

    Uint8 hat = SDL_HAT_CENTERED;
    if (b & INPUT_GAMEPAD_DPAD_UP) hat |= SDL_HAT_UP;
    if (b & INPUT_GAMEPAD_DPAD_DOWN) hat |= SDL_HAT_DOWN;
    if (b & INPUT_GAMEPAD_DPAD_LEFT) hat |= SDL_HAT_LEFT;
    if (b & INPUT_GAMEPAD_DPAD_RIGHT) hat |= SDL_HAT_RIGHT;
    if (joystick->hats[0] != hat) SDL_PrivateJoystickHat(joystick, 0, hat);

    axis(joystick, 0, p->thumb_lx, 0);
    axis(joystick, 1, p->thumb_ly, 1);
    axis(joystick, 2, p->thumb_rx, 0);
    axis(joystick, 3, p->thumb_ry, 1);
}

void SDL_SYS_JoystickClose(SDL_Joystick *joystick)
{
    SDL_free(joystick->hwdata);
    joystick->hwdata = NULL;
}

void SDL_SYS_JoystickQuit(void) {}
