/*
 * Everything that acts in a level: EntityBase has a method to call every frame
 * and one for events, Placed has a position, and Entity an animated sprite.
 *
 * The "FSM slot" {s16 lo, s16 hi, fn} is gcc 2.7.2's pointer-to-member-function
 * {delta, index, pfn}: index < 0 calls pfn directly, index > 0 is a vtable
 * lookup, 0 is null. The vtable pointer goes at the end of the class that
 * introduces the first virtual, which is why it sits at +0x18 here.
 *
 * Names are guesses; layouts mirror include/Game/, which this must be kept in
 * step with. Inline methods must be defined before the methods that use them,
 * or gcc emits a call.
 */
#ifndef ENTITY_HH
#define ENTITY_HH
#include "drawable.hh"
#include "shapes.hh"

struct EntityBase; struct Placed; struct Entity; struct TileInfo;
typedef s16 (Placed::*CoordFn)(s16);
typedef void (EntityBase::*TickFn)();
typedef s32 (EntityBase::*EventFn)(u16, s32, Entity *);

struct EntityBase {
    TickFn tick; EventFn event;             /* 00, 08 */
    s16 allocSize; u16 mask; u8 active;
    EntityBase();
    EntityBase(s16 z);
    void SetTick(TickFn f) { tick = f; }
    void SetEvent(EventFn f) { event = f; }
    s32 Send(u16 ev, s32 arg, Entity *from) { if (event) return (this->*event)(ev, arg, from); return 0; }
    virtual ~EntityBase() { }               /* vptr 18 */
    virtual void Place() { }                /* vtable +10, before drawing */
    virtual void Flush() { }                /* vtable +18, after drawing */
    /* Defined after the destructor: gcc emits a local sized delete for it,
       but inlines the same operation into later derived destructors. */
    HEAP_NEW
    void operator delete(void *p, u32) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
};
static inline s16 Unscale(s16 v, s32 sc) { return (v << 16) / sc; }
/* A level's palette, which may turn its colours round or fade between tints. */
struct Tone { s8 r, g, b; };
struct PaletteMotion { u8 flags, from, to, speed; }; /* flags: 1 = moves, 2 = backwards */
struct AnimatedPalette : EntityBase {
    u16 *colours, *shown; Tone *tints;       /* 1C, 20, 24 */
    Point clut; u16 clutId;                 /* 28, 2C */
    u16 steps, step, lastStep;              /* 2E .. 32 */
    u8 depth, first, last, backwards, period, timer; /* 34 .. 39 */
    AnimatedPalette(u8 d);
    ~AnimatedPalette();
    void SetColours(void *src);
    void Upload(u16 *c);
    void Cycle();
    void Tint();
    void StartCycle(u8 speed, u8 from, u8 to, u8 back);
    void StartTint(Tone *t, u16 n, u8 speed, u8 from, u8 to);
    u16 ClutId() { return clutId; }
};
/* Something with a place in the level: position, scale and bounds. */
struct Placed : EntityBase {
    TickFn render;                          /* 1C */
    CoordFn xform, yform;                   /* 24, 2C */
    SpriteContext *ctx;                     /* 34 */
    Rect box; s16 bx0, by0, bx1, by1; Rect screen; /* 38, 40, 48 */
    s32 baseScaleX, baseScaleY;             /* 50 */
    volatile s32 scaleX, scaleY;            /* 58 */
    s32 parallax, parallaxY; s16 x, y; u16 xf, yf; u16 goesWithHead, rotation; u8 flipX, flipY, changed, boundsValid;
    Placed(s16 z);
    ~Placed();
    void Place();
    void Flush();
    s16 ScaleX(s16 v);
    s16 ScaleY(s16 v);
    s16 ParallaxX(s16 v);
    s16 ParallaxY(s16 v);
    /* Stays where it is on the screen. */
    s16 FixedX(s16 v);
    s16 FixedY(s16 v);
    void MakeContext(s16 z, s16 w, s16 h, u8 bits);
    void GetScreenBox(Rect *r);
    /* The drawn box in level coordinates; ignores scale. */
    void GetDrawnBox(Rect *r);
    void SetFlipX(u8 to);
    void SetFlipY(u8 to);
    u8 Contains(s16 x, s16 y);
    u8 Overlaps(Point lo, Point hi);
    s32 Play(u32 id);
    void PanVoice(s32 voice);
    u8 IsOffScreen();
    void UpdateScreenBox();
    u8 IsOffLeft();
    u8 IsOffRight();
    u8 IsOffY();
    /* What is written in the class. The compiler left a copy of each at the end of
       entity.cc, so this is all of it, in its order. */
    void Render() { if (render) (this->*render)(); }
    void SetRender(TickFn f) { render = f; }
    s16 TransformX(s16 v) { if (xform) return (this->*xform)(v); return v; }
    void SetXform(CoordFn f) { xform = f; }
    s16 TransformY(s16 v) { if (yform) return (this->*yform)(v); return v; }
    void SetYform(CoordFn f) { yform = f; }
    SpriteContext *Context() { return ctx; }
    s16 X() { return x; }
    s16 Y() { return y; }
    s16 WorldX() { return TransformX(x); }
    s16 WorldY() { return TransformY(y); }
    Rect Box() { return box; }
    s32 UnscaleX(s32 v) { return (v << 16) / scaleX; }
    s32 UnscaleY(s32 v) { return (v << 16) / scaleY; }
    void UnscaleRect(Rect *r) {
        r->l = (r->l << 16) / scaleX;
        r->r = (r->r << 16) / scaleX;
        r->t = (r->t << 16) / scaleY;
        r->b = (r->b << 16) / scaleY;
    }
    void SetX(s16 v) { x = v; }
    void SetY(s16 v) { y = v; }
    void MoveTo(s16 toX, s16 toY) { x = toX; y = toY; }
    /* What an Entity does about events until it is given something else. */
    s32 Ignore(u16 ev, s32 arg, Entity *from) { return 0; }
    u8 FlipX() { return flipX; }
    u8 FlipY() { return flipY; }
    void SetBaseScale(s32 v) { baseScaleX = v; baseScaleY = v; }
    void SetBaseScaleX(s32 v) { baseScaleX = v; }
    void SetBaseScaleY(s32 v) { baseScaleY = v; }
    s32 BaseScaleX() { return baseScaleX; }
    s32 BaseScaleY() { return baseScaleY; }
    void SetScaleOnly(s32 v) { scaleX = v; *(s32 *)&scaleY = v; }
    void SetScaleX(s32 v) { *(s32 *)&scaleX = v; }
    void SetScaleY(s32 v) { *(s32 *)&scaleY = v; }
    s32 GetScaleX() { return scaleX; }
    s32 GetScaleY() { return scaleY; }
    void SetRotation(u16 v) { rotation = v; }
    u16 Rotation() { return rotation; }
    u16 GoesWithHead() { return goesWithHead; }
};
/* A Placed thing drawn from an animated sprite. */
struct Entity : Placed {
    SpriteRef sprite; FrameRef frames; Unpacker *unpacker; TickFn *sequence; /* 78, 8C, 90 */ TickFn queued, state, onExit; /* 98, A0, A8 */
    void *pixels; s32 stepX, stepY; u32 newSprite; s32 newFrame, newLoop, newLast; u32 spriteId; /* BC */ u32 aheadSprite; s32 pixelBytes; u16 frameCount; s16 frame, loopFrame, lastFrame; /* D8 */ u16 animFlags; s16 seqPos, seqLen; volatile s16 stepDX, stepDY; s16 aheadFrame; u16 holdCount, aheadStep; u8 backwards, loops, animating, newBackwards, newLoops, newAnimating, useBlend, sharedPixels, paletteChanged, decoding, aheadFlipX, aheadFlipY, cleared, drawAlways, halfRate;
    Entity(s16 z);
    Entity(u32 sprite, s16 z, s16 x, s16 y, u8 flag);
    Entity(u32 *sprites, s16 z, s16 x, s16 y);
    ~Entity();
    void Place();
    void Flush();
    void ResetAnimation();
    void AllocShared(s16 z);
    void AllocOwn(s16 z, u32 sprite);
    void AllocForAll(s16 z, u32 *sprites);
    void Update();
    void ProcessQueue();
    void StepSequence();
    /* The kind of tile at a point. */
    u8 TileAt(s16 x, s16 y);
    /* How high the ground is there, in this entity's own scale. */
    s16 GroundY(u8 tile, s16 px, s16 py);
    void SetState(TickFn fn);
    void SetFrame(s16 frame);
    void SetFrameByCue(s32 event);
    void SetLoopFrame(u16 frame);
    void SetLoopByCue(s32 event);
    void SetLastFrame(s16 frame);
    void SetLastByCue(s32 event);
    void SetAnimating(u8 on);
    void SetLoops(u8 on);
    void SetBackwards(u8 back);
    void NextFrame();
    s16 FindEvent(s32 event);
    void StartSequence(TickFn *states, s16 count);
    void SetOnExit(TickFn fn);
    s32 HitBox(u16 mask, u16 ev, s32 arg);
    void HitAllInBox(u16 mask, u16 ev, s32 arg);
    u8 Touches(u16 mask);
    void AllocPixels();
    void MoveByFrame();
    void MakeContextAndPixels(s16 z, s16 w, s16 h, u8 bits);
    void HitAllAtPoint(u16 mask, u16 ev, s32 arg);
    s32 HitAtPoint(u16 mask, u16 ev, s32 arg);
    void UseWorldScale();
    void ApplyChanges();
    void StepAnimation();
    void LoadFrame();
    void MoveByStep();
    void SetSprite(u32 sprite, u16 flags);
    void SwapSprite(u32 sprite, u16 flags);
    u32 SpriteId() { return spriteId; }
    s16 CurrentFrame() { return frame; }
    void QueueState(TickFn f) { queued = f; }
    void SetUseBlend(u8 on) { useBlend = on; }
    void *Pixels() { return pixels; }
};
/* Changes the size of what is drawn; it stays where it is. */
static inline void RescaleX(Placed *const e, s32 s) { e->scaleX = s; e->x = Unscale(e->x, e->scaleX); }
static inline void RescaleY(Placed *const e, s32 s) { e->scaleY = s; e->y = Unscale(e->y, e->scaleY); }
static inline void Rescale(Placed *const e, s32 s) {
    RescaleX(e, s);
    RescaleY(e, s);
    e->baseScaleX = s;
    e->baseScaleY = s;
}
/* The scales as plain fields: this compiler treats a volatile one differently
   next to a branch, and in a few functions the original's did not. */
