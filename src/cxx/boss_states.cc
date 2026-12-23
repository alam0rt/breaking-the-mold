/*
 * States of the other four bosses.
 *
 * @const GlennYntisState_Aggro D_800A5BA0
 * @const GlennYntisState_Hit1 D_800A5BA8
 * @const ShrineyGuardReadyAttackState D_800A5C08
 * @const JoeHeadJoeState_Attack1 D_800A5C38
 * @const JoeHeadJoeState_Attack2 D_800A5C40
 * @const JoeHeadJoeClearVoice D_800A5C48
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 */
#include "enemy.hh"
#include "asset_names.hh"
#include "events.hh"
extern "C" {
u8 JoeHeadJoeCheckPlayerInAttackRange(Entity *joe);
extern u8 D_8009BB28[][18];
struct KloggMove { u8 left, right, place; };
extern KloggMove *D_8009BA34[];
extern s16 D_8009B8D8[];
}
/* Beating a boss: leave for the level it was guarding. */
static inline void BossBeaten(GameState *gs, u8 level) {
    gs->bonusLevel = 1;
    gs->bonusTarget = level;
}
struct Glenn : Foe {
    u8 p10C, hasDebris, p10E[2], type, p111[5], step; /* 10D, 110, 116 */
    s32 OnHit(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWalk");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("GlennYntisEventHandler");
    s32 OnDying(u16 ev, s32 arg, Entity *from) asm("GlennYntisDeathEventHandler");
    void Tick() asm("CollectibleTickCallback");
    void Low() asm("GlennYntisState_Aggro");
    void High() asm("GlennYntisState_Hit1");
    void Dying() asm("GlennYntisDefeatedState");
    void Beaten() asm("GlennYntisVictoryCallback");
};
/* Nothing sets the result unless he was hit: it returns whatever was there. */
s32 Glenn::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result;
    Point pos;
    Rect unused;
    if (ev == EV_SHOT) {
        pos.x = from->x;
        pos.y = from->Y();
        if (y - pos.y < 40) {
            EntitySetState(this, (TickFn)&Glenn::Low);
            pos.x = pos.x + 32;
        } else {
            EntitySetState(this, (TickFn)&Glenn::High);
        }
        Particle *burst = new Particle(SPR_OBJECT_RICOCHET_1, pos, flipX, baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        AddEntityToSortedRenderList(g_pGameState, burst);
        result = (s32)this;
    }
    if (!result) result = OnHit(ev, arg, from);
    return result;
}
void Glenn::Dying() {
    BossBeaten(g_pGameState, type);
    hasDebris = 0;
    step = 0;
    SetEvent((EventFn)&Glenn::OnDying);
    SetTick((TickFn)&Glenn::Tick);
    SetEntitySpriteId(this, SPR_YNT_DIE, 1);
    SetRender(0);
    SetQueued((TickFn)&Glenn::Beaten);
}
struct Klogg : Entity {
    SpawnDef *spawn; s16 p104; u8 type, move; s32 velX; u8 stage, p10D[7], step; /* 100 .. 114 */
    s32 OnDying(u16 ev, s32 arg, Entity *from) asm("KloggDeathEventHandler");
    void Tick() asm("KloggUpdateWithSound");
    void Dying() asm("KloggDefeatState");
    void Beaten() asm("MonkeyMageDeathCallback");
    void Move() asm("KloggMoveToTargetPosition");
};
void Klogg::Dying() {
    BossBeaten(g_pGameState, type);
    step = 0;
    SetEvent((EventFn)&Klogg::OnDying);
    SetTick((TickFn)&Klogg::Tick);
    SetEntitySpriteId(this, SPR_KLOGG_DIE, 1);
    SetRender(0);
    SetQueued((TickFn)&Klogg::Beaten);
}
void Klogg::Move() {
    s32 target = D_8009B8D8[D_8009BA34[stage][move].place];
    s32 limit, dist;
    if (x > target) {
        limit = -0x80000;
        velX += -0x10000;
        if (x - target < 16) limit = -(((x - target) & 15) << 14);
        if (velX < limit) velX = limit;
    } else if (x < target) {
        limit = 0x80000;
        velX += 0x10000;
        if (target - x < 16) limit = ((target - x) & 15) << 14;
        if (velX > limit) velX = limit;
    } else goto arrived;
    {
        s32 fx = (x << 16) + xf + velX;
        x = fx >> 16;
        xf = fx;
    }
    return;
arrived:
    EntityProcessCallbackQueue(this);
}
struct Guard : Foe {
    u8 p10C, p10D[3], type, p111, wait, loops, p114, open, p116[2]; s32 speed; u8 steps; /* 110 .. 11C */
    s32 OnActive(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardActiveEventHandler");
    void DyingTick() asm("EnemyUpdateWithCollisionAndDeath");
    void StunTick() asm("ShrineyGuardStunTickCallback");
    void Dying() asm("ShrineyGuardDeathState");
    void Beaten() asm("ShrineyGuardDeathCallback");
    void Hurt() asm("ShrineyGuardStartLoopingAttackState");
    void HurtAgain() asm("ShrineyGuardAttackCounterState");
    void Move() asm("ShrineyGuardMoveCallback");
    void Stop() asm("ShrineyGuardReadyAttackState");
};
void Guard::Dying() {
    BossBeaten(g_pGameState, type);
    open = 0;
    p10C = 2;
    SetEvent((EventFn)&Guard::OnActive);
    p111 = 0;
    SetTick((TickFn)&Guard::DyingTick);
    SetEntitySpriteId(this, SPR_SHRINEY_GUARD_DEATH, 1);
    SetRender(0);
    EntitySetRenderFlags(this, 0);
    SetQueued((TickFn)&Guard::Beaten);
}
void Guard::Hurt() {
    loops = 5;
    open = 0;
    p10C = 2;
    SetEvent((EventFn)&Guard::OnActive);
    p111 = 0;
    SetTick((TickFn)&Guard::StunTick);
    SetEntitySpriteId(this, SPR_SHRINEY_GUARD_LOOP_START, 1);
    SetRender(0);
    SetQueued((TickFn)&Guard::HurtAgain);
}
void Guard::Move() {
    steps++;
    s32 fx = (x << 16) + xf;
    if (!flipX) fx -= speed;
    else fx += speed;
    x = fx >> 16;
    xf = fx;
    if (steps > 24) {
        speed -= 0x1800;
        if (speed < 0) speed = 0;
        if (speed == 0) EntitySetState(this, (TickFn)&Guard::Stop);
    } else {
        speed += 0x8000;
        if (speed > 0x50000) speed = 0x50000;
    }
}
struct Joe : Foe {
    u8 p10C[4], type, p111; u16 wait; u8 ball, turn, p116, p117; s32 voice; /* 110 .. 118 */
    s32 OnAttack(u16 ev, s32 arg, Entity *from) asm("JoeHeadJoeAttackEventHandler");
    s32 OnDying(u16 ev, s32 arg, Entity *from) asm("JoeHeadJoeDeathEventHandler");
    void AttackTick() asm("JoeHeadJoe_CheckAttackAndUpdate");
    void DyingTick() asm("JoeHeadJoeUpdateWithCollisionCheck");
    void Rest() asm("JoeHeadJoeSetIdleState");
    void Choose() asm("JoeHeadJoeSelectAttackPattern");
    void Plain() asm("JoeHeadJoeState_Attack1");
    void Throw() asm("JoeHeadJoeState_Attack2");
    void Done() asm("JoeHeadJoeClearVoice");
    void Dying() asm("JoeHeadJoeDeathAnimState");
    void Beaten() asm("KloggDeathCallback");
};
void Joe::Rest() {
    if (!JoeHeadJoeCheckPlayerInAttackRange(this)) {
        p117 = 0;
        wait = 40;
        if (!ball) wait = 70;
        if (g_pPlayerState->bossHP >= 2) wait += 30;
        if (g_pPlayerState->bossHP >= 1) wait += 20;
        SetTick((TickFn)&Joe::AttackTick);
        SetEvent((EventFn)&Joe::OnAttack);
        SetEntitySpriteId(this, SPR_BOSS_JOEHEAD_IDLE_1, 1);
        voice = PlayEntityPositionSound(this, FX_BOSS_HEAD_IDLE_01);
        EntitySetCallback(this, (TickFn)&Joe::Done);
    }
}
void Joe::Choose() {
    if (!JoeHeadJoeCheckPlayerInAttackRange(this)) {
        s16 round = 5 - g_pPlayerState->bossHP;
        if (round >= 5) round = 0;
        ball = D_8009BB28[round][turn];
        if (ball == 0) EntitySetState(this, (TickFn)&Joe::Plain);
        else EntitySetState(this, (TickFn)&Joe::Throw);
        if (++turn >= 18) turn = 0;
    }
}
void Joe::Dying() {
    BossBeaten(g_pGameState, type);
    p117 = 0;
    p116 = 1;
    SetTick((TickFn)&Joe::DyingTick);
    SetEvent((EventFn)&Joe::OnDying);
    SetEntitySpriteId(this, SPR_BOSS_JOEHEAD_DIE, 1);
    SetQueued((TickFn)&Joe::Beaten);
}
