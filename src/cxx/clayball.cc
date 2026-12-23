/*
 * Balls of clay and platforms that follow a path.
 */
#include "asset_names.hh"
#include "platform.hh"
#include "cues.hh"

#define ApartM(a, b) ((a) <= (b) ? (b) - (a) : (a) - (b))
extern "C" {
void UpdateEntityAlongPath(s16 *distance, Point *pos, Point *points, s16 count, u8 closed);
}

#define DISTANCE(a, b) ((a) <= (b) ? (b) - (a) : (a) - (b))
#define PIECE(sprite) g_pGameState->Add(new Debris(sprite, x + at.x, y + at.y, baseScaleX))

Point ringPoints[] asm("D_8009C0F4") = {
    {1, -64}, {13, -63}, {25, -59}, {36, -53}, {46, -45}, {54, -36}, {60, -25}, {63, -13}, {64, 0},
    {63, 12}, {60, 24}, {54, 35}, {46, 45}, {36, 53}, {25, 59}, {13, 62}, {1, 63}, {-12, 62},
    {-24, 59}, {-35, 53}, {-44, 45}, {-52, 35}, {-58, 24}, {-62, 12}, {-63, 0}, {-62, -13},
    {-58, -25}, {-52, -36}, {-44, -45}, {-35, -53}, {-24, -59}, {-12, -63}
};

/* How long a closed path is, on the longer axis of each leg. */
extern "C" s16 CalculatePathDistance(Point *points, s16 count) {
    s16 total = 0;
    s16 i = 0;
    if (count > 0) do {
        Point from = points[i];
        Point to;
        if (i + 1 >= count) to = points[0];
        else to = points[i + 1];
        s16 dx = ApartM(from.x, to.x);
        s16 dy = ApartM(from.y, to.y);
        if (dx >= dy) total += dx;
        else total += dy;
        i++;
    } while (i < count);
    return total;
}

/* When the walk passes the end it starts again, and the caller's distance is
   cut to what was left. `open` paths have no leg from the last point back. */
extern "C" void UpdateEntityAlongPath(s16 *distance, Point *pos, Point *points, s16 count, u8 open) {
    s16 left = *distance;
    s16 i = 0;
    pos->x = points[0].x;
    pos->y = points[0].y;
    if (left > 0) do {
        if (open && i == count - 1) {
            i = 0;
            *distance = left;
        }
        Point from = points[i];
        Point to;
        if (i + 1 >= count) to = points[0];
        else to = points[i + 1];
        s16 dx, dy;
        { s16 a = to.x; s16 b = from.x; if (b <= a) dx = a - b; else dx = b - a; }
        { s16 a = to.y; s16 b = from.y; if (b <= a) dy = a - b; else dy = b - a; }
        if (dx >= dy) {
            if (left >= dx) {
                left -= dx;
                i++;
                if (i >= count) {
                    i = 0;
                    *distance = left;
                }
                pos->x = points[i].x;
                pos->y = points[i].y;
            } else {
                if (from.x <= to.x) pos->x += left;
                else pos->x -= left;
                if (from.y <= to.y) pos->y = points[i].y + left * dy / dx;
                else pos->y = points[i].y - left * dy / dx;
                left = 0;
            }
        } else {
            if (left >= dy) {
                left -= dy;
                i++;
                if (i >= count) {
                    i = 0;
                    *distance = left;
                }
                pos->x = points[i].x;
                pos->y = points[i].y;
            } else {
                if (from.x <= to.x) pos->x = points[i].x + left * dx / dy;
                else pos->x = points[i].x - left * dx / dy;
                if (from.y <= to.y) pos->y += left;
                else pos->y -= left;
                left = 0;
            }
        }
    } while (left > 0);
}