static inline s32 &PlainScaleX(Placed *const e) { return *(s32 *)&e->scaleX; }
static inline s32 &PlainScaleY(Placed *const e) { return *(s32 *)&e->scaleY; }

/* The tile layers of a level, by size. See layers.hh for what draws them. */
struct BigLayer : EntityBase {
    Drawable *grid;                         /* 1C */
    s32 scrollX, scrollY;                   /* 20: share of the camera's movement */
    s32 driftX, driftY;                     /* 28: in eighths of a pixel */
    s16 speedX, speedY, w, h;               /* 30, 34: size in tiles */
    u8 wrapX, wrapY, fromRight, fromBottom; /* 38, 3A */
    BigLayer(Color *tint, s16 z, TileInfo *tiles, u16 *map, Rect r, s16 w, s16 h, u8 wx, u8 wy, u8 f);
    ~BigLayer();
    void Scroll();
    Drawable *Grid() { return grid; }
    void SetScrollX(s32 v) { scrollX = v; }
    void SetScrollY(s32 v) { scrollY = v; }
    void SetSpeedX(s16 v) { speedX = v; }
    void SetSpeedY(s16 v) { speedY = v; }
    void SetFromRight(u8 v) { fromRight = v; }
    void SetFromBottom(u8 v) { fromBottom = v; }
};
struct MidLayer : EntityBase {
    Drawable *grid;                         /* 1C */
    s32 scrollX, scrollY;                   /* 20: share of the camera's movement */
    s32 driftX, driftY;                     /* 28: in eighths of a pixel */
    s16 speedX, speedY, w, h;               /* 30, 34: size in tiles */
    u8 wrapX, wrapY, fromRight, fromBottom; /* 38, 3A */
    MidLayer(Color *tint, s16 z, TileInfo *tiles, u16 *map, Rect r, s16 w, s16 h, s16 n, u8 wx, u8 wy, u8 f);
    ~MidLayer();
    void Scroll();
    Drawable *Grid() { return grid; }
    void SetScrollX(s32 v) { scrollX = v; }
    void SetScrollY(s32 v) { scrollY = v; }
    void SetSpeedX(s16 v) { speedX = v; }
    void SetSpeedY(s16 v) { speedY = v; }
    void SetFromRight(u8 v) { fromRight = v; }
    void SetFromBottom(u8 v) { fromBottom = v; }
};
struct SmallLayer : EntityBase {
    Drawable *grid;                         /* 1C */
    s32 scrollX, scrollY;                   /* 20: share of the camera's movement */
    s32 driftX, driftY;                     /* 28: in eighths of a pixel */
    s16 speedX, speedY, w, h;               /* 30, 34: size in tiles */
    u8 wrapX, wrapY, fromRight, fromBottom; /* 38, 3A */
    SmallLayer(Color *tint, s16 z, TileInfo *tiles, u16 *map, Rect r, s16 w, s16 h, s16 n, u8 wx, u8 wy, u8 f);
    ~SmallLayer();
    void Scroll();
    Drawable *Grid() { return grid; }
    void SetScrollX(s32 v) { scrollX = v; }
    void SetScrollY(s32 v) { scrollY = v; }
    void SetSpeedX(s16 v) { speedX = v; }
    void SetSpeedY(s16 v) { speedY = v; }
    void SetFromRight(u8 v) { fromRight = v; }
    void SetFromBottom(u8 v) { fromBottom = v; }
};

/* LayerSprite_ctor calls the ScreenSprite constructor, then
   replaces just the destructor and Flush slots (800103CC -> 80010A88). */
struct StripFrame { void **shapes; u8 hold; Rect box; u16 unused; };
struct ScreenSprite : EntityBase {
    StripFrame *frames; ShapeList *ctx;    /* 1C, 20 */
    Rect box; s16 x, y; u8 frame, timer, fixed; /* 24, 2C, 30 */
    ScreenSprite(StripFrame *f, s16 z, s16 px, s16 py, u8 onScreen);
    ~ScreenSprite();
    void Place();
    void Tick();
    ShapeList *Context() { return ctx; }
};
/* The sheet of pictures for the animated tiles: a sprite that is never shown. The
   tiles take their texture from it. */
struct TileAnim : Entity {
    TileAnim();
    ~TileAnim();
};

#endif
