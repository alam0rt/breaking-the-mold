/*
 * What happens to Glenn Yntis during an attack.
 *
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @const GlennYntisDefeatedState D_800A5BB0
 * @const GlennYntisState_Hit2 D_800A5BB8
 */
#include "game.hh"
extern "C" s32 PlaySoundEffect(u32 id, s32 pan, s32 loop);
struct Glenn : Entity {
    u8 p100[0x11], swings, repeats;         /* 111 */
    s32 OnHit(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWalk");
    void Dying() asm("GlennYntisDefeatedState");
    void Reeling() asm("GlennYntisState_Hit2");
    s32 OnOpenEvent(u16 ev, s32 arg, Entity *from) asm("GlennYntisDamageEventHandler");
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
/* Jumping on him counts only while he is open to it. */
s32 Glenn::OnOpenEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    Point pos;
    Rect a, b;
    if (ev == 0x1002) {
        u32 image;
        pos.x = from->X();
        pos.y = from->Y();
        if (Y() - pos.y < 40) {
            pos.x = pos.x + 32;
            image = 0x8B603980;
        } else {
            PlaySoundEffect(0xE0C00650, 0xA0, 0);
            g_pPlayerState->bossHP--;
            if (g_pPlayerState->bossHP == 0) EntitySetState(this, (TickFn)&Glenn::Dying);
            else EntitySetState(this, (TickFn)&Glenn::Reeling);
            image = 0x98004092;
        }
        Particle *burst = new Particle(image, pos, flipX, baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        AddEntityToSortedRenderList(g_pGameState, burst);
        result = (s32)this;
    }
    if (!result) result = OnHit(ev, arg, from);
    if (ev == 2) {
        if (swings) {
            if (--swings == 0) SetAnimationTargetFrameIndex(this, -1);
        } else EntityProcessCallbackQueue(this);
    }
    return result;
}
