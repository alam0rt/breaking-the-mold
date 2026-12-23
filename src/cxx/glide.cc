/*
 * The Glide level: the player's craft, which turns, thrusts and bounces off
 * walls.
 *
 * @symbol __6EntityPUisss     InitEntityWithSprite
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol __11LayerSpritePUiG5PointsUc InitScrollingLayerEntity
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @symbol __11FadeOverlay     CreateFadeOverlayEntity
 * @symbol __8Shrapnelissii    InitShrapnel
 * @symbol _vt.5Glide          D_80011CF4
 * @symbol __5GlideP3Padss     CreateGlidePlayerEntity
 * @symbol _._5Glide           FinnEntityDestroyWithSoundCleanup
 * @const FinnStateInit_SetSpriteByAngle  D_800A5F84
 * @const FinnDeathExplosion              D_800A5F8C
 * @const FinnStateInit_SetTimerAndTick   D_800A5F94
 */
#include "vehicle.hh"
#include "asset_names.hh"
#include "events.hh"

/* A piece of the wreck, thrown outwards. */
struct Shrapnel : Entity { u8 p100[0x14]; Shrapnel(s32 scale, s16 x, s16 y, s32 vx, s32 vy); };

struct Glide : Entity {
    Pad *input; s32 velX, velY;             /* 100, 104, 108 */
    s16 angle; u8 heading; s8 turn;         /* 10C, 10E, 10F */
    u8 thrusting, turning, timer, touching; /* 110, 111, 112, 113 */
    s32 voice;                              /* 114 */
    u8 exitTimer, exitLevel, fading;        /* 118, 119, 11A */
    Glide(Pad *pad, s16 x, s16 y);
    ~Glide();
    /* Which side of a diagonal tile the craft is on. */
    s32 AboveRising() asm("FinnSubtileTest_SumLt16");
    s32 BelowRising() asm("FinnSubtileTest_SumGe15");
    s32 BelowFalling() asm("FinnSubtileTest_DiffLt16");
    s32 AboveFalling() asm("FinnSubtileTest_DiffGe15");
    void Tick() asm("FinnMainTickHandler");
    void TickExit() asm("FinnTick_LevelExitCountdown");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("FinnEvent_DamageToDeathExplosion");
    s32 OnEventQueue(u16 ev, s32 arg, Entity *from) asm("FINNEventHandler_DeathExplosion");
    s32 OnEventDying(u16 ev, s32 arg, Entity *from) asm("FinnEvent_QueueOnAnimReady");
    void Move() asm("FinnVehicleMovementUpdate");
    void Steer() asm("FinnHandleInput");
    void TurnSprite() asm("FinnUpdateRotationSprite");
    void Fly() asm("FinnStateInit_SetSpriteByAngle");
    void Die() asm("FinnDeathExplosion");
    void EndLevel() asm("RunnState_SetAdvanceLevelAndHide");
    void Exit() asm("FinnStateInit_SetTimerAndTick");
    u8 IsBouncy(u8 *tile) asm("IsTileTypeSolidOrHazard");
    void CheckZones() asm("FinnCheckTriggerZones");
    void Throw(u16 dir, s32 speed) asm("SpawnAngledProjectile");
    void Update() asm("EntityUpdateCallback");
    Pad *GetInput() asm("GetFinnStateValue_800704F0");
    void SetInput(Pad *pad) asm("SetFinnStateValue_800704FC");
};
u32 glideSprites[] asm("D_8009CA34") = { GLIDE_HEADINGS, SPR_SUB_DIE, 0 };
u32 glideHeadings[] asm("D_8009CA7C") = { GLIDE_HEADINGS };

Glide::Glide(Pad *pad, s16 px, s16 py) : Entity(glideSprites, 0x3E8, px, py) {
    voice = -1;
    allocSize = 0x3E8;
    input = pad;
    SetTick((TickFn)&Glide::Tick);
    SetEvent((EventFn)&Glide::OnEvent);
    velX = 0x20000;
    velY = 0;
    angle = 0x400;
    xf = 0;
    yf = 0;
    heading = 0;
    turn = 0;
    thrusting = 0;
    turning = 0;
    timer = 0x14;
    EntitySetState(this, (TickFn)&Glide::Fly);
    touching = 0;
    exitLevel = 0;
}

