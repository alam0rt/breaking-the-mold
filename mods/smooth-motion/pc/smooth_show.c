/* smooth_show.c  --  shows as many pictures between two steps as the monitor has time for. */
#include <stdlib.h>

#include <SDL2/SDL.h>

#include "evil.h"
#include "lag.h"
#include "port_hal.h"
#include "port_runtime.h"
#include "smooth.h"

static int s_smooth = 1, s_ahead = 1, s_layers = 1;

int port_smooth_ahead(void) {
    static int forced = -2;                 /* -1 = not */
    if (forced == -2) {
        const char *env = getenv("PORT_SMOOTH_AHEAD");
        forced = env ? atoi(env) != 0 : -1;
    }
    return forced >= 0 ? forced : s_ahead;
}

/* PORT_SMOOTH_LAYERS: 0 or 1 for tests. */
int port_smooth_layers(void) {
    static int forced = -2;                 /* -1 = not */
    if (forced == -2) {
        const char *env = getenv("PORT_SMOOTH_LAYERS");
        forced = env ? atoi(env) != 0 : -1;
    }
    return forced >= 0 ? forced : s_layers;
}

int port_smooth_on(void) {
    return !evil_classic() && (port_smooth_forced() || (s_smooth && !evil_test_plain()));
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
int port_smooth_show(void) {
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
            if (port_smooth_ahead()) lag_whole();
            port_gpu_present();
        }
        port_pace_frame();
        return 1;
    }
    refresh = port_window_refresh();
    if (refresh <= 55 || port_pad_fast_forward()) return 0;
    period = freq / refresh;
    if (now > g_portDue + freq / 10 || g_portDue > now + step) g_portDue = shown = now;
    if (now > g_portDue + step) return 0;     /* behind: the game's speed comes first */
    if (shown < g_portDue || shown > now + period) shown = now > g_portDue ? now : g_portDue;
    do {
        float at = (float)(shown - g_portDue) / step;
        port_gpu_draw_between(at < 1.0f ? 1.0f - at : 0.0f);
        if (port_smooth_ahead()) lag_whole();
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
    } while (shown < g_portDue + step);
    g_portDue += step;
    return 1;
}

static void init(void) {
    g_portHooks.packet = port_smooth_note;
    g_portHooks.packets_ready = port_smooth_ready;
    g_portHooks.packet_move = port_smooth_move;
    g_portHooks.layer_made = port_smooth_forget;
}

static int key(int sym) {
    if (sym != SDLK_F7) return 0;
    if (evil_classic()) {
        port_log("smooth motion is off in classic mode");
        return 1;
    }
    s_smooth = !s_smooth;
    host_options_changed();
    port_log("smooth motion %s", s_smooth ? "on" : "off");
    return 1;
}

static const PortSetting k_settings[] = {
    { "smooth", &s_smooth, 0, 1, "move smoothly on a monitor above 50 Hz (F7 while playing)",
      SETTING_PICTURE, "SMOOTH MOTION", "MORE THAN THE ORIGINAL 50 PICTURES A SECOND, IF THE MONITOR CAN SHOW THEM", "F7", .looks = 1, .locked = evil_classic },
    { "smooth_ahead", &s_ahead, 0, 1, "with smooth: guess where things go next, instead of showing them 1/50 s later",
      SETTING_PICTURE, "SMOOTH WITHOUT DELAY", "WITH SMOOTH MOTION: QUICKER TO THE BUTTONS. THINGS THAT STOP SUDDENLY MAY TWITCH", .looks = 1, .locked = evil_classic },
    { "smooth_layers", &s_layers, 0, 1, "with smooth: far layers glide by less than a pixel",
      SETTING_PICTURE, "GLIDING BACKGROUNDS", "WITH SMOOTH MOTION: FAR LAYERS GLIDE INSTEAD OF JUMPING FROM PIXEL TO PIXEL", .looks = 1, .locked = evil_classic },
};
const EvilMod evil_smooth_motion = {
    .name = "smooth-motion", .settings = k_settings, .settingCount = 3, .init = init, .key = key, .show = port_smooth_show,
};
