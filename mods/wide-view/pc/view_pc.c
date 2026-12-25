/* view_pc.c  --  what the window has room for, and the settings and keys for it. */
#include <stdio.h>

#include <SDL2/SDL.h>

#include "evil.h"
#include "port_hal.h"
#include "port_runtime.h"
#include "wide_view.h"

int g_wide = 1, g_zoom;
int port_view_wide(void) { return g_wide && !evil_classic(); }
int port_view_zoom(void) { return evil_classic() ? 0 : g_zoom; }

/* How many zoom steps there are in this window. */
static int zoom_steps(void) {
    int w, h;
    port_gpu_window_size(&w, &h);
    return h > VIEW_H ? (h + VIEW_H - 1) / VIEW_H - 1 : 0;
}
/* How far back: 0 = as the original, up to zoom_steps(). The setting itself is in
 * pixels of the window, so there the farther, the lower the number. */
static int zoom_place(void) {
    int zoom = port_view_zoom(), place = zoom ? zoom_steps() + 1 - zoom : 0;
    return place > 0 ? place : 0;
}

/* How many more pixels fit on each side of the 320, and above and below the 240.
 * Without zoom the 240 are as high as the window. */
void port_gpu_view_margin(int levelW, int levelH, int *marginX, int *marginY) {
    int zoom = port_view_zoom(), margin = port_view_forced() && !evil_classic() ? (port_view_forced() - VIEW_W) / 2 : 0, w, h;
    int window = port_gpu_window_size(&w, &h);
    if (window && port_view_wide()) {
        if (h < VIEW_H) return;
        if (port_gpu_whole_pixels()) {
            int n = w / VIEW_W < h / VIEW_H ? w / VIEW_W : h / VIEW_H;
            margin = n > 0 ? (w / n - VIEW_W) / 2 : 0;
        } else {
            margin = (w * VIEW_H / h - VIEW_W) / 2;
        }
    }
    if (margin > VIEW_MARGIN) margin = VIEW_MARGIN;
    *marginX = margin > 0 ? margin : 0;
    if (window && zoom) {
        float scale = (float)zoom;
        int up;
        if (levelW && scale < (float)w / levelW) scale = (float)w / levelW;
        if (levelH && scale < (float)h / levelH) scale = (float)h / levelH;
        up = (int)((h / scale - VIEW_H) / 2);
        if (up < 4) return;                 /* a strip above the sky is not worth it */
        if (up > VIEW_ZOOM_Y) up = VIEW_ZOOM_Y;
        margin = (int)((w / scale - VIEW_W) / 2);
        if (!port_view_wide() && margin > (up * VIEW_W) / VIEW_H) margin = up * VIEW_W / VIEW_H;
        if (margin > VIEW_ZOOM_X) margin = VIEW_ZOOM_X;
        *marginX = margin > 0 ? margin : 0;
        *marginY = up;
    }
}

static int move_zoom(int by) {
    int place = zoom_place() + by, steps = zoom_steps();
    if (place < 0 || place > steps) return 0;
    g_zoom = place ? steps + 1 - place : 0;
    return 1;
}
static void zoom_text(char *out, unsigned size) {
    int place = zoom_place();
    if (place) snprintf(out, size, "%d", place);
    else snprintf(out, size, "NORMAL");
}

/* F6: one step back each time, and after the last the original's height again. */
static int key(int sym) {
    if ((sym == SDLK_F6 && evil_classic()) || (sym == SDLK_F10 && evil_locked())) {
        port_log("the wide view cannot be changed in this game");
        return 1;
    }
    switch (sym) {
    case SDLK_F6:
        if (!move_zoom(1)) g_zoom = 0;
        if (g_zoom) port_log("zoom: %d pixels to one of the game's", g_zoom);
        else port_log("zoom: off");
        break;
    case SDLK_F10: g_wide = !g_wide; break;
    default: return 0;
    }
    host_options_changed();
    return 1;
}

static const PortSetting k_settings[] = {
    { "wide", &g_wide, 0, 1, "a wide window shows more of the level (F10 while playing); 0 = always 4:3",
      SETTING_PICTURE, "WIDE VIEW", "MORE OF THE LEVEL AT THE SIDES INSTEAD OF BLACK BARS", "F10", .locked = evil_locked, .play = EVIL_PART },
    { "zoom", &g_zoom, 0, 16, "window pixels to one of the game's (F6 while playing): 1 = tiny sprites and the most of the level; 0 = as high as the original's picture",
      SETTING_PICTURE, "VIEW DISTANCE", "HOW FAR BACK THE CAMERA IS. FARTHER SHOWS MORE OF THE LEVEL", "F6",
      .move = move_zoom, .text = zoom_text, .locked = evil_classic },
};
/* Things begin when they come into the picture: earlier in a wider one. In a 4:3 window
 * without zoom there is no more to see, and so nothing that differs. */
static const char *unofficial(void) { return g_viewMarginY ? "VIEW DISTANCE" : g_viewMargin ? "WIDE VIEW" : 0; }
static void init(void) { g_viewFar = zoom_place; }
/* By the settings and not the margins: a level makes its first sprites before they are known. */
static int more_memory(void) {
    return g_viewMargin || g_viewMarginY ? EVIL_MORE_EFFECTS : port_view_wide() || port_view_zoom() ? EVIL_MORE_MEMORY : 0;
}

const EvilMod evil_wide_view = {
    .name = "wide-view", .settings = k_settings, .settingCount = 2, .init = init, .key = key, .frame = port_view_update,
    .unofficial = unofficial, .more_memory = more_memory,
};
