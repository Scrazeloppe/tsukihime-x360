/* SPDX-License-Identifier: LGPL-2.1-or-later  (SDL 1.2 drivers for xsdk) */
/* SDL 1.2 video driver for xsdk.
   The screen is an ordinary 32-bit surface in RAM. Each update scales it (nearest pixel) to fill the
   1280x720 display's height, keeping its shape (640x480 becomes 960x720 with black bars), and copies it
   into the display's next front buffer with xsdk's texture upload, which writes the tiled layout the
   display scans. No shaders are involved, so nothing beyond libxsdk is needed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "SDL.h"
#include "SDL_video.h"
#include "../SDL_sysvideo.h"
#include "../SDL_pixels_c.h"
#include "../../events/SDL_events_c.h"

#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/texture.h"
#include "xsdk/xam.h"

#define _THIS SDL_VideoDevice *this

struct SDL_PrivateVideoData {
    int up;                  /* display open */
    uint32_t width, height;  /* the display's frame, 1280x720 */
    XsdkTexture frame;       /* layout of a front buffer */
    uint32_t *scaled;        /* one whole frame, scaled, in the texture's byte order */
    int *xmap;               /* display column -> screen column, -1 for the bars */
    int src_w, src_h;
    void *pixels;            /* the screen surface's pixels */
    unsigned frames, failures;
    int bars_done;           /* scaled[] already holds the black bars (smooth path) */
};

extern void xsdk_pump_events(_THIS);   /* SDL_xsdkevents.c */

static int Available(void) { return 1; }

static void DeleteDevice(SDL_VideoDevice *device)
{
    free(device->hidden);
    free(device);
}

static void close_display(_THIS)
{
    struct SDL_PrivateVideoData *h = this->hidden;
    if (h->up) {
        xsdk_present_close();
        xsdk_gpu_close();
        h->up = 0;
    }
}

static int VideoInit(_THIS, SDL_PixelFormat *vformat)
{
    struct SDL_PrivateVideoData *h = this->hidden;
    NTSTATUS st = xsdk_gpu_open();
    if (!NT_SUCCESS(st)) { SDL_SetError("xsdk_gpu_open failed: 0x%08X", (unsigned)st); return -1; }
    st = xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &h->width, &h->height);
    if (!NT_SUCCESS(st)) { xsdk_gpu_close(); SDL_SetError("xsdk_present_open failed: 0x%08X", (unsigned)st); return -1; }
    st = xsdk_texture_init(&h->frame, XSDK_FORMAT_A8R8G8B8, h->width, h->height, 1, true);
    if (!NT_SUCCESS(st)) { close_display(this); SDL_SetError("xsdk_texture_init failed"); return -1; }
    h->scaled = (uint32_t *)malloc(h->width * h->height * 4);
    h->xmap = (int *)malloc(h->width * sizeof(int));
    if (!h->scaled || !h->xmap) { close_display(this); SDL_OutOfMemory(); return -1; }
    h->up = 1;
    xsdk_system_ui_open();   /* start listening for the Guide opening (see xsdk_video_keep_alive) */
    xsdk_log_write("SDL xsdk video: display %ux%u", (unsigned)h->width, (unsigned)h->height);

    vformat->BitsPerPixel = 32;
    vformat->BytesPerPixel = 4;
    vformat->Rmask = 0x00FF0000;
    vformat->Gmask = 0x0000FF00;
    vformat->Bmask = 0x000000FF;
    vformat->Amask = 0;
    this->info.current_w = h->width;
    this->info.current_h = h->height;
    return 0;
}

static SDL_Rect **ListModes(_THIS, SDL_PixelFormat *format, Uint32 flags)
{
    (void)this; (void)flags;
    return format->BitsPerPixel == 32 ? (SDL_Rect **)-1 : NULL;   /* any size, 32-bit */
}

