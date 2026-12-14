/* SPDX-License-Identifier: GPL-2.0-or-later  (part of the ONScripter-EN Xbox 360 port) */
/* xsdk_platform.cpp - Xbox 360 startup for ONScripter-EN as an Aurora .xex (xsdk).
 *
 * The xsdk counterpart of xenon_platform.cpp: the same four functions the engine calls
 * (xenon_platform_init, xenon_game_dir, xenon_console_echo, xenon_fatal), plus the debug
 * helpers called from SDL's event pump (xenon_pump_hook).
 *
 * xsdk already brings up the console: storage is mounted as usb:, usb1:, usb2:, hdd:;
 * stdout/stderr go to <title>.log beside the .xex, and to the PC when net_log.txt is
 * beside it (the Aurora network loader writes that file).
 */
#if defined(XENON) && defined(XSDK)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <utime.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "SDL.h"
#include "xenon_platform.h"

extern "C" {
#include "xsdk/kernel.h"
#include "xsdk/log.h"
}

static const char *DRIVES[] = { "usb:", "usb1:", "usb2:", "hdd:", NULL };
static const char *GAME_DIRS[] = { "tsukihime", "Tsukihime", "TSUKIHIME", "ons", NULL };
static char game_dir[256] = "";
static char save_dir[256] = "";

static bool exists(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0;
}

/* ---- where saves go ----
 * A GOD package (and Xenia's game folder) is read-only, so saves, envdata, the backlog and global
 * variables go to a folder of their own. First choice is the hard drive, so the GOD and the USB
 * folder share one set of saves. */
static const char *SAVE_DIRS[] = { "hdd:/TsukihimeSaves/", "usb:/TsukihimeSaves/", NULL };

/* dir ends in '/'. Creates it if missing and checks that a file can be written there. */
static bool writable_dir(const char *dir)
{
    char d[256];
    snprintf(d, sizeof(d), "%s", dir);
    size_t n = strlen(d);
    if (n > 1 && d[n - 1] == '/') d[n - 1] = '\0';
    if (!exists(d)) mkdir(d, 0777);
    char probe[300];
    snprintf(probe, sizeof(probe), "%s.write-test", dir);
    FILE *f = fopen(probe, "wb");
    if (!f) return false;
    bool ok = fputc('x', f) != EOF;
    ok = fclose(f) == 0 && ok;
    unlink(probe);
    return ok;
}

/* The files the engine writes: save slots, settings, global variables, backlog, read-text marks. */
static bool is_save_file(const char *name)
{
    static const char *fixed[] = { "envdata", "gloval.sav", "global.sav", "NScrllog.dat", "NScrflog.dat", "kidoku.dat", NULL };
    for (int i = 0; fixed[i]; i++)
        if (strcasecmp(name, fixed[i]) == 0) return true;
    size_t n = strlen(name);
    return n > 8 && strncasecmp(name, "save", 4) == 0 && strcasecmp(name + n - 4, ".dat") == 0;
}

static int count_save_files(const char *dir)
{
    DIR *d = opendir(dir);
    if (!d) return 0;
    int count = 0;
    while (struct dirent *e = readdir(d))
        if (is_save_file(e->d_name)) count++;
    closedir(d);
    return count;
}

/* Copies one file and keeps its date, which the load menu shows. */
static bool copy_file(const char *from, const char *to)
{
    FILE *in = fopen(from, "rb");
    if (!in) return false;
    FILE *out = fopen(to, "wb");
    if (!out) { fclose(in); return false; }
    char buf[16384];
    size_t got;
    bool ok = true;
    while (ok && (got = fread(buf, 1, sizeof(buf), in)) > 0)
        ok = fwrite(buf, 1, got, out) == got;
    fclose(in);
    ok = fclose(out) == 0 && ok;
    struct stat st;
    if (ok && stat(from, &st) == 0) {
        struct utimbuf t = { st.st_atime, st.st_mtime };
        utime(to, &t);
    }
    return ok;
}

/* First run with an empty save folder: copy the saves from the old place, the game folder on USB
 * (or beside the .xex). The originals stay where they are. */
