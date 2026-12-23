/*
 * The player's simpler states, their ticks and event handlers; and the Halo,
 * the Flighty Bird, the body left behind by a Phart Head, and the overlay
 * shown on climbing poles.
 *
 * @symbol __6EntityUisssUc     InitEntitySprite
 * @symbol __6EntityPUisss      InitEntityWithSprite
 * @symbol _._6Entity           DestroyEntityAndFreeMemory
 * @symbol _vt.10EntityBase     D_80011824
 * @symbol _vt.9PoleFront       D_800117E4
 * @symbol __9PoleFrontP6Player InitClimbPoleTackOnEntity
 * @symbol _._9PoleFront        FinnSubentityDestroyCallback_Vtable0x800117e4
 * @symbol _vt.8LeftBody        D_800117C4
 * @symbol __8LeftBodyssUci     InitPhartHeadBodyEntity
 * @symbol _._8LeftBody         FinnSubentityDestroyCallback_Vtable0x800117c4
 * @symbol _vt.4Halo            D_800117A4
 * @symbol _._4Halo             EntityDestructor_FreeResourceAt24
 * @symbol _vt.10PlayerBird     D_80011784
 * @symbol _._10PlayerBird      FinnSubentityDestroyCallback_Vtable0x80011784
 * @symbol _vt.5Plain           D_80011824
 * @symbol _._5Plain            FinnSubentityDestroyCallback_Simple
 * @symbol __dl__5PlainPvUi     FreeEntityNoTeardown_8006ed88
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
#include "pad.hh"
#include "asset_names.hh"
#include "events.hh"
#include "effects.hh"
#include "player_parts.hh"
#include "player_states.hh"

extern "C" {
extern "C" u16 g_GameFlags;
extern u32 tackOnSprites[] asm("D_8009C254");
}

#define P(f) ((TickFn)&Player::f)
#define EV(f) ((EventFn)&Player::f)
#define STAND(p) ((TickFn)((p)->plat ? &Player::RidePlatform : &Player::WallMove))
#define WALK(p) ((TickFn)((p)->plat ? &Player::WalkOnPlatform : &Player::GroundMove))
#define KNEEL(p) ((TickFn)((p)->plat ? &Player::FollowPlatform : &Player::StickToGround))

void Player::DropPoleFront() {
    g_pGameState->lookBehind = 0;
    if (poleFront) {
        g_pGameState->Remove(poleFront);
        poleFront = 0;
    }
}
void Player::LetGoOfPlatform() {
    if (plat) {
        s16 speed = velY;
        if (scaleX == 0x8000) speed = speed >> 1;
        plat->Send(EV_RIDER_OFF, speed, this);
        plat = 0;
    }
}
s32 Player::HurtBy(Entity *enemy) {
    if (invuln) return 0;
    HitBy(enemy);
    return 1;
}
void Player::PushedBy(Entity *enemy, s32 speed) {
    Rect theirs, ours;
    enemy->GetScreenBox(&theirs);
    GetScreenBox(&ours);
    if (scaleX == 0x8000) speed *= 2;
    s32 reach = (speed >> 16) - 13;
    if (theirs.t - reach < ours.b && x >= theirs.l && x <= theirs.r) HurtBy(enemy);
}
void Player::Setup(TickFn t, EventFn e, TickFn i, TickFn r, u32 image) {
    SetTick(t);
    SetEvent(e);
    SetInput(i);
    SetRender(r);
    SetSprite(image, 1);
}

void Player::RandomTint() {
    savedR = rand();
    savedG = rand();
    savedB = rand();
    keepTint = 1;
}
void Player::CountTick() {
    runTicks++;
    Tick();
}
void Player::CooldownTick() {
    if (timer13C) timer13C--;
    Tick();
}
void Player::SpinTick() {
    if (baseScaleX) SetSize(baseScaleX - 0xC00);
    rotation += 0x20;
    if ((u16)rotation >= 0x1000) rotation -= 0x1000;
    Tick();
}
void Player::DebugTick() {
    if (!(g_GameFlags & 1)) {
        if (spriteId == SPR_KLAY_DIE_FALL) {
            ctx->visible = 1;
            SetState(P(StartDying));
        } else {
            dying = 0;
            ctx->visible = 1;
            SetState(P(Jump));
        }
        g_pGameState->canPause = 1;
    }
    if (input) (this->*input)();
    Update();
    if (invuln) invuln--;
}
void Player::WaitTick() {
    if (wakeTimer && --wakeTimer == 0) ProcessQueue();
    Tick();
}
void Player::AttachedTick() {
    Tick();
    if (attached) {
        attached->x = x;
        attached->y = y + attachedYOff;
        attached->ctx->SetColour(rgb[0], rgb[1], rgb[2]);
        if (phartHeadTimer) attached->ctx->ghost = 1;
        else attached->ctx->ghost = 0;
    }
}
s32 Player::OnZoneTrigger(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHRINK:
        Shrink();
        break;
    case EV_UNSHRINK:
        Unshrink();
        break;
    case EV_DISAPPEAR:
        if (!dying && !levelExit) SetState(P(LeaveLevel));
        break;
    case EV_APPEAR:
        x = from->x;
        y = from->Y() + 0x20;
        SetState(P(EnterLevel));
        break;
    case EV_CAN_LEAVE:
        result = !dying && !levelExit;
        break;
    }
    return result;
}
s32 Player::OnEventClip(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
s32 Player::OnAirEventClip(u16 ev, s32 arg, Entity *from) {
    s32 result = OnAirEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
s32 Player::OnBounce(u16 ev, s32 arg, Entity *from) {
    s32 result = OnAirEventClip(ev, arg, from);
    if (ev == EV_ANIM_CUE && arg == 0x1A800898) {
        landingTimer = 5;
        cushion = -0x1200;
        bounceLock = 0;
        jumpHold = 0;
        altSpeed = 0;
        velY -= 0x60000;
        if (velY < -0x90000) velY = -0x90000;
        SetRender(P(AirMove));
        LetGoOfPlatform();
    }
    return result;
}
s32 Player::OnPoleEventClip(u16 ev, s32 arg, Entity *from) {
    s32 result = OnPoleEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
s32 Player::OnPoleFall(u16 ev, s32 arg, Entity *from) {
    s32 result = OnAirEvent(ev, arg, from);
    switch (ev) {
    case EV_ANIM_CUE:
        if (arg == 0x50900004) DropPoleFront();
        break;
    case EV_ANIM_END:
        SetEvent(EV(OnAirEvent));
        SetSprite(SPR_KLAY_FALL, 1);
        SetLoopByCue(0x01084280);
        SetFrameByCue(0x01084280);
        break;
    }
    return result;
}
s32 Player::OnRunStart(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEventClip(ev, arg, from);
    if (ev == EV_ANIM_CUE && arg == 0x1210CD03) {
        u16 ahead = PADLright;
        if (flipX) ahead = PADLleft;
        if (pInput->held & ahead) SetState(P(RunOutOfTurn));
    }
    return result;
}
s32 Player::OnChuteClose(u16 ev, s32 arg, Entity *from) {
    s32 result = OnAirEventClip(ev, arg, from);
    if (ev == EV_ANIM_CUE && arg == 0x10022814) bird->Come(1);
    return result;
}

/* L1, L2, R1 and R2 each use a powerup; a sound says there is none left. */
u8 Player::UsePowerup() {
    u8 none = 0;
    if (pInput->pressed & PADL1) {
        if (g_pPlayerState->phoenixHands) {
            SetState(P(PhoenixHand));
            return 1;
        }
        none = 1;
    } else if (pInput->pressed & PADL2) {
        if (!plat && g_pPlayerState->phartHeads) {
            SetState(P(PhartHead));
            return 1;
        }
        none = 1;
    } else if (pInput->pressed & PADR1) {
        if (g_pPlayerState->universeEnemas) {
            SetState(P(UniverseEnema));
            return 1;
        }
        none = 1;
    } else if (pInput->pressed & PADR2) {
        if (g_pPlayerState->superWillies) {
            SetState(P(SuperWillie));
            return 1;
        }
        none = 1;
    }
    if (none) Play(FX_BUTTON_BUZZER);
    return 0;
}
void Player::NoPowerup() {
    u8 none = 0;
    if (pInput->pressed & PADL1) none = 1;
    else if (pInput->pressed & PADL2) none = 1;
    else if (pInput->pressed & PADR1) none = 1;
    else if (pInput->pressed & PADR2) none = 1;
    if (none) Play(FX_BUTTON_BUZZER);
}

