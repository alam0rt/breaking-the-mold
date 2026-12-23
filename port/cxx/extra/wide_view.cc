/*
 * How much more than the original's 320 pixels is shown. See port/include/view.h.
 */
#include "game.hh"
#include "view.h"

/* The menus, the results and the recorded demos stay as they were: their pages
 * are 320 pixels wide, and a demo only works out if everything is made when it
 * was in the original. A small level is shown no wider than it is. */
extern "C" void port_view_update() {
    s32 margin = port_gpu_view_margin();
    GameState *g = g_pGameState;
    if (margin && (!g || !g->level.tileHeader || g->demo || !g->player
        || (g->level.Flags() & (LEVEL_MENU | LEVEL_RESULTS)))) margin = 0;
    if (margin && (g->limitLeft || g->limitRight)) {
        s32 room = (g->levelRight - VIEW_W) / 2;
        if (room < 0) room = 0;
        if (margin > room) margin = room;
    }
    g_viewMargin = margin;
}
