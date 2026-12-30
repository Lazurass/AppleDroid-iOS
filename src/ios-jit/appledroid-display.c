/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * AppleDroid -- DisplayChangeListener bridge.  See appledroid-display.h.
 *
 * Written fresh rather than adapted from UTM's CocoaSpice, which is Apache-2.0
 * and therefore incompatible with QEMU's GPLv2. See docs/01-licensing.md.
 */

#include "qemu/osdep.h"
#include "qemu/main-loop.h"
#include "qemu/thread.h"
#include "ui/console.h"
#include "ui/input.h"
#include "qapi/error.h"
#include "qapi/util.h"
#include "qapi/qapi-types-ui.h"

#include "appledroid-display.h"

#include <os/log.h>
#include <sys/time.h>

static double appledroid_dpy_now_ms(void)
{
    static double base = 0;
    struct timeval tv;
    gettimeofday(&tv, NULL);
    double t = tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0;
    if (base == 0) { base = t; }
    return t - base;
}

#define APPLEDROID_DLOG(fmt, ...)                                                    \
    do {                                                                       \
        os_log(OS_LOG_DEFAULT, "[appledroid-dpy] " fmt, ##__VA_ARGS__);              \
        fprintf(stderr, "[%9.2fms][appledroid-dpy] " fmt "\n",                       \
                appledroid_dpy_now_ms(), ##__VA_ARGS__);                             \
        fflush(stderr);                                                        \
    } while (0)

typedef struct AppleDroidDisplayState {
    DisplayChangeListener dcl;
    QemuMutex             lock;

    DisplaySurface *surface;
    uint64_t        generation;
    uint64_t        sequence;
    bool            inited;
} AppleDroidDisplayState;

static AppleDroidDisplayState appledroid;

/* ------------------------------------------------------------ DCL callbacks */
/* All of these run on the QEMU main-loop thread with the BQL held. */

static void appledroid_dpy_gfx_update(DisplayChangeListener *dcl,
                                int x, int y, int w, int h)
{
    (void)dcl;
    /*
     * Deliberately not tracking dirty rectangles. The guest framebuffer for a
     * phone-sized surface uploads to a Metal texture in well under a frame, and
     * partial-rect bookkeeping across two threads buys nothing until that stops
     * being true. Revisit if profiling on device says otherwise.
     */
    uint64_t seq = qatomic_fetch_inc(&appledroid.sequence) + 1;

    /* The first few draws are the interesting ones -- they prove the guest is
     * alive and rendering. After that, log sparsely so a long session does not
     * drown the log. */
    if (seq <= 5 || (seq % 600) == 0) {
        APPLEDROID_DLOG("gfx_update #%llu rect=%dx%d@%d,%d",
                  (unsigned long long)seq, w, h, x, y);
    }
}

static void appledroid_dpy_gfx_switch(DisplayChangeListener *dcl,
                                DisplaySurface *new_surface)
{
    (void)dcl;
    qemu_mutex_lock(&appledroid.lock);
    appledroid.surface = new_surface;
    appledroid.generation++;
    uint64_t gen = appledroid.generation;
    int w = new_surface ? surface_width(new_surface) : 0;
    int h = new_surface ? surface_height(new_surface) : 0;
    int stride = new_surface ? surface_stride(new_surface) : 0;
    int bpp = new_surface ? surface_bits_per_pixel(new_surface) : 0;
    const void *data = new_surface ? surface_data(new_surface) : NULL;
    qemu_mutex_unlock(&appledroid.lock);

    /*
     * Not counted as a frame.
     *
     * It used to be, and that made every frame-rate number twice what it
     * should have been: virtio-gpu issues exactly one gfx_update per flip, so
     * counting both meant counting each frame in two places. The log showed it
     * plainly -- "gfx_update #1800" and "gfx_switch gen=900" on the same
     * millisecond. A frame is a draw, and gfx_update is the draw.
     *
     * Logged sparsely for the same reason the update path is. This runs on the
     * main loop with the BQL held, so every line written here is time no vCPU
     * can run, and a busy guest flips thirty times a second.
     */
    if (gen <= 5 || (gen % 600) == 0) {
        APPLEDROID_DLOG("gfx_switch gen=%llu surface=%p %dx%d stride=%d bpp=%d data=%p",
                  (unsigned long long)gen, (void *)new_surface, w, h, stride, bpp, data);
    }
}

static bool appledroid_dpy_gfx_check_format(DisplayChangeListener *dcl,
                                      pixman_format_code_t format)
{
    (void)dcl;
    /* 32bpp only: it is what virtio-gpu gives us and what Metal wants. */
    bool ok = (format == PIXMAN_x8r8g8b8 || format == PIXMAN_a8r8g8b8);
    APPLEDROID_DLOG("gfx_check_format 0x%x -> %s", (unsigned)format, ok ? "accept" : "reject");
    return ok;
}

static void appledroid_dpy_refresh(DisplayChangeListener *dcl)
{
    graphic_hw_update(dcl->con);
}

static const DisplayChangeListenerOps appledroid_dcl_ops = {
    .dpy_name             = "appledroid",
    .dpy_refresh          = appledroid_dpy_refresh,
    .dpy_gfx_update       = appledroid_dpy_gfx_update,
    .dpy_gfx_switch       = appledroid_dpy_gfx_switch,
    .dpy_gfx_check_format = appledroid_dpy_gfx_check_format,
};

/* ------------------------------------------------------------- public API */

void appledroid_display_init(void)
{
    if (appledroid.inited) {
        APPLEDROID_DLOG("init: already initialised, ignoring");
        return;
    }
    APPLEDROID_DLOG("init: registering DisplayChangeListener");

    qemu_mutex_init(&appledroid.lock);
    appledroid.dcl.ops = &appledroid_dcl_ops;
    appledroid.dcl.con = qemu_console_lookup_by_index(0);

    if (appledroid.dcl.con == NULL) {
        /* The most likely way this whole path fails quietly. With -display none
         * QEMU still creates a console for the graphics device, but if the device
         * is missing or named differently there is nothing to attach to, and every
         * later symptom is just "black screen". */
        APPLEDROID_DLOG("init: FATAL -- qemu_console_lookup_by_index(0) returned NULL. "
                  "No graphics console exists; check that -device virtio-gpu-pci "
                  "is on the command line.");
        return;
    }
    APPLEDROID_DLOG("init: console[0]=%p graphic=%d",
              (void *)appledroid.dcl.con, QEMU_IS_GRAPHIC_CONSOLE(appledroid.dcl.con) ? 1 : 0);

    register_displaychangelistener(&appledroid.dcl);
    appledroid.inited = true;
    APPLEDROID_DLOG("init: listener registered; QEMU will now drive dpy_refresh");
}

bool appledroid_display_lock_frame(AppleDroidFrameInfo *out)
{
    if (!appledroid.inited || out == NULL) {
        return false;
    }
    qemu_mutex_lock(&appledroid.lock);
    if (appledroid.surface == NULL) {
        qemu_mutex_unlock(&appledroid.lock);
        return false;
    }
    out->pixels     = surface_data(appledroid.surface);
    out->width      = surface_width(appledroid.surface);
    out->height     = surface_height(appledroid.surface);
    out->stride     = surface_stride(appledroid.surface);
    out->bpp        = surface_bits_per_pixel(appledroid.surface);
    out->generation = appledroid.generation;
    out->sequence   = qatomic_read(&appledroid.sequence);

    if (out->pixels == NULL || out->width <= 0 || out->height <= 0) {
        qemu_mutex_unlock(&appledroid.lock);
        return false;
    }
    return true; /* caller must unlock */
}

void appledroid_display_unlock_frame(void)
{
    if (appledroid.inited) {
        qemu_mutex_unlock(&appledroid.lock);
    }
}

uint64_t appledroid_display_sequence(void)
{
    return appledroid.inited ? qatomic_read(&appledroid.sequence) : 0;
}

/*
 * Input belongs to the machine, not to whichever display is drawing it.
 *
 * Every function below used to open with `if (!appledroid.inited) return;` and send
 * to appledroid.dcl.con -- the software listener's console. appledroid_display_init() only
 * runs when GL fails, so on a GPU-backed guest the entire input path was a
 * silent early return: a touch was mapped, scaled, clamped, and then dropped
 * before it reached even a log line. Touch had never worked in GPU mode.
 *
 * Console 0 is the guest's display in both modes, so ask for it directly and
 * fall back to the software listener's console only because it is already
 * resolved when that path is the live one.
 */
static QemuConsole *appledroid_input_console(void)
{
    if (appledroid.dcl.con) {
        return appledroid.dcl.con;
    }
    return qemu_console_lookup_by_index(0);
}

/*
 * The guest's resolution, from the console rather than from a DisplaySurface.
 *
 * In GL mode there is no surface to measure -- the picture is a texture that
 * never passes through QEMU. The console knows the size either way, because
 * virtio-gpu calls qemu_console_resize() as part of setting a scanout.
 */
static void appledroid_input_size(QemuConsole *con, int *w, int *h)
{
    *w = con ? qemu_console_get_width(con, 0) : 0;
    *h = con ? qemu_console_get_height(con, 0) : 0;
    if (*w > 0 && *h > 0) {
        return;
    }
    qemu_mutex_lock(&appledroid.lock);
    *w = appledroid.surface ? surface_width(appledroid.surface) : 0;
    *h = appledroid.surface ? surface_height(appledroid.surface) : 0;
    qemu_mutex_unlock(&appledroid.lock);
}

/*
 * Ask the guest to make its display this size.
 *
 * Rotating Android inside a fixed portrait panel was the wrong shape of fix:
 * Android honoured the rotation and then letterboxed the app into a
 * sub-rectangle, so the picture was small and -- because the window accepting
 * input was that rectangle and not where the finger mapped to -- correctly
 * placed touches went nowhere.
 *
 * This is what QEMU provides for the case: dpy_set_ui_info() hands the guest a
 * preferred geometry, its virtio-gpu driver does a modeset, and the scanout
 * genuinely becomes that size. Android then has a real landscape display rather
 * than a portrait one it has to fit a landscape app into, and nothing needs
 * rotating anywhere -- not the shader, not the touch map.
 */
/*
 * What the guest's display actually is, right now.
 *
 * Distinct from what we asked for. A modeset request is a suggestion: the guest
 * driver may act on it, and Android's compositor may or may not reflow behind
 * that. Reading the console back is the only way to know which happened, and
 * landscape has to behave whichever way it goes.
 */
void appledroid_display_guest_size(int32_t *width, int32_t *height)
{
    QemuConsole *con;
    int w = 0, h = 0;
    bool held = bql_locked();

    if (!held) {
        bql_lock();
    }
    con = appledroid_input_console();
    appledroid_input_size(con, &w, &h);
    if (!held) {
        bql_unlock();
    }
    if (width)  { *width  = w; }
    if (height) { *height = h; }
}

void appledroid_display_set_ui_size(int32_t width, int32_t height)
{
    QemuConsole *con;
    QemuUIInfo info;

    if (width <= 0 || height <= 0) {
        return;
    }
    /*
     * Take the lock only if it is not already held.
     *
     * This runs from two places with opposite expectations. From the UI thread
     * the BQL is free and must be taken. Immediately after qemu_init() returns
     * it is already held -- QEMU keeps it from init until the main loop starts
     * -- and taking it again trips "assertion failed: (!bql_locked())". The
     * first version asserted before qemu_init because the mutex did not exist
     * yet; the second asserted after it because the mutex was already ours.
     */
    bool held = bql_locked();
    if (!held) {
        bql_lock();
    }
    con = appledroid_input_console();
    if (con) {
        info = *dpy_get_ui_info(con);
        info.width = width;
        info.height = height;
        dpy_set_ui_info(con, &info, false);
    }
    if (!held) {
        bql_unlock();
    }
    APPLEDROID_DLOG("asked the guest for a %dx%d display (console %p)",
              width, height, (void *)con);
}

void appledroid_display_send_pointer(int32_t x, int32_t y, bool button_down)
{
    QemuConsole *con;
    int w, h;

    /*
     * qemu_input_* must run under the BQL. Taking it here rather than marshalling
     * through a bottom half keeps touch latency down; the hold is a few
     * microseconds and the UI thread blocking that long is not perceptible.
     */
    bql_lock();
    con = appledroid_input_console();
    appledroid_input_size(con, &w, &h);

    static uint64_t pointer_events = 0;
    uint64_t ev = ++pointer_events;

    if (con && w > 0 && h > 0) {
        if (x < 0) { x = 0; } else if (x >= w) { x = w - 1; }
        if (y < 0) { y = 0; } else if (y >= h) { y = h - 1; }
        qemu_input_queue_abs(con, INPUT_AXIS_X, x, 0, w);
        qemu_input_queue_abs(con, INPUT_AXIS_Y, y, 0, h);
        qemu_input_queue_btn(con, INPUT_BUTTON_LEFT, button_down);
        qemu_input_event_sync();
        if (ev <= 20 || (ev % 200) == 0) {
            APPLEDROID_DLOG("pointer #%llu -> guest (%d,%d) down=%d [surface %dx%d]",
                      (unsigned long long)ev, x, y, button_down ? 1 : 0, w, h);
        }
    } else {
        APPLEDROID_DLOG("pointer #%llu DROPPED -- console=%p size=%dx%d",
                  (unsigned long long)ev, (void *)con, w, h);
    }
    bql_unlock();
}

bool appledroid_display_send_key(const char *qcode_name, bool down)
{
    QemuConsole *con;

    if (qcode_name == NULL) {
        return false;
    }

    /*
     * Resolved by name through QEMU's own QKeyCode table rather than by passing a
     * raw enum value across the boundary. The numbers are positional in
     * qapi/ui.json -- 162 of them -- so hardcoding them on the Swift side would
     * silently remap every key the moment that list gains an entry.
     */
    int qcode = qapi_enum_parse(&QKeyCode_lookup, qcode_name, -1, NULL);
    if (qcode < 0) {
        APPLEDROID_DLOG("key '%s' is not a QKeyCode; ignored", qcode_name);
        return false;
    }

    static uint64_t keys = 0;
    uint64_t n = ++keys;

    bql_lock();
    con = appledroid_input_console();
    if (con) {
        qemu_input_event_send_key_qcode(con, (QKeyCode)qcode, down);
    }
    bql_unlock();
    if (!con) {
        APPLEDROID_DLOG("key '%s' dropped -- no console", qcode_name);
        return false;
    }

    if (n <= 20 || (n % 100) == 0) {
        APPLEDROID_DLOG("key #%llu '%s' (qcode %d) down=%d",
                  (unsigned long long)n, qcode_name, qcode, down ? 1 : 0);
    }
    return true;
}

void appledroid_display_request_update(void)
{
    if (!appledroid.inited) {
        return;
    }
    bql_lock();
    graphic_hw_update(appledroid.dcl.con);
    bql_unlock();
}