static void migrate_saves()
{
    if (count_save_files(save_dir) > 0) return;
    char from[256] = "";
    if (strcmp(game_dir, save_dir) != 0 && count_save_files(game_dir) > 0)
        snprintf(from, sizeof(from), "%s", game_dir);
    for (int d = 0; DRIVES[d] && !from[0]; d++)
        for (int i = 0; GAME_DIRS[i] && !from[0]; i++) {
            char cand[256];
            snprintf(cand, sizeof(cand), "%s/%s/", DRIVES[d], GAME_DIRS[i]);
            if (strcmp(cand, save_dir) != 0 && count_save_files(cand) > 0)
                snprintf(from, sizeof(from), "%s", cand);
        }
    if (!from[0]) return;
    DIR *d = opendir(from);
    if (!d) return;
    int copied = 0, failed = 0;
    while (struct dirent *e = readdir(d)) {
        if (!is_save_file(e->d_name)) continue;
        char src[300], dst[300];
        snprintf(src, sizeof(src), "%s%s", from, e->d_name);
        snprintf(dst, sizeof(dst), "%s%s", save_dir, e->d_name);
        if (copy_file(src, dst)) copied++; else failed++;
    }
    closedir(d);
    printf("Saves: copied %d file(s) from %s%s\n", copied, from, failed ? " (some failed)" : "");
}

static void choose_save_dir()
{
    for (int i = 0; SAVE_DIRS[i] && !save_dir[0]; i++)
        if (writable_dir(SAVE_DIRS[i])) snprintf(save_dir, sizeof(save_dir), "%s", SAVE_DIRS[i]);
    /* no hard drive or USB to write to: the game folder, as before, if it takes writes */
    if (!save_dir[0] && writable_dir(game_dir)) snprintf(save_dir, sizeof(save_dir), "%s", game_dir);
    /* Xenia: the only folder it lets a title write to */
    if (!save_dir[0] && writable_dir("cache:/")) snprintf(save_dir, sizeof(save_dir), "%s", "cache:/");
    if (!save_dir[0]) {
        printf("Saves: no writable folder found; saving will not work\n");
        return;
    }
    printf("Save folder: %s\n", save_dir);
    migrate_saves();
}

static bool is_game_dir(const char *dir)
{
    static const char *scripts[] = { "nscript.dat", "0.txt", "00.txt", "nscript.___", NULL };
    char p[300];
    for (int i = 0; scripts[i]; i++) {
        snprintf(p, sizeof(p), "%s%s", dir, scripts[i]);
        if (exists(p)) return true;
    }
    return false;
}

/* ---- debug: remote commands from port\tools\x360cmd.py (UDP 50361) ---- */
#define CMD_PORT 50361
static int cmd_fd = -1;
extern "C" volatile int xenon_audio_stage;          /* SDL_xsdkaudio.c */
extern "C" volatile unsigned int xenon_audio_loops;

static void mem_report(const char *why)
{
    struct mallinfo mi = mallinfo();
    printf("XMEM [%u] %s: heap in use %u KB, free inside heap %u KB, heap arena %u KB\n",
           (unsigned)SDL_GetTicks(), why, (unsigned)mi.uordblks / 1024, (unsigned)mi.fordblks / 1024,
           (unsigned)mi.arena / 1024);
}

/* the main thread's call chain (PowerPC back chain: 0(r1) -> caller frame, 4(caller) = saved LR) */
static void backtrace_now()
{
    unsigned int *fp = (unsigned int *)__builtin_frame_address(0);
    char line[512];
    int n = snprintf(line, sizeof(line), "XBT [%u] main thread:", (unsigned)SDL_GetTicks());
    for (int depth = 0; depth < 24 && fp; depth++) {
        unsigned int next = fp[0];
        if (next <= (unsigned int)fp || next - (unsigned int)fp > 0x100000) break;   /* stays within the stack */
        unsigned int lr = ((unsigned int *)next)[1];
        if (!lr) break;
        n += snprintf(line + n, sizeof(line) - n, " %08x", lr);
        if (n >= (int)sizeof(line) - 12) break;
        fp = (unsigned int *)next;
    }
    printf("%s\n", line);
}

static void cmd_start()
{
    cmd_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (cmd_fd < 0) { printf("XSDK: no command socket\n"); return; }
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(CMD_PORT);
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(cmd_fd, (sockaddr *)&a, sizeof a) != 0) { close(cmd_fd); cmd_fd = -1; printf("XSDK: command port busy\n"); return; }
    fcntl(cmd_fd, F_SETFL, O_NONBLOCK);
}

