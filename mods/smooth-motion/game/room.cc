/* room.cc  --  how far Klaymen can still go before something stops him, for smooth.c. */
#include "player.hh"
#include "smooth.h"

enum { WALL = 0x65 };

extern "C" int port_smooth_player(PlayerRoom *out) {
    World *w = g_pGameState;
    if (!w || !w->player || w->player != w->subject
        || w->level.Flags() & (LEVEL_FINN | LEVEL_MENU | LEVEL_RESULTS | LEVEL_RUNN | LEVEL_SOAR | LEVEL_GLIDE)) return 0;
    Player *p = (Player *)w->player;
    if (p->xform == (CoordFn)&Placed::FixedX) return 0;         /* he dies, in the middle of the picture */
    out->drawable = p->ctx;
    out->x = p->WorldX();
    out->y = p->WorldY();
    out->cameraX = w->camX;
    out->cameraY = w->camY;
    out->left = out->right = out->down = SMOOTH_FAR;
    for (s16 i = 0; i < SMOOTH_FAR; i++) {
        if (out->left == SMOOTH_FAR && p->TileAt(p->x - i - 1, p->y - 0x10) == WALL) out->left = i;
        if (out->right == SMOOTH_FAR && p->TileAt(p->x + i + 1, p->y - 0x10) == WALL) out->right = i;
        if (p->render == (TickFn)&Player::AirMove && out->down == SMOOTH_FAR) {
            u8 tile = p->TileAt(p->x, p->y + i);
            if (tile == WALL || IsSolid(tile)) out->down = i;
        }
    }
    return 1;
}
