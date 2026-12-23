/*
 * Moving platforms: ones that follow a path, ones that set off when stepped
 * on, the ring of small platforms, the timed switch and the clock platform.
 *
 * @symbol __6EntityUisssUc              InitEntitySprite
 * @symbol __8PlatformP5SpawnUiUcUc      InitGenericSpriteEntity
 * @symbol __8PlatformUissUsUcUc         InitClayballProjectile
 * @symbol _vt.8Platform                 D_800116E8
 * @symbol __12RingPlatformUissP6EntityUc InitCircularPlatformEntity
 * @symbol _vt.12RingPlatform            D_80011668
 * @symbol __12PathPlatformP5SpawnUiUc   InitClayballOnPath
 * @symbol _vt.12PathPlatform            D_800116A8
 * @symbol __12StepPlatformP5SpawnUiUc   InitClayballAtWaypoint
 * @symbol _vt.12StepPlatform            D_80011688
 * @symbol __11TimedSwitchP5SpawnUiUc    InitBonusClayballEntity
 * @symbol _vt.11TimedSwitch             D_80011628
 * @symbol __8ParticleUiG5PointUciii     InitParticleEntity
 * @symbol __4SignUis                    InitSwitchBlockEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
struct Spawn { u8 p00[8]; s16 x, y; u16 way; u8 p0E[4]; u16 type; u8 p14, channel, flags; };
struct Platform;
#define Apart(a, b) ((a) <= (b) ? (b) - (a) : (a) - (b))
extern "C" {
extern Point D_8009C0F4[];
Point SetEntitySpawnData(GameState *gs, u16 path);
void SendMessageToPlayer(GameState *gs, s32 mask, s32 ev, s32 arg, Entity *from);
void InterpolateTimedPathPosition(s16 *t, Point *pos, Point *points, s16 count, u8 rate);
void UpdateEntityAlongPath(s16 *distance, Point *pos, Point *points, s16 count, u8 open);
void ClayballResetState(Platform *e);

/* How long a closed path is, on the longer axis of each leg. */
s16 CalculatePathDistance(Point *points, s16 count) {
    s16 total = 0;
    s16 i = 0;
    if (count > 0) do {
        Point from = points[i];
        Point to;
        if (i + 1 >= count) to = points[0];
        else to = points[i + 1];
        s16 dx = Apart(from.x, to.x);
        s16 dy = Apart(from.y, to.y);
        if (dx >= dy) total += dx;
        else total += dy;
        i++;
    } while (i < count);
    return total;
}
}
struct Sign : Entity {
    Entity *owner; u8 p104[8]; Point off; u8 p110, look, p112[2]; /* 100, 10C, 111 */
    Sign(u32 sprite, s16 z);
    void SetOffset(Point p) { off = p; }
};
struct Platform : Entity {
    Spawn *spawn; Point home; Point *points; s16 count, along; /* 100, 104, 108, 10C, 10E */
    u8 p110[4]; s32 riseY; u8 open, rate, look, p11B; /* 114, 118 */
    Sign *sign; u16 path; u8 done, p123;    /* 11C, 120, 122 */
    void Setup(u16 way, u8 a, u8 b) asm("GenericSpriteEntityInitCallback");
    void Tick() asm("GenericSpriteEntityTickCallback");
    void Follow(Point &to) {
        x = home.x + to.x;
        riseY = (home.y + to.y - y) << 16;
        y = home.y + to.y;
    }
    void MoveTimed() asm("EntityTick_InterpolateTimedPath");
    s32 OnSign(u16 ev, s32 arg, Entity *from) asm("EntityCollision_SpawnSwitchBlock");
    Platform(Spawn *s, u32 image, u8 a, u8 b);
    Platform(u32 image, s16 px, s16 py, u16 way, u8 a, u8 b);
    ~Platform();
};
Platform::Platform(Spawn *s, u32 image, u8 a, u8 b) : Entity(image, 0x3C0, s->x, s->y - 1, 0) {
    spawn = s;
    Setup(spawn->way, a, b);
}
Platform::Platform(u32 image, s16 px, s16 py, u16 way, u8 a, u8 b) : Entity(image, 0x3C0, px, py, 0) {
    spawn = 0;
    Setup(way, a, b);
}
void Platform::MoveTimed() {
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, rate);
    Follow(at);
    if (open) {
        if (at.x == points[count - 1].x && at.y == points[count - 1].y) along = 0;
    }
}
static inline s32 BaseEvent(Platform *e, u16 ev) {
    s32 result = 0;
    if (ev == EV_FIND_PLATFORM) result = (s32)e;
    return result;
}
/* Touched by the player: show the sign for where this goes. */
s32 Platform::OnSign(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    if (ev != EV_ANIM_CUE) result = BaseEvent(this, ev);
    else {
        if (!sign && !frame && arg != 0x1084280 && path) {
            Point at = SetEntitySpawnData(g_pGameState, path);
            if (at.x || at.y) {
                at.x += home.x;
                at.y += home.y;
                sign = new Sign(arg, 0x3BF);
                AddEntityToSortedRenderList(g_pGameState, sign);
                sign->owner = this;
                sign->SetOffset(at);
                sign->look = look;
            }
        }
    }
    return result;
}

