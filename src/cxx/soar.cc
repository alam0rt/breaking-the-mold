/*
 * The Soar level: the auto-running player on the ground and in the air, its
 * launch sequence and its death.
 *
 * @symbol __6EntityUisssUc     InitEntitySprite
 * @symbol __6EntityPUisss     InitEntityWithSprite
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol __6DebrisUissiiii   InitDebrisParticleEntity
 * @symbol __11LayerSpritePUiG5PointsUc InitScrollingLayerEntity
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @symbol __11FadeOverlay     CreateFadeOverlayEntity
 * @symbol _vt.10SoarLaunch    D_80011D74
 * @symbol __10SoarLaunchss    InitEntity_FinnSpawnCountdown
 * @symbol _._10SoarLaunch     RunnDestroyCallback_Vtable0x80011d74
 * @symbol _vt.9SoarDeath      D_80011D54
 * @symbol __9SoarDeathss      InitEntity_FinnScaledSprite
 * @symbol _._9SoarDeath       RunnDestroyCallback_Vtable0x80011d54
 * @symbol _vt.4Soar           D_80011D34
 * @symbol __4SoarP3Padss      CreateSoarPlayerEntity
 * @symbol _._4Soar            EntityDestructor_WithSPUVoiceStopAt10c
 * @const PlatformState_SetBounceAndHideSprite  D_800A5FA4
 * @const EntityEnterAnimatedIdleState          D_800A5FAC
 * @const SoarStateInit_BeginFlightMode         D_800A5FB4
 * @const RunnEntityDamageEffect                D_800A5FBC
 * @const PlatformStateInit_IdleNoGravity       D_800A5FC4
 * @const RunnState_DeathAdvanceLevel           D_800A5FCC
 * @const PlatformStateInit_BounceWithGravity   D_800A5FD4
 * @const PlatformStateInit_LandFromFlight      D_800A5FDC
 * @const PlatformState_StopSound               D_800A5FE4
 * @const PlatformState_EnablePlayerInput       D_800A5FEC
 */
#include "vehicle.hh"
#include "asset_names.hh"
#include "events.hh"

extern "C" {
void SetAnimationLoopFrame(Entity *e, u32 id);
void SetAnimationSpriteCallback(Entity *e, u32 id);
void SetAnimationFrameCallback(Entity *e, u32 id);
void SendMessageToPlayer(GameState *gs, s32 a, s32 ev, s32 arg, Entity *from);
}

/* Waits, then slides off to the right. */
struct SoarLaunch : Entity {
    u8 countdown;                           /* 100 */
    SoarLaunch(s16 x, s16 y);
    void Tick() asm("FinnSpawnCountdownTickCallback");
    void MoveRight() asm("FinnExitMoveRightTickCallback");
};

/* What is left of the player: throws debris, then ends the level. */
struct SoarDeath : Entity {
    s16 ScaleX(s16 v) asm("ScaleXByEntityScale");
    s16 ScaleY(s16 v) asm("ScaleYByEntityScale");
    void Animate() asm("ApplyAnimationPositionOffsets");
    void Slide() asm("RunnRender_AnimOffsetWithSlide");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("RunnEvent_CutsceneDebrisAndLevel");
    SoarDeath(s16 x, s16 y);
};

