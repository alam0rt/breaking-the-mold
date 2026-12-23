/*
 * A platform with a clock hand on it.
 *
 * @symbol __6EntityUisssUc                InitEntitySprite
 * @symbol __13ClockPlatformP8SpawnDefUiUc InitClockPlatformWithTimer
 * @symbol _vt.8Platform                   D_800116E8
 * @symbol _vt.13ClockPlatform             D_800116C8
 * @const ClayballIndicatorState_Wait D_800A5CE8
 */
#include "game.hh"
#include "asset_names.hh"
#include "platform.hh"
inline Platform::Platform(SpawnDef *s, u32 image, u8 push, u8 hurt) : Entity(image, 0x3C0, s->x, s->y - 1, 0) {
    spawn = s;
    Setup(spawn->group, push, hurt);
}
static inline void TakeSpawnColour(Platform *e) {
    if (e->spawn) {
        u32 zone; s32 arg;
        if (CheckTriggerZoneCollision(g_pGameState, e->spawn->x, e->spawn->y, &zone, &arg)) {
            u8 r, g, b;
            if (HandleGenericTriggerZone(g_pGameState, zone, &r, &g, &b)) e->ctx->SetColour(r, g, b);
        }
    }
}
ClockPlatform::ClockPlatform(SpawnDef *s, u32 image, u8 push) : Platform(s, image, push, 0) {
    Tint(g_pGameState->tint[0], g_pGameState->tint[1], g_pGameState->tint[2]);
    TakeSpawnColour(this);
    rider = 0;
    wait = 0;
    EntitySetState(this, (TickFn)&ClockPlatform::Idle);
    if (spawn->type == 0x13) {
        at.x = 0x21;
        at.y = 0x17;
    } else if (spawn->type == 0x14) {
        at.x = 0x19;
        at.y = 0x14;
    } else {
        at.x = 0x12;
        at.y = 0x15;
    }
    hand = new Entity(SPR_SHUTTLE_CLOCK_HAND, 0x3C5, x + at.x, y + at.y, 0);
    hand->allocSize = 0x38E;
    SetAnimationTargetFrameIndex(hand, 0);
    SetAnimationFrameIndex(hand, 0);
    EntitySetRenderFlags(hand, 0);
    hand->active = 0;
    SetupEntityScaleCallbacks(hand);
    AddEntityToSortedRenderList(g_pGameState, hand);
    size = baseScaleX;
}
