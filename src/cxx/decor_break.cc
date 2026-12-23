/*
 * What a present ball leaves breaks into five clayballs.
 *
 * @symbol __10ClayPickupP8SpawnDef InitClayballWithRandomColor
 */
#include "game.hh"
#include "events.hh"
#include "pickup.hh"
extern "C" {
extern Point fiveClayPlaces[] asm("D_8009B2C4");
}
/* When hit it stops being solid; when its clip ends it leaves five clayballs. */
s32 FiveClay::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev);
    if (ev == EV_ANIM_END) {
        for (s16 i = 0; i < 5; i++) {
            SpawnDef *d = (SpawnDef *)AllocateFromHeap(g_pBlbHeapBase, 0x18, 1, 0);
            d->group = 0;
            d->x = fiveClayPlaces[i].x + WorldX();
            d->y = fiveClayPlaces[i].y + WorldY();
            d->flags = 1;
            d->type = 7;
            Rect *r = (Rect *)d;
            r->l = d->x - 16;
            r->r = d->x + 16;
            r->t = d->y - 16;
            r->b = d->y + 16;
            Entity *e = new ClayPickup(d);
            g_pGameState->Add(e);
            g_pGameState->AddSolid(e);
            g_pGameState->AddDef(d);
        }
        g_pGameState->Send(EV_REMOVE, 0, this);
    }
    return result;
}