struct Soar : Entity {
    Pad *input; s32 velX, velY, voice;      /* 100, 104, 108, 10C */
    s16 screenX; s32 lift;                  /* 110, 114 */
    u8 jumpTime, launchTime;                /* 118, 119 */
    u8 airborne, jumpBuffer, nextLevel, active; /* 11A, 11B, 11C, 11D */
    u16 leaveTimer, exitTimer;              /* 11E, 120 */
    u8 r, g, b;                             /* 122 */
    Soar(Pad *pad, s16 x, s16 y);
    ~Soar();
    s16 GroundY(u8 tile, s16 x, s16 y) asm("CalcEntityYFromTileCollision");
    u8 NearGround(u8 tile, s16 x, s16 y, s16 at) asm("CheckEntityNearTileY");
    void Tick() asm("PlatformTick_MainWithSoundAndTimers");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("PlatformEntityOnCollision");
    s32 OnEventQueue(u16 ev, s32 arg, Entity *from) asm("PlatformEvent_CollisionAndQueue");
    s32 OnEventDying(u16 ev, s32 arg, Entity *from) asm("PlatformEvent_QueueOnAnimReady");
    void AdvanceX() asm("FinnAdvanceXByVelocity");
    void Run() asm("PlatformEntityTickMoving");
    void RunAhead() asm("PlatformSpeedRampTick");
    void Fly() asm("RunnPhysicsAndTileCollisionTick");
    void Tumble() asm("RunnRender_ApplyGravityAndVelocity");
    void Steer() asm("PlatformEntityProcessInput");
    void CheckZones() asm("PlatformEntityCheckTriggerZones");
    void StartRun() asm("PlatformStateInit_ResumeWithSound");
    void StopSound() asm("PlatformState_StopSound");
    void Jump() asm("PlatformStateInit_BounceWithGravity");
    void Fall() asm("PlatformStateInit_IdleNoGravity");
    void Wait() asm("PlatformState_SetBounceAndHideSprite");
    void Drop() asm("SoarStateInit_BeginFlightMode");
    void Touchdown() asm("SoarState_BeginFlight");
    void EnableInput() asm("PlatformState_EnablePlayerInput");
    void Land() asm("PlatformStateInit_LandFromFlight");
    void Die() asm("RunnEntityDamageEffect");
    void EndLevel() asm("RunnState_DeathAdvanceLevel");
    void Leave() asm("EntityEnterAnimatedIdleState");
    void FadeOut() asm("PlatformStateInit_FadeAndTimer");
    void Update() asm("EntityUpdateCallback");
    void Animate() asm("ApplyAnimationPositionOffsets");
    Pad *GetInput() asm("SoarGetInput");
    void SetInput(Pad *pad) asm("SoarSetInput");
    u8 IsSolidTile(u8 tile) asm("SoarIsSolidTile");
};
u32 soarSprites[] asm("D_8009CABC") = {
    SPR_KLAY_DRIVEY_RUN_NORMAL, SPR_KLAY_DRIVEY_DIE, SPR_KLAY_DRIVEY_JUMP_NORMAL, SPR_KLAY_ENTER_LEVEL,
    SPR_KLAY_DRIVEY_RUN_START, SPR_KLAY_DRIVEY_STOP, SPR_OBJECT_DRIVEY_IDLE, 0
};

SoarLaunch::SoarLaunch(s16 px, s16 py) : Entity(SPR_PROJECTILE_NORMAL_BALL, 0x7D0, px, py, 0) {
    SetAnimationTargetFrameIndex(this, frame);
    EntitySetRenderFlags(this, 0);
    SetTick((TickFn)&SoarLaunch::Tick);
    countdown = 0xAA;
}

void SoarLaunch::Tick() {
    g_pGameState->player = this;
    if (countdown != 0) {
        countdown--;
        if (countdown == 0) SetRender((TickFn)&SoarLaunch::MoveRight);
    }
    EntityUpdateCallback(this);
}

void SoarLaunch::MoveRight() {
    x += 5;
    if (x >= g_pGameState->levelRight - 0xA0) SetRender(0);
}

SoarDeath::SoarDeath(s16 px, s16 py) : Entity(SPR_KLAY_DIE_EXPLODE, 0x3E8, px, py, 0) {
    baseScaleX = 0xA000;
    baseScaleY = 0xA000;
    allocSize = 0x442;
    SetEvent((EventFn)&SoarDeath::OnEvent);
    EntitySetRenderFlags(this, 0);
    SetRender((TickFn)&SoarDeath::Slide);
    SetXform((CoordFn)&SoarDeath::ScaleX);
    SetYform((CoordFn)&SoarDeath::ScaleY);
}

void SoarDeath::Slide() {
    Animate();
    if (frame < 0x11) x += 5;
}

s32 SoarDeath::OnEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_END:
        g_pGameState->levelOver = 1;
        break;
    case EV_ANIM_CUE:
        if (arg == FX_KLAY_DIE_EXPLODE) {
            s16 px = (x << 16) / baseScaleX, py = (y << 16) / baseScaleY;
            g_pGameState->shake = 0x1D;
            for (s16 i = 0; i < 2; i++) {
                AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_KLAY_EXPLODE_PIECE_01, px, py - 0x1E, baseScaleX));
                AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_KLAY_EXPLODE_PIECE_02, px, py - 0x1E, baseScaleX));
                AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_KLAY_EXPLODE_PIECE_03, px, py - 0x1E, baseScaleX));
            }
            AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_KLAY_EXPLODE_HEAD, px, y - 0x32, baseScaleX, 0x60000, -0xD0000, 0x400));
        } else if (arg == 0x80CA433) {
            s16 px = (x << 16) / baseScaleX, py = (y << 16) / baseScaleY;
            AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_KLAY_EXPLODE_PIECE_01, px, py - 0x1E, baseScaleX));
            AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_KLAY_EXPLODE_PIECE_02, px, py - 0x1E, baseScaleX));
            AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_KLAY_EXPLODE_PIECE_03, px, py - 0x1E, baseScaleX));
            Point pos;
            pos.x = 0;
            pos.y = 0;
            AddEntityToBothLists(g_pGameState, new LayerSprite(D_8009C288, pos, 0x2710, 1));
            pos.x = x;
            pos.y = y - 0x32;
            LayerSprite *flash = new LayerSprite(D_8009C9C4, pos, 0x3D6, 0);
            flash->ctx->blend = 3;
            AddEntityToBothLists(g_pGameState, flash);
        }
        break;
    }
    return 0;
}

