/*
 * States of the other four bosses.
 *
 * @const GlennYntisState_Aggro D_800A5BA0
 * @const GlennYntisState_Hit1 D_800A5BA8
 * @const ShrineyGuardReadyAttackState D_800A5C08
 * @const JoeHeadJoeState_Attack1 D_800A5C38
 * @const JoeHeadJoeState_Attack2 D_800A5C40
 * @const JoeHeadJoeClearVoice D_800A5C48
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 */
#include "enemy.hh"
#include "asset_names.hh"
#include "events.hh"
#include "boss.hh"
extern "C" {
u8 JoeHeadJoeCheckPlayerInAttackRange(Entity *joe);
extern u8 D_8009BB28[][18];
struct KloggMove { u8 left, right, place; };
extern KloggMove *D_8009BA34[];
extern s16 D_8009B8D8[];
}
/* Nothing sets the result unless he was hit: it returns whatever was there. */
s32 GlennYntis::OnIdleEvent(u16 ev, s32 arg, Entity *from) {
    s32 result;
    Point pos;
    Rect unused;
    if (ev == EV_SHOT) {
        pos.x = from->x;
        pos.y = from->Y();
        if (y - pos.y < 40) {
            EntitySetState(this, (TickFn)&GlennYntis::ShotLow);
            pos.x = pos.x + 32;
        } else {
            EntitySetState(this, (TickFn)&GlennYntis::ShotHigh);
        }
        Particle *burst = new Particle(SPR_OBJECT_RICOCHET_1, pos, flipX, baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        AddEntityToSortedRenderList(g_pGameState, burst);
        result = (s32)this;
    }
    if (!result) result = OnEvent(ev, arg, from);
    return result;
}
void GlennYntis::Dying() {
    BossBeaten(g_pGameState, level);
    hasDebris = 0;
    piece = 0;
    SetEvent((EventFn)&GlennYntis::OnDyingEvent);
    SetTick((TickFn)&GlennYntis::Tick);
    SetEntitySpriteId(this, SPR_YNT_DIE, 1);
    SetRender(0);
    SetQueued((TickFn)&GlennYntis::Beaten);
}
void Klogg::Dying() {
    BossBeaten(g_pGameState, level);
    piece = 0;
    SetEvent((EventFn)&Klogg::OnDyingEvent);
    SetTick((TickFn)&Klogg::Tick);
    SetEntitySpriteId(this, SPR_KLOGG_DIE, 1);
    SetRender(0);
    SetQueued((TickFn)&Klogg::Beaten);
}
void Klogg::MoveToTarget() {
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
void ShrineyGuard::Dying() {
    BossBeaten(g_pGameState, level);
    open = 0;
    harm = 2;
    SetEvent((EventFn)&ShrineyGuard::OnLoopEvent);
    loops = 0;
    SetTick((TickFn)&ShrineyGuard::Tick);
    SetEntitySpriteId(this, SPR_SHRINEY_GUARD_DEATH, 1);
    SetRender(0);
    EntitySetRenderFlags(this, 0);
    SetQueued((TickFn)&ShrineyGuard::Beaten);
}
void ShrineyGuard::Hurt() {
    stun = 5;
    open = 0;
    harm = 2;
    SetEvent((EventFn)&ShrineyGuard::OnLoopEvent);
    loops = 0;
    SetTick((TickFn)&ShrineyGuard::StunTick);
    SetEntitySpriteId(this, SPR_SHRINEY_GUARD_LOOP_START, 1);
    SetRender(0);
    SetQueued((TickFn)&ShrineyGuard::NextRoll);
}
void ShrineyGuard::Move() {
    steps++;
    s32 fx = (x << 16) + xf;
    if (!flipX) fx -= speed;
    else fx += speed;
    x = fx >> 16;
    xf = fx;
    if (steps > 24) {
        speed -= 0x1800;
        if (speed < 0) speed = 0;
        if (speed == 0) EntitySetState(this, (TickFn)&ShrineyGuard::Stop);
    } else {
        speed += 0x8000;
        if (speed > 0x50000) speed = 0x50000;
    }
}
void JoeHeadJoe::Idle() {
    if (!JoeHeadJoeCheckPlayerInAttackRange(this)) {
        walking = 0;
        wait = 40;
        if (!ball) wait = 70;
        if (g_pPlayerState->bossHP >= 2) wait += 30;
        if (g_pPlayerState->bossHP >= 1) wait += 20;
        SetTick((TickFn)&JoeHeadJoe::IdleTick);
        SetEvent((EventFn)&JoeHeadJoe::OnEvent);
        SetEntitySpriteId(this, SPR_BOSS_JOEHEAD_IDLE_1, 1);
        voice = PlayEntityPositionSound(this, FX_BOSS_HEAD_IDLE_01);
        EntitySetCallback(this, (TickFn)&JoeHeadJoe::IdleVoiceOver);
    }
}
void JoeHeadJoe::PickAttack() {
    if (!JoeHeadJoeCheckPlayerInAttackRange(this)) {
        s16 round = 5 - g_pPlayerState->bossHP;
        if (round >= 5) round = 0;
        ball = D_8009BB28[round][turn];
        if (ball == 0) EntitySetState(this, (TickFn)&JoeHeadJoe::RollBall);
        else EntitySetState(this, (TickFn)&JoeHeadJoe::ThrowBall);
        if (++turn >= 18) turn = 0;
    }
}
void JoeHeadJoe::Dying() {
    BossBeaten(g_pGameState, level);
    walking = 0;
    hurt = 1;
    SetTick((TickFn)&JoeHeadJoe::Tick);
    SetEvent((EventFn)&JoeHeadJoe::OnDyingEvent);
    SetEntitySpriteId(this, SPR_BOSS_JOEHEAD_DIE, 1);
    SetQueued((TickFn)&JoeHeadJoe::Beaten);
}