static SDL_Surface *SetVideoMode(_THIS, SDL_Surface *current, int width, int height, int bpp, Uint32 flags)
{
    struct SDL_PrivateVideoData *h = this->hidden;
    (void)bpp; (void)flags;
    if (width <= 0 || height <= 0 || width > 4096 || height > 4096) { SDL_SetError("bad mode %dx%d", width, height); return NULL; }
    free(h->pixels);
    h->pixels = calloc(1, (size_t)width * height * 4);
    if (!h->pixels) { SDL_OutOfMemory(); return NULL; }
    if (!SDL_ReallocFormat(current, 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0)) return NULL;
    current->flags = SDL_FULLSCREEN | SDL_SWSURFACE;
    current->w = width;
    current->h = height;
    current->pitch = width * 4;
    current->pixels = h->pixels;
    h->src_w = width;
    h->src_h = height;

    /* fit the height (or the width, for wide screens), keep the shape, centre */
    int dw = (int)((int64_t)width * h->height / height), dh = h->height;
    if (dw > (int)h->width) { dw = h->width; dh = (int)((int64_t)height * h->width / width); }
    int x0 = ((int)h->width - dw) / 2;
    for (uint32_t x = 0; x < h->width; x++) {
        int rel = (int)x - x0;
        h->xmap[x] = (rel >= 0 && rel < dw) ? (int)((int64_t)rel * width / dw) : -1;
    }
    xsdk_log_write("SDL xsdk video: mode %dx%d shown as %dx%d at x %d", width, height, dw, dh, x0);
    return current;
}

/* Smooth scaling (on by default; the right stick click toggles it, see SDL_xsdkevents.c) */
static int smooth = 1;

/* per-byte average of two pixels, rounding down */
static inline uint32_t avg(uint32_t a, uint32_t b) { return (a & b) + (((a ^ b) & 0xFEFEFEFEu) >> 1); }
static inline uint32_t conv(uint32_t p) { return __builtin_bswap32(p) | 0xFF; }   /* 0x00RRGGBB -> B,G,R,FF */

/* exactly 1.5x (640x480 -> 960x720): each 2 source pixels become 3 - the first, their blend, the second -
   and the same for rows. Filled into h->scaled, which already holds the black bars. */
static void scale_3_2(struct SDL_PrivateVideoData *h, int x0)
{
    const int W = h->width, sw = h->src_w, sh = h->src_h;
    for (int j = 0; j + 1 < sh; j += 2) {
        const uint32_t *r0 = (const uint32_t *)h->pixels + (size_t)j * sw, *r1 = r0 + sw;
        uint32_t *o0 = h->scaled + (size_t)(j / 2 * 3) * W + x0, *o1 = o0 + W, *o2 = o1 + W;
        for (int k = 0; k + 1 < sw; k += 2) {
            uint32_t a = conv(r0[k]), b = conv(r0[k + 1]), c = conv(r1[k]), d = conv(r1[k + 1]);
            uint32_t ab = avg(a, b), cd = avg(c, d);
            o0[0] = a;         o0[1] = ab;         o0[2] = b;
            o1[0] = avg(a, c); o1[1] = avg(ab, cd); o1[2] = avg(b, d);
            o2[0] = c;         o2[1] = cd;         o2[2] = d;
            o0 += 3; o1 += 3; o2 += 3;
        }
    }
}

void xsdk_video_toggle_smooth(_THIS);

/* hand the already-scaled image to the display. The Guide's first opening held a frame up 2.7 s on xsdk's tests,
   so the wait for a free buffer is 5 s. */
static void show_scaled(struct SDL_PrivateVideoData *h)
{
    const int W = h->width, H = h->height;
    uint32_t address;
    NTSTATUS st = xsdk_present_begin(&address, 5000);
    if (!NT_SUCCESS(st)) {
        if (h->failures++ < 5) xsdk_log_write("SDL xsdk video: xsdk_present_begin failed 0x%08X", (unsigned)st);
        return;
    }
    xsdk_texture_attach(&h->frame, xsdk_present_pixels(address));
    xsdk_texture_upload_rows(&h->frame, 0, 0, H, h->scaled, W * 4);
    xsdk_present_end();
    h->frames++;
}

/* scale the screen into the frame buffer image, then show it */
static void present(_THIS)
{
    struct SDL_PrivateVideoData *h = this->hidden;
    if (!h->up || !h->pixels) return;
    const int W = h->width, H = h->height, sw = h->src_w, sh = h->src_h;
    int dh = H, y0 = 0;
    {
        int dw = (int)((int64_t)sw * H / sh);
        if (dw > W) { dh = (int)((int64_t)sh * W / sw); y0 = (H - dh) / 2; }
    }
    const uint32_t black = 0x000000FF;   /* B,G,R,A bytes: A=FF */
    if (smooth && y0 == 0 && dh == sh * 3 / 2 && sh % 2 == 0 && sw % 2 == 0 && sw * 3 / 2 <= W) {
        int x0 = (W - sw * 3 / 2) / 2;
        if (!h->bars_done) {   /* the bars never change: fill them once */
            for (int i = 0; i < W * H; i++) h->scaled[i] = black;
            h->bars_done = 1;
        }
        scale_3_2(h, x0);
        goto show;
    }
    h->bars_done = 0;
    int last_sy = -1;
    for (int y = 0; y < H; y++) {
        uint32_t *out = h->scaled + (size_t)y * W;
        int rel = y - y0;
        if (rel < 0 || rel >= dh) { for (int x = 0; x < W; x++) out[x] = black; last_sy = -1; continue; }
        int sy = (int)((int64_t)rel * sh / dh);
        if (sy == last_sy) { memcpy(out, out - W, W * 4); continue; }   /* repeated row */
        last_sy = sy;
        const uint32_t *in = (const uint32_t *)h->pixels + (size_t)sy * sw;
        for (int x = 0; x < W; x++) {
            int sx = h->xmap[x];
            out[x] = sx < 0 ? black : conv(in[sx]);
        }
    }
show:
    show_scaled(h);
}

