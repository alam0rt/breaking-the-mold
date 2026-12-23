/*
 * A platform with a clock hand on it.
 *
 * @symbol __6EntityUisssUc InitEntitySprite
 * @symbol __13ClockPlatformP8SpawnDefUiUc InitClockPlatformWithTimer
 * @symbol _vt.7WaySign D_800116E8
 * @symbol _vt.13ClockPlatform D_800116C8
 * @const ClayballIndicatorState_Wait D_800A5CE8
 */
#include "game.hh"
#include "asset_names.hh"
struct WaySign : Entity {
    SpawnDef *spawn; u8 p104[0x20];         /* 100 */
    void Setup(u16 way, u8 a, u8 b) asm("GenericSpriteEntityInitCallback");
    WaySign(SpawnDef *s, u32 image, u8 a) : Entity(image, 0x3C0, s->x, s->y - 1, 0) {
        spawn = s;
        Setup(spawn->group, a, 0);
    }
    ~WaySign();
};
struct ClockPlatform : WaySign {
    u8 p124[4]; s32 p128; Point at; Entity *hand; s32 p134, size; /* 128 .. 138 */
    void Wait() asm("ClayballIndicatorState_Wait");
    void TakeZoneColour() {
        if (spawn) {
            u32 zone; s32 arg;
            if (CheckTriggerZoneCollision(g_pGameState, spawn->x, spawn->y, &zone, &arg)) {
                u8 r, g, b;
                if (HandleGenericTriggerZone(g_pGameState, zone, &r, &g, &b)) ctx->SetColour(r, g, b);
            }
        }
    }
    void Tint(u8 r, u8 g, u8 b) { ctx->SetColour(r, g, b); }
    ClockPlatform(SpawnDef *s, u32 image, u8 a);
    ~ClockPlatform();
};
ClockPlatform::ClockPlatform(SpawnDef *s, u32 image, u8 a) : WaySign(s, image, a) {
    Tint(g_pGameState->tint[0], g_pGameState->tint[1], g_pGameState->tint[2]);
    TakeZoneColour();
    p128 = 0;
    p124[0] = 0;
    EntitySetState(this, (TickFn)&ClockPlatform::Wait);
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