Glide::~Glide() {
    if (voice >= 0) {
        StopSPUVoice(voice);
        voice = -1;
    }
}

s32 Glide::AboveRising() { u8 fx = x & 0xF, fy = y & 0xF; return fx + fy < 0x10; }
s32 Glide::BelowRising() { u8 fx = x & 0xF, fy = y & 0xF; return fx + fy >= 0xF; }
s32 Glide::BelowFalling() { u8 fx = x & 0xF, fy = y & 0xF; s32 d = fx + 0xF; return d - fy < 0x10; }
s32 Glide::AboveFalling() { u8 fx = x & 0xF, fy = y & 0xF; s32 d = fx + 0xF; return d - fy >= 0xF; }

void Glide::Tick() {
    if (voice >= 0) {
        if (thrusting || turning) UpdateEntitySoundPanning(this, voice);
        else {
            StopSPUVoice(voice);
            voice = -1;
        }
    } else if (thrusting || turning) voice = PlayEntityPositionSound(this, FX_PUFF_FALL_3);
    if (--timer == 0) {
        rand();
        timer = 0x14;
    }
    thrusting = 0;
    turning = 0;
    CheckZones();
    Steer();
    Move();
    TurnSprite();
    EntityUpdateCallback(this);
}

void Glide::TickExit() {
    if (--exitTimer == 0) g_pGameState->nextLevel = exitLevel;
    else if (!fading && exitTimer < 0x21) {
        AddToZOrderList(g_pGameState, new FadeOverlay);
        fading = 1;
    }
    if (voice >= 0) {
        StopSPUVoice(voice);
        voice = -1;
    }
    thrusting = 0;
    turning = 0;
    velX += 0x2000;
    Move();
    TurnSprite();
    EntityUpdateCallback(this);
}

s32 Glide::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_HURT) EntitySetState(this, (TickFn)&Glide::Die);
    return 0;
}

s32 Glide::OnEventQueue(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_HURT) EntitySetState(this, (TickFn)&Glide::Die);
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(this);
    return 0;
}

s32 Glide::OnEventDying(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(this);
    return 0;
}

/* Solid tiles stop the craft at their edge; bouncy ones (see IsBouncy) turn it
 * back at half speed. */