/* The Guide (Xbox button) is drawn by XAM only while the title keeps swapping frames: a still screen sends none, and
   the Guide would open unseen and hold the controller (xsdk docs/HARDWARE.md, "The Guide, milestone 37"). So while
   it or another XAM dialog is open, the event pump shows the last frame again every vblank. */
void xsdk_video_keep_alive(_THIS)
{
    struct SDL_PrivateVideoData *h = this->hidden;
    static int was_open = 0;
    if (!h || !h->up || !h->pixels) return;
    int open = xsdk_system_ui_open();
    if (open != was_open) {
        xsdk_log_write("SDL xsdk video: system UI (Guide) %s", open ? "opened" : "closed");
        was_open = open;
    }
    if (open) show_scaled(h);
}

void xsdk_video_toggle_smooth(_THIS)
{
    smooth = !smooth;
    xsdk_log_write("SDL xsdk video: %s scaling", smooth ? "smooth" : "sharp (nearest pixel)");
    present(this);   /* show the change at once, even on a still screen */
}

static void UpdateRects(_THIS, int numrects, SDL_Rect *rects)
{
    (void)numrects; (void)rects;
    present(this);
}

static int FlipHWSurface(_THIS, SDL_Surface *surface)
{
    (void)surface;
    present(this);
    return 0;
}

static int SetColors(_THIS, int firstcolor, int ncolors, SDL_Color *colors)
{
    (void)this; (void)firstcolor; (void)ncolors; (void)colors;
    return 1;
}

static void VideoQuit(_THIS)
{
    struct SDL_PrivateVideoData *h = this->hidden;
    close_display(this);
    if (this->screen) this->screen->pixels = NULL;
    free(h->pixels); h->pixels = NULL;
    free(h->scaled); h->scaled = NULL;
    free(h->xmap); h->xmap = NULL;
}

static int AllocHWSurface(_THIS, SDL_Surface *surface) { (void)this; (void)surface; return -1; }
static void FreeHWSurface(_THIS, SDL_Surface *surface) { (void)this; (void)surface; }
static int LockHWSurface(_THIS, SDL_Surface *surface) { (void)this; (void)surface; return 0; }
static void UnlockHWSurface(_THIS, SDL_Surface *surface) { (void)this; (void)surface; }
static void InitOSKeymap(_THIS) { (void)this; }

static SDL_VideoDevice *CreateDevice(int devindex)
{
    (void)devindex;
    SDL_VideoDevice *device = (SDL_VideoDevice *)calloc(1, sizeof(SDL_VideoDevice));
    if (!device || !(device->hidden = (struct SDL_PrivateVideoData *)calloc(1, sizeof(struct SDL_PrivateVideoData)))) {
        SDL_OutOfMemory();
        free(device);
        return NULL;
    }
    device->VideoInit = VideoInit;
    device->ListModes = ListModes;
    device->SetVideoMode = SetVideoMode;
    device->SetColors = SetColors;
    device->UpdateRects = UpdateRects;
    device->VideoQuit = VideoQuit;
    device->AllocHWSurface = AllocHWSurface;
    device->FreeHWSurface = FreeHWSurface;
    device->LockHWSurface = LockHWSurface;
    device->UnlockHWSurface = UnlockHWSurface;
    device->FlipHWSurface = FlipHWSurface;
    device->InitOSKeymap = InitOSKeymap;
    device->PumpEvents = xsdk_pump_events;
    device->free = DeleteDevice;
    return device;
}

VideoBootStrap XENON_bootstrap = { "xsdk", "Xbox 360 display through xsdk", Available, CreateDevice };