static void cmd_poll()
{
    if (cmd_fd < 0) return;
    char c[128];
    int n = recv(cmd_fd, c, sizeof(c) - 1, 0);
    if (n <= 0) return;
    while (n > 0 && (c[n - 1] == '\n' || c[n - 1] == '\r')) n--;
    c[n] = 0;
    printf("XCMD > %s\n", c);
    if (!strcmp(c, "mem")) mem_report("on request");
    else if (!strcmp(c, "bt")) backtrace_now();
    else if (!strcmp(c, "audio")) printf("XAUDIO sound thread step %d, loops %u\n", xenon_audio_stage, xenon_audio_loops);
    else printf("XCMD commands: mem | bt | audio\n");
}

/* called from SDL's event pump on the main thread */
extern "C" void xenon_pump_hook(void)
{
    static const char *names[] = { "not started", "waiting for a free sound frame", "mixing (SDL_mixer callback)",
                                   "converting + queueing", "idle" };
    static unsigned int last_loops = 0, last_change = 0, last_mem = 0;
    static bool reported = false;
    unsigned int now = SDL_GetTicks();
#ifndef XSDK_RELEASE   /* test builds only: remote commands and the 30 s memory report */
    cmd_poll();
    if (now - last_mem >= 30000) { last_mem = now; mem_report("every 30 s"); }
#else
    (void)last_mem;
#endif
    unsigned int loops = xenon_audio_loops;
    if (loops != last_loops) {
        if (reported) printf("XAUDIO [%u] sound thread running again\n", now);
        last_loops = loops; last_change = now; reported = false;
        return;
    }
    if (!reported && loops > 0 && now - last_change > 500) {
        int st = xenon_audio_stage;
        printf("XAUDIO [%u] sound thread STALLED for %u ms at step %d: %s (loops %u)\n",
               now, now - last_change, st, (st >= 0 && st <= 4) ? names[st] : "?", loops);
        reported = true;
    }
}

void xenon_platform_init()
{
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);
#ifdef XSDK_RELEASE
    printf("ONScripter-EN for Xbox 360 (xsdk .xex), release build " __DATE__ " " __TIME__ "\n");
#else
    printf("ONScripter-EN for Xbox 360 (xsdk .xex), test build " __DATE__ " " __TIME__ "\n");
#endif
    printf("log: %s\n", xsdk_log_path() ? xsdk_log_path() : "(none)");
#ifndef XSDK_RELEASE
    cmd_start();   /* UDP 50361, for port\tools\x360cmd.py */
#endif
    /* installed as a tile: default.xex sits inside the game folder itself */
    if (is_game_dir("game:/")) strcpy(game_dir, "game:/");
    for (int d = 0; DRIVES[d] && !game_dir[0]; d++)
        for (int i = 0; GAME_DIRS[i] && !game_dir[0]; i++) {
            char cand[256];
            snprintf(cand, sizeof(cand), "%s/%s/", DRIVES[d], GAME_DIRS[i]);
            if (is_game_dir(cand)) strcpy(game_dir, cand);
        }
    if (!game_dir[0])
        xenon_fatal("Could not find the game. Put default.xex in the folder with the game files "
                    "(nscript.dat, arc.nsa...), or put the game files in a folder named 'tsukihime' "
                    "at the root of the USB drive.");
    printf("Game folder: %s\n", game_dir);
    choose_save_dir();
}

void xenon_console_echo(bool on) { (void)on; }   /* no text console: everything goes to the log */

void xenon_fatal(const char *msg)
{
    printf("FATAL: %s\n", msg);
    printf("Press Back to return to Aurora.\n");
    for (;;) {
        INPUT_STATE in = {};
        if (XamInputGetState(0, 0, &in) == ERROR_SUCCESS && (in.gamepad.buttons & INPUT_GAMEPAD_BACK)) exit(1);
        const timespec t = { 0, 50000000 };
        nanosleep(&t, NULL);
    }
}

const char *xenon_game_dir() { return game_dir; }
const char *xenon_save_dir() { return save_dir; }

#endif /* XENON && XSDK */