Soar::Soar(Pad *pad, s16 px, s16 py) : Entity(soarSprites, 0x3E8, px, py) {
    allocSize = 0x3E8;
    input = pad;
    jumpTime = 0;
    launchTime = 0;
    airborne = 0;
    leaveTimer = 0;
    jumpBuffer = 0;
    nextLevel = 0;
    exitTimer = 0;
    r = 0x40;
    g = 0x40;
    b = 0x40;
    active = 0;
    SetTick((TickFn)&Soar::Tick);
    SetEvent((EventFn)&Soar::OnEvent);
    AddToZOrderList(g_pGameState, new SoarLaunch(x, y + 0x80));
    Point pos;
    pos.x = x;
    pos.y = y + 0x80;
    CheckZones();
    Particle *puff = new Particle(SPR_OBJECT_DRIVEY_IDLE, pos, 0, 0x10000, 0x3D4, 0);
    puff->p100 = 0x6F;
    EntitySetRenderFlags(puff, 1);
    puff->ctx->SetColour(r, g, b);
    AddEntityToSortedRenderList(g_pGameState, puff);
    velX = 0;
    voice = -1;
    EntitySetState(this, (TickFn)&Soar::Wait);
}

Soar::~Soar() {
    StopSPUVoice(voice);
}

s16 Soar::GroundY(u8 tile, s16 px, s16 py) {
    s16 wy = ToWorldY(py);
    s16 gy = (wy | 0xF) - GetSlopeHeightAtSubpixel(g_pGameState, tile, ToWorldX(px));
    gy = Unscale(gy, scaleY);
    if (scaleX == 0xC000 && ((gy & 3) == 1 || (gy & 3) == 2)) gy++;
    return gy;
}

u8 Soar::NearGround(u8 tile, s16 px, s16 py, s16 at) {
    s16 wy = ToWorldY(py);
    s16 gy = (wy | 0xF) - GetSlopeHeightAtSubpixel(g_pGameState, tile, ToWorldX(px));
    gy = Unscale(gy, scaleY);
    return (u16)(at - gy) < 10;
}

void Soar::Tick() {
    UpdateEntitySoundPanning(this, voice);
    if (leaveTimer && --leaveTimer == 0) EntitySetState(this, (TickFn)&Soar::Leave);
    if (exitTimer && --exitTimer == 0) g_pGameState->nextLevel = nextLevel;
    if (jumpBuffer) jumpBuffer--;
    screenX = WorldX() - g_pGameState->CamX();
    if (active) Steer();
    CheckZones();
    EntityUpdateCallback(this);
}

s32 Soar::OnEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_APPEAR:
        x = from->WorldX();
        y = from->WorldY() + 0x20;
        EntitySetState(this, (TickFn)&Soar::Drop);
        break;
    case EV_HURT:
        EntitySetState(this, (TickFn)&Soar::Die);
        break;
    }
    return 0;
}

s32 Soar::OnEventQueue(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(this);
    return result;
}

s32 Soar::OnEventDying(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(this);
    return 0;
}

void Soar::AdvanceX() {
    s32 nx = (x << 16) + xf;
    nx += velX;
    x = nx >> 16;
    xf = nx;
}

