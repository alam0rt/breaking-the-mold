/* =============================================================================
 * host_main.c  --  PC-port process entry: SDL window + frame driver
 * =============================================================================
 * On PSX the game's frame loop is entered at the asm `main` (@0x800828B0). On
 * PC the host C runtime entry is THIS main(): it brings up the SDL window/GL
 * context, then hands control to the game boot spine via port_game_main().
 *
 * Phase 0: port_game_main() is a weak stub (port_runtime.c) that aborts on the
 * first HAL call, proving the ABI/toolchain/link path. Phase 2 replaces it with
 * the functional-C boot loop (the converted PSX `main`).
 *
 * SDL is optional at compile time so the CP-0.6 "-m32 -c clean" gate holds even
 * before the flake ships SDL2 (CP-0.7). With SDL present a real window opens;
 * without it, main() still links and drives the boot (and aborts on first stub).
 * ========================================================================== */
#include <stdlib.h>
#include <stdio.h>

#include "port_runtime.h"
#include "port_hal.h"
#include "host_options.h"
#include "view.h"

/* SDL is used ONLY when CMake found the (32-bit) SDL2 library AND added it to
 * the link (it defines PORT_HAVE_SDL2 in that case). We deliberately do NOT
 * probe __has_include here: the SDL2 headers may be present in the environment
 * while the 32-bit library is not linked, which would compile SDL calls that
 * then fail at link. Gating on the CMake flag keeps compile and link in sync.
 * Without SDL the port still links and drives the boot (aborting on the first
 * unimplemented HAL stub) -- enough for the Phase-0 link gate. */
#if defined(PORT_HAVE_SDL2)
#  define HOST_USE_SDL 1
#  include <SDL2/SDL.h>
#else
#  define HOST_USE_SDL 0
#endif

/* The PSX picture. The window is a multiple of it (window_scale). */
#define HOST_W 320
#define HOST_H 240

/* The game boot spine. Weak stub in port_runtime.c (Phase 0); strong override
 * in port_boot.c (Phase 1 HAL bring-up harness) / the converted PSX main
 * (Phase 2). host_main() brings up the window, then hands off here. */

#if HOST_USE_SDL
static SDL_Window *g_window;
static SDL_GLContext g_glctx;

/* The desktop's own mode, not a mode change: nothing else on it is disturbed. */
static void set_fullscreen(int on) {
    if (SDL_SetWindowFullscreen(g_window, on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) != 0) {
        port_log("SDL_SetWindowFullscreen failed: %s", SDL_GetError());
        return;
    }
    SDL_ShowCursor(on ? SDL_DISABLE : SDL_ENABLE);
}

void port_window_toggle_fullscreen(void) {
    int on = !(SDL_GetWindowFlags(g_window) & SDL_WINDOW_FULLSCREEN_DESKTOP);
    set_fullscreen(on);
    g_host_options.fullscreen = on;
    host_options_changed();
}

void port_window_show_paused(int paused) {
    SDL_SetWindowTitle(g_window, paused ? "Skullmonkeys (PC port) - paused" : "Skullmonkeys (PC port)");
}

void port_gpu_set_vsync(int on) {
    SDL_GL_SetSwapInterval(on ? 1 : 0);
}

int port_window_refresh(void) {
    SDL_DisplayMode mode;
    const char *env = getenv("PORT_REFRESH");       /* for tests */
    if (env && atoi(env) > 0) return atoi(env);
    int display = SDL_GetWindowDisplayIndex(g_window);
    if (display < 0 || SDL_GetCurrentDisplayMode(display, &mode) != 0 || mode.refresh_rate <= 0) return 60;
    return mode.refresh_rate;
}

static int host_sdl_init(void) {
#if defined(__linux__) && defined(SDL_HINT_VIDEODRIVER)
    /* A native file manager's drops may never reach an Xwayland window.
     * Prefer the compositor's protocol, keeping explicit driver choices and X11 fallback. */
    if (getenv("WAYLAND_DISPLAY")) {
        SDL_SetHintWithPriority(SDL_HINT_VIDEODRIVER, "wayland,x11", SDL_HINT_DEFAULT);
    }
#endif
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        port_log("SDL_Init failed: %s", SDL_GetError());
        return -1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    g_window = SDL_CreateWindow(
        "Skullmonkeys (PC port)",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        (port_view_forced() ? port_view_forced() : HOST_W) * g_host_options.window_scale, HOST_H * g_host_options.window_scale,
        SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!g_window) {
        port_log("SDL_CreateWindow failed: %s", SDL_GetError());
        return -1;
    }
    g_glctx = SDL_GL_CreateContext(g_window);
    if (!g_glctx) {
        port_log("SDL_GL_CreateContext failed: %s", SDL_GetError());
        return -1;
    }
    SDL_SetWindowMinimumSize(g_window, HOST_W, HOST_H);
    port_gpu_set_vsync(g_host_options.vsync);   /* the boot loop paces to 50 Hz */
    if (g_host_options.fullscreen) set_fullscreen(1);
    /* Hand the window to the GPU backend so it can present (SwapWindow). */
    port_gpu_set_window(g_window);
    port_log("SDL window + GL2.1 context up (%dx%d @%dx, %s).", HOST_W, HOST_H, g_host_options.window_scale, SDL_GetCurrentVideoDriver());
    return 0;
}

static void host_sdl_shutdown(void) {
    if (g_glctx) SDL_GL_DeleteContext(g_glctx);
    if (g_window) SDL_DestroyWindow(g_window);
    SDL_Quit();
}
#endif /* HOST_USE_SDL */

int main(int argc, char **argv) {
    int bad;
    g_portNamedGame = argc > 1 ? argv[1] : NULL;
    port_log("Skullmonkeys PC port starting.");

    host_options_load();
#if HOST_USE_SDL
    if (host_sdl_init() != 0) {
        return 1;
    }
#else
    port_log("(built without SDL2 -- no window this build)");
    port_gpu_set_window(0);
#endif

    /* Hand off to the game boot / HAL bring-up loop. */
    bad = port_game_main();
    host_options_save();

#if HOST_USE_SDL
    host_sdl_shutdown();
#endif
    /* On the console main never returns, so the destructors of the game's global
     * objects never run. They must not here either: the heap they free into is gone. */
    fflush(NULL);
    _Exit(bad);
}

