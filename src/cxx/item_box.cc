/*
 * What comes out of a present ball: five clayballs, or whatever its spawn record names.
 *
 * @symbol __8FiveClayss InitEntityType0x3DE
 */
#include "game.hh"
#include "pickup.hh"
extern "C" {
extern u8 D_8009B1F8[];
void AddToEntityDefList(GameState *gs, SpawnDef *d);
}
void PresentBall::Open() {
    spawn->flags |= 2;
    s16 wx = ToWorldX(x);
    s16 wy = ToWorldY(y);
    if (spawn->group == 0) AddEntityToSortedRenderList(g_pGameState, new FiveClay(wx, wy));
    else {
        SpawnDef *d = (SpawnDef *)AllocateFromHeap(g_pBlbHeapBase, 0x18, 1, 0);
        d->x = wx + 0x10;
        d->y = wy + 0x10;
        Rect *r = (Rect *)d;
        d->group = 0;
        r->l = wx;
        r->t = wy;
        r->r = wx + 0x20;
        r->b = wy + 0x20;
        d->flags = 0;
        if ((u32)spawn->group >= 0x1A) spawn->group = 7;
        d->type = D_8009B1F8[spawn->group];
        AddToEntityDefList(g_pGameState, d);
    }
}
