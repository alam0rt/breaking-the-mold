/*
 * An enemy that drops something, then sends a shot out to each side of it.
 *
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @symbol __10ScaledShotssUc InitEntity_ScaledSprite2
 */
#include "enemy.hh"
struct ScaledShot : Entity { u8 p100[0xC]; ScaledShot(s16 px, s16 py, u8 left); };
struct Bomber : Foe {
    u8 p10C[8]; Point target;               /* 114 */
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerSpawnMultipleProjectiles");
};
s32 Bomber::OnEvent(u16 ev, s32 arg, Entity *from) {
    Point pos;
    if (ev == 0x1002) {
        if (g_pGameState->f149) {
            hit = 1;
            if (from == attacker) attacker = 0;
        } else {
            pos.x = from->x;
            pos.y = from->y;
            Particle *puff = new Particle(0x8B603980, pos, flipX, baseScaleX, 0x3D4, 0);
            puff->ctx->SetBlend(1);
            AddEntityToSortedRenderList(g_pGameState, puff);
        }
        return (s32)this;
    }
    if (ev == 1) {
        if (arg == 0x10022814) {
            pos.x = x;
            pos.y = y;
            Particle *puff = new Particle(0x082C0536, pos, flipX, baseScaleX, 0x3D4, 0);
            puff->ctx->SetBlend(1);
            SetEntityFacingDirection(puff, 1);
            AddEntityToSortedRenderList(g_pGameState, puff);
            target.x = x;
            target.y = y;
        } else if (arg == 0x3A130A24) {
            AddEntityToSortedRenderList(g_pGameState, new ScaledShot(target.x, target.y, 1));
            AddEntityToSortedRenderList(g_pGameState, new ScaledShot(target.x, target.y, 0));
        }
    }
    return 0;
}
