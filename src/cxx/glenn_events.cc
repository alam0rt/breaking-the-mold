/*
 * What happens to Glenn Yntis during an attack.
 *
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 */
#include "game.hh"
struct Glenn : Entity {
    u8 p100[0x11], swings, repeats;         /* 111 */
    s32 OnHit(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWalk");
    void PickAttack() asm("GlennYntisSelectRandomAnimState");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("GlennYntisAttackEventHandler");
};
s32 Glenn::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    Point pos;
    Rect a, b;
    if (ev == 0x1002) {
        pos.x = from->X();
        pos.y = from->Y();
        if (y - pos.y < 40) pos.x = pos.x + 32;
        Particle *burst = new Particle(0x8B603980, pos, flipX, baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        AddEntityToSortedRenderList(g_pGameState, burst);
        result = (s32)this;
    }
    if (!result) result = OnHit(ev, arg, from);
    switch (ev) {
    case 2:
        if (swings) {
            if (--swings == 0) SetAnimationTargetFrameIndex(this, -1);
        } else if (repeats) {
            repeats--;
            PickAttack();
        } else EntityProcessCallbackQueue(this);
        break;
    case 1:
        switch ((u32)arg) {
        case 0x18443181:
            g_pGameState->f11A = 20;
            break;
        case 0x0C088092:
        case 0x00088383:
        case 0x8448C1C2: {
            u32 trail;
            if (arg == 0x8448C1C2) trail = 0x48F843D4;
            else if (arg == 0x0C088092) trail = 0x08B9135C;
            else trail = 0x08BA0250;
            pos.x = x;
            pos.y = y;
            AddEntityToSortedRenderList(g_pGameState, new Particle(trail, pos, flipX, baseScaleX, 0x3C9, 0));
            break;
        }
        }
        break;
    }
    return result;
}