/* The longer side of the leg sets the pace; the shorter side follows. */
extern "C" void InterpolateTimedPathPosition(s16 *time, Point *out, Point *path, s16 count, s16 ticks) {
    s16 leg = *time / ticks;
    s32 rest = *time % ticks;
    if (leg >= count) {
        leg = 0;
        *time = rest;
    }
    s16 step = *time % ticks;
    out->x = path[leg].x;
    out->y = path[leg].y;
    Point from = path[leg];
    Point to;
    if (leg + 1 >= count) to = path[0];
    else to = path[leg + 1];
    s16 dx = DISTANCE(from.x, to.x);
    s16 dy = DISTANCE(from.y, to.y);
    if (dx >= dy) {
        if (dx == 0) return;
        s16 done = dx * step / ticks;
        if (from.x <= to.x) out->x += done;
        else out->x -= done;
        if (from.y <= to.y) out->y = path[leg].y + done * dy / dx;
        else out->y = path[leg].y - done * dy / dx;
    } else {
        s16 done = dy * step / ticks;
        if (from.x <= to.x) out->x = path[leg].x + done * dx / dy;
        else out->x = path[leg].x - done * dx / dy;
        if (from.y <= to.y) out->y += done;
        else out->y -= done;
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
void Platform::Setup(u16 way, u8 push, u8 hurt) {
    allocSize = 900;
    mask = 8;
    goesWithHead = 0;
    pushes = push;
    hurts = hurt;
    SetTick((TickFn)&Platform::Tick);
    SetEvent((EventFn)&Platform::OnEvent);
    ctx->SetBlend(1);
    if (g_pGameState->worldScale == 0xC000 && !g_pGameState->level.FullSizeObjects()) UseWorldScale();
    path = way;
    rate = 8;
    squash = 0;
    riseY = 0;
    closed = 0;
    home.x = x;
    home.y = y;
    if (path) {
        g_pGameState->SwitchMap(path, &points, &count);
        if (count) {
            SetRender((TickFn)&Platform::MoveTimed);
            along = g_pGameState->frame % (count * rate);
            Point at;
            InterpolateTimedPathPosition(&along, &at, points, count, rate);
            x = home.x + at.x;
            y = home.y + at.y;
        } else path = 0;
        if (points[count - 1].x == points[0].x && points[count - 1].y == points[0].y) {
            closed = 1;
            count--;
        }
    }
    if (path == 0) {
        x = home.x;
        y = home.y;
        points = 0;
        count = 0;
    }
    beam = 0;
    Tint(g_pGameState->tint1[0], g_pGameState->tint1[1], g_pGameState->tint1[2]);
    TakeZoneColour();
}

void Platform::TakeZoneColour() {
    u32 zone;
    s32 arg;
    u8 r, g, b;
    if (!spawn) return;
    if (!g_pGameState->FindZone(spawn->x, spawn->y, &zone, &arg)) return;
    if (!g_pGameState->ZoneTint(zone, &r, &g, &b)) return;
    ctx->SetColour(r, g, b);
}
void Platform::Tick() {
    Entity::Update();
    if (hurts) HitBox(2, EV_HURT, 1);
    else if (pushes) HitBox(2, EV_PUSHED, riseY);
    s32 gone = 0;
    if (spawn && IsOffScreen()) gone = g_pGameState->IsOffScreen(spawn) != 0;
    if (gone) {
        spawn->flags &= ~1;
        spawn = 0;
        g_pGameState->Send(EV_REMOVE, 0, this);
        if (beam) {
            beam->Send(EV_GONE, 0, this);
            beam = 0;
        }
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
        if (!beam && !frame && arg != CUE_LOOP_START && path) {
            Point at = g_pGameState->SwitchMapAt(path);
            if (at.x || at.y) {
                at.x += home.x;
                at.y += home.y;
                beam = new ElectroBeam(arg, 0x3BF);
                g_pGameState->Add(beam);
                beam->from = this;
                beam->SetEnd(at);
                beam->squash = squash;
            }
        }
    }
    return result;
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
static inline void TakeSpawnColour(Platform *e) {
    if (e->spawn) {
        u32 zone; s32 arg;
        if (g_pGameState->FindZone(e->spawn->x, e->spawn->y, &zone, &arg)) {
            u8 r, g, b;
            if (g_pGameState->ZoneTint(zone, &r, &g, &b)) e->ctx->SetColour(r, g, b);
        }
    }
}
ClockPlatform::ClockPlatform(SpawnDef *s, u32 image, u8 push) : Platform(s, image, push, 0) {
    Tint(g_pGameState->tint[0], g_pGameState->tint[1], g_pGameState->tint[2]);
    TakeSpawnColour(this);
    rider = 0;
    wait = 0;
    SetState((TickFn)&ClockPlatform::Idle);
    if (spawn->type == 0x13) {
        at.x = 0x21;
        at.y = 0x17;
    } else if (spawn->type == 0x14) {
        at.x = 0x19;
        at.y = 0x14;
    } else {
        at.x = 0x12;
        at.y = 0x15;
    }
    hand = new Entity(SPR_SHUTTLE_CLOCK_HAND, 0x3C5, x + at.x, y + at.y, 0);
    hand->allocSize = 0x38E;
    hand->SetLastFrame(0);
    hand->SetFrame(0);
    hand->SetLoops(0);
    hand->active = 0;
    hand->UseWorldScale();
    g_pGameState->Add(hand);
    size = baseScaleX;
}

ClockPlatform::~ClockPlatform() {
    if (hand) {
        g_pGameState->RemoveDrawing(hand->ctx);
        g_pGameState->RemoveTicking(hand);
        delete hand;
        hand = 0;
    }
}
void ClockPlatform::Tick() {
    if (wait && --wait == 0) SetState((TickFn)&ClockPlatform::Shatter);
    Platform::Tick();
    PlaceHand();
}

void ClockPlatform::GrowTick() {
    SetBaseScale(baseScaleX + size / 30);
    Entity::Update();
    if (baseScaleX >= size) {
        PlaceHand();
        hand->SetLastFrame(0);
        hand->SetFrame(0);
        hand->SetLoops(0);
        hand->ctx->visible = 1;
        SetBaseScale(size);
        SetTick((TickFn)&ClockPlatform::Tick);
        SetEvent((EventFn)&ClockPlatform::OnEvent);
    }
}
void ClockPlatform::HiddenTick() {
    if (timer && --timer == 0) SetState((TickFn)&ClockPlatform::Grow);
    Update();
}
static inline s32 PlainEvent(Platform *e, u16 ev) {
    s32 result = 0;
    if (ev == EV_FIND_PLATFORM) result = (s32)e;
    return result;
}
static inline s32 PlatformEvent(Platform *e, u16 ev, s32 arg) {
    s32 result = 0;
    if (ev != EV_ANIM_CUE) result = PlainEvent(e, ev);
    else {
        if (!e->beam && !e->frame && arg != CUE_LOOP_START && e->path) {
            Point at = g_pGameState->SwitchMapAt(e->path);
            if (at.x || at.y) {
                at.x += e->home.x;
                at.y += e->home.y;
                e->beam = new ElectroBeam(arg, 0x3BF);
                g_pGameState->Add(e->beam);
                e->beam->from = e;
                e->beam->SetEnd(at);
                e->beam->squash = e->squash;
            }
        }
    }
    return result;
}

s32 ClockPlatform::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = PlatformEvent(this, ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        rider = from;
        SetState((TickFn)&ClockPlatform::Start);
        break;
    case EV_RIDER_OFF:
        rider = 0;
        break;
    }
    return result;
}
void ClockPlatform::Start() {
    wait = 30;
    hand->SetLastFrame(-1);
    SetTick((TickFn)&ClockPlatform::Tick);
    SetEvent((EventFn)&ClockPlatform::OnEvent);
}
void ClockPlatform::Shatter() {
    if (hand) hand->ctx->visible = 0;
    Point pos;
    pos.x = x + at.x;
    pos.y = y + at.y;
    Particle *burst = new Particle(SPR_SHUTTLE_EXPLODE, pos, flipX, baseScaleX, 0x3D4, 0);
    burst->ctx->SetBlend(1);
    g_pGameState->Add(burst);
    PIECE(SPR_SHUTTLE_EXPLODE_PIECE_01);
    PIECE(SPR_SHUTTLE_EXPLODE_PIECE_02);
    PIECE(FX_PLAYER_SWIM_PRE);
    PIECE(SPR_SHUTTLE_EXPLODE_PIECE_04);
    if (rider) {
        rider->Send(EV_CARRIER_GONE, 0, this);
        rider = 0;
    }
    if (points) SetRender(0);
    timer = 300;
    SetEvent(0);
    SetTick((TickFn)&ClockPlatform::HiddenTick);
    ctx->visible = 0;
}
void ClockPlatform::Idle() {
    SetTick((TickFn)&ClockPlatform::Tick);
    SetEvent((EventFn)&ClockPlatform::OnEvent);
}
void ClockPlatform::Grow() {
    Play(FX_OBJECT_REAPPEAR);
    SetBaseScale(0);
    ctx->visible = 1;
    if (points) SetRender((TickFn)&Platform::MoveTimed);
    SetEvent(0);
    SetTick((TickFn)&ClockPlatform::GrowTick);
}
void ClockPlatform::PlaceHand() {
    if (hand) {
        if (PlainScaleX(this) != 0xC000) {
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

PathPlatform::PathPlatform(SpawnDef *sp, u32 image, u8 push) : Platform(sp, image, push, 0) {
    speed = 0x10000;
    if (points) {
        SetEvent((EventFn)&PathPlatform::OnEvent);
        SetRender((TickFn)&PathPlatform::SlowDown);
        u32 now = g_pGameState->frame;
        along = now % CalculatePathDistance(points, count);
    }
}

s32 PathPlatform::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = PlatformEvent(this, ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        SetRender((TickFn)&PathPlatform::SpeedUp);
        break;
    case EV_RIDER_OFF:
        SetRender((TickFn)&PathPlatform::SlowDown);
        break;
    }
    return result;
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
    goesWithHead = 1;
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
void StepPlatform::MoveTick() {
    Update();
    if (pushes) HitBox(2, EV_PUSHED, riseY);
}
void StepPlatform::DropTick() {
    Entity::Update();
    if (IsOffScreen()) {
        g_pGameState->Send(EV_REMOVE, 0, this);
        if (beam) {
            beam->Send(EV_GONE, 0, this);
            beam = 0;
        }
    }
}
void StepPlatform::Drop() {
    y = y + fall;
    fall = fall + 1;
}
s32 StepPlatform::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = PlatformEvent(this, ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        if (spawn->channel) g_pGameState->SendToSubject(8, EV_SWITCH_ON, spawn->channel, this);
        SetRender((TickFn)&StepPlatform::Move);
        SetTick((TickFn)&StepPlatform::MoveTick);
        rider = from;
        if (spawn->type == 0x39) Play(FX_SHUTTLE_CASTLE);
        break;
    case EV_RIDER_OFF:
        rider = 0;
        break;
    case EV_SWITCH_ON:
        if (arg == spawn->channel) {
            SetRender((TickFn)&StepPlatform::Move);
            SetTick((TickFn)&StepPlatform::MoveTick);
        }
        break;
    }
    return result;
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
    points = ringPoints;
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
        g_pGameState->Send(EV_REMOVE, 0, this);
        Point at;
        at.x = x + 0x22;
        at.y = y + 0x10;
        Particle *p = new Particle(SPR_FX_EXPLODE_NORMAL, at, flipX, baseScaleX, 0x3D4, 0);
        p->ctx->SetBlend(1);
        g_pGameState->Add(p);
        if (rider) rider->Send(EV_CARRIER_GONE, 0, this);
    }
}
s32 RingPlatform::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = PlatformEvent(this, ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        centre->Send(EV_RIDER_ON, 0, this);
        rider = from;
        break;
    case EV_RIDER_OFF:
        rider = 0;
        break;
    case EV_TAKE:
        done = 1;
        break;
    case EV_CLAIM:
        ctx->SetColour(0x20, 0x80, 0x20);
        break;
    case EV_LIGHT:
        ctx->SetColour(0x40, 0xA0, 0);
        break;
    }
    return result;
}
void RingPlatform::Move() {
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, rate);
    if (index < 3) at.x = -at.x;
    Follow(at);
}
SwitchedPlatform::SwitchedPlatform(SpawnDef *s, u32 image, u8 push) : Platform(s, image, push, 0) {
    squash = 0;
    rider = 0;
    Hide();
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
s32 SwitchedPlatform::OnHiddenEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_SWITCH_ON && arg == spawn->channel) {
        source = from;
        Show();
    }
    return 0;
}