/* Goes round its path, faster while someone rides it. */
struct PathPlatform : Platform {
    union { s32 speed; struct { u16 low; s16 whole; } s; }; /* 124 */
    s32 Step() { return s.whole; }
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("PathFollowerEventHandler");
    void Move() asm("PathFollowerUpdatePosition");
    void SlowDown() asm("PathFollowerUpdateWithSpeedDown");
    void SpeedUp() asm("PathFollowerUpdateWithSpeedUp");
    PathPlatform(Spawn *s, u32 image, u8 a);
    ~PathPlatform();
};
PathPlatform::PathPlatform(Spawn *sp, u32 image, u8 a) : Platform(sp, image, a, 0) {
    speed = 0x10000;
    if (points) {
        SetEvent((EventFn)&PathPlatform::OnEvent);
        SetRender((TickFn)&PathPlatform::SlowDown);
        u32 now = g_pGameState->frame;
        along = now % CalculatePathDistance(points, count);
    }
}
void PathPlatform::Move() {
    Point at;
    along += Step();
    UpdateEntityAlongPath(&along, &at, points, count, open);
    Follow(at);
}
void PathPlatform::SlowDown() {
    Move();
    if (speed > 0x10000) {
        speed -= 0x10000;
        if (speed < 0x10000) speed = 0x10000;
    }
}
void PathPlatform::SpeedUp() {
    Move();
    if (speed < 0x80000) {
        speed += 0x5000;
        if (speed > 0x80000) speed = 0x80000;
    }
}

/* Sets off along its path when stepped on, and drops at the end. */
struct StepPlatform : Platform {
    Entity *rider; s16 p128;                /* 124, 128 */
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardEventHandler");
    void Move() asm("CircularPlatformUpdatePath");
    void Drop() asm("PathFollowerApplyFallVelocity");
    void DropTick() asm("PathFollowerTickWithOffscreenCheck");
    StepPlatform(Spawn *s, u32 image, u8 a);
    ~StepPlatform();
};
StepPlatform::StepPlatform(Spawn *s, u32 image, u8 a) : Platform(s, image, a, 0) {
    p70 = 1;
    SetEvent((EventFn)&StepPlatform::OnEvent);
    SetRender(0);
    along = 0;
    if (points) {
        x = home.x + points->x;
        y = home.y + points->y;
    }
    rider = 0;
    p128 = 0;
    look = 0;
}
void StepPlatform::DropTick() {
    EntityUpdateCallback(this);
    if (IsEntityOffScreen(this)) {
        g_pGameState->Send(EV_GAME, 0, this);
        if (sign) {
            sign->Send(EV_GONE, 0, this);
            sign = 0;
        }
    }
}
void StepPlatform::Move() {
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, rate);
    Follow(at);
    if (along >> 3 == count - 1) {
        SetEvent(0);
        SetTick((TickFn)&StepPlatform::DropTick);
        SetRender((TickFn)&StepPlatform::Drop);
        if (rider) rider->Send(EV_CARRIER_GONE, 0, this);
    }
}

/* One of six that circle in two rings of three. */
struct RingPlatform : Platform {
    Entity *centre, *rider; u8 index;       /* 124, 128, 12C */
    void Tick() asm("ClayballTickWithParticleSpawn");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("CircularPlatformEventHandler");
    void Move() asm("CircularPlatformUpdateWithMirror");
    RingPlatform(u32 image, s16 px, s16 py, Entity *c, u8 i);
    ~RingPlatform();
};
RingPlatform::RingPlatform(u32 image, s16 px, s16 py, Entity *c, u8 i) : Platform(image, px, py, 0, 0, 0) {
    SetTick((TickFn)&RingPlatform::Tick);
    SetEvent((EventFn)&RingPlatform::OnEvent);
    SetRender((TickFn)&RingPlatform::Move);
    index = i;
    *(volatile s16 *)&count = 32;           /* the original reads it back */
    points = D_8009C0F4;
    home.x = x;
    home.y = y;
    active = 0;
    done = 0;
    centre = c;
    rider = 0;
    along = (index % 3) * (*(s16 *)&count * rate / 3);
}
void RingPlatform::Tick() {
    Platform::Tick();
    if (done) {
        g_pGameState->Send(EV_GAME, 0, this);
        Point at;
        at.x = x + 0x22;
        at.y = y + 0x10;
        Particle *p = new Particle(SPR_FX_EXPLODE_NORMAL, at, flipX, baseScaleX, 0x3D4, 0);
        p->ctx->SetBlend(1);
        AddEntityToSortedRenderList(g_pGameState, p);
        if (rider) rider->Send(EV_CARRIER_GONE, 0, this);
    }
}
void RingPlatform::Move() {
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, rate);
    if (index < 3) at.x = -at.x;
    Follow(at);
}

