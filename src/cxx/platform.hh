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
    ~Platform();
    void Setup(u16 way, u8 push, u8 hurt) asm("GenericSpriteEntityInitCallback");
    void Tick() asm("GenericSpriteEntityTickCallback");
    void TakeZoneColour() asm("EntityCheckTriggerZone");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityCollision_SpawnSwitchBlock");
    void MoveTimed() asm("EntityTick_InterpolateTimedPath");
    void Tint(u8 r, u8 g, u8 b) { ctx->SetColour(r, g, b); }
    void Follow(Point &to) {
        x = home.x + to.x;
        riseY = (home.y + to.y - y) << 16;
        y = home.y + to.y;
    }
};
/* Goes round its path, faster while someone rides it. */
struct PathPlatform : Platform {
    union { s32 speed; struct { u16 low; s16 whole; } s; }; /* 124 */
    PathPlatform(SpawnDef *s, u32 image, u8 push);
    ~PathPlatform();
    s32 Step() { return s.whole; }
    void Move() asm("PathFollowerUpdatePosition");
    void SlowDown() asm("PathFollowerUpdateWithSpeedDown");
    void SpeedUp() asm("PathFollowerUpdateWithSpeedUp");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("PathFollowerEventHandler");
};
/* Sets off along its path when stepped on or switched on, and drops at the end. */
struct StepPlatform : Platform {
    Entity *rider; s16 fall;                /* 124, 128 */
    StepPlatform(SpawnDef *s, u32 image, u8 push);
    ~StepPlatform();
    void MoveTick() asm("PathFollowerTickWithCollision");
    void DropTick() asm("PathFollowerTickWithOffscreenCheck");
    void Move() asm("CircularPlatformUpdatePath");
    void Drop() asm("PathFollowerApplyFallVelocity");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardEventHandler");
};
/* The Monkey Mage's skulls: six that circle in two rings of three. */
struct RingPlatform : Platform {
    Entity *centre, *rider; u8 index;       /* 124, 128, 12C */
    RingPlatform(u32 image, s16 px, s16 py, Entity *c, u8 i);
    ~RingPlatform();
    void Tick() asm("ClayballTickWithParticleSpawn");
    void Move() asm("CircularPlatformUpdateWithMirror");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("CircularPlatformEventHandler");
};
/* Appears when its switch is pressed. */
struct SwitchedPlatform : Platform {
    Entity *rider, *source;                 /* 124: source = the switch */
    SwitchedPlatform(SpawnDef *s, u32 image, u8 push);
    ~SwitchedPlatform();
    void Hide() asm("ClayballResetState");
    void Show() asm("ClayballSpawnSwitchBlock");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ClayballSwitchEventHandler");
    s32 OnHiddenEvent(u16 ev, s32 arg, Entity *from) asm("ClayballSpawnOnSignalHandler");
};
/* The switch: works for five seconds after it is stood on. */
struct TimedSwitch : Platform {
    u16 left; u8 pressed, hurry; s32 tickVoice, hum; /* 124, 126, 127, 128, 12C */
    TimedSwitch(SpawnDef *s, u32 image, u8 push);
    ~TimedSwitch();
    void Tick() asm("ShrineyGuardSoundUpdateTick");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardEventWithSound");
};
/* Has a clock hand on it. Blows up half a second after it is stood on, and
 * comes back later. */
struct ClockPlatform : Platform {
    u8 wait, p125[3]; Entity *rider; Point at; Entity *hand; u16 timer, p136; s32 size; /* 124, 128 .. 138 */
    ClockPlatform(SpawnDef *s, u32 image, u8 push);
    ~ClockPlatform();
    void Tick() asm("ClayballIndicatorWaitTick");
    void HiddenTick() asm("ClayballIndicatorTimerTick");
    void GrowTick() asm("ClayballIndicatorExpandTick");
    void PlaceHand() asm("UpdateChildEntityOffset");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ClayballIndicatorEventHandler");
    void Idle() asm("ClayballIndicatorState_Wait");
    void Start() asm("ClayballState_HideIndicatorAndWait");
    void Shatter() asm("ClayballState_DestroyWithDebris");
    void Grow() asm("ShrineyGuardDeactivateWithSound");
};
#endif
