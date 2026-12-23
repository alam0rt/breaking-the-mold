/*
 * The platforms: round balls that hang still, move or appear.
 */
#ifndef PLATFORM_HH
#define PLATFORM_HH
#include "object.hh"

struct Platform : Entity {
    SpawnDef *spawn; Point home; Point *points; s16 count, along; /* 100, 104, 108, 10C, 10E */
    u8 hurts, pushes, p112[2]; s32 riseY;   /* 110, 114 */
    u8 closed, rate, squash, p11B; ElectroBeam *beam; u16 path; u8 done, p123; /* 118, 11C, 120, 122: closed = its path is a ring */
    Platform(SpawnDef *s, u32 image, u8 push, u8 hurt);
    Platform(u32 image, s16 px, s16 py, u16 way, u8 push, u8 hurt);
    void Setup(u16 way, u8 push, u8 hurt);
    void Tick();
    void TakeZoneColour();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    void MoveTimed();
    void Tint(u8 r, u8 g, u8 b) { ctx->SetColour(r, g, b); }
    void Follow(Point &to) {
        x = home.x + to.x;
        riseY = (home.y + to.y - y) << 16;
        y = home.y + to.y;
    }
};
/* Has a clock hand on it. Blows up half a second after it is stood on, and
 * comes back later. */
struct ClockPlatform : Platform {
    u8 wait, p125[3]; Entity *rider; Point at; Entity *hand; u16 timer, p136; s32 size; /* 124, 128 .. 138 */
    ClockPlatform(SpawnDef *s, u32 image, u8 push);
    ~ClockPlatform();
    void Tick();
    void HiddenTick();
    void GrowTick();
    void PlaceHand();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    void Idle();
    void Start();
    void Shatter();
    void Grow();
};
/* Goes round its path, faster while someone rides it. */
struct PathPlatform : Platform {
    union { s32 speed; struct { u16 low; s16 whole; } s; }; /* 124 */
    PathPlatform(SpawnDef *s, u32 image, u8 push);
    s32 Step() { return s.whole; }
    void Move();
    void SlowDown();
    void SpeedUp();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
};
/* Sets off along its path when stepped on or switched on, and drops at the end. */
struct StepPlatform : Platform {
    Entity *rider; s16 fall;                /* 124, 128 */
    StepPlatform(SpawnDef *s, u32 image, u8 push);
    void MoveTick();
    void DropTick();
    void Move();
    void Drop();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
};
/* The Monkey Mage's skulls: six that circle in two rings of three. */
struct RingPlatform : Platform {
    Entity *centre, *rider; u8 index;       /* 124, 128, 12C */
    RingPlatform(u32 image, s16 px, s16 py, Entity *c, u8 i);
    void Tick();
    void Move();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
};
/* Appears when its switch is pressed. */
struct SwitchedPlatform : Platform {
    Entity *rider, *source;                 /* 124: source = the switch */
    SwitchedPlatform(SpawnDef *s, u32 image, u8 push);
    void Hide();
    void Show();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    s32 OnHiddenEvent(u16 ev, s32 arg, Entity *from);
};
/* The switch: works for five seconds after it is stood on. */
struct TimedSwitch : Platform {
    u16 left; u8 pressed, hurry; s32 tickVoice, hum; /* 124, 126, 127, 128, 12C */
    TimedSwitch(SpawnDef *s, u32 image, u8 push);
    ~TimedSwitch();
    void Tick();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
};
#endif
