/*
 * Bringing things to life as they come near the screen. Each frame looks at
 * every other entry of the level's list.
 */
#include "game.hh"
struct ScreenSize { u16 w, h; };
#define SCREEN ((ScreenSize *)g_pBlbHeapBase)
struct Spawnable { s16 l, t, r, b; u8 p08[0xA]; u16 type; u8 p14[2], flags; };
struct SpawnNode { SpawnNode *next; Spawnable *def; };
struct Spawner : Entity { };
typedef void (Spawner::*MakeFn)(Spawnable *);
struct Stage { u8 p00[0x28]; SpawnNode *defs; u8 p2C[0x18]; s16 camX, camY; u8 p48[0x34]; MakeFn *makers; u16 makerCount; u8 p82[0x8A]; s32 frame; };
static inline void SetRect(Rect *q, s16 l, s16 t, s16 r, s16 b) { q->l = l; q->t = t; q->r = r; q->b = b; }
extern "C" void SpawnOnScreenEntities(Stage *gs) {
    Rect r;
    SetRect(&r, gs->camX - 16, gs->camY - 16, gs->camX + SCREEN->w + 16, gs->camY + SCREEN->h + 16);
    s32 turn = gs->frame & 1;
    SpawnNode *n = gs->defs;
    if (n) do {
        Spawnable *d = n->def;
        if ((turn & 1) && d->l < r.r && d->r > r.l && !(d->flags & 1) && d->t < r.b && d->b > r.t && d->type < gs->makerCount) {
            MakeFn make = gs->makers[d->type];
            (((Spawner *)gs)->*make)(d);
            d->flags |= 1;
        }
        turn++;
        n = n->next;
    } while (n);
}
