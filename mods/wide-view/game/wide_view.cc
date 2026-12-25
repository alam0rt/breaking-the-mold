/*
 * How much more than the original's 320x240 pixels is shown. See port/include/view.h.
 */
#include "game.hh"
#include "wide_view.h"
#include "screen.hh"
#include <stdlib.h>

extern "C" void port_log(const char *fmt, ...);
static s32 s_full[2];

extern "C" void port_view_full(int kind) { s_full[kind]++; }

/* The game fades a sound out over the 160 pixels beside its picture. At the end of
 * a level the player can be further out than that here, and still be shown. */
extern "C" int port_view_pan(int x) {
    int m = g_viewMargin;
    if (x < -m) return x + m;
    if (x > VIEW_W + m) return x - m;
    return (x + m) * VIEW_W / (VIEW_W + 2 * m);
}

/* The menus, the results and the recorded demos stay as they were: their pages
 * are 320 pixels wide, and a demo only works out if everything is made when it
 * was in the original. A small level is shown no wider than it is, but one of just
 * a screen is: port/decomp/layer/wide_layers.c mirrors it. */
extern "C" void port_view_update() {
    static const char *log = getenv("PORT_LOG_MEMORY");
    if (log && g_pGameState && g_pGameState->frame % 100 == 0)
    {
        int now, most, all;
        port_more_used(&now, &most, &all);
        port_log("memory: %d free, %d at the least; %d textures and %d blocks refused; extra texture memory %d, %d at the most, of %d",
                 g_pScreen->unitsLeft * 16, g_pScreen->lowest * 16, s_full[0], s_full[1], now, most, all);
    }
    int x = 0, y = 0;
    u8 room = 0;
    GameState *g = g_pGameState;
    if (g && g->level.tileHeader && !g->demo && (g->player || g_viewFree)
        && !(g->level.Flags() & (LEVEL_MENU | LEVEL_RESULTS))) {
        s32 wide = g->limitLeft || g->limitRight || g_viewFree ? g->levelRight : 0;
        s32 high = g->limitTop || g->limitBottom || g_viewFree ? g->levelBottom - 10 : 0;     /* the camera stays 5 away */
        room = g->levelRight == VIEW_W;
        if (room) wide = 0;
        port_gpu_view_margin(wide, high, &x, &y);
        if (wide && x > (wide - VIEW_W) / 2) x = (wide - VIEW_W) / 2;
        if (high && y > (high - VIEW_H) / 2) y = (high - VIEW_H) / 2;
    }
    g_viewMargin = x > 0 ? x : 0;
    g_viewMarginY = y > 0 ? y : 0;
    g_viewEdge = room ? 0 : g_viewMargin;
    if (g_viewKept) {
        if (g_viewMargin > g_playMargin) g_viewMargin = g_playMargin;
        if (g_viewMarginY > g_playMarginY) g_viewMarginY = g_playMarginY;
        g_viewEdge = g_playEdge;
        return;
    }
    g_playMargin = g_viewMargin;
    g_playMarginY = g_viewMarginY;
    g_playEdge = g_viewEdge;
}
