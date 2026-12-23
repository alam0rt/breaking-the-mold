/*
 * A piece of scenery that breaks into clayballs.
 *
 * @symbol __10ClayPickupP8SpawnDef InitClayballWithRandomColor
 */
#include "game.hh"
#include "events.hh"
extern "C" {
extern Point D_8009B2C4[];
void AddToUpdateQueue(GameState *gs, Entity *e);
void AddToEntityDefList(GameState *gs, SpawnDef *d);
}
struct ClayPickup : Entity { u8 p100[0x20]; ClayPickup(SpawnDef *d); };
struct Decor : Entity {
    u8 p100[0x1D], broken;                  /* 11D */
    s32 OnHit(u16 ev) {
        s32 result = 0;
        if (ev == EV_TAKE) {
            result = (s32)this;
            broken = 1;
            mask = 0;
        }
        return result;
    }
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("DecorEntitySpawnExplosionPieces");
};
/* When hit it stops being solid; when its clip ends it leaves five clayballs. */
s32 Decor::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnHit(ev);
    if (ev == EV_ANIM_END) {
        for (s16 i = 0; i < 5; i++) {
            SpawnDef *d = (SpawnDef *)AllocateFromHeap(g_pBlbHeapBase, 0x18, 1, 0);
            d->group = 0;
            d->x = D_8009B2C4[i].x + WorldX();
            d->y = D_8009B2C4[i].y + WorldY();
            d->flags = 1;
            d->type = 7;
            Rect *r = (Rect *)d;
            r->l = d->x - 16;
            r->r = d->x + 16;
            r->t = d->y - 16;
            r->b = d->y + 16;
            Entity *e = new ClayPickup(d);
            AddEntityToSortedRenderList(g_pGameState, e);
            AddToUpdateQueue(g_pGameState, e);
            AddToEntityDefList(g_pGameState, d);
        }
        g_pGameState->Send(EV_GAME, 0, this);
    }
    return result;
}