void Entity::MoveByStep() {
    s32 fx = (x << 16) + xf;
    s32 fy = (y << 16) + yf;
    if (flipX) fx -= stepX; else fx += stepX;
    if (flipY) fy -= stepY; else fy += stepY;
    x = fx >> 16;
    y = fy >> 16;
    xf = fx;
    yf = fy;
}
void Player::PoleMove() {
    MoveByStep();
    if (stepY < 0) {
        u8 tile = EntityApplyMovementCallbacks(this, x, y - 0x40);
        if (Lethal(&tile)) {
            DropPoleFront();
            HitTile(tile);
        } else if (tile != 0x7D) {
            y = SnapY(y - 0x30) + 0x40;
            yf = 0;
            SetState(P(PoleStop));
        }
    } else {
        u8 tile = EntityApplyMovementCallbacks(this, x, y);
        if (Lethal(&tile)) {
            DropPoleFront();
            HitTile(tile);
        } else if (tile != 0x7D) SetState(P(PoleFall));
    }
}
void Player::ElevatorMove() {
    s32 fy = (y << 16) + yf;
    if (EntityApplyMovementCallbacks(this, x, y) == 0x53) {
        velY -= 0x5000;
        if (velY < -0x80000) velY = -0x80000;
    } else SetState(P(Fall));
    fy += velY;
    y = fy >> 16;
    yf = fy;
}

