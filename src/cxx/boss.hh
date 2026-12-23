/*
 * The five bosses, and what the Monkey Mage carries.
 */
#ifndef BOSS_HH
#define BOSS_HH
#include "enemy.hh"

/* Beating a boss: leave for the level it was guarding. */
static inline void BossBeaten(GameState *gs, u8 level) {
    gs->bonusLevel = 1;
    gs->bonusTarget = level;
}
/* The row of hearts for the boss. */
struct BossBar : Entity {
    u8 shown;                               /* 100 */
    BossBar(u32 sprite, s16 dy);
    ~BossBar();
    void Tick() asm("BossHPBarTickCallback");
    s16 PlainX(s16 v) asm("GetWorldPositionX");
    s16 PlainY(s16 v) asm("GetWorldPositionY");
};

/* In all of them: level = where to go once it is beaten. */
struct GlennYntis : Enemy {
    u8 level, loops, repeats, p113;         /* 110 */
    u16 wait; u8 piece, p117; s32 voice;    /* 114, 118 */
    GlennYntis(SpawnDef *s);
    ~GlennYntis();
    void IdleTick() asm("Hazard_TickWithBehaviorTransition");
    s32 OnIdleEvent(u16 ev, s32 arg, Entity *from) asm("GlennYntisEventHandler");
    s32 OnOpenEvent(u16 ev, s32 arg, Entity *from) asm("GlennYntisDamageEventHandler");
    s32 OnAttackEvent(u16 ev, s32 arg, Entity *from) asm("GlennYntisAttackEventHandler");
    s32 OnDyingEvent(u16 ev, u32 arg, Entity *from) asm("GlennYntisDeathEventHandler");
    void Idle() asm("GlennYntisState_Idle");
    void AfterIdle() asm("HazardSelectRandomBehavior");
    void Attacks() asm("GlennYntisSetPhaseFromHP");
    void PickAttack() asm("GlennYntisSelectRandomAnimState");
    void AttackA() asm("GlennYntisIdleAnimState");
    void AttackB() asm("GlennYntisAnimStateB");
    void AttackC() asm("GlennYntisAnimStateC");
    void ShotLow() asm("GlennYntisState_Aggro");
    void ShotHigh() asm("GlennYntisState_Hit1");
    void Hurt() asm("GlennYntisState_Hit2");
    void Dying() asm("GlennYntisDefeatedState");
    void Beaten() asm("GlennYntisVictoryCallback");
    void StopIdleSound() asm("HazardStopSound");
    void StopHitSound() asm("HazardStopSoundAlt");
};
struct ShrineyGuard : Enemy {
    u8 level, loops, wait, stun, rolls, open, p116[2]; /* 110 */
    s32 speed; u8 steps;                    /* 118 */
    ShrineyGuard(SpawnDef *s);
    ~ShrineyGuard();
    void Tick() asm("EnemyUpdateWithCollisionAndDeath");
    void IdleTick() asm("ShrineyGuardIdleTickCallback");
    void StunTick() asm("ShrineyGuardStunTickCallback");
    void Move() asm("ShrineyGuardMoveCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardBossEventHandler");
    s32 OnLoopEvent(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardActiveEventHandler");
    s32 OnRollEvent(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardAttackEventHandler");
    void Choose() asm("BossRandomAttackChoice");
    void WindUp() asm("ShrineyGuardSetAttackState");
    void WindUpTwice() asm("ShrineyGuardSetLoopingAttackState");
    void NextRoll() asm("ShrineyGuardAttackCounterState");
    void Roll() asm("ShrineyGuardAttackAnimState");
    void Stop() asm("ShrineyGuardReadyAttackState");
    void Spit() asm("ShrineyGuardIdleState");
    void Hurt() asm("ShrineyGuardStartLoopingAttackState");
    void Dying() asm("ShrineyGuardDeathState");
    void Beaten() asm("ShrineyGuardDeathCallback");
    void LoseHeart() {
        g_pPlayerState->bossHP--;
        if (g_pPlayerState->bossHP == 0) EntitySetState(this, (TickFn)&ShrineyGuard::Dying);
        else EntitySetState(this, (TickFn)&ShrineyGuard::Hurt);
    }
};
struct JoeHeadJoe : Enemy {
    u8 level, p111; u16 wait;               /* 110 */
    u8 ball, turn, hurt, walking; s32 voice; /* 114, 118 */
    JoeHeadJoe(SpawnDef *s);
    ~JoeHeadJoe();
    void Tick() asm("JoeHeadJoeUpdateWithCollisionCheck");
    void IdleTick() asm("JoeHeadJoe_CheckAttackAndUpdate");
    s32 OnEvent(u16 ev, u32 arg, Entity *from) asm("JoeHeadJoeAttackEventHandler");
    s32 OnEndEvent(u16 ev, u32 arg, Entity *from) asm("JoeHeadJoeBounceEventHandler");
    s32 OnDyingEvent(u16 ev, s32 arg, Entity *from) asm("JoeHeadJoeDeathEventHandler");
    void Idle() asm("JoeHeadJoeSetIdleState");
    void Walk() asm("JoeHeadJoeMoveAndCheckAttack");
    void PickAttack() asm("JoeHeadJoeSelectAttackPattern");
    void RollBall() asm("JoeHeadJoeState_Attack1");
    void ThrowBall() asm("JoeHeadJoeState_Attack2");
    void Hit() asm("JoeHeadJoeState_Hit");
    void Dying() asm("JoeHeadJoeDeathAnimState");
    void Beaten() asm("KloggDeathCallback");
    void IdleVoiceOver() asm("JoeHeadJoeClearVoice");
    void WalkVoiceOver() asm("JoeHeadJoeClearVoiceAlt");
    void LoseHeart() {
        turn = 0;
        g_pPlayerState->bossHP--;
        if (g_pPlayerState->bossHP == 0) EntitySetState(this, (TickFn)&JoeHeadJoe::Dying);
        else EntitySetState(this, (TickFn)&JoeHeadJoe::Hit);
    }
};
/* Klogg stands on nothing, and is not an Enemy. */
struct Klogg : Entity {
    SpawnDef *spawn; u16 timer; u8 level, move; /* 100 */
    s32 velX; u8 stage, p10D[3];            /* 108 */
    s32 voice; u8 piece, p115; u16 quiet;   /* 110 */
    Klogg(SpawnDef *s);
    ~Klogg();
    void Tick() asm("KloggUpdateWithSound");
    void IdleTick() asm("KloggUpdateWithTimer");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("KloggEventHandler");
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from) asm("EntityCollision_EnemyHitWithCallback");
    s32 OnDyingEvent(u16 ev, u32 arg, Entity *from) asm("KloggDeathEventHandler");
    void MoveToTarget() asm("KloggMoveToTargetPosition");
    void Idle() asm("KloggState_Idle");
    void Move() asm("KloggSetMoveState");
    void Throw() asm("KloggSpawnProjectilesCallback");
    void Hit() asm("KloggState_Hit");
    void Dying() asm("KloggDefeatState");
    void Beaten() asm("MonkeyMageDeathCallback");
    void Burst(s16 dx, s16 dy) asm("SpawnParticleAndMenuEntity");
};

/* The Monkey Mage's lightning staff. */
struct Staff : Entity {
    u8 count, gone, timer, p103; Entity *skull; /* 100 */
    s16 homeX, homeY; u8 fading, harm, p10E[2]; /* 108 */
    Staff(s16 px, s16 py);
    ~Staff();
    void MovePath() asm("ApplyAnimationPositionOffsets");
    void Tick() asm("EntityTickWithReadyCheck");
    void TimerTick() asm("EntityTickWithTimer");
    void LightTick() asm("MonkeyMageLightningLightTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MonkeyMageLightningEventHandler");
    s32 OnCountEvent(u16 ev, s32 arg, Entity *from) asm("MonkeyMageLightningEventHandlerWithCounter");
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from) asm("MonkeyMageLightningEventHandlerWithComplete");
    void Idle() asm("MonkeyMageLightningState_Idle");
    void Attack() asm("MonkeyMageLightningState_Attack");
    void AttackWait() asm("MonkeyMageLightningState_AttackWait");
    void Light() asm("MonkeyMageLightningState_Light");
    void Resume() asm("MonkeyMageLightningState_AttackResume");
    void Hit() asm("MonkeyMageLightningState_Hit");
    void GoHome() {
        SetSize(0x10000);
        x = homeX;
        y = homeY;
    }
};
/* The bubble round the Mage. */
struct Shield : Entity {
    u8 off, glow;                           /* 100 */
    Shield(s16 px, s16 py);
    ~Shield();
    void Tick() asm("BackgroundSparkleFadeTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("BackgroundSparkleContactEventHandler");
    void Show() asm("SetEntityAnimationState");
    void Hide() asm("InitBackgroundSparkleRevealState");
    void Glow() asm("StartBackgroundSparkleFade");
    /* The same as Show and Hide, for functions that have them inline. */
    void Appear() {
        ctx->visible = 1;
        off = 0;
        EntitySetRenderFlags(this, 1);
        SetAnimationLoopFrame(this, 0x01084280);
        SetAnimationSpriteCallback(this, 0x02421405);
        SetAnimationFrameIndex(this, 0);
    }
    void Vanish() {
        off = 1;
        SetAnimationTargetFrameIndex(this, -1);
        SetAnimationFrameCallback(this, 0x02421405);
    }
};
struct MonkeyMage : Enemy {
    u8 loops, touchHarm, open, p113;        /* 110 */
    Entity *skulls[6], *held; Staff *staff; Shield *shield; /* 114, 12C */
    u8 falls, step, steps, p13B; Point *path; /* 138 */
    u8 level, p141[3]; s32 voice;           /* 140 */
    MonkeyMage(SpawnDef *s);
    ~MonkeyMage();
    void Tick() asm("MonkeyMageTickCallback");
    void TimerTick() asm("EntityTickWithShortTimer");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MonkeyMageEventHandler");
    s32 OnIdleEvent(u16 ev, s32 arg, Entity *from) asm("MonkeyMageIdleEventHandler");
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from) asm("MonkeyMageEventHandlerWithComplete");
    void Follow() asm("EntityFollowPathTick");
    s16 PlainX(s16 v) asm("GetWorldPositionX");
    s16 PlainY(s16 v) asm("GetWorldPositionY");
    void Idle() asm("MonkeyMageState_Idle");
    void Attack() asm("MonkeyMageState_Attack");
    void Hit() asm("MonkeyMageState_Hit");
    void Recover() asm("MonkeyMageState_HitRecover");
    void Dying() asm("MonkeyMageState_Die");
    void Gone() asm("MonkeyMageState_DeathWait");
    void FallFront() asm("MonkeyMageState_FallFront");
    void FallBack() asm("MonkeyMageState_FallBack");
    void Beaten() asm("MonkeyMageState_DeathEnd");
    void StopVoice() asm("EntityStopSound");
    void TakeSkull() asm("EntitySwapChildPointer");
    s16 NumSkulls() { return 6; }
    void LoseHeart() {
        g_pPlayerState->bossHP--;
        if (g_pPlayerState->bossHP == 0) {
            EntitySetState(this, (TickFn)&MonkeyMage::Dying);
            staff->Send(EV_TAKE, 0, this);
        } else {
            EntitySetState(this, (TickFn)&MonkeyMage::Hit);
            staff->Send(EV_STOMPED, 0, this);
        }
    }
    void CloseShield() {
        if (open) {
            shield->Appear();
            open = 0;
        }
    }
};
/* The smoke that rises from the Mage's body. */
struct DeathSmoke : Entity {
    u8 done, p101[3];                       /* 100 */
    DeathSmoke(Point pos);
    ~DeathSmoke();
    void Tick() asm("ParticleEmitterTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntitySetReadyFlag");
    void MovePath() asm("ApplyAnimationPositionOffsets");
};
#endif
