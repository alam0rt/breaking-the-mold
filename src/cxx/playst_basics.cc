/*
 * The player's simpler states, their ticks and event handlers; and the Halo,
 * the Flighty Bird, the body left behind by a Phart Head, and the overlay
 * shown on climbing poles.
 *
 * @symbol __6EntityUisssUc         InitEntitySprite
 * @symbol __6EntityPUisss          InitEntityWithSprite
 * @symbol _._6Entity               DestroyEntityAndFreeMemory
 * @symbol _vt.10EntityBase         D_80011824
 * @symbol _vt.6TackOn              D_800117E4
 * @symbol __6TackOnP6Player        InitClimbPoleTackOnEntity
 * @symbol _._6TackOn               FinnSubentityDestroyCallback_Vtable0x800117e4
 * @symbol _vt.8LeftBody            D_800117C4
 * @symbol __8LeftBodyssUci         InitPhartHeadBodyEntity
 * @symbol _._8LeftBody             FinnSubentityDestroyCallback_Vtable0x800117c4
 * @symbol _vt.4Halo                D_800117A4
 * @symbol _._4Halo                 EntityDestructor_FreeResourceAt24
 * @symbol _vt.8Follower            D_80011784
 * @symbol _._8Follower             FinnSubentityDestroyCallback_Vtable0x80011784
 * @symbol _vt.5Plain               D_80011824
 * @symbol _._5Plain                FinnSubentityDestroyCallback_Simple
 * @symbol __dl__5PlainPvUi         FreeEntityNoTeardown_8006ed88
 * @switch PlayerEvent_ZoneTriggerHandler jtbl_80011AE4
 * @const PlayerStateInit_Fall D_800A5D30
 * @const PlayerStateInit_HitKnockbackRight D_800A5D50
 * @const PlayerStateInit_HitKnockbackLeft D_800A5D58
 * @const PlayerStateInit_ReturnToPhartHeadBody D_800A5D78
 * @const PlayerState_Death D_800A5D80
 * @const PlayerState_DeathStart D_800A5D98
 * @const PlayerStateInit_Jump D_800A5DB0
 * @const PlayerState_LevelExitTeleporter D_800A5DB8
 * @const PlayerStateInit_EnterLevel D_800A5DC0
 * @const PlayerStateInit_RunStartFromTurn D_800A5DD0
 * @const PlayerStateInit_PhoenixHand D_800A5DD8
 * @const PlayerStateInit_PhartHead D_800A5DE0
 * @const UniverseEnemaActivate D_800A5DE8
 * @const PlayerStateInit_SuperWillie D_800A5DF0
 * @const PlayerStateInit_ClimbPoleStop D_800A5EC0
 * @const PlayerStateInit_ClimbPoleFall D_800A5EF4
 * @const PlayerState_ClearShooting D_800A5F04
 * @const PlayerState_StopSoundAndClear D_800A5F0C
 * @const PlayerState_LevelExitComplete D_800A5F2C
 * @const PlayerDestroyVoiceCallback D_800A5F34
 * @const PlayerState_RemoveAttachedEntity D_800A5F3C
 * @const PlayerState_SuperWillieComplete D_800A5F54
 * @const PlayerCallback_RestoreNormalHitbox D_800A5F5C
 */
#include "game.hh"
#include "Game/entity_events.h"
#include "pad.hh"
#include "asset_names.hh"

struct Follower;
extern "C" {
extern u16 g_GameFlags;
extern u16 runButton asm("D_800A5970");
extern u32 tackOnSprites[] asm("D_8009C254");
s32 PlaySoundEffect(u32 id, s32 pan, s32 flag);
void RemoveEntityFromAllLists(GameState *gs, Entity *e);
void SetAnimationActive(Entity *e, s32 on);
void SetAnimationFrameIndex(Entity *e, s16 frame);
void SetAnimationSpriteFlags(Entity *e, u32 id, u8 f);
void SetAnimationLoopFrame(Entity *e, u32 cue);
void SetAnimationSpriteCallback(Entity *e, u32 cue);
void SetAnimationFrameCallback(Entity *e, u32 cue);
s16 TransformYCoordWithScaleSnapped(Entity *e, s16 y);
void PlayerTickCallback(Player *p);
void PlayerEnterShrinkZone(Player *p);
void PlayerExitShrinkZone(Player *p);
void ClearEntityStateFlag(Follower *f);
void SetEntityStateFlagWithValue(Follower *f, u8 quiet);
}