void Player::Idle() {
    fidgetShort = (rand() & 0x7F) + 0x30;
    fidgetLong = (rand() & 0xFF) + 0x100;
    velY = 0;
    carryX = 0;
    Setup(P(IdleTick), EV(OnEvent), P(IdleInput), STAND(this), SPR_KLAY_IDLE_NORMAL);
}
void Player::IdleLookAround() {
    Setup(P(Tick), EV(OnEventClip), P(IdleInput), STAND(this), SPR_KLAYMEN_IDLEBLINK_ANIM);
    SetQueued(P(IdleHandlers));
}
void Player::HideGlow() {
    ctx->SetBlend(0);
    Particle *glow = (Particle *)attached;
    if (glow) {
        glow->left = 1;
        glow->SetLoops(1);
        attached = 0;
    }
}
void Player::RunStart() {
    runTicks = 0;
    Setup(P(Tick), EV(OnEventClip), P(RunStartInput), WALK(this), SPR_KLAY_RUN_START);
    SetQueued(P(Run));
}
void Player::Turn() {
    runTicks = 0;
    Setup(P(Tick), EV(OnRunStart), P(RunStartInput), WALK(this), SPR_KLAY_TURN);
    SetQueued(P(Idle));
}
void Player::RunOutOfTurn() {
    runTicks = 0;
    Setup(P(Tick), EV(OnRunStart), P(RunStartInput), WALK(this), SPR_KLAY_RUN_START);
    SetFrame(1);
    SetQueued(P(Run));
}
void Player::ContinueShootRunning() {
    shotY = -0x28;
    velY = 0;
    runTicks = 0;
    isShooting = 1;
    SetTick(P(Tick));
    SetEvent(EV(OnShoot));
    SetInput(P(RunStartInput));
    if (plat) SetRender(P(WalkOnPlatform));
    else SetRender(P(GroundMove));
    SwapSprite(SPR_KLAY_SHOOT_RUNNING, 1);
    SetQueued(P(Run));
    SetOnExit(P(StopShooting));
}
void Player::Run() {
    velY = 0;
    if (spriteId == SPR_KLAY_RUN_FAST || spriteId == SPR_KLAY_SHOOT_RUNNING) runTicks = 12;
    else runTicks = 0;
    velY = 0;
    Setup(P(CountTick), EV(OnEvent), P(RunInput), WALK(this), SPR_KLAY_RUN_NORMAL);
}
void Player::ContinueShootStandingFromRun() {
    shotY = -0x28;
    isShooting = 1;
    carryX = 0;
    SetTick(P(Tick));
    SetEvent(EV(OnShoot));
    SetInput(P(IdleInput));
    if (plat) SetRender(P(RidePlatform));
    else SetRender(P(WallMove));
    SwapSprite(SPR_KLAY_SHOOT_STANDING, 1);
    SetQueued(P(Idle));
    SetOnExit(P(StopShooting));
}
void Player::RunFast() {
    StopSPUVoice(soundHandle);
    soundHandle = Play(FX_KLAY_RUN_FAST);
    runTicks = 12;
    Setup(P(Tick), EV(OnEvent), P(RunFastInput), WALK(this), SPR_KLAY_RUN_FAST);
    SetOnExit(P(StopRunSound));
}
void Player::StopRunSound() {
    StopSPUVoice(soundHandle);
    soundHandle = -1;
}
void Player::PushWall() {
    runTicks = 12;
    velY = 0;
    Setup(P(Tick), EV(OnEvent), P(PushInput), WALK(this), SPR_KLAY_PUSH_WALL);
    SetLastByCue(0x02421405);
    SetLoopByCue(FX_KLAY_FOOTSTEP_LEFT_NORMAL);
    SetFrame(0);
}
void Player::PushWallRelease() {
    runTicks = 12;
    velY = 0;
    Setup(P(Tick), EV(OnEventClip), P(IdleInput), STAND(this), SPR_KLAY_PUSH_WALL);
    SetFrame(14);
    SetQueued(P(Idle));
}
void Player::CrouchSlide() {
    Setup(P(Tick), EV(OnEventClip), 0, P(GroundMove), 0x4A298690);
    SetQueued(P(GetUp));
}
void Player::Stunned() {
    loops = 3;
    Setup(P(Tick), EV(OnStunned), P(IdleInput), P(GroundMove), SPR_KLAY_RUN_TRIP_STUNNED);
    SetQueued(P(GetUp));
}
void Player::GetUp() {
    Setup(P(Tick), EV(OnEventClip), P(IdleInput), P(GroundMove), SPR_KLAY_RUN_TRIP_GET_UP);
    SetQueued(P(Idle));
}
void Player::Land() {
    velY = 0;
    carryX = 0;
    u32 image = spriteId == SPR_KLAY_FALL ? SPR_KLAY_LAND_FROM_FALL : SPR_KLAY_LAND_NORMAL;
    Setup(P(Tick), EV(OnEventClip), P(IdleInput), STAND(this), image);
    SetQueued(P(Idle));
}
void Player::ContinueShootStandingFromAir() {
    shotY = -0x28;
    isShooting = 1;
    carryX = 0;
    velY = 0;
    SetTick(P(Tick));
    SetEvent(EV(OnShoot));
    SetInput(P(IdleInput));
    if (plat) SetRender(P(RidePlatform));
    else SetRender(P(WallMove));
    SwapSprite(SPR_KLAY_SHOOT_STANDING, 1);
    SetQueued(P(Idle));
    SetOnExit(P(StopShooting));
}
void Player::ClearBounceFlag() { g_pGameState->bouncing = 0; }
void Player::StopBouncingAndShooting() {
    g_pGameState->bouncing = 0;
    isShooting = 0;
}
void Player::ShootStanding() {
    shotY = -0x28;
    isShooting = 1;
    shotQueued = 0;
    carryX = 0;
    Setup(P(Tick), EV(OnShoot), P(IdleInput), STAND(this), SPR_KLAY_SHOOT_STANDING);
    SetQueued(P(Idle));
    SetOnExit(P(StopShooting));
}
void Player::ShootRunning() {
    shotY = -0x28;
    isShooting = 1;
    shotQueued = 0;
    Setup(P(Tick), EV(OnShoot), P(RunStartInput), WALK(this), SPR_KLAY_SHOOT_RUNNING);
    SetQueued(P(Run));
    SetOnExit(P(StopShooting));
}
void Player::ShootDucking() {
    shotY = -0x17;
    isShooting = 1;
    shotQueued = 0;
    Setup(P(Tick), EV(OnShoot), P(DuckInput), STAND(this), SPR_KLAY_SHOOT_DUCKING);
    SetQueued(P(DuckIdle));
    SetOnExit(P(StopShooting));
}
void Player::StopShooting() { isShooting = 0; }
void Player::ExitDone() {
    SetLastFrame(frame);
    SetLoops(0);
    g_pGameState->playerDead = 1;
    mustDie = 1;
}
void Player::DuckDown() {
    carryX = 0;
    Setup(P(Tick), EV(OnEventClip), P(DuckInput), STAND(this), SPR_KLAY_DUCK_DOWN);
    SetQueued(P(DuckIdle));
}
void Player::DuckIdle() { Setup(P(Tick), EV(OnEvent), P(DuckInput), STAND(this), SPR_KLAY_DUCK_IDLE); }
void Player::DuckTurn() {
    Setup(P(Tick), EV(OnEventClip), P(DuckInput), STAND(this), SPR_KLAY_DUCK_TURN);
    SetQueued(P(DuckIdle));
}
void Player::DuckGetUp() {
    Setup(P(Tick), EV(OnEventClip), P(IdleInput), STAND(this), SPR_KLAY_DUCK_GET_UP);
    SetQueued(P(Idle));
}

