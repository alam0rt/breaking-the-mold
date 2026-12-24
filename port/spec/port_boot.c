/* =============================================================================
 * port_boot.c  --  PC-port game boot / frame driver (TARGET_PC)
 * =============================================================================
 * Provides the strong port_game_main() that host_main() hands off to. It brings
 * up every HAL backend + the BLB heap, then runs the game boot spine
 * (port_game_boot_init) and drives the game frame loop (port_game_boot_frame),
 * weaving in SDL present / input / 50 Hz pacing between iterations.
 *
 * During Phase 2 bring-up the boot / frame path calls into functions that are
 * still only asm (generated weak stubs) -- the first such call aborts with its
 * name, which is the next conversion task. Set PORT_HAL_HARNESS=1 to run the
 * old HAL-only smoke loop instead (no game code), useful for isolating backend
 * issues. See docs/plans/pc-port.md CP-2.1.
 * ========================================================================== */
#include "port_runtime.h"
#include "port_hal.h"
#include "host_options.h"

#include <stdlib.h>

#if defined(PORT_HAVE_SDL2)
#  include <SDL2/SDL.h>
#endif

#include "disc.h"
#include "smooth.h"
#include "editor.h"

/* PAL is 50 Hz -> 20 ms/frame. */
#define PORT_FRAME_MS 20
#define FAST_FORWARD  4

#if defined(PORT_HAVE_SDL2)
/* Sleep until the next frame is due. The due times are 20 ms apart whatever the
 * frame itself took, and however long the swap waited for the monitor: a fixed
 * sleep after the swap gave 30 frames a second on a 60 Hz display. */
static Uint64 due;

static void pace_frame(void) {
    static int was_fast;
    Uint64 freq = SDL_GetPerformanceFrequency();
    Uint64 now = SDL_GetPerformanceCounter();
    int fast = port_pad_fast_forward();
    Uint64 step = freq * PORT_FRAME_MS / 1000;

    if (fast != was_fast) {
        was_fast = fast;
        port_gpu_set_vsync(g_host_options.vsync && !fast);
    }
    if (fast) step /= FAST_FORWARD;

    due += step;
    /* First frame, or far behind (a pause, a slow load): start afresh instead
     * of rushing through the missed frames. */
    if (now > due + freq / 10) {
        due = now;
        return;
    }
    if (due > now) SDL_Delay((Uint32)((due - now) * 1000 / freq));
}

/* PORT_LOG_PACE=1: how regular the pictures are, once a second. */
static void log_pace(Uint64 now, Uint64 freq, int first, float at) {
    static int on = -1, steps, pictures;
    static Uint64 since, last, longest;
    static float lastAt, least = 9, most;
    float moved;
    if (on < 0) on = getenv("PORT_LOG_PACE") != NULL;
    if (!on) return;
    if (last && now - last > longest) longest = now - last;
    last = now;
    moved = at - lastAt + (first ? 1 : 0);      /* in steps, since the last picture */
    lastAt = at;
    if (moved < least) least = moved;
    if (moved > most) most = moved;
    steps += first;
    pictures++;
    if (now - since < freq) return;
    if (since) port_log("pace: %d steps, %d pictures, longest %.1f ms, moved %.2f to %.2f steps each",
                        steps, pictures, longest * 1000.0 / freq, least, most);
    since = now;
    steps = pictures = 0;
    longest = 0;
    least = 9;
    most = 0;
}

/* Show the way from the step before the last to the last one, in as many
 * pictures as the monitor has time for. Returns 1 when the next step is due; 0 if
 * the last step is to be shown as it is, by the caller. */
static int show_between(void) {
    static Uint64 shown;            /* the time the next picture is for */
    static Uint64 last;             /* when the last one was put up */
    Uint64 freq = SDL_GetPerformanceFrequency();
    Uint64 step = freq * PORT_FRAME_MS / 1000, now = SDL_GetPerformanceCounter();
    int refresh, n = port_smooth_forced(), i, first = 1;
    Uint64 period;

    if (!port_smooth_on() || !port_smooth_usable()) return 0;
    if (n) {
        for (i = 1; i <= n; i++) {
            port_gpu_draw_between(1.0f - (float)i / n);
            port_gpu_present();
        }
        pace_frame();
        return 1;
    }
    refresh = port_window_refresh();
    if (refresh <= 55 || port_pad_fast_forward()) return 0;
    period = freq / refresh;
    if (now > due + freq / 10 || due > now + step) due = shown = now;
    if (now > due + step) return 0;     /* behind: the game's speed comes first */
    if (shown < due || shown > now + period) shown = now > due ? now : due;
    do {
        float at = (float)(shown - due) / step;
        port_gpu_draw_between(at < 1.0f ? 1.0f - at : 0.0f);
        port_gpu_present();
        now = SDL_GetPerformanceCounter();
        log_pace(now, freq, first, at < 1.0f ? at : 1.0f);
        first = 0;
        /* The swap does not wait without vsync, or for a window nobody sees. */
        if (now < last + period * 3 / 4) {
            SDL_Delay((Uint32)((last + period - now) * 1000 / freq));
            now = SDL_GetPerformanceCounter();
        }
        last = now;
        /* The monitor is regular, the return from the swap less so: follow it slowly. */
        shown += period;
        if (now > shown + period / 2 || shown > now + period / 2) shown = now;
        else shown = (Uint64)((Sint64)shown + (Sint64)(now - shown) / 8);
    } while (shown < due + step);
    due += step;
    return 1;
}
#endif

