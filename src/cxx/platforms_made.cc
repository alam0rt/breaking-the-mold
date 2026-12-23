/*
 * Moving platforms: ones that follow a path, ones that set off when stepped
 * on, the ring of small platforms, the timed switch and the clock platform.
 *
 * @symbol __6EntityUisssUc               InitEntitySprite
 * @symbol __8PlatformP8SpawnDefUiUcUc    InitGenericSpriteEntity
 * @symbol __8PlatformUissUsUcUc          InitClayballProjectile
 * @symbol _vt.8Platform                  D_800116E8
 * @symbol __12RingPlatformUissP6EntityUc InitCircularPlatformEntity
 * @symbol _vt.12RingPlatform             D_80011668
 * @symbol __12PathPlatformP8SpawnDefUiUc InitClayballOnPath
 * @symbol _vt.12PathPlatform             D_800116A8
 * @symbol __12StepPlatformP8SpawnDefUiUc InitClayballAtWaypoint
 * @symbol _vt.12StepPlatform             D_80011688
 * @symbol __11TimedSwitchP8SpawnDefUiUc  InitBonusClayballEntity
 * @symbol _vt.11TimedSwitch              D_80011628
 * @symbol __8ParticleUiG5PointUcisUc     InitParticleEntity
 * @symbol __11ElectroBeamUis             InitSwitchBlockEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "platform.hh"
#define Apart(a, b) ((a) <= (b) ? (b) - (a) : (a) - (b))
extern "C" {
extern Point D_8009C0F4[];
Point SetEntitySpawnData(GameState *gs, u16 path);
void UpdateEntityAlongPath(s16 *distance, Point *pos, Point *points, s16 count, u8 closed);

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
Platform::Platform(SpawnDef *s, u32 image, u8 push, u8 hurt) : Entity(image, 0x3C0, s->x, s->y - 1, 0) {
    spawn = s;
    Setup(spawn->group, push, hurt);
}
Platform::Platform(u32 image, s16 px, s16 py, u16 way, u8 push, u8 hurt) : Entity(image, 0x3C0, px, py, 0) {
    spawn = 0;
    Setup(way, push, hurt);
}
void Platform::MoveTimed() {
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, rate);
    Follow(at);
    if (closed) {
        if (at.x == points[count - 1].x && at.y == points[count - 1].y) along = 0;
    }
}
static inline s32 BaseEvent(Platform *e, u16 ev) {
    s32 result = 0;
    if (ev == EV_FIND_PLATFORM) result = (s32)e;
    return result;
}
/* Touched by the player: show the sign for where this goes. */
s32 Platform::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    if (ev != EV_ANIM_CUE) result = BaseEvent(this, ev);
    else {
        if (!beam && !frame && arg != 0x1084280 && path) {
            Point at = SetEntitySpawnData(g_pGameState, path);
            if (at.x || at.y) {
                at.x += home.x;
                at.y += home.y;
                beam = new ElectroBeam(arg, 0x3BF);
                AddEntityToSortedRenderList(g_pGameState, beam);
                beam->from = this;
                beam->SetEnd(at);
                beam->squash = squash;
            }
        }
    }
    return result;
}

PathPlatform::PathPlatform(SpawnDef *sp, u32 image, u8 push) : Platform(sp, image, push, 0) {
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
    UpdateEntityAlongPath(&along, &at, points, count, closed);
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

StepPlatform::StepPlatform(SpawnDef *s, u32 image, u8 push) : Platform(s, image, push, 0) {
    p70 = 1;
    SetEvent((EventFn)&StepPlatform::OnEvent);
    SetRender(0);
    along = 0;
    if (points) {
        x = home.x + points->x;
        y = home.y + points->y;
    }
    rider = 0;
    fall = 0;
    squash = 0;
}
void StepPlatform::DropTick() {
    EntityUpdateCallback(this);
    if (IsEntityOffScreen(this)) {
        g_pGameState->Send(EV_GAME, 0, this);
        if (beam) {
            beam->Send(EV_GONE, 0, this);
            beam = 0;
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

TimedSwitch::TimedSwitch(SpawnDef *s, u32 image, u8 push) : Platform(s, image, push, 0) {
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
        if (arg == spawn->channel) Hide();
        break;
    }
    return result;
}

void ClockPlatform::GrowTick() {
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
void ClockPlatform::Grow() {
    PlayEntityPositionSound(this, FX_OBJECT_REAPPEAR);
    SetSize(0);
    ctx->visible = 1;
    if (points) SetRender((TickFn)&Platform::MoveTimed);
    SetEvent(0);
    SetTick((TickFn)&ClockPlatform::GrowTick);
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