/* Thrown one way or another by what hurt the player. */
void Player::KnockedUp() {
    landingTimer = 8;
    bounceLock = 8;
    altSpeed = 0;
    velY = -0x24000;
    jumpHold = 8;
    HurtState();
}
void Player::BlownUpRight() {
    landingTimer = 8;
    bounceLock = 8;
    flipX = 1;
    altSpeed = 0x28000;
    velY = -0x24000;
    jumpHold = 8;
    HurtState();
}
void Player::KnockedRight() {
    landingTimer = 4;
    bounceLock = 4;
    flipX = 1;
    altSpeed = 0x28000;
    velY = -0x24000;
    jumpHold = 10;
    HurtState();
}
void Player::BlownDownRight() {
    landingTimer = 0;
    bounceLock = 0;
    flipX = 1;
    altSpeed = 0x28000;
    velY = 0x24000;
    jumpHold = 8;
    HurtState();
}
void Player::BlownDown() {
    landingTimer = 0;
    bounceLock = 0;
    altSpeed = 0;
    velY = 0x24000;
    jumpHold = 8;
    HurtState();
}
void Player::BlownDownLeft() {
    landingTimer = 0;
    bounceLock = 0;
    flipX = 0;
    altSpeed = -0x28000;
    velY = 0x24000;
    jumpHold = 8;
    HurtState();
}
void Player::KnockedLeft() {
    landingTimer = 4;
    bounceLock = 4;
    flipX = 0;
    altSpeed = -0x28000;
    velY = -0x24000;
    jumpHold = 10;
    HurtState();
}
void Player::BlownUpLeft() {
    landingTimer = 8;
    bounceLock = 8;
    flipX = 0;
    altSpeed = -0x28000;
    velY = -0x24000;
    jumpHold = 8;
    HurtState();
}
void Player::ToExit() { SetState(P(ExitDone)); }

