#ifndef CXX_ENTITY_HH
#define CXX_ENTITY_HH
/*
 * C++ view of Entity / PlayerEntity for the functions built with cc1plus.
 *
 * The "FSM slot" {s16 lo, s16 hi, fn} is gcc 2.7.2's pointer-to-member-function
 * {delta, index, pfn}: index < 0 calls pfn directly, index > 0 is a vtable
 * lookup, 0 is null. Member names are guesses; layouts are the same as
 * include/Game/entity.h, which this must be kept in step with.
 */
typedef signed char s8; typedef short s16; typedef int s32; typedef unsigned short u16; typedef unsigned char u8; typedef unsigned int u32;
struct Entity; struct Player;
struct Rect { s16 l, t, r, b; };
typedef s16 (Entity::*CoordFn)(s16);
typedef void (Entity::*TickFn)();
typedef s32 (Entity::*EventFn)(u16, s32, Entity *);
extern "C" {
void GetEntityScreenBounds(Entity *e, Rect *r);
void EntitySetState(Entity *e, TickFn fn);
u8 EntityApplyMovementCallbacks(Entity *e, s16 x, s16 y);
void PlayerProcessBounceCollision(Player *e, u8 tile);
s16 TransformXCoordWithScaleSnapped(Entity *e, s16 x);
}
struct Entity {
    TickFn tick;            /* 00 */
    EventFn event;          /* 08 */
    s16 allocSize, mask;    /* 10 */
    u8 active, p15, p16, p17;
    void *vt;               /* 18 */
    TickFn render;          /* 1C */
    CoordFn xform;          /* 24 */
    CoordFn yform;          /* 2C */
    void *ctx;              /* 34 */
    u8 p38[0x40-0x38];
    s16 bx0, by0, bx1, by1; /* 40: by1 = +46 */
    u8 p48[0x58-0x48];
    s32 scaleX, scaleY;     /* 58 */
    u8 p60[8];
    s16 x, y;               /* 68 */
    u16 xf, yf;             /* 6C */
    u8 p70[4];
    u8 flipX, flipY;        /* 74 */
    u8 p76[0xA0-0x76];
    TickFn nextState;       /* A0 */
    u8 pA8[0xB4-0xA8];
    s32 stepX, stepY;       /* B4 */
    u8 pBC[0x100-0xBC];
    s16 ToWorldX(s16 v) { if (xform) return (this->*xform)(v); return v; }
    s16 ToWorldY(s16 v) { if (yform) return (this->*yform)(v); return v; }
    s16 WorldX() { return ToWorldX(x); }
    s16 WorldY() { return ToWorldY(y); }
};
struct Player : Entity {
    void PushWall() asm("PlayerStateInit_PushWall");
    void Fall() asm("PlayerStateInit_Fall");
    void *pInput; TickFn input;     /* 100,104 */
    s32 carryX, velY, velX, cushion; /* 10C.. */
    u8 landingTimer, jumpBuf, bounceLock, jumpHold; /* 11C */
    s32 altSpeed, maxVel;           /* 120 */
    u8 invuln; u8 p129[3];
    Entity *plat;                   /* 12C */
    s16 offX, offY;                 /* 130 */
    u8 shotQueued, isShooting;      /* 134 */
    u8 Lethal(u8 *t) {
        u8 v = *t;
        if ((u8)(v + 0x4B) < 3 || (v & 0xFF) == 0xC9 || (v & 0xFF) == 0xCB || (u8)(v + 0x23) < 3) {
            if (invuln != 0) { *t = 0x65; return 0; }
            return 1;
        }
        return 0;
    }
};
static inline s16 Unscale(s16 v, s32 sc) { return (v << 16) / sc; }
static inline s32 SnapLeft(Entity *e, s16 x) { return (s16)(((e->ToWorldX(x) & ~0xF) << 16) / e->scaleX); }

#endif