/* Tile 0xB5 kills. */
void Soar::Run() {
    AdvanceX();
    u8 t0 = EntityApplyMovementCallbacks(this, x + 2, y - 0xF);
    u8 t1 = EntityApplyMovementCallbacks(this, x + 2, y - 0x10);
    u8 t2 = EntityApplyMovementCallbacks(this, x + 2, y - 0x20);
    u8 t3 = EntityApplyMovementCallbacks(this, x + 2, y - 0x30);
    u8 t4 = EntityApplyMovementCallbacks(this, x + 2, y - 0x40);
    if (t0 == 0xB5 || t1 == 0xB5 || t2 == 0xB5 || t3 == 0xB5 || t4 == 0xB5) {
        EntitySetState(this, (TickFn)&Soar::Die);
        return;
    }
    u8 tile = EntityApplyMovementCallbacks(this, x, y - 7);
    if (IsSolid(tile)) y = GroundY(tile, x, y - 7);
    else {
        tile = EntityApplyMovementCallbacks(this, x, y + 2);
        if (tile == 0xB5) EntitySetState(this, (TickFn)&Soar::Die);
        else if (IsSolid(tile)) y = GroundY(tile, x, y + 2);
        else if (tile == 0) {
            tile = EntityApplyMovementCallbacks(this, x, y + 0x10);
            if (IsSolid(tile)) y = GroundY(tile, x, y + 0x10);
            else EntitySetState(this, (TickFn)&Soar::Fall);
        }
    }
}

void Soar::RunAhead() {
    u8 done = 0;
    if (screenX < 0x100) {
        if (velX < 0x80000) {
            velX += 0x4000;
            if (velX > 0x80000) velX = 0x80000;
            done = 1;
        }
    }
    if (!done && velX > 0x50000) {
        velX -= 0x8000;
        if (velX < 0x50000) velX = 0x50000;
    }
    Run();
}

void Soar::Fly() {
    u8 landed = 0;
    AdvanceX();
    s32 ny = (y << 16) + yf;
    u8 t0 = EntityApplyMovementCallbacks(this, x, y);
    u8 t1 = EntityApplyMovementCallbacks(this, x, y - 0x10);
    u8 t2 = EntityApplyMovementCallbacks(this, x, y - 0x20);
    u8 t3 = EntityApplyMovementCallbacks(this, x, y - 0x30);
    if (t0 == 0xB5 || t1 == 0xB5 || t2 == 0xB5 || t3 == 0xB5) {
        EntitySetState(this, (TickFn)&Soar::Die);
        return;
    }
    if (lift) {
        velY += lift;
        ny += velY;
        lift = 0;
    } else {
        velY += 0x5000;
        if (velY > 0x80000) velY = 0x80000;
        ny += velY;
    }
    y = ny >> 16;
    yf = ny;
    if (velY < 0) {
        if (EntityApplyMovementCallbacks(this, x, y - 0x40) == 0xB5) {
            y = ((y - 0x40) & ~0xF) + 0x50;
            EntitySetState(this, (TickFn)&Soar::Die);
        }
    } else if (velY > 0) {
        u8 tile = EntityApplyMovementCallbacks(this, x, y);
        if (tile == 0x5B || y > Unscale(g_pGameState->levelBottom, scaleY)) EntitySetState(this, (TickFn)&Soar::EndLevel);
        else if (tile == 0xB5) {
            y = (y & ~0xF) - 1;
            EntitySetState(this, (TickFn)&Soar::Die);
        } else {
            if (IsSolid(tile) && NearGround(tile, x, y, y)) {
                y = GroundY(tile, x, y);
                landed = 1;
            } else {
                u8 above = EntityApplyMovementCallbacks(this, x, y - 8);
                if (IsSolid(above) && NearGround(above, x, y - 8, y)) {
                    y = GroundY(above, x, y - 8);
                    landed = 1;
                }
            }
            if (!landed) {
                tile = EntityApplyMovementCallbacks(this, x + 0xC, y);
                if (tile == 0xB5) {
                    y = (y & ~0xF) - 1;
                    EntitySetState(this, (TickFn)&Soar::Die);
                } else {
                    if (IsSolid(tile) && NearGround(tile, x + 0xC, y, y)) {
                        x += 0xC;
                        y = GroundY(tile, x + 0xC, y);
                        landed = 1;
                    } else {
                        s32 above = EntityApplyMovementCallbacks(this, x + 0xC, y - 8);
                        if (IsSolid(above) && NearGround(above, x + 0xC, y - 8, y)) {
                            x += 0xC;
                            y = GroundY(above, x + 0xC, y - 8);
                            landed = 1;
                        }
                    }
                }
            }
        }
    }
    if (landed) {
        if (jumpBuffer && (input->held & jumpButton)) EntitySetState(this, (TickFn)&Soar::Jump);
        else EntitySetState(this, (TickFn)&Soar::Land);
    }
}

