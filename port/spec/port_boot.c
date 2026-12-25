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
#include "game_files.h"
#include "port_hooks.h"

#define FAST_FORWARD  4

#if defined(PORT_HAVE_SDL2)
/* Sleep until the next frame is due. The due times are 20 ms apart whatever the
 * frame itself took, and however long the swap waited for the monitor: a fixed
 * sleep after the swap gave 30 frames a second on a 60 Hz display. */
unsigned long long g_portDue;
int g_portHurry;

void port_pace_frame(void) {
    static int was_fast, asked;
    Uint64 freq = SDL_GetPerformanceFrequency();
    Uint64 now = SDL_GetPerformanceCounter();
    int fast = port_pad_fast_forward();
    Uint64 step = freq * PORT_FRAME_MS / 1000;

    if (!asked && getenv("PORT_FAST")) g_portHurry = 1;     /* a test */
    asked = 1;
    if (g_portHurry) {
        g_portDue = now;
        return;
    }
    if (fast != was_fast) {
        was_fast = fast;
        port_gpu_set_vsync(g_host_options.vsync && !fast);
    }
    if (fast) step /= FAST_FORWARD;

    g_portDue += step;
    /* First frame, or far behind (a pause, a slow load): start afresh instead
     * of rushing through the missed frames. */
    if (now > g_portDue + freq / 10) {
        g_portDue = now;
        return;
    }
    if (g_portDue > now) SDL_Delay((Uint32)((g_portDue - now) * 1000 / freq));
}

#endif

const char *g_portNamedGame;                /* on the command line */
const char *g_portJobFile;
int g_portJob, g_portJobResult = 2;

/* Bring up every HAL backend + the BLB heap. Returns 0 on success. */
static int port_hal_bringup(void) {
    if (port_gpu_init() != 0) {
        port_panic("GPU backend failed to initialise");
    }
    if (!game_files_ready(g_portNamedGame)) return -1;
    if (port_cd_init() == 0) {
        static unsigned char sec0[2048];
        if (port_cd_read_sectors(0, 1, sec0) == 0) {
            port_log("cd: self-test read sector 0 ok (%02x %02x %02x %02x)",
                     sec0[0], sec0[1], sec0[2], sec0[3]);
        }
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
        port_pace_frame();
#endif
    }
}

int port_game_main(void) {
    const char *cap_env = getenv("PORT_MAX_FRAMES");
#if defined(PORT_HAVE_SDL2)
    int shown;
#endif
    unsigned frame_cap = cap_env ? (unsigned)strtoul(cap_env, 0, 10) : 0;

    port_log("Skullmonkeys game boot starting.");
    if (port_hal_bringup() != 0) {
        port_gpu_shutdown();
        return 1;
    }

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
        game_files_take_drop();     /* also while another window has the focus */
        if (g_portHooks.loop) g_portHooks.loop();
        if (port_pad_quit_requested()) break;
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
        shown = g_portHooks.show && g_portHooks.show();
        if (!shown)
#endif
            port_gpu_present();
        port_bios_advance_frame();
        if (frame_cap && port_bios_vblank_count() >= frame_cap) break;
#if defined(PORT_HAVE_SDL2)
        if (!shown) port_pace_frame();
#endif
    }

done:
    if (g_portHooks.quit) g_portHooks.quit();
    port_log("shutdown after %u frames.", port_bios_vblank_count());
    port_spu_shutdown();
    port_gpu_shutdown();
    port_heap_shutdown();
    return 0;
}


