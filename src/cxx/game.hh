#ifndef CXX_GAME_HH
#define CXX_GAME_HH
/*
 * C++ classes for the functions in src/cxx/*.cc, built with cc1plus.
 *
 * The "FSM slot" {s16 lo, s16 hi, fn} is gcc 2.7.2's pointer-to-member-function
 * {delta, index, pfn}: index < 0 calls pfn directly, index > 0 is a vtable
 * lookup, 0 is null. The vtable pointer goes at the end of the class that
 * introduces the first virtual, which is why it sits at +0x18 here.
 *
 * Names are guesses; layouts mirror include/Game/, which this must be kept in
 * step with. Inline methods must be defined before the methods that use them,
 * or gcc emits a call. Small accessors and by-value setters are deliberate:
 * they are what reproduces the original register use and stack copies.
 */
typedef signed char s8; typedef short s16; typedef int s32; typedef unsigned short u16; typedef unsigned char u8; typedef unsigned int u32;
struct Entity; struct GameState; struct Player;
struct Rect { s16 l, t, r, b; };
struct VramRect { s16 x, y, w, h; };
typedef s16 (Entity::*CoordFn)(s16);
typedef void (Entity::*TickFn)();
typedef s32 (Entity::*EventFn)(u16, s32, Entity *);

struct PlayerState {
    u8 p00[0x11];
    u8 lives, orbs, bullets, phoenixHands, phartHeads, universeEnemas; /* 11 */
    u8 powerups;                            /* 17: 1 = Halo, 2 = Yellow Bird */
    u8 p18, icons1970, swirlyQs, swirlyQTotal, superWillies; /* 18 */
    u8 p1D[3], fadePending, p21[3];         /* 20 */
};
extern "C" {
extern void *g_pBlbHeapBase; extern GameState *g_pGameState; extern PlayerState *g_pPlayerState asm("D_800A597C");
void FreeFromHeap(void *heap, void *p, s32 a, s32 b);
s32 rand();
void EntityUpdateCallback(Entity *e);
void SetEntitySpriteId(Entity *e, u32 id, u8 f);
void EntitySetState(Entity *e, TickFn fn);
void EntitySetCallback(Entity *e, TickFn fn);
void EntitySetRenderFlags(Entity *e, s32 f);
void SetAnimationTargetFrameIndex(Entity *e, s16 frame);
void EntityProcessCallbackQueue(Entity *e);
void PlayEntityPositionSound(Entity *e, u32 id);
s32 CollisionCheckWrapper(Entity *e, s32 mask, s32 ev, s32 arg);
u8 CheckEntityBoxCollision(Entity *e, s32 mask);
u8 IsEntityOffScreen(Entity *e);
u8 EntityApplyMovementCallbacks(Entity *e, s16 x, s16 y);
void GetEntityScreenBounds(Entity *e, Rect *r);
void PlayerProcessBounceCollision(Player *e, u8 tile);
s16 TransformXCoordWithScaleSnapped(Entity *e, s16 x);
void FreeVRAMSlot(void *heap, VramRect r);
void FreeCLUTSlot(void *heap, void *slot);
void RemoveFromRenderList(GameState *gs, void *p);
void RemoveFromTickList(GameState *gs, void *p);
void RemoveEntityFromUpdateQueue(GameState *gs, void *p);
u8 GetCurrentStageIndex(void *level);
}
#define HEAP_DELETE void operator delete(void *p) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
/* Anything on the render list; vtable pointer at +0x0C, draw first. */
struct Drawable { s32 d00, d04; u8 p08[2], visible, p0B; virtual void Draw(); };
struct SpriteContext : Drawable {
    VramRect vram;                          /* 10 */
    u8 clut[0x0E]; u16 clutUsed;            /* 18, 26 */
    u8 p28[6], ownsVram, ownsAny;           /* 2E, 2F */
    HEAP_DELETE
    virtual ~SpriteContext();
};
struct EntityBase {
    TickFn tick; EventFn event;             /* 00, 08 */
    s16 allocSize; u16 mask; u8 active, p15[3];
    HEAP_DELETE
    virtual ~EntityBase() { }               /* vptr 18 */
};
struct Entity : EntityBase {
    TickFn render;                          /* 1C */
    CoordFn xform, yform;                   /* 24, 2C */
    SpriteContext *ctx;                     /* 34 */
    u8 p38[8]; s16 bx0, by0, bx1, by1; u8 p48[8];
    s32 baseScaleX, baseScaleY;             /* 50 */
    s32 scaleX, scaleY;                     /* 58 */
    u8 p60[8]; s16 x, y; u16 xf, yf; u8 p70[4]; u8 flipX, flipY, p76, p77;
    u8 p78[0x20]; TickFn queued, state;     /* 98, A0 */
    u8 pA8[0xB4 - 0xA8]; s32 stepX, stepY; u8 pBC[0xDA - 0xBC]; s16 frame; u8 pDC[4]; u16 animFlags; u8 pE2[0x1E];
    ~Entity();
    s32 Send(u16 ev, s32 arg, Entity *from) { if (event) return (this->*event)(ev, arg, from); return 0; }
    s16 ToWorldX(s16 v) { if (xform) return (this->*xform)(v); return v; }
    s16 ToWorldY(s16 v) { if (yform) return (this->*yform)(v); return v; }
    s16 WorldX() { return ToWorldX(x); }
    s16 WorldY() { return ToWorldY(y); }
    void SetTick(TickFn f) { tick = f; }
    void SetEvent(EventFn f) { event = f; }
    void SetRender(TickFn f) { render = f; }
    void SetQueued(TickFn f) { queued = f; }
    void Render() { if (render) (this->*render)(); }
};
struct ListNode { ListNode *next; Entity *entity; };
struct GameState { TickFn tick; EventFn event; u8 p10[0x14]; ListNode *updateList; u8 p28[0x60 - 0x28]; u8 f60; u8 p61[0x84 - 0x61], level[0x146 - 0x84]; u8 f146, f147, f148, f149, f14A, f14B; Entity *hud;
    s32 Send(u16 ev, s32 arg, Entity *from) { if (event) return (((Entity *)this)->*event)(ev, arg, from); return 0; }
    u8 StageIndex() { return GetCurrentStageIndex(level); }
};
struct Player : Entity {
    void *pInput; TickFn input; s32 carryX, velY, velX, cushion; u8 landingTimer, jumpBuf, bounceLock, jumpHold; s32 altSpeed, maxVel;
    u8 invuln, p129[3]; Entity *plat; s16 offX, offY; u8 shotQueued, isShooting; s16 shotY; u8 p138, fidgetShort; u16 fidgetLong; u8 p13C[0x168 - 0x13C];
    struct Halo { u8 p[0x2C]; u8 done; } *halo; u8 p16C[0x1B2 - 0x16C]; u8 levelExit;
    void SetInput(TickFn f) { input = f; }
    void Update() asm("EntityUpdateCallback");
    s32 OnZoneTrigger(u16 ev, s32 arg, Entity *from) asm("PlayerEvent_ZoneTriggerHandler");
    void RandomIdle() asm("PlayerState_PlayRandomIdleAnimation");
    void IdleLookAround() asm("PlayerState_IdleLookAround");
    void ClearBounceFlag() asm("PlayerState_ClearBounceFlag");
    void PushWall() asm("PlayerStateInit_PushWall");
    void Fall() asm("PlayerStateInit_Fall");
    u8 Lethal(u8 *t) {
        u8 v = *t;
        if ((u8)(v + 0x4B) < 3 || (v & 0xFF) == 0xC9 || (v & 0xFF) == 0xCB || (u8)(v + 0x23) < 3) {
            if (invuln != 0) { *t = 0x65; return 0; }
            return 1;
        }
        return 0;
    }
};
static inline u8 IsSolid(u8 tile) { return tile != 0 && tile < 0x3C; }
static inline s16 Unscale(s16 v, s32 sc) { return (v << 16) / sc; }
static inline s32 SnapLeft(Entity *e, s16 x) { return (s16)(((e->ToWorldX(x) & ~0xF) << 16) / e->scaleX); }

#endif