void Soar::Tumble() {
    s32 nx = (x << 16) + xf, ny = (y << 16) + yf;
    velY += 0x5000;
    if (velY > 0x80000) velY = 0x80000;
    nx += velX;
    ny += velY;
    y = ny >> 16;
    x = nx >> 16;
    yf = ny;
    xf = nx;
}

void Soar::Steer() {
    u8 done = 0;
    lift = 0;
    if (input->pressed & jumpButton) {
        if (airborne) jumpBuffer = 10;
        else EntitySetState(this, (TickFn)&Soar::Jump);
    }
    if ((input->held & 0x2000) && screenX < 0x100) {
        if (velX < 0x80000) {
            velX += 0x4000;
            if (velX > 0x80000) velX = 0x80000;
            done = 1;
        }
    }
    if ((input->held & 0x8000) && screenX > 0x40) {
        if (velX > 0x20000 && !done) {
            velX -= 0x8000;
            if (velX < 0x20000) velX = 0x20000;
            done = 1;
        }
    }
    if (!done) {
        if (velX < 0x50000) {
            velX += 0x4000;
            if (velX > 0x50000) velX = 0x50000;
        } else if (velX > 0x50000) {
            velX -= 0x8000;
            if (velX < 0x50000) velX = 0x50000;
        }
    }
    if (launchTime) {
        launchTime--;
        jumpTime--;
        lift = -0x1200;
    } else if (jumpTime) {
        jumpTime--;
        if (input->held & jumpButton) lift = -0x1200;
        else if (velY < -0x48000) velY = -0x48000;
    }
}

void Soar::CheckZones() {
    u32 zone; s32 arg;
    if (CheckTriggerZoneCollision(g_pGameState, WorldX(), WorldY(), &zone, &arg)) {
        switch (zone) {
        case 0x2D:
            if (active) {
                if (state == (TickFn)&Soar::StartRun) SetRender((TickFn)&Soar::RunAhead);
                if (g_pPlayerState->swirlyQs < 3) nextLevel = 0x63;
                else nextLevel = arg;
                active = 0;
                leaveTimer = 0x5A;
            }
            break;
        case 0:
            if (active) {
                if (state == (TickFn)&Soar::StartRun) SetRender((TickFn)&Soar::RunAhead);
                nextLevel = arg;
                active = 0;
                leaveTimer = 0x5A;
            }
            break;
        case 0x51: SetSpawnOffsetGroup1(g_pGameState, 1); break;
        case 0x65: SetSpawnOffsetGroup1(g_pGameState, 0); break;
        case 0x79: SetSpawnOffsetGroup1(g_pGameState, 2); break;
        case 0x52: SetSpawnOffsetGroup2(g_pGameState, 1); break;
        case 0x66: SetSpawnOffsetGroup2(g_pGameState, 0); break;
        case 0x7A: SetSpawnOffsetGroup2(g_pGameState, 2); break;
        default:
            if (HandleGenericTriggerZone(g_pGameState, zone, &r, &g, &b)) ctx->SetColour(r, g, b);
            break;
        }
    }
}

void Soar::StartRun() {
    voice = PlayEntityPositionSound(this, FX_KLAY_DRIVEY_RUN);
    velY = 0;
    airborne = 0;
    if (active) SetRender((TickFn)&Soar::Run);
    else SetRender((TickFn)&Soar::RunAhead);
    SetEvent((EventFn)&Soar::OnEvent);
    SetTick((TickFn)&Soar::Tick);
    SetEntitySpriteId(this, SPR_KLAY_DRIVEY_RUN_NORMAL, 1);
    EntitySetCallback(this, (TickFn)&Soar::StopSound);
}

void Soar::StopSound() {
    StopSPUVoice(voice);
    voice = -1;
}

void Soar::Jump() {
    jumpTime = 5;
    launchTime = 0;
    lift = -0x1200;
    velY = -0x60000;
    jumpBuffer = 0;
    airborne = 1;
    SetRender((TickFn)&Soar::Fly);
    SetEvent((EventFn)&Soar::OnEvent);
    SetTick((TickFn)&Soar::Tick);
    SetEntitySpriteId(this, SPR_KLAY_DRIVEY_JUMP_NORMAL, 1);
    SetAnimationLoopFrame(this, 0x1084280);
    SetAnimationSpriteCallback(this, 0x2421405);
    SetAnimationFrameIndex(this, 0);
}