void Player::PoleIdle() { Setup(P(Tick), EV(OnPoleEvent), P(PoleInput), 0, SPR_KLAY_CLIMB_POLE_IDLE); }
void Player::PoleUp() { Setup(P(Tick), EV(OnPoleEvent), P(PoleMoveInput), P(PoleMove), SPR_KLAY_CLIMB_POLE_UP); }
void Player::PoleDown() {
    StopSPUVoice(soundHandle);
    soundHandle = PlaySoundEffect(FX_KLAY_CLIMB_POLE_DOWN, 0xA0, 0);
    Setup(P(Tick), EV(OnPoleEvent), P(PoleMoveInput), P(PoleMove), SPR_KLAY_CLIMB_POLE_DOWN);
    SetOnExit(P(StopPoleSound));
}
void Player::StopPoleSound() { StopSPUVoice(soundHandle); }
void Player::PoleFall() {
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
    Setup(P(CooldownTick), EV(OnPoleFall), P(AirInput), P(AirMove), SPR_KLAY_CLIMB_POLE_FALL);
    SetOnExit(P(LetGoOfPole));
}
void Player::LetGoOfPole() { DropPoleFront(); }

void Player::PhoenixHand() {
    carryX = 0;
    Setup(P(Tick), EV(OnPhoenix), 0, STAND(this), SPR_KLAY_PU_BIRD_THING);
    SetQueued(P(Idle));
}
void Player::PhartHeadDone() {
    g_pGameState->freezeWorld = 0;
    if (!invuln) invuln = 1;
}
void Player::SuperWillieLand() {
    Setup(P(Tick), EV(OnWillie), 0, KNEEL(this), SPR_KLAY_LAND_NORMAL);
    SetQueued(P(SuperWillieRecover));
}
void Player::SuperWillieRecover() {
    Setup(P(Tick), EV(OnWillieRecover), 0, KNEEL(this), SPR_KLAY_IDLE_NORMAL);
    SetOnExit(P(SuperWillieDone));
    SetQueued(P(Idle));
}
void Player::SuperWillieDone() {
    g_pGameState->freezeWorld = 0;
    if (!invuln) invuln = 1;
}
void Player::ChuteFloat() {
    bird->Leave();
    drifting = 1;
    g_pGameState->bouncing = 0;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x10;
    Setup(P(CooldownTick), EV(OnAirEvent), P(AirInput), P(AirMove), SPR_KLAY_FLIGHTY_FLOAT);
    SetOnExit(P(NormalHitbox));
}
void Player::NormalHitbox() {
    bird->Come(0);
    drifting = 0;
    g_pGameState->bouncing = 0;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x30;
}

