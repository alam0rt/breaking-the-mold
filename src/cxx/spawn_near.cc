/*
 * Bringing things to life as they come near the screen. Each frame looks at
 * every other entry of the level's list.
 */
#include "game.hh"
#include "screen.hh"
static inline void SetRect(Rect *q, s16 l, s16 t, s16 r, s16 b) { q->l = l; q->t = t; q->r = r; q->b = b; }
extern "C" void SpawnOnScreenEntities(GameState *gs) {
    Rect r;
    SetRect(&r, gs->camX - 16, gs->camY - 16, gs->camX + SCREEN->w + 16, gs->camY + SCREEN->h + 16);
    s32 turn = gs->frame & 1;
    DefNode *n = gs->defs;
    if (n) do {
        SpawnDef *d = n->item;
        if ((turn & 1) && d->area.l < r.r && d->area.r > r.l && !(d->flags & 1) && d->area.t < r.b && d->area.b > r.t && d->type < gs->makerCount) {
            MakeFn make = gs->makers[d->type];
            (gs->*make)(d);
            d->flags |= 1;
        }
        turn++;
        n = n->next;
    } while (n);
}
