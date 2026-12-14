/* SPDX-License-Identifier: LGPL-2.1-or-later  (SDL 1.2 drivers for xsdk) */
/* SDL 1.2 configuration for Xbox 360 titles built with xsdk (https://github.com/xenosworks/xsdk).
   Installed as SDL_config.h. The drivers keep libSDLXenon's names (XENON_bootstrap etc.) so SDL's
   driver tables need no changes; their code is in src/video/xsdk, src/audio/xsdk, src/joystick/xsdk. */
#ifndef _SDL_config_h
#define _SDL_config_h

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#define SDL_BYTEORDER SDL_BIG_ENDIAN
#define SDL_HAS_64BIT_TYPE 1

/* drivers */
#define SDL_VIDEO_DRIVER_XENON 1
#define SDL_AUDIO_DRIVER_XENON 1
#define SDL_JOYSTICK_XSDK 1
#define SDL_CDROM_DUMMY 1
#define SDL_LOADSO_DISABLED 1
#define SDL_THREAD_PTHREAD 1
#define SDL_THREAD_PTHREAD_RECURSIVE_MUTEX 1
#define SDL_TIMER_UNIX 1

/* C library */
#define STDC_HEADERS 1
#define HAVE_STDIO_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STDARG_H 1
#define HAVE_STRING_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_STDINT_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_CTYPE_H 1
#define HAVE_MATH_H 1
#define HAVE_MALLOC 1
#define HAVE_CALLOC 1
#define HAVE_REALLOC 1
#define HAVE_FREE 1
#define HAVE_GETENV 1
#define HAVE_PUTENV 1
#define HAVE_QSORT 1
#define HAVE_MEMSET 1
#define HAVE_MEMCPY 1
#define HAVE_MEMMOVE 1
#define HAVE_MEMCMP 1
#define HAVE_STRLEN 1
#define HAVE_STRDUP 1
#define HAVE_STRCHR 1
#define HAVE_STRRCHR 1
#define HAVE_STRSTR 1
#define HAVE_STRTOL 1
#define HAVE_STRTOUL 1
#define HAVE_STRTOD 1
#define HAVE_ATOI 1
#define HAVE_ATOF 1
#define HAVE_STRCMP 1
#define HAVE_STRNCMP 1
#define HAVE_STRCASECMP 1
#define HAVE_STRNCASECMP 1
#define HAVE_SSCANF 1
#define HAVE_SNPRINTF 1
#define HAVE_VSNPRINTF 1
#define HAVE_NANOSLEEP 1
#define HAVE_CLOCK_GETTIME 1

#endif