/* A switch that works for a while after being pressed. */
struct TimedSwitch : Platform {
    u16 left; u8 pressed, hurry; s32 tickVoice, hum; /* 124, 126, 127, 128, 12C */
    void Tick() asm("ShrineyGuardSoundUpdateTick");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardEventWithSound");
    TimedSwitch(Spawn *s, u32 image, u8 a);
    ~TimedSwitch();
};
TimedSwitch::TimedSwitch(Spawn *s, u32 image, u8 a) : Platform(s, image, a, 0) {
    allocSize = 899;
    SetEvent((EventFn)&TimedSwitch::OnEvent);
    SetTick((TickFn)&TimedSwitch::Tick);
    left = 0;
    pressed = 0;
    hurry = 0;
    tickVoice = -1;
    hum = -1;
}
void TimedSwitch::Tick() {
    UpdateEntitySoundPanning(this, hum);
    if (pressed) {
        PlayEntityPositionSound(this, FX_SHUTTLE_HOLOGRAM_ON);
        StopSPUVoice(hum);
        hum = PlayEntityPositionSound(this, FX_SHUTTLE_HOLOGRAM_READY);
        SendMessageToPlayer(g_pGameState, 8, EV_SWITCH_ON, spawn->channel, this);
        pressed = 0;
    }
    if (left) {
        UpdateEntitySoundPanning(this, tickVoice);
        left--;
        if (!hurry && left < 90) {
            StopSPUVoice(tickVoice);
            tickVoice = PlayEntityPositionSound(this, FX_SHUTTLE_HOLOGRAM_TIMER);
            hurry = 1;
        }
        if (!left) {
            StopSPUVoice(tickVoice);
            tickVoice = -1;
            StopSPUVoice(hum);
            hum = -1;
            PlayEntityPositionSound(this, FX_SHUTTLE_HOLOGRAM_OFF);
            SendMessageToPlayer(g_pGameState, 8, EV_SWITCH_OFF, spawn->channel, this);
        }
    }
    Platform::Tick();
}
/* Appears when its switch is pressed. */
struct SwitchedPlatform : Platform {
    Entity *rider;                          /* 124 */
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ClayballSwitchEventHandler");
};
s32 SwitchedPlatform::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_FIND_PLATFORM:
        result = (s32)this;
        break;
    case EV_RIDER_ON:
        rider = from;
        break;
    case EV_RIDER_OFF:
        rider = 0;
        break;
    case EV_SWITCH_OFF:
        if (arg == spawn->channel) ClayballResetState(this);
        break;
    }
    return result;
}

/* A platform with a clock hand on it. */
struct ClockPlatform : Platform {
    u8 p124[8]; Point at; Entity *hand; s32 p134, size; /* 12C, 130, 138 */
    void Appear() asm("ShrineyGuardDeactivateWithSound");
    void Grow() asm("ClayballIndicatorExpandTick");
    void Tick() asm("ClayballIndicatorWaitTick");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ClayballIndicatorEventHandler");
    void PlaceHand() asm("UpdateChildEntityOffset");
};
void ClockPlatform::Grow() {
    SetSize(baseScaleX + size / 30);
    EntityUpdateCallback(this);
    if (baseScaleX >= size) {
        PlaceHand();
        SetAnimationTargetFrameIndex(hand, 0);
        SetAnimationFrameIndex(hand, 0);
        EntitySetRenderFlags(hand, 0);
        hand->ctx->visible = 1;
        SetSize(size);
        SetTick((TickFn)&ClockPlatform::Tick);
        SetEvent((EventFn)&ClockPlatform::OnEvent);
    }
}
void ClockPlatform::Appear() {
    PlayEntityPositionSound(this, FX_OBJECT_REAPPEAR);
    SetSize(0);
    ctx->visible = 1;
    if (points) SetRender((TickFn)&Platform::MoveTimed);
    SetEvent(0);
    SetTick((TickFn)&ClockPlatform::Grow);
}
/* At three quarters size only some pixels line up. */
static inline s16 Snap(s16 v) { if ((v & 3) == 1 || (v & 3) == 2) v++; return v; }
void ClockPlatform::PlaceHand() {
    if (hand) {
        if (PlainScaleX() != 0xC000) {
            hand->x = x + at.x;
            hand->y = y + at.y;
        } else {
            s16 hx = x + at.x;
            if ((hx & 3) == 1 || (hx & 3) == 2) hx++;
            s16 hy = y + at.y;
            if ((hy & 3) == 1 || (hy & 3) == 2) hy++;
            hand->x = hx;
            hand->y = hy;
        }
    }
}