PoleFront::PoleFront(Player *p) : Entity(tackOnSprites, 0x424, 0, 0) {
    player = p;
    allocSize = 1001;
    SetTick((TickFn)&PoleFront::Tick);
    SetXform(&Placed::ScaleX);
    SetYform(&Placed::ScaleY);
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
        SetXform(&Placed::ScaleX);
        SetYform(&Placed::ScaleY);
    }
    SetFrameByCue(0x182D840C);
    SetLoops(0);
}

Halo::~Halo() { FreeFromHeap(g_pBlbHeapBase, star, 0, 0); }
static inline s32 CamY() { return g_pGameState->camY; }
void Halo::Follow() {
    scale = owner->scaleX;
    x = owner->x;
    Rect box = owner->Box();
    s32 top = (u16)box.t;
    y = owner->Y() + top;
    if (done) star->visible = 0;
}
void Halo::Place() {
    if (scale == 0x10000) {
        star->drawX = x - g_pGameState->CamX();
        star->drawY = y - CamY();
    } else {
        star->drawX = ((x * scale) >> 16) - g_pGameState->CamX();
        star->drawY = ((y * scale) >> 16) - CamY();
    }
    star->moving = 1;
}
void Halo::Flush() { if (done) g_pGameState->Send(EV_REMOVE, (s32)star, (Entity *)this); }

s32 PlayerBird::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}
/* Called without a bird too. On the PlayStation that writes to address 0,
 * which is harmless there. */
void PlayerBird::Leave() {
#ifdef TARGET_PC
    if (!this) return;
#endif
    show = 0;
}
void PlayerBird::Come(u8 quiet) {
    this->quiet = quiet;
    show = 1;
}
void PlayerBird::Rest() {
    SetEvent(0);
    SetSprite(SPR_OBJECT_FLIGHTY_BIRD_FLY, 1);
    if (!shown) SetAnimating(0);
}
PlayerBird::~PlayerBird() { }
void Halo::StartFall() { done = 1; }
void Halo::StartStar() { star->size = 0x20; }
Star *Halo::GetStar() { return star; }
LeftBody::~LeftBody() { }
PoleFront::~PoleFront() { }
void Player::FireHeadsCheat() { fireHeads = 1; }
void Player::TinyCheat() { tiny = 1; }
void Player::AfterimagesCheat() { afterimages = 1; }
u8 Player::IsSolidTile(u8 tile) { return IsSolid(tile); }
void Player::SetInputTo(TickFn input) { this->input = input; }
void Player::GetTint(u8 *r, u8 *g, u8 *b) {
    *r = rgb[0];
    *g = rgb[1];
    *b = rgb[2];
}
void Player::SetTintTo(u8 r, u8 g, u8 b) { SetTint(r, g, b); }
Pad *Player::GetPad() { return pInput; }
void Player::SetPad(Pad *pad) { pInput = pad; }
extern "C" void FinnNoopCallback_8006ED44(void) { }
extern "C" void FinnNoopCallback_8006ED4C(void) { }

#include "plain.hh"
