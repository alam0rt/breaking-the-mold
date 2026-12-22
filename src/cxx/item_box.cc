/*
 * What comes out of a box: a clayball, or whatever its spawn entry names.
 *
 * @symbol __9LooseClayss InitEntityType0x3DE
 */
#include "game.hh"
extern "C" {
extern u8 D_8009B1F8[];
void AddToEntityDefList(GameState *gs, SpawnDef *d);
}
struct LooseClay : Entity { u8 p100[0x20]; LooseClay(s16 px, s16 py); };
struct ItemBox : Entity {
    SpawnDef *spawn;                        /* 100 */
    void Open() asm("SpawnEntityOrTriggerZone");
};
void ItemBox::Open() {
    spawn->flags |= 2;
    s16 wx = ToWorldX(x);
    s16 wy = ToWorldY(y);
    if (spawn->group == 0) AddEntityToSortedRenderList(g_pGameState, new LooseClay(wx, wy));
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
