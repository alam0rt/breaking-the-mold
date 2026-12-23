/*
 * What happens to Glenn Yntis during an attack.
 *
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @const GlennYntisDefeatedState D_800A5BB0
 * @const GlennYntisState_Hit2 D_800A5BB8
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "boss.hh"
extern "C" s32 PlaySoundEffect(u32 id, s32 pan, s32 loop);
struct Glenn : Entity {
    FOE_FIELDS
    BOSS_FIELDS
    GLENN_FIELDS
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
    if (ev == EV_SHOT) {
        pos.x = from->X();
        pos.y = from->Y();
        if (y - pos.y < 40) pos.x = pos.x + 32;
        Particle *burst = new Particle(SPR_OBJECT_RICOCHET_1, pos, flipX, baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        AddEntityToSortedRenderList(g_pGameState, burst);
        result = (s32)this;
    }
    if (!result) result = OnHit(ev, arg, from);
    switch (ev) {
    case EV_ANIM_END:
        if (loops) {
            if (--loops == 0) SetAnimationTargetFrameIndex(this, -1);
        } else if (repeats) {
            repeats--;
            PickAttack();
        } else EntityProcessCallbackQueue(this);
        break;
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case 0x18443181:
            g_pGameState->shake = 20;
            break;
        case 0x0C088092:
        case 0x00088383:
        case 0x8448C1C2: {
            u32 trail;
            if (arg == 0x8448C1C2) trail = SPR_BOSS_YNT_ARM_HIGH;
            else if (arg == 0x0C088092) trail = SPR_BOSS_YNT_ARM_MID;
            else trail = SPR_BOSS_YNT_ARM_LOW;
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
    if (ev == EV_SHOT) {
        u32 image;
        pos.x = from->X();
        pos.y = from->Y();
        if (Y() - pos.y < 40) {
            pos.x = pos.x + 32;
            image = SPR_OBJECT_RICOCHET_1;
        } else {
            PlaySoundEffect(FX_SKULL_SCREAM_01, 0xA0, 0);
            g_pPlayerState->bossHP--;
            if (g_pPlayerState->bossHP == 0) EntitySetState(this, (TickFn)&Glenn::Dying);
            else EntitySetState(this, (TickFn)&Glenn::Reeling);
            image = SPR_FX_EXPLODE_NORMAL;
        }
        Particle *burst = new Particle(image, pos, flipX, baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        AddEntityToSortedRenderList(g_pGameState, burst);
        result = (s32)this;
    }
    if (!result) result = OnHit(ev, arg, from);
    if (ev == EV_ANIM_END) {
        if (loops) {
            if (--loops == 0) SetAnimationTargetFrameIndex(this, -1);
        } else EntityProcessCallbackQueue(this);
    }
    return result;
}