void Glide::Move() {
    u8 hit = 0;
    if (velX > 0x20000) velX = 0x20000;
    else if (velX < -0x20000) velX = -0x20000;
    if (velY > 0x20000) velY = 0x20000;
    else if (velY < -0x20000) velY = -0x20000;
    if (velX < 0) {
        velX += 0xC00;
        if (velX > 0) velX = 0;
    } else if (velX > 0) {
        velX -= 0xC00;
        if (velX < 0) velX = 0;
    }
    if (velY < 0) {
        velY += 0xC00;
        if (velY > 0) velY = 0;
    } else if (velY > 0) {
        velY -= 0xC00;
        if (velY < 0) velY = 0;
    }
    /* The two register pins and the do-while only reproduce the original's
     * register choice; the original source must differ from this in some way. */
    register u8 at asm("$4") = EntityApplyMovementCallbacks(this, x, y);
    u8 tile;
    do tile = at; while (0);
    register s32 kind asm("$3") = at;
    u8 fx = x & 0xF, fy = y & 0xF;
    if (kind) {
        hit = 1;
        switch (kind) {
        case 0x65:
            if (AboveRising()) {
                if (BelowFalling()) { x -= fx + 1; velX = 0; }
                else { y -= fy + 1; velY = 0; }
            } else {
                if (BelowFalling()) { y = y - fy + 0x10; velY = 0; }
                else { x = x - fx + 0x10; velX = 0; }
            }
            break;
        case 0xB8:
            if (BelowFalling()) { x -= fx + 1; velX = 0; }
            else { y -= fy + 1; velY = 0; }
            break;
        case 0xBA:
            if (BelowRising()) { x = x - fx + 0x10; velX = 0; }
            else { y -= fy + 1; velY = 0; }
            break;
        case 0xE0:
            if (AboveRising()) { x -= fx + 1; velX = 0; }
            else { y = y - fy + 0x10; velY = 0; }
            break;
        case 0xE2:
            if (AboveFalling()) { x = x - fx + 0x10; velX = 0; }
            else { y = y - fy + 0x10; velY = 0; }
            break;
        case 0xCC: x -= fx + 1; velX = 0; break;
        case 0xB9: y -= fy + 1; velY = 0; break;
        case 0xCE: x = x - fx + 0x10; velX = 0; break;
        case 0xE1: y = y - fy + 0x10; velY = 0; break;
        case 0x52: EntitySetState(this, (TickFn)&Glide::Die); break;
        default:
            if (IsBouncy(&tile)) {
                if (tile == 0xB5 && AboveRising()) {
                    if (velX < velY) {
                        if (velY < 0) { velY = -(velY >> 1); if (velX < 0) velX = -(velX >> 1); }
                        while (tile == 0xB5 && AboveRising()) { y++; tile = EntityApplyMovementCallbacks(this, x, y); }
                    } else {
                        if (velX < 0) { velX = -(velX >> 1); if (velY < 0) velY = -(velY >> 1); }
                        while (tile == 0xB5 && AboveRising()) { x++; tile = EntityApplyMovementCallbacks(this, x, y); }
                    }
                } else if (tile == 0xB7 && AboveFalling()) {
                    if (-velX < velY) {
                        if (velY < 0) { velY = -(velY >> 1); if (velX > 0) velX = -(velX >> 1); }
                        while (tile == 0xB7 && AboveFalling()) { y++; tile = EntityApplyMovementCallbacks(this, x, y); }
                    } else {
                        if (velX > 0) { velX = -(velX >> 1); if (velY < 0) velY = -(velY >> 1); }
                        while (tile == 0xB7 && AboveFalling()) { x--; tile = EntityApplyMovementCallbacks(this, x, y); }
                    }
                } else if (tile == 0xDD && BelowFalling()) {
                    if (velX < -velY) {
                        if (velY > 0) { velY = -(velY >> 1); if (velX < 0) velX = -(velX >> 1); }
                        while (tile == 0xDD && BelowFalling()) { y--; tile = EntityApplyMovementCallbacks(this, x, y); }
                    } else {
                        if (velX < 0) { velX = -(velX >> 1); if (velY > 0) velY = -(velY >> 1); }
                        while (tile == 0xDD && BelowFalling()) { x++; tile = EntityApplyMovementCallbacks(this, x, y); }
                    }
                } else if (tile == 0xDF && BelowRising()) {
                    if (-velX < -velY) {
                        if (velY > 0) { velY = -(velY >> 1); if (velX > 0) velX = -(velX >> 1); }
                        while (tile == 0xDF && BelowRising()) { y--; tile = EntityApplyMovementCallbacks(this, x, y); }
                    } else {
                        if (velX > 0) { velX = -(velX >> 1); if (velY > 0) velY = -(velY >> 1); }
                        while (tile == 0xDF && BelowRising()) { x--; tile = EntityApplyMovementCallbacks(this, x, y); }
                    }
                } else if (tile == 0xB6) {
                    if (velY < 0) velY = -(velY >> 1);
                    u8 oy = y & 0xF; y = y - oy + 0x10;
                } else if (tile == 0xDE) {
                    if (velY > 0) velY = -(velY >> 1);
                    u8 oy = y & 0xF; y -= oy + 1;
                } else if (tile == 0xC9) {
                    if (velX < 0) velX = -(velX >> 1);
                    u8 ox = x & 0xF; x = x - ox + 0x10;
                } else if (tile == 0xCB) {
                    if (velX > 0) velX = -(velX >> 1);
                    u8 ox = x & 0xF; x -= ox + 1;
                }
            }
            break;
        }
    }
    if (hit) {
        if (!touching) PlayEntityPositionSound(this, FX_KLAY_SUB_BUMP);
        touching = 1;
    } else touching = 0;
    s32 nx = (x << 16) + xf, ny = (y << 16) + yf;
    nx += velX;
    ny += velY;
    x = nx >> 16;
    y = ny >> 16;
    xf = nx;
    yf = ny;
}

void Glide::Steer() {
    if (input->held & 0x2000) {
        turning = 1;
        turn += 0x10;
        if (turn > 0x40) turn = 0x40;
    } else if (input->held & 0x8000) {
        turning = 1;
        turn -= 0x10;
        if (turn < -0x40) turn = -0x40;
    } else if (turn > 0) {
        turn -= 8;
        if (turn < 0) turn = 0;
    } else if (turn < 0) {
        turn += 8;
        if (turn > 0) turn = 0;
    }
    angle += turn;
    if (input->held & jumpButton) {
        velY -= (csin(0x400 - angle) << 13) >> 12;
        velX += (ccos(0x400 - angle) << 13) >> 12;
        thrusting = 1;
    }
}