void Soar::Fall() {
    jumpTime = 0;
    launchTime = 0;
    lift = 0;
    velY = 0;
    jumpBuffer = 0;
    airborne = 1;
    SetRender((TickFn)&Soar::Fly);
    SetEvent((EventFn)&Soar::OnEvent);
    SetTick((TickFn)&Soar::Tick);
    SetEntitySpriteId(this, SPR_KLAY_DRIVEY_JUMP_NORMAL, 1);
    SetAnimationLoopFrame(this, 0x1084280);
    SetAnimationSpriteCallback(this, 0x2421405);
    SetAnimationFrameIndex(this, 0);
}

void Soar::Wait() {
    g_pGameState->bouncing = 1;
    SetTick((TickFn)&Soar::Update);
    SetEvent((EventFn)&Soar::OnEvent);
    SetRender(0);
    SetAnimationTargetFrameIndex(this, frame);
    EntitySetRenderFlags(this, 0);
    ctx->visible = 0;
}

void Soar::Drop() {
    baseScaleX = 0xA000;
    baseScaleY = 0xA000;
    ctx->visible = 1;
    jumpTime = 0;
    launchTime = 0;
    lift = 0;
    velY = 0;
    jumpBuffer = 0;
    airborne = 1;
    SetRender((TickFn)&Soar::Fly);
    SetEvent((EventFn)&Soar::OnEventQueue);
    SetTick((TickFn)&Soar::Tick);
    active = 0;
    SetEntitySpriteId(this, SPR_KLAY_ENTER_LEVEL, 1);
    SetQueued((TickFn)&Soar::Touchdown);
}

void Soar::Touchdown() {
    baseScaleX = 0x10000;
    baseScaleY = 0x10000;
    y += 0x1E;
    velY = 0;
    velX = 0x50000;
    airborne = 0;
    SetRender((TickFn)&Soar::Animate);
    SetEvent((EventFn)&Soar::OnEventQueue);
    SetTick((TickFn)&Soar::Tick);
    active = 0;
    SetEntitySpriteId(this, SPR_KLAY_DRIVEY_RUN_START, 1);
    SetQueued((TickFn)&Soar::StartRun);
    EntitySetCallback(this, (TickFn)&Soar::EnableInput);
}

void Soar::EnableInput() {
    active = 1;
    SendMessageToPlayer(g_pGameState, 4, EV_APPEAR, 0, 0);
}

void Soar::Land() {
    velY = 0;
    airborne = 0;
    SetRender((TickFn)&Soar::Run);
    SetEvent((EventFn)&Soar::OnEventQueue);
    SetTick((TickFn)&Soar::Tick);
    SetEntitySpriteId(this, SPR_KLAY_DRIVEY_JUMP_NORMAL, 1);
    SetAnimationFrameCallback(this, FX_KLAY_DRIVEY_LAND);
    SetAnimationTargetFrameIndex(this, -1);
    SetQueued((TickFn)&Soar::StartRun);
}

void Soar::Die() {
    airborne = 0;
    SetRender((TickFn)&Soar::Tumble);
    SetEvent((EventFn)&Soar::OnEventDying);
    SetTick((TickFn)&Soar::Update);
    SetEntitySpriteId(this, SPR_KLAY_DRIVEY_DIE, 1);
    PlayEntityPositionSound(this, FX_KLAY_DRIVEY_DIE);
    AddEntityToSortedRenderList(g_pGameState, new SoarDeath(x, y - 0x1E));
}

void Soar::EndLevel() {
    g_pGameState->levelOver = 1;
    SetTick(0);
    SetRender(0);
}

void Soar::Leave() {
    airborne = 0;
    SetRender((TickFn)&Soar::Animate);
    SetEvent((EventFn)&Soar::OnEventQueue);
    SetTick((TickFn)&Soar::Tick);
    active = 0;
    SetEntitySpriteId(this, SPR_KLAY_DRIVEY_STOP, 1);
    SetQueued((TickFn)&Soar::FadeOut);
}

void Soar::FadeOut() {
    AddToZOrderList(g_pGameState, new FadeOverlay);
    exitTimer = 0x20;
    SetEntitySpriteId(this, SPR_OBJECT_DRIVEY_IDLE, 1);
    SetEvent((EventFn)&Soar::OnEvent);
    SetTick((TickFn)&Soar::Tick);
    SetRender(0);
}

Pad *Soar::GetInput() { return input; }
void Soar::SetInput(Pad *pad) { input = pad; }
u8 Soar::IsSolidTile(u8 tile) { return tile != 0 && tile < 0x3C; }
