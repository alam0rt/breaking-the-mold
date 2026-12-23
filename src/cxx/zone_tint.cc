/*
 * Taking the tint of the zone something stands in. Pickups and enemies each
 * have their own copy.
 */
#include "game.hh"
static inline void TakeZoneTint(Entity *e) {
    u32 zone;
    s32 value;
    u8 r, g, b;
    if (g_pGameState->FindZone(e->WorldX(), e->WorldY(), &zone, &value)) {
        if (g_pGameState->ZoneTint(zone, &r, &g, &b)) e->ctx->SetColour(r, g, b);
    }
}
extern "C" {
void UpdateDecorEntityTriggerColors(Entity *e) { TakeZoneTint(e); }
void UpdateCollectibleTriggerZone(Entity *e) { TakeZoneTint(e); }
}