/* One sprite for each of 16 headings; the rest of the angle is done by turning
 * the sprite. */
void Glide::TurnSprite() {
    u8 now = ((angle + 0x80) >> 8) & 0xF;
    rotation = (s8)angle;
    if (thrusting && animFrame == 4) animFrame = 2;
    if (now != heading) {
        heading = now;
        u16 keep = animFrame;
        spriteId = glideHeadings[now];
        sprite.Load(spriteId);
        UpdateSpriteFrameData(this);
        animFrame = keep;
        p76 = 1;
    }
}

void Glide::Fly() {
    SetTick((TickFn)&Glide::Tick);
    SetEvent((EventFn)&Glide::OnEvent);
    s16 a = angle;
    u8 now = ((a + 0x80) >> 8) & 0xF;
    heading = now;
    rotation = (s8)a;
    SetEntitySpriteId(this, glideHeadings[now], 1);
}

void Glide::Die() {
    Point pos;
    pos.x = x;
    pos.y = y;
    LayerSprite *flash = new LayerSprite(D_8009C9C4, pos, 0x3D6, 0);
    flash->ctx->blend = 3;
    AddEntityToBothLists(g_pGameState, flash);
    AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_FX_WATER_BUBBLE_EXPLODE, pos, 0, 0x10000, 0x3D4, 0));
    ChangeRenderZOrder(g_pGameState, ctx, 0x3C5);
    for (u16 dir = 0; dir < 0x1000; dir += 0x200) Throw(dir, (dir >> 9) + 0x10);
    SetTick((TickFn)&Glide::Update);
    SetEvent((EventFn)&Glide::OnEventDying);
    SetEntitySpriteId(this, SPR_SUB_DIE, 1);
    rotation = angle;
    EntitySetRenderFlags(this, 0);
    SetQueued((TickFn)&Glide::EndLevel);
}

void Glide::EndLevel() {
    g_pGameState->levelOver = 1;
    EntitySetRenderFlags(this, 0);
}

void Glide::Exit() {
    fading = 0;
    exitTimer = 0x5C;
    SetTick((TickFn)&Glide::TickExit);
}

u8 Glide::IsBouncy(u8 *tile) {
    if ((u8)(*tile + 0x4B) < 3) return 1;
    if (*tile == 0xC9 || *tile == 0xCB || (u8)(*tile + 0x23) < 3) return 1;
    return 0;
}

void Glide::CheckZones() {
    u32 zone; s32 arg;
    if (CheckTriggerZoneCollision(g_pGameState, WorldX(), WorldY(), &zone, &arg)) {
        switch (zone) {
        case 0:
            EntitySetState(this, (TickFn)&Glide::Exit);
            exitLevel = arg;
            break;
        case 0x51: SetSpawnOffsetGroup1(g_pGameState, 1); break;
        case 0x65: SetSpawnOffsetGroup1(g_pGameState, 0); break;
        case 0x79: SetSpawnOffsetGroup1(g_pGameState, 2); break;
        case 0x52: SetSpawnOffsetGroup2(g_pGameState, 1); break;
        case 0x66: SetSpawnOffsetGroup2(g_pGameState, 0); break;
        case 0x7A: SetSpawnOffsetGroup2(g_pGameState, 2); break;
        default: {
            u8 r, g, b;
            if (HandleGenericTriggerZone(g_pGameState, zone, &r, &g, &b)) ctx->SetColour(r, g, b);
            break;
        }
        }
    }
}

void Glide::Throw(u16 dir, s32 speed) {
    s32 a = 0xC00 - dir;
    s32 dy = -((csin(a) * speed) >> 12);
    s32 dx = (ccos(a) * speed) >> 12;
    AddEntityToSortedRenderList(g_pGameState, new Shrapnel(parallax, x + dx, y + dy, (dx << 16) >> 6, (dy << 16) >> 6));
}

Pad *Glide::GetInput() { return input; }
void Glide::SetInput(Pad *pad) { input = pad; }