void SwitchedPlatform::Hide() {
    if (beam) {
        g_pGameState->Remove(beam);
        beam = 0;
    }
    if (rider) {
        rider->Send(EV_CARRIER_GONE, 0, this);
        rider = 0;
    }
    SetEvent((EventFn)&SwitchedPlatform::OnHiddenEvent);
    SetLastFrame(frame);
    SetLoops(0);
    ctx->visible = 0;
}
void SwitchedPlatform::Show() {
    if (spawn->type == 0x5A) beam = new ElectroBeam(SPR_ELECTRO_BEAM_LARGE, 0x2EE);
    else if (spawn->type == 0x5B) beam = new ElectroBeam(SPR_ELECTRO_BEAM_MEDIUM, 0x2EE);
    else beam = new ElectroBeam(SPR_ELECTRO_BEAM_SMALL, 0x2EE);
    g_pGameState->Add(beam);
    beam->from = this;
    Point at;
    at.x = source->WorldX() + 4;
    at.y = source->WorldY() + 4;
    beam->SetEnd(at);
    beam->squash = squash;
    SetEvent((EventFn)&SwitchedPlatform::OnEvent);
    SetLastFrame(-1);
    SetLoops(1);
    ctx->visible = 1;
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
    PanVoice(hum);
    if (pressed) {
        Play(FX_SHUTTLE_HOLOGRAM_ON);
        StopSPUVoice(hum);
        hum = Play(FX_SHUTTLE_HOLOGRAM_READY);
        g_pGameState->SendToSubject(8, EV_SWITCH_ON, spawn->channel, this);
        pressed = 0;
    }
    if (left) {
        PanVoice(tickVoice);
        left--;
        if (!hurry && left < 90) {
            StopSPUVoice(tickVoice);
            tickVoice = Play(FX_SHUTTLE_HOLOGRAM_TIMER);
            hurry = 1;
        }
        if (!left) {
            StopSPUVoice(tickVoice);
            tickVoice = -1;
            StopSPUVoice(hum);
            hum = -1;
            Play(FX_SHUTTLE_HOLOGRAM_OFF);
            g_pGameState->SendToSubject(8, EV_SWITCH_OFF, spawn->channel, this);
        }
    }
    Platform::Tick();
}
s32 TimedSwitch::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = PlatformEvent(this, ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        StopSPUVoice(tickVoice);
        tickVoice = -1;
        left = 0;
        pressed = 1;
        break;
    case EV_RIDER_OFF:
        left = 300;
        hurry = 0;
        break;
    }
    return result;
}
TimedSwitch::~TimedSwitch() {
    StopSPUVoice(tickVoice);
    tickVoice = -1;
    StopSPUVoice(hum);
    hum = -1;
}
