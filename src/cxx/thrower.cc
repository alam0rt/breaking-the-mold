/*
 * An enemy that shoots at the end of its throw.
 *
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 * @symbol __7LobShotssUci InitEntity_ScaledAnimated1
 * @symbol __8DartShotssUci InitEntity_ScaledSprite1
 */
#include "enemy.hh"
#include "asset_names.hh"
#include "events.hh"
struct LobShot : Entity { LobShot(s16 px, s16 py, u8 left, s32 scale); };
struct DartShot : Entity { DartShot(s16 px, s16 py, u8 left, s32 scale); };
struct Thrower : Foe {
    HARM_FIELDS
    u8 lobs, height;                        /* 110 */
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerSpawnProjectile");
};
s32 Thrower::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHOT:
        hit = 1;
        if (from == attacker) attacker = 0;
        result = (s32)this;
        break;
    case EV_STOMPED:
        hit = 1;
        break;
    case EV_CLAIM:
        if (!attacker) {
            attacker = from;
            result = 1;
        }
        break;
    }
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(this);
    if (ev == EV_ANIM_CUE && arg == FX_SKULL_FIRE_01) {
        Point pos;
        pos.y = y - height;
        if (flipX == 1) pos.x = x + 0x23;
        else pos.x = x - 0x23;
        AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_GUN_SMOKE_01, pos, flipX, baseScaleX, 0x3D4, 0));
        if (lobs) {
            if (flipX == 1) pos.x = x + 0x37;
            else pos.x = x - 0x37;
            AddEntityToSortedRenderList(g_pGameState, new LobShot(pos.x, pos.y, !flipX, baseScaleX));
        } else AddEntityToSortedRenderList(g_pGameState, new DartShot(pos.x, pos.y, !flipX, baseScaleX));
    }
    return result;
}