struct PlayerBasics : Player {
    /* states */
    void KnockedRight() asm("PlayerStateInit_HitKnockbackRight");
    void KnockedLeft() asm("PlayerStateInit_HitKnockbackLeft");
    void BackToBody() asm("PlayerStateInit_ReturnToPhartHeadBody");
    void Die() asm("PlayerState_Death");
    void StartDying() asm("PlayerState_DeathStart");
    void Hurt() asm("PlayerStateInit_Hurt");
    void Jump() asm("PlayerStateInit_Jump");
    void LeaveLevel() asm("PlayerState_LevelExitTeleporter");
    void EnterLevel() asm("PlayerStateInit_EnterLevel");
    void Run() asm("PlayerStateInit_Run");
    void RunOutOfTurn() asm("PlayerStateInit_RunStartFromTurn");
    void DuckIdle() asm("PlayerStateInit_DuckIdle");
    void GetUp() asm("PlayerStateInit_TripGetUp");
    void PoleStop() asm("PlayerStateInit_ClimbPoleStop");
    void PoleFall() asm("PlayerStateInit_ClimbPoleFall");
    void Phoenix() asm("PlayerStateInit_PhoenixHand");
    void PhartHead() asm("PlayerStateInit_PhartHead");
    void Enema() asm("UniverseEnemaActivate");
    void Willie() asm("PlayerStateInit_SuperWillie");
    void WillieRecover() asm("PlayerStateInit_SuperWillieRecover");
    void ExitDone() asm("PlayerState_LevelExitComplete");
    void BlinkDone() asm("PlayerCallback_SetIdleStateCallbacks");
    /* what they call when done */
    void StopShooting() asm("PlayerState_ClearShooting");
    void StopRunSound() asm("PlayerState_StopSoundAndClear");
    void StopPoleSound() asm("PlayerDestroyVoiceCallback");
    void LetGoOfPole() asm("PlayerState_RemoveAttachedEntity");
    void WillieDone() asm("PlayerState_SuperWillieComplete");
    void NormalHitbox() asm("PlayerCallback_RestoreNormalHitbox");
    /* ticks */
    void IdleTick() asm("PlayerState_IdleRandom");
    void CountTick() asm("PlayerState_FrameCountTick");
    /* input */
    void RunStartInput() asm("PlayerCallback_RunStartInputHandler");
    void RunInput() asm("PlayerCallback_RunInputHandler");
    void RunFastInput() asm("PlayerCallback_RunFastInputHandler");
    void PushInput() asm("PlayerCallback_PushWallInputHandler");
    void DuckInput() asm("PlayerCallback_DuckInputHandler");
    void PoleInput() asm("PlayerCallback_ClimbPoleInputHandler");
    void PoleMoveInput() asm("PlayerCallback_ClimbPoleMoveInputHandler");
    /* movement */
    void Walls() asm("PlayerCallback_HorizontalWallCollision");
    void Ride() asm("PlayerCallback_RidingPlatformPhysics");
    void Ground() asm("PlayerCallback_VerticalCollisionCheck");
    void Follow() asm("PlayerCallback_PlatformFollowUpdate");
    void PoleMove() asm("PlayerCallback_ClimbPolePhysics");
    /* events */
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("PlayerEntityEventHandler");
    s32 OnPole(u16 ev, s32 arg, Entity *from) asm("PlayerEntityEventHandlerAlt");
    s32 OnStunned(u16 ev, s32 arg, Entity *from) asm("PlayerEvent_ZoneTriggerHandlerAlt");
    s32 OnRunStart(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_RunStartEventHandler");
    s32 OnShoot(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_ShootEventHandler");
    s32 OnPoleFall(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_ClimbPoleFallEventHandler");
    s32 OnPhoenix(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_PhoenixHandEventHandler");
    s32 OnWillie(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_SuperWillieEventHandler");
    s32 OnWillieRecover(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_SuperWillieRecoverEventHandler");

    void SetState(TickFn t, EventFn e, TickFn i, TickFn r, u32 image) asm("PlayerSetupCallbacksAndSprite");
    void SetTint(u8 r, u8 g, u8 b) {
        rgb[0] = r;
        rgb[1] = g;
        rgb[2] = b;
        ctx->SetColour(rgb[0], rgb[1], rgb[2]);
    }
    /* Hurt in whichever way the player's powerups allow. */
    void HitBy(Entity *enemy) {
        if (g_pPlayerState->powerups & 1) {
            if (enemy->x > x) EntitySetState(this, (TickFn)&PlayerBasics::KnockedLeft);
            else EntitySetState(this, (TickFn)&PlayerBasics::KnockedRight);
        } else if (phartHeadTimer) EntitySetState(this, (TickFn)&PlayerBasics::BackToBody);
        else EntitySetState(this, (TickFn)&PlayerBasics::Die);
    }
};
#define P(f) ((TickFn)&PlayerBasics::f)
#define EV(f) ((EventFn)&PlayerBasics::f)
#define STAND(p) ((TickFn)((p)->plat ? &PlayerBasics::Ride : &PlayerBasics::Walls))
#define WALK(p) ((TickFn)((p)->plat ? &Player::PlayerCallback_WalkingOnPlatform : &Player::PlayerCallback_HandleMovementAndCollision))
#define KNEEL(p) ((TickFn)((p)->plat ? &PlayerBasics::Follow : &PlayerBasics::Ground))
typedef PlayerBasics PB;

extern "C" {
void PlayerClearClimbPoleTackOn(PB *p) {
    g_pGameState->lookBehind = 0;
    if (p->p140) {
        RemoveEntityFromAllLists(g_pGameState, p->p140);
        p->p140 = 0;
    }
}
void PlayerNotifyEntityRelease(PB *p) {
    if (p->plat) {
        s16 speed = p->velY;
        if (p->scaleX == 0x8000) speed = speed >> 1;
        p->plat->Send(EVT_RIDER_DETACH, speed, p);
        p->plat = 0;
    }
}
s32 PlayerProcessEnemyHit(PB *p, Entity *enemy) {
    if (p->invuln) return 0;
    p->HitBy(enemy);
    return 1;
}
void CheckPlayerHitByEnemy(PB *p, Entity *enemy, s32 speed) {
    Rect theirs, ours;
    GetEntityScreenBounds(enemy, &theirs);
    GetEntityScreenBounds(p, &ours);
    if (p->scaleX == 0x8000) speed *= 2;
    s32 reach = (speed >> 16) - 13;
    if (theirs.t - reach < ours.b && p->x >= theirs.l && p->x <= theirs.r) PlayerProcessEnemyHit(p, enemy);
}
}
void PlayerBasics::SetState(TickFn t, EventFn e, TickFn i, TickFn r, u32 image) {
    SetTick(t);
    SetEvent(e);
    SetInput(i);
    SetRender(r);
    SetEntitySpriteId(this, image, 1);
}

extern "C" void ApplyRandomRGBEffect(PB *p) {
    p->savedR = rand();
    p->savedG = rand();
    p->savedB = rand();
    p->p1AE = 1;
}
void PlayerBasics::CountTick() {
    p156++;
    PlayerTickCallback();
}
extern "C" void PlayerState_CooldownTick(PB *p) {
    if (p->timer13C) p->timer13C--;
    PlayerTickCallback(p);
}
extern "C" void PlayerState_FallWithRotation(PB *p) {
    if (p->baseScaleX) p->SetSize(p->baseScaleX - 0xC00);
    p->rotation += 0x20;
    if ((u16)p->rotation >= 0x1000) p->rotation -= 0x1000;
    PlayerTickCallback(p);
}
extern "C" void PlayerState_DebugCameraTick(PB *p) {
    if (!(g_GameFlags & 1)) {
        if (p->spriteId == SPR_KLAY_DIE_FALL) {
            p->ctx->visible = 1;
            EntitySetState(p, P(StartDying));
        } else {
            p->p178 = 0;
            p->ctx->visible = 1;
            EntitySetState(p, P(Jump));
        }
        g_pGameState->canPause = 1;
    }
    if (p->input) (p->*p->input)();
    EntityUpdateCallback(p);
    if (p->invuln) p->invuln--;
}
extern "C" void PlayerState_QueuedCallbackTimer(PB *p) {
    if (p->wakeTimer && --p->wakeTimer == 0) EntityProcessCallbackQueue(p);
    PlayerTickCallback(p);
}
extern "C" void PlayerState_UpdateAttachedEntity(PB *p) {
    PlayerTickCallback(p);
    if (p->attached) {
        p->attached->x = p->x;
        p->attached->y = p->y + p->attachedYOff;
        p->attached->ctx->SetColour(p->rgb[0], p->rgb[1], p->rgb[2]);
        if (p->phartHeadTimer) p->attached->ctx->f38 = 1;
        else p->attached->ctx->f38 = 0;
    }
}
extern "C" s32 PlayerEvent_ZoneTriggerHandler(PB *p, u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EVT_ENTER_SHRINK_ZONE:
        PlayerEnterShrinkZone(p);
        break;
    case EVT_EXIT_SHRINK_ZONE:
        PlayerExitShrinkZone(p);
        break;
    case EVT_LEVEL_EXIT_TELEPORT:
        if (!p->p178 && !p->levelExit) EntitySetState(p, P(LeaveLevel));
        break;
    case EVT_ATTACH_TO_ENTITY:
        p->x = from->x;
        p->y = from->Y() + 0x20;
        EntitySetState(p, P(EnterLevel));
        break;
    case EVT_CAN_INTERACT_QUERY:
        result = !p->p178 && !p->levelExit;
        break;
    }
    return result;
}
extern "C" s32 PlayerCallback_EventHandlerWithQueue(PB *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnEvent(ev, arg, from);
    if (ev == EVT_ANIM_END) EntityProcessCallbackQueue(p);
    return result;
}
extern "C" s32 PlayerCallback_CollisionHandlerWithQueue(PB *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->PlayerEntityCollisionHandler(ev, arg, from);
    if (ev == EVT_ANIM_END) EntityProcessCallbackQueue(p);
    return result;
}
extern "C" s32 PlayerBounceCallback(PB *p, u16 ev, s32 arg, Entity *from) {
    s32 result = PlayerCallback_CollisionHandlerWithQueue(p, ev, arg, from);
    if (ev == EVT_ANIM_FRAME && arg == 0x1A800898) {
        p->landingTimer = 5;
        p->cushion = -0x1200;
        p->bounceLock = 0;
        p->jumpHold = 0;
        p->altSpeed = 0;
        p->velY -= 0x60000;
        if (p->velY < -0x90000) p->velY = -0x90000;
        p->SetRender(P(PlayerCallback_FallingPhysicsMain));
        PlayerNotifyEntityRelease(p);
    }
    return result;
}
extern "C" s32 PlayerCallback_EventHandlerAltWithQueue(PB *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnPole(ev, arg, from);
    if (ev == EVT_ANIM_END) EntityProcessCallbackQueue(p);
    return result;
}
s32 PlayerBasics::OnPoleFall(u16 ev, s32 arg, Entity *from) {
    s32 result = PlayerEntityCollisionHandler(ev, arg, from);
    switch (ev) {
    case EVT_ANIM_FRAME:
        if (arg == 0x50900004) PlayerClearClimbPoleTackOn(this);
        break;
    case EVT_ANIM_END:
        SetEvent(EV(PlayerEntityCollisionHandler));
        SetEntitySpriteId(this, SPR_KLAY_FALL, 1);
        SetAnimationLoopFrame(this, 0x01084280);
        SetAnimationFrameCallback(this, 0x01084280);
        break;
    }
    return result;
}
s32 PlayerBasics::OnRunStart(u16 ev, s32 arg, Entity *from) {
    s32 result = ::PlayerCallback_EventHandlerWithQueue(this, ev, arg, from);
    if (ev == EVT_ANIM_FRAME && arg == 0x1210CD03) {
        u16 ahead = PADLright;
        if (flipX) ahead = PADLleft;
        if (pInput->held & ahead) EntitySetState(this, P(RunOutOfTurn));
    }
    return result;
}
extern "C" s32 PlayerCallback_ChuteCloseEventHandler(PB *p, u16 ev, s32 arg, Entity *from) {
    s32 result = PlayerCallback_CollisionHandlerWithQueue(p, ev, arg, from);
    if (ev == EVT_ANIM_FRAME && arg == 0x10022814) SetEntityStateFlagWithValue((Follower *)p->bird, 1);
    return result;
}

/* L1, L2, R1 and R2 each use a powerup; a sound says there is none left. */
extern "C" s32 TryActivatePowerup(PB *p) {
    u8 none = 0;
    if (p->pInput->pressed & PADL1) {
        if (g_pPlayerState->phoenixHands) {
            EntitySetState(p, P(Phoenix));
            return 1;
        }
        none = 1;
    } else if (p->pInput->pressed & PADL2) {
        if (!p->plat && g_pPlayerState->phartHeads) {
            EntitySetState(p, P(PhartHead));
            return 1;
        }
        none = 1;
    } else if (p->pInput->pressed & PADR1) {
        if (g_pPlayerState->universeEnemas) {
            EntitySetState(p, P(Enema));
            return 1;
        }
        none = 1;
    } else if (p->pInput->pressed & PADR2) {
        if (g_pPlayerState->superWillies) {
            EntitySetState(p, P(Willie));
            return 1;
        }
        none = 1;
    }
    if (none) PlayEntityPositionSound(p, FX_BUTTON_BUZZER);
    return 0;
}
extern "C" void PlayerPlaySoundOnDirectionInput(PB *p) {
    u8 none = 0;
    if (p->pInput->pressed & PADL1) none = 1;
    else if (p->pInput->pressed & PADL2) none = 1;
    else if (p->pInput->pressed & PADR1) none = 1;
    else if (p->pInput->pressed & PADR2) none = 1;
    if (none) PlayEntityPositionSound(p, FX_BUTTON_BUZZER);
}

extern "C" void ApplyEntityPositionUpdate(Entity *e) {
    s32 fx = (e->x << 16) + e->xf;
    s32 fy = (e->y << 16) + e->yf;
    if (e->flipX) fx -= e->stepX; else fx += e->stepX;
    if (e->flipY) fy -= e->stepY; else fy += e->stepY;
    e->x = fx >> 16;
    e->y = fy >> 16;
    e->xf = fx;
    e->yf = fy;
}
void PlayerBasics::PoleMove() {
    ApplyEntityPositionUpdate(this);
    if (stepY < 0) {
        u8 tile = EntityApplyMovementCallbacks(this, x, y - 0x40);
        if (Lethal(&tile)) {
            PlayerClearClimbPoleTackOn(this);
            PlayerProcessBounceCollision(this, tile);
        } else if (tile != 0x7D) {
            y = TransformYCoordWithScaleSnapped(this, y - 0x30) + 0x40;
            yf = 0;
            EntitySetState(this, P(PoleStop));
        }
    } else {
        u8 tile = EntityApplyMovementCallbacks(this, x, y);
        if (Lethal(&tile)) {
            PlayerClearClimbPoleTackOn(this);
            PlayerProcessBounceCollision(this, tile);
        } else if (tile != 0x7D) EntitySetState(this, P(PoleFall));
    }
}
extern "C" void PlayerCallback_ElevatorPhysics(PB *p) {
    s32 fy = (p->y << 16) + p->yf;
    if (EntityApplyMovementCallbacks(p, p->x, p->y) == 0x53) {
        p->velY -= 0x5000;
        if (p->velY < -0x80000) p->velY = -0x80000;
    } else EntitySetState(p, P(Fall));
    fy += p->velY;
    p->y = fy >> 16;
    p->yf = fy;
}

extern "C" void PlayerStateInit_Idle(PB *p) {
    p->fidgetShort = (rand() & 0x7F) + 0x30;
    p->fidgetLong = (rand() & 0xFF) + 0x100;
    p->velY = 0;
    p->carryX = 0;
    p->SetState(P(IdleTick), EV(OnEvent), P(PlayerCallback_IdleInputHandler), STAND(p), SPR_KLAY_IDLE_NORMAL);
}
extern "C" void PlayerState_IdleLookAround(PB *p) {
    p->SetState(P(PlayerTickCallback), EV(PlayerCallback_EventHandlerWithQueue), P(PlayerCallback_IdleInputHandler), STAND(p), SPR_KLAYMEN_IDLEBLINK_ANIM);
    p->SetQueued(P(BlinkDone));
}
extern "C" void PlayerState_UpdateTPageAndHideHalo(PB *p) {
    p->ctx->SetBlend(0);
    Particle *glow = (Particle *)p->attached;
    if (glow) {
        glow->p100 = 1;
        EntitySetRenderFlags(glow, 1);
        p->attached = 0;
    }
}
extern "C" void PlayerStateInit_RunStart(PB *p) {
    p->p156 = 0;
    p->SetState(P(PlayerTickCallback), EV(PlayerCallback_EventHandlerWithQueue), P(RunStartInput), WALK(p), SPR_KLAY_RUN_START);
    p->SetQueued(P(Run));
}
extern "C" void PlayerStateInit_Turn(PB *p) {
    p->p156 = 0;
    p->SetState(P(PlayerTickCallback), EV(OnRunStart), P(RunStartInput), WALK(p), SPR_KLAY_TURN);
    p->SetQueued(P(PlayerStateInit_Idle));
}
void PlayerBasics::RunOutOfTurn() {
    p156 = 0;
    SetState(P(PlayerTickCallback), EV(OnRunStart), P(RunStartInput), WALK(this), SPR_KLAY_RUN_START);
    SetAnimationFrameIndex(this, 1);
    SetQueued(P(Run));
}
extern "C" void PlayerStateInit_ContinueShootRunning(PB *p) {
    p->shotY = -0x28;
    p->velY = 0;
    p->p156 = 0;
    p->isShooting = 1;
    p->SetTick(P(PlayerTickCallback));
    p->SetEvent(EV(OnShoot));
    p->SetInput(P(RunStartInput));
    if (p->plat) p->SetRender(P(PlayerCallback_WalkingOnPlatform));
    else p->SetRender(P(PlayerCallback_HandleMovementAndCollision));
    SetAnimationSpriteFlags(p, SPR_KLAY_SHOOT_RUNNING, 1);
    p->SetQueued(P(Run));
    EntitySetCallback(p, P(StopShooting));
}
void PlayerBasics::Run() {
    velY = 0;
    if (spriteId == SPR_KLAY_RUN_FAST || spriteId == SPR_KLAY_SHOOT_RUNNING) p156 = 12;
    else p156 = 0;
    velY = 0;
    SetState(P(CountTick), EV(OnEvent), P(RunInput), WALK(this), SPR_KLAY_RUN_NORMAL);
}
extern "C" void PlayerStateInit_ContinueShootStandingFromRun(PB *p) {
    p->shotY = -0x28;
    p->isShooting = 1;
    p->carryX = 0;
    p->SetTick(P(PlayerTickCallback));
    p->SetEvent(EV(OnShoot));
    p->SetInput(P(PlayerCallback_IdleInputHandler));
    if (p->plat) p->SetRender(P(Ride));
    else p->SetRender(P(Walls));
    SetAnimationSpriteFlags(p, SPR_KLAY_SHOOT_STANDING, 1);
    p->SetQueued(P(PlayerStateInit_Idle));
    EntitySetCallback(p, P(StopShooting));
}
extern "C" void PlayerStateInit_RunFast(PB *p) {
    StopSPUVoice(p->soundHandle);
    p->soundHandle = PlayEntityPositionSound(p, FX_KLAY_RUN_FAST);
    p->p156 = 12;
    p->SetState(P(PlayerTickCallback), EV(OnEvent), P(RunFastInput), WALK(p), SPR_KLAY_RUN_FAST);
    EntitySetCallback(p, P(StopRunSound));
}
void PlayerBasics::StopRunSound() {
    StopSPUVoice(soundHandle);
    soundHandle = -1;
}
extern "C" void PlayerStateInit_PushWall(PB *p) {
    p->p156 = 12;
    p->velY = 0;
    p->SetState(P(PlayerTickCallback), EV(OnEvent), P(PushInput), WALK(p), SPR_KLAY_PUSH_WALL);
    SetAnimationSpriteCallback(p, 0x02421405);
    SetAnimationLoopFrame(p, FX_KLAY_FOOTSTEP_LEFT_NORMAL);
    SetAnimationFrameIndex(p, 0);
}
extern "C" void PlayerStateInit_PushWallRelease(PB *p) {
    p->p156 = 12;
    p->velY = 0;
    p->SetState(P(PlayerTickCallback), EV(PlayerCallback_EventHandlerWithQueue), P(PlayerCallback_IdleInputHandler), STAND(p), SPR_KLAY_PUSH_WALL);
    SetAnimationFrameIndex(p, 14);
    p->SetQueued(P(PlayerStateInit_Idle));
}
extern "C" void PlayerStateInit_CrouchSlide(PB *p) {
    p->SetState(P(PlayerTickCallback), EV(PlayerCallback_EventHandlerWithQueue), 0, P(PlayerCallback_HandleMovementAndCollision), 0x4A298690);
    p->SetQueued(P(GetUp));
}
extern "C" void PlayerStateInit_TripStunned(PB *p) {
    p->loops = 3;
    p->SetState(P(PlayerTickCallback), EV(OnStunned), P(PlayerCallback_IdleInputHandler), P(PlayerCallback_HandleMovementAndCollision), SPR_KLAY_RUN_TRIP_STUNNED);
    p->SetQueued(P(GetUp));
}
void PlayerBasics::GetUp() {
    SetState(P(PlayerTickCallback), EV(PlayerCallback_EventHandlerWithQueue), P(PlayerCallback_IdleInputHandler), P(PlayerCallback_HandleMovementAndCollision), SPR_KLAY_RUN_TRIP_GET_UP);
    SetQueued(P(PlayerStateInit_Idle));
}
extern "C" void PlayerStateInit_Land(PB *p) {
    p->velY = 0;
    p->carryX = 0;
    u32 image = p->spriteId == SPR_KLAY_FALL ? SPR_KLAY_LAND_FROM_FALL : SPR_KLAY_LAND_NORMAL;
    p->SetState(P(PlayerTickCallback), EV(PlayerCallback_EventHandlerWithQueue), P(PlayerCallback_IdleInputHandler), STAND(p), image);
    p->SetQueued(P(PlayerStateInit_Idle));
}
extern "C" void PlayerStateInit_ContinueShootStandingFromAir(PB *p) {
    p->shotY = -0x28;
    p->isShooting = 1;
    p->carryX = 0;
    p->velY = 0;
    p->SetTick(P(PlayerTickCallback));
    p->SetEvent(EV(OnShoot));
    p->SetInput(P(PlayerCallback_IdleInputHandler));
    if (p->plat) p->SetRender(P(Ride));
    else p->SetRender(P(Walls));
    SetAnimationSpriteFlags(p, SPR_KLAY_SHOOT_STANDING, 1);
    p->SetQueued(P(PlayerStateInit_Idle));
    EntitySetCallback(p, P(StopShooting));
}
extern "C" void PlayerState_ClearBounceFlag(PB *p) { g_pGameState->bouncing = 0; }
extern "C" void PlayerState_ClearBounceAndShooting(PB *p) {
    g_pGameState->bouncing = 0;
    p->isShooting = 0;
}
extern "C" void PlayerStateInit_ShootStanding(PB *p) {
    p->shotY = -0x28;
    p->isShooting = 1;
    p->shotQueued = 0;
    p->carryX = 0;
    p->SetState(P(PlayerTickCallback), EV(OnShoot), P(PlayerCallback_IdleInputHandler), STAND(p), SPR_KLAY_SHOOT_STANDING);
    p->SetQueued(P(PlayerStateInit_Idle));
    EntitySetCallback(p, P(StopShooting));
}
extern "C" void PlayerStateInit_ShootRunning(PB *p) {
    p->shotY = -0x28;
    p->isShooting = 1;
    p->shotQueued = 0;
    p->SetState(P(PlayerTickCallback), EV(OnShoot), P(RunStartInput), WALK(p), SPR_KLAY_SHOOT_RUNNING);
    p->SetQueued(P(Run));
    EntitySetCallback(p, P(StopShooting));
}
extern "C" void PlayerStateInit_ShootDucking(PB *p) {
    p->shotY = -0x17;
    p->isShooting = 1;
    p->shotQueued = 0;
    p->SetState(P(PlayerTickCallback), EV(OnShoot), P(DuckInput), STAND(p), SPR_KLAY_SHOOT_DUCKING);
    p->SetQueued(P(DuckIdle));
    EntitySetCallback(p, P(StopShooting));
}
void PlayerBasics::StopShooting() { isShooting = 0; }
void PlayerBasics::ExitDone() {
    SetAnimationTargetFrameIndex(this, frame);
    EntitySetRenderFlags(this, 0);
    g_pGameState->playerDead = 1;
    p159 = 1;
}
extern "C" void PlayerStateInit_DuckDown(PB *p) {
    p->carryX = 0;
    p->SetState(P(PlayerTickCallback), EV(PlayerCallback_EventHandlerWithQueue), P(DuckInput), STAND(p), SPR_KLAY_DUCK_DOWN);
    p->SetQueued(P(DuckIdle));
}
void PlayerBasics::DuckIdle() { SetState(P(PlayerTickCallback), EV(OnEvent), P(DuckInput), STAND(this), SPR_KLAY_DUCK_IDLE); }
extern "C" void PlayerStateInit_DuckTurn(PB *p) {
    p->SetState(P(PlayerTickCallback), EV(PlayerCallback_EventHandlerWithQueue), P(DuckInput), STAND(p), SPR_KLAY_DUCK_TURN);
    p->SetQueued(P(DuckIdle));
}
extern "C" void PlayerStateInit_DuckGetUp(PB *p) {
    p->SetState(P(PlayerTickCallback), EV(PlayerCallback_EventHandlerWithQueue), P(PlayerCallback_IdleInputHandler), STAND(p), SPR_KLAY_DUCK_GET_UP);
    p->SetQueued(P(PlayerStateInit_Idle));
}

/* Thrown one way or another by what hurt the player. */
extern "C" void PlayerStateInit_HurtKnockbackUp(PB *p) {
    p->landingTimer = 8;
    p->bounceLock = 8;
    p->altSpeed = 0;
    p->velY = -0x24000;
    p->jumpHold = 8;
    p->Hurt();
}
extern "C" void PlayerStateInit_HurtKnockbackUpRight(PB *p) {
    p->landingTimer = 8;
    p->bounceLock = 8;
    p->flipX = 1;
    p->altSpeed = 0x28000;
    p->velY = -0x24000;
    p->jumpHold = 8;
    p->Hurt();
}
void PlayerBasics::KnockedRight() {
    landingTimer = 4;
    bounceLock = 4;
    flipX = 1;
    altSpeed = 0x28000;
    velY = -0x24000;
    jumpHold = 10;
    Hurt();
}
extern "C" void PlayerStateInit_HurtKnockbackDownRight(PB *p) {
    p->landingTimer = 0;
    p->bounceLock = 0;
    p->flipX = 1;
    p->altSpeed = 0x28000;
    p->velY = 0x24000;
    p->jumpHold = 8;
    p->Hurt();
}
extern "C" void PlayerStateInit_HurtKnockbackDown(PB *p) {
    p->landingTimer = 0;
    p->bounceLock = 0;
    p->altSpeed = 0;
    p->velY = 0x24000;
    p->jumpHold = 8;
    p->Hurt();
}
extern "C" void PlayerStateInit_HurtKnockbackDownLeft(PB *p) {
    p->landingTimer = 0;
    p->bounceLock = 0;
    p->flipX = 0;
    p->altSpeed = -0x28000;
    p->velY = 0x24000;
    p->jumpHold = 8;
    p->Hurt();
}
void PlayerBasics::KnockedLeft() {
    landingTimer = 4;
    bounceLock = 4;
    flipX = 0;
    altSpeed = -0x28000;
    velY = -0x24000;
    jumpHold = 10;
    Hurt();
}
extern "C" void PlayerStateInit_HurtKnockbackUpLeft(PB *p) {
    p->landingTimer = 8;
    p->bounceLock = 8;
    p->flipX = 0;
    p->altSpeed = -0x28000;
    p->velY = -0x24000;
    p->jumpHold = 8;
    p->Hurt();
}
extern "C" void PlayerState_TransitionToLevelExit(PB *p) { EntitySetState(p, P(ExitDone)); }

extern "C" void PlayerStateInit_ClimbPoleIdle(PB *p) { p->SetState(P(PlayerTickCallback), EV(OnPole), P(PoleInput), 0, SPR_KLAY_CLIMB_POLE_IDLE); }
extern "C" void PlayerStateInit_ClimbPoleUp(PB *p) { p->SetState(P(PlayerTickCallback), EV(OnPole), P(PoleMoveInput), P(PoleMove), SPR_KLAY_CLIMB_POLE_UP); }
extern "C" void PlayerStateInit_ClimbPoleDown(PB *p) {
    StopSPUVoice(p->soundHandle);
    p->soundHandle = PlaySoundEffect(FX_KLAY_CLIMB_POLE_DOWN, 0xA0, 0);
    p->SetState(P(PlayerTickCallback), EV(OnPole), P(PoleMoveInput), P(PoleMove), SPR_KLAY_CLIMB_POLE_DOWN);
    EntitySetCallback(p, P(StopPoleSound));
}
void PlayerBasics::StopPoleSound() { StopSPUVoice(soundHandle); }
void PlayerBasics::PoleFall() {
    if (pInput->held & runButton) maxVel = 0x38000;
    else maxVel = 0x28000;
    landingTimer = 0;
    bounceLock = 0;
    jumpHold = 0;
    altSpeed = 0;
    cushion = 0;
    velX = 0;
    timer13C = 0;
    if (velY < -0x90000) velY = -0x90000;
    SetState(P(PlayerState_CooldownTick), EV(OnPoleFall), P(PlayerCallback_JumpInputAndCounters), P(PlayerCallback_FallingPhysicsMain), SPR_KLAY_CLIMB_POLE_FALL);
    EntitySetCallback(this, P(LetGoOfPole));
}
void PlayerBasics::LetGoOfPole() { PlayerClearClimbPoleTackOn(this); }

void PlayerBasics::Phoenix() {
    carryX = 0;
    SetState(P(PlayerTickCallback), EV(OnPhoenix), 0, STAND(this), SPR_KLAY_PU_BIRD_THING);
    SetQueued(P(PlayerStateInit_Idle));
}
extern "C" void PlayerState_PhartHeadComplete(PB *p) {
    g_pGameState->freezeWorld = 0;
    if (!p->invuln) p->invuln = 1;
}
extern "C" void PlayerStateInit_SuperWillieLand(PB *p) {
    p->SetState(P(PlayerTickCallback), EV(OnWillie), 0, KNEEL(p), SPR_KLAY_LAND_NORMAL);
    p->SetQueued(P(WillieRecover));
}
void PlayerBasics::WillieRecover() {
    SetState(P(PlayerTickCallback), EV(OnWillieRecover), 0, KNEEL(this), SPR_KLAY_IDLE_NORMAL);
    EntitySetCallback(this, P(WillieDone));
    SetQueued(P(PlayerStateInit_Idle));
}
void PlayerBasics::WillieDone() {
    g_pGameState->freezeWorld = 0;
    if (!invuln) invuln = 1;
}
extern "C" void PlayerStateInit_ChuteFloat(PB *p) {
    ClearEntityStateFlag((Follower *)p->bird);
    p->drifting = 1;
    g_pGameState->bouncing = 0;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x10;
    p->SetState(P(PlayerState_CooldownTick), EV(PlayerEntityCollisionHandler), P(PlayerCallback_JumpInputAndCounters), P(PlayerCallback_FallingPhysicsMain), SPR_KLAY_FLIGHTY_FLOAT);
    EntitySetCallback(p, P(NormalHitbox));
}
void PlayerBasics::NormalHitbox() {
    SetEntityStateFlagWithValue((Follower *)bird, 0);
    drifting = 0;
    g_pGameState->bouncing = 0;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x30;
}

/* Drawn over the player on a climbing pole. */
struct TackOn : Entity {
    Player *owner;                          /* 100 */
    void Tick() asm("ClimbPoleTackOnTickCallback");
    TackOn(Player *p);
    ~TackOn();
};
TackOn::TackOn(Player *p) : Entity(tackOnSprites, 0x424, 0, 0) {
    owner = p;
    allocSize = 1001;
    SetTick((TickFn)&TackOn::Tick);
    SetXform((CoordFn)&Placed::ScaleX);
    SetYform((CoordFn)&Placed::ScaleY);
}
/* The body, while the player is a Phart Head. */
struct LeftBody : Entity { LeftBody(s16 px, s16 py, u8 left, s32 scale); ~LeftBody(); };
LeftBody::LeftBody(s16 px, s16 py, u8 left, s32 scale) : Entity(SPR_KLAY_PU_FARTHEAD, 999, px, py, 0) {
    allocSize = 1001;
    flipX = left;
    if (scale != 0x10000) {
        SetSize(scale);
        scaleX = scale;
        scaleY = scale;
        SetXform((CoordFn)&Placed::ScaleX);
        SetYform((CoordFn)&Placed::ScaleY);
    }
    SetAnimationFrameCallback(this, 0x182D840C);
    EntitySetRenderFlags(this, 0);
}

struct Star : Drawable { u8 p10[0x1D0], size, p1E1[6], moving; }; /* 1E0, 1E7 */
struct Halo : EntityBase { Entity *owner; s16 x, y; Star *star; s32 scale; u8 done; ~Halo(); }; /* 1C .. 2C */
Halo::~Halo() { FreeFromHeap(g_pBlbHeapBase, star, 0, 0); }
static inline s32 CamY() { return g_pGameState->camY; }
extern "C" {
void FinnSubentityUpdatePositionFromParent(Halo *h) {
    h->scale = h->owner->scaleX;
    h->x = h->owner->x;
    Rect box = h->owner->Box();
    s32 top = (u16)box.t;
    h->y = h->owner->Y() + top;
    if (h->done) h->star->visible = 0;
}
void FinnRenderCallback_ProjectToScreen(Halo *h) {
    if (h->scale == 0x10000) {
        h->star->d00 = h->x - g_pGameState->CamX();
        h->star->d02 = h->y - CamY();
    } else {
        h->star->d00 = ((h->x * h->scale) >> 16) - g_pGameState->CamX();
        h->star->d02 = ((h->y * h->scale) >> 16) - CamY();
    }
    h->star->moving = 1;
}
void FinnDispatchGsEventOnFlag(Halo *h) { if (h->done) g_pGameState->Send(EVT_GAME_NOTIFY, (s32)h->star, (Entity *)h); }
}

/* The Flighty Bird: trails behind the player until it is needed. */
struct Follower : Entity { u8 p100[13], show, shown, quiet; ~Follower(); }; /* 10D .. 10F */
extern "C" {
s32 FinnSubEvent_ProcessQueueOnReady(Follower *f, u16 ev) {
    if (ev == EVT_ANIM_END) EntityProcessCallbackQueue(f);
    return 0;
}
/* Called without a bird too. On the PlayStation that writes to address 0,
 * which is harmless there. */
void ClearEntityStateFlag(Follower *f) {
#ifdef TARGET_PC
    if (!f) return;
#endif
    f->show = 0;
}
void SetEntityStateFlagWithValue(Follower *f, u8 quiet) {
    f->quiet = quiet;
    f->show = 1;
}
void FinnSubState_SetIdleSpriteAndPause(Follower *f) {
    f->SetEvent(0);
    SetEntitySpriteId(f, SPR_OBJECT_FLIGHTY_BIRD_FLY, 1);
    if (!f->shown) SetAnimationActive(f, 0);
}
}
Follower::~Follower() { }
extern "C" {
void SetFinnPointerSmallFlag(Halo *h) { h->done = 1; }
void ArmFinnPointerTargetTimer(Halo *h) { h->star->size = 0x20; }
Star *GetFinnPointerTarget(Halo *h) { return h->star; }
}
LeftBody::~LeftBody() { }
TackOn::~TackOn() { }
extern "C" {
void SetPlayerFireHeadsCheatFlag(Player *p) { p->fireHeads = 1; }
void SetPlayerShrinkFlag(Player *p) { p->p1B0 = 1; }
void SetPlayerParticleFlag(Player *p) { p->p1AF = 1; }
u8 IsNonzeroAndBelow60(Player *p, u8 tile) { return IsSolid(tile); }
void SetFinnPairValue(Player *p, TickFn input) { p->input = input; }
void GetPlayerCurrentRGB(Player *p, u8 *r, u8 *g, u8 *b) {
    *r = p->rgb[0];
    *g = p->rgb[1];
    *b = p->rgb[2];
}
void SetPlayerCurrentRGB(PB *p, u8 r, u8 g, u8 b) { p->SetTint(r, g, b); }
Pad *GetFinnStateValue(Player *p) { return p->pInput; }
void SetFinnStateValue(Player *p, Pad *pad) { p->pInput = pad; }
void FinnNoopCallback_8006ED44(void) { }
void FinnNoopCallback_8006ED4C(void) { }
}

/* EntityBase with its delete operator called, not inlined. */
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
