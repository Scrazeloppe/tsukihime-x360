/* SPDX-License-Identifier: GPL-2.0-or-later  (part of the ONScripter-EN Xbox 360 port) */
#ifndef XENON_PLATFORM_H
#define XENON_PLATFORM_H

#ifdef XENON
#include <stdio.h>
#include <SDL_timer.h>
/* Startup checkpoint: printed to screen and log with milliseconds since boot. */
#define XCHK(msg) printf("XENON [%6u ms] %s\n", (unsigned)SDL_GetTicks(), (msg))
#else
#define XCHK(msg) ((void)0)
#endif

#ifdef XENON
/* Initialise console hardware and storage, locate the game folder and
 * redirect stdout/stderr to <game>/ons-log.txt. Never returns if no game
 * folder is found. */
void xenon_platform_init();

/* Game folder with trailing slash, e.g. "uda0:/tsukihime/". */
const char *xenon_game_dir();

#ifdef XSDK
/* Writable folder for saves, with trailing slash; "" if none was found. */
const char *xenon_save_dir();
#endif

/* Show (or stop showing) log output on screen. It is always written to the log file. */
void xenon_console_echo(bool on);

/* Show a message on screen and halt (never returns). */
void xenon_fatal(const char *msg);
#endif

#endif
