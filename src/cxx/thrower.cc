/*
 * An enemy that shoots at the end of its throw.
 *
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @symbol __7LobShotssUci InitEntity_ScaledAnimated1
 * @symbol __8DartShotssUci InitEntity_ScaledSprite1
 */
#include "enemy.hh"
struct LobShot : Entity { LobShot(s16 px, s16 py, u8 left, s32 scale); };
struct DartShot : Entity { DartShot(s16 px, s16 py, u8 left, s32 scale); };
struct Thrower : Foe {
    s32 p10C; u8 lobs, height;              /* 110 */
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerSpawnProjectile");
};
s32 Thrower::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case 0x1002:
        hit = 1;
        if (from == attacker) attacker = 0;
        result = (s32)this;
        break;
    case 0x1001:
        hit = 1;
        break;
    case 0x1008:
        if (!attacker) {
            attacker = from;
            result = 1;
        }
        break;
    }
    if (ev == 2) EntityProcessCallbackQueue(this);
    if (ev == 1 && arg == 0x61200640) {
        Point pos;
        pos.y = y - height;
        if (flipX == 1) pos.x = x + 0x23;
        else pos.x = x - 0x23;
        AddEntityToSortedRenderList(g_pGameState, new Particle(0x24002913, pos, flipX, baseScaleX, 0x3D4, 0));
        if (lobs) {
            if (flipX == 1) pos.x = x + 0x37;
            else pos.x = x - 0x37;
            AddEntityToSortedRenderList(g_pGameState, new LobShot(pos.x, pos.y, !flipX, baseScaleX));
        } else AddEntityToSortedRenderList(g_pGameState, new DartShot(pos.x, pos.y, !flipX, baseScaleX));
    }
    return result;
}
