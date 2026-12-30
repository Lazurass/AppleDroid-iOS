/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * The app's view of libqemu-aarch64-softmmu.dylib.
 *
 * Deliberately hand-written rather than including QEMU's own headers: ui/console.h
 * pulls in most of the emulator and cannot be compiled by an Xcode target. These
 * declarations must stay in step with src/ios-jit/appledroid-display.h and
 * src/ios-jit/appledroid-ios-jit.h, and with system/qemu.symbols in the QEMU tree --
 * a symbol missing from that file links fine and fails at load.
 */
#ifndef APPLEDROID_BRIDGE_H
#define APPLEDROID_BRIDGE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __OBJC__
#import "AppleDroidNativeHome.h"
#endif

/* Mirrors AppleDroidFrameInfo in appledroid-display.h. */
typedef struct AppleDroidFrameInfo {
    const void *pixels;
    int32_t  width;
    int32_t  height;
    int32_t  stride;
    uint32_t bpp;
    uint64_t generation;
    uint64_t sequence;
} AppleDroidFrameInfo;

/* --- QEMU's own public API (system/qemu.symbols) --- */
void qemu_init(int argc, char **argv);
void qemu_main_loop(void);
void qemu_cleanup(void);

/* --- AppleDroid's display/input bridge --- */
void     appledroid_display_init(void);
bool     appledroid_display_lock_frame(AppleDroidFrameInfo *out);
void     appledroid_display_unlock_frame(void);
uint64_t appledroid_display_sequence(void);
void     appledroid_display_send_pointer(int32_t x, int32_t y, bool button_down);
bool     appledroid_display_send_key(const char *qcode_name, bool down);
void     appledroid_display_request_update(void);

/* --- AppleDroid's JIT substrate --- */
void appledroid_ios_jit_install_trap_handler(void);
/* Claim the JIT region while StikDebug is still attached, before the guest
   download. Pass the same size QEMU will ask for (tb-size). */
bool appledroid_ios_jit_prewarm(size_t bytes);
bool appledroid_ios_jit_prewarm_self(size_t bytes);
bool appledroid_ios_jit_is_available(void);
/* Whether a plain MAP_JIT mapping executes in this process -- the second of the
 * two routes to executable memory, measured rather than predicted. */
bool appledroid_ios_jit_mapjit_works(void);
const char *appledroid_ios_jit_self_route(void);
void appledroid_ios_jit_detach(void);
void appledroid_ios_jit_log_footprint(const char *tag);
size_t appledroid_ios_available_memory(void);

/* --- AppleDroid's GL display path --- */
/* Bring the GL display up against a CAMetalLayer. Returns false if EGL, the
   surface, or the console could not be set up, in which case the caller should
   fall back to appledroid_display_init(). */
/* Must be called BEFORE qemu_init(): sets display_opengl so virtio-gpu-gl can
   realize, since devices are created inside qemu_init(). */
bool     appledroid_display_gl_early(void);
/* MAIN THREAD: ANGLE sets up a CAMetalLayer here, and CALayer is not thread-safe. */
bool     appledroid_display_gl_create(void *native_layer, int32_t width, int32_t height);
/* QEMU thread: make the context current and register the listener. */
/* Is GL usable here? Registers nothing. */
bool     appledroid_display_gl_probe(void);
bool     appledroid_display_gl_bind(void);
uint64_t appledroid_display_gl_frames(void);
void     appledroid_display_set_ui_size(int32_t width, int32_t height);
void     appledroid_display_guest_size(int32_t *width, int32_t *height);

/* Audio, from appledroid-audio.c. The format is fixed there and mirrored here so the
 * render callback never has to negotiate one. */
#define APPLEDROID_AUDIO_RATE     48000
#define APPLEDROID_AUDIO_CHANNELS 2
int32_t  appledroid_audio_pull(int16_t *dst, int32_t frames);
bool     appledroid_audio_active(void);
uint64_t appledroid_audio_frames_in(void);
uint64_t appledroid_audio_underruns(void);

/* Present the guest's scanout from its own MTLTexture, bypassing GL. See the
 * comment in appledroid-display-gl.h: on this stack the GL texture id that comes with
 * each scanout is not readable from our context, and the pixels are in the
 * native Metal handle instead. `texture` is an id<MTLTexture> and is valid only
 * for the duration of the call. */
typedef void (*appledroid_metal_present_fn)(void *texture, int32_t flip,
                                      int32_t width, int32_t height);
void     appledroid_display_gl_set_metal_presenter(appledroid_metal_present_fn fn);

/* --- AppleDroid's machine snapshots --- */
/* Restore the saved machine, if one exists. Call straight after qemu_init() and
   before qemu_main_loop(). False means nothing to restore, which is the normal
   first-run case rather than a failure. */
bool appledroid_snapshot_load_at_startup(void);
/* Save the running machine. Asynchronous; the vCPUs stop for the duration. */
void appledroid_snapshot_save(void (*cb)(bool ok, const char *what));

/* --- AppleDroid's guest memory balloon --- */
/* Ask the guest to shrink to, or grow back to, this much usable RAM. Safe from
   any thread; the request is asynchronous, so treat it as steering rather than
   as an allocation that has already happened. */
void appledroid_balloon_set_bytes(int64_t target_bytes);

/* --- On-device pairing for Built-in StikJIT (JITPairing.swift) --- */
#include "AppleDroidRPPairing.h"

/* --- The experimental translation layer --- */
/* Compiled into the app itself, not into the QEMU library: see
   docs/04-translation-layer.md for why the two are kept apart. */
#include "../../translation-layer/appledroid-tl.h"
#include "../../translation-layer-next/appledroid-tl-unity-app.h"
#include "../../translation-layer-next/appledroid-console-host.h"

/* AppleDroid 3.2's JIT-less mode (JITLess.swift, SigningCertificate.swift): libraries made into signed dylibs ahead of time. */
void tl_ld_set_aot_dir(const char *dir);
#include "../../translation-layer-next/appledroid-tl-aot.h"
#include "../../translation-layer-next/appledroid-tl-codesign.h"
#include "../../translation-layer-next/appledroid-tl-xmem.h"

/* --- The Kernarium runtime (KernariumScreen.swift) ---
   Not QEMU's: this is the other guest backend, loaded from the app's own Frameworks by
   dlopen. Nothing in it is loaded until Android 17 is started. */
#include "Kernarium/AppleDroidKernarium.h"

#endif /* APPLEDROID_BRIDGE_H */