/* Bring up every HAL backend + the BLB heap. Returns 0 on success. */
static int port_hal_bringup(void) {
    if (port_cd_init() == 0) {
        static unsigned char sec0[2048];
        if (port_cd_read_sectors(0, 1, sec0) == 0) {
            port_log("cd: self-test read sector 0 ok (%02x %02x %02x %02x)",
                     sec0[0], sec0[1], sec0[2], sec0[3]);
        }
    }
    if (port_gpu_init() != 0) {
        port_panic("GPU backend failed to initialise");
    }
    port_spu_init();
    port_pad_init();
    if (port_heap_init() != 0) {
        port_panic("BLB heap allocation failed");
    }
    return 0;
}

/* HAL-only smoke loop (PORT_HAL_HARNESS=1): no game code, just clear+present. */
static void port_hal_harness(unsigned frame_cap) {
    port_log("Phase 1 HAL harness (PORT_HAL_HARNESS): no game logic.");
    for (;;) {
        port_pad_poll();
        if (port_pad_quit_requested()) break;
        port_gpu_begin_frame();
        if (getenv("PORT_GPU_SELFTEST")) port_gpu_selftest();
        port_gpu_present();
        port_bios_fire_vsync();
        port_bios_advance_frame();
        if (frame_cap && port_bios_vblank_count() >= frame_cap) break;
#if defined(PORT_HAVE_SDL2)
        pace_frame();
#endif
    }
}

void port_game_main(void) {
    const char *cap_env = getenv("PORT_MAX_FRAMES");
    unsigned edit = getenv("PORT_EDIT") ? (unsigned)strtoul(getenv("PORT_EDIT"), 0, 10) : 0;   /* at that frame */
    int list_objects = getenv("PORT_LIST_OBJECTS") != NULL;
#if defined(PORT_HAVE_SDL2)
    int between;
#endif
    unsigned frame_cap = cap_env ? (unsigned)strtoul(cap_env, 0, 10) : 0;

    port_log("Skullmonkeys game boot starting.");
    port_hal_bringup();

    if (getenv("PORT_HAL_HARNESS")) {
        port_hal_harness(frame_cap);
        goto done;
    }

    /* Boot prologue: aborts (with the function name) at the first still-asm
     * boot callee -- that name is the next Phase-2 conversion task. */
    port_game_boot_init();
    port_log("game boot prologue complete; entering frame loop.");

    for (;;) {
        port_pad_poll();
        if (port_pad_quit_requested()) break;
        if (port_pad_take_editor() || (edit && port_bios_vblank_count() >= edit)) {
            edit = 0;
            port_editor_run();
            if (port_pad_quit_requested()) break;
            port_pad_poll();
        }
        if (list_objects && port_bios_vblank_count() >= 5) {
            port_list_objects();
            break;
        }
#if defined(PORT_HAVE_SDL2)
        if (port_pad_paused()) {
            if (port_pad_take_redraw()) port_gpu_redraw();
            SDL_Delay(PORT_FRAME_MS);
            continue;
        }
#endif

        music_pump();
        port_gpu_begin_frame();
        port_game_boot_frame();     /* one game frame (may abort until converted) */
        /* Fire the registered VSync ISR (Screen_Init installs
         * TriggerBufferSwapIfReady): if the frame is ready it runs
         * Screen_Swap -> DrawOTag, rendering the OT to the GL back
         * buffer, which port_gpu_present then swaps to screen. */
        port_bios_fire_vsync();
        port_trace_frame();         /* optional GameState dump (PORT_TRACE_* env) */
#if defined(PORT_HAVE_SDL2)
        between = show_between();
        if (!between)
#endif
            port_gpu_present();
        port_bios_advance_frame();
        if (frame_cap && port_bios_vblank_count() >= frame_cap) break;
#if defined(PORT_HAVE_SDL2)
        if (!between) pace_frame();
#endif
    }

done:
    port_editor_rescue();
    port_log("shutdown after %u frames.", port_bios_vblank_count());
    port_spu_shutdown();
    port_gpu_shutdown();
    port_heap_shutdown();
}


