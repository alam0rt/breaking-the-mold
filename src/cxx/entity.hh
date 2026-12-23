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

struct EntityBase; struct Placed; struct Entity;
typedef s16 (Placed::*CoordFn)(s16);
typedef void (EntityBase::*TickFn)();
typedef s32 (EntityBase::*EventFn)(u16, s32, Entity *);

struct EntityBase {
    TickFn tick; EventFn event;             /* 00, 08 */
    s16 allocSize; u16 mask; u8 active, p15[3];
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
/* Something with a place in the level: position, scale and bounds. */
struct Placed : EntityBase {
    TickFn render;                          /* 1C */
    CoordFn xform, yform;                   /* 24, 2C */
    SpriteContext *ctx;                     /* 34 */
    Rect box; s16 bx0, by0, bx1, by1; Rect screen; /* 38, 40, 48 */
    s32 baseScaleX, baseScaleY;             /* 50 */
    volatile s32 scaleX, scaleY;            /* 58 */
    s32 parallax, parallaxY; s16 x, y; u16 xf, yf; s16 goesWithHead, rotation; u8 flipX, flipY, changed, boundsValid;
    Placed(s16 z);
    ~Placed();
    void Place() asm("Placed_Place");
    void Flush() asm("Placed_Flush");
    /* The drawn box in level coordinates; ignores scale. */
    void GetDrawBox(Rect *r) {
        if (flipX) {
            r->l = x - box.l - box.r + 1;
            r->r = x - box.l;
        } else {
            r->l = x + box.l;
            r->r = box.r + (x + box.l) - 1;
        }
        if (flipY) {
            r->t = y - box.t - box.b + 1;
            r->b = y - box.t;
        } else {
            r->t = y + box.t;
            r->b = box.b + (y + box.t) - 1;
        }
    }
    s16 ScrollX();
    s16 ScrollY();
    s16 ToWorldX(s16 v) { if (xform) return (this->*xform)(v); return v; }
    s16 ToWorldY(s16 v) { if (yform) return (this->*yform)(v); return v; }
    s32 X() { return x; }
    s32 Y() { return y; }
    s16 WorldX() { return ToWorldX(x); }
    s16 WorldY() { return ToWorldY(y); }
    Rect Box() { return box; }
    void SetXform(CoordFn f) { xform = f; }
    void SetYform(CoordFn f) { yform = f; }
    void SetRender(TickFn f) { render = f; }
    /* cc1plus here will not put a volatile access in, or move code past one
       into, a delay slot; the original compiler did in two functions. */
    s32 &PlainScaleX() { return *(s32 *)&scaleX; }
    s32 &PlainScaleY() { return *(s32 *)&scaleY; }
    void RescaleX(s32 s) { scaleX = s; x = Unscale(x, scaleX); }
    void SetSize(s32 s) { baseScaleX = s; baseScaleY = s; }
    void RescaleY(s32 s) { scaleY = s; y = Unscale(y, scaleY); }
    void SetScale(s32 s) { RescaleX(s); RescaleY(s); baseScaleX = s; baseScaleY = s; }
    s16 ScaleX(s16 v) asm("ScaleXByEntityScale");
    s16 ScaleY(s16 v) asm("ScaleYByEntityScale");
    s16 ParallaxX(s16 v) asm("CalculateParallaxXOffset");
    s16 ParallaxY(s16 v) asm("WorldToScreenYWithParallax");
    /* Stays where it is on the screen. */
    s16 FixedX(s16 v) asm("GetWorldPositionX");
    s16 FixedY(s16 v) asm("GetWorldPositionY");
    void Render() { if (render) (this->*render)(); }
    u16 GoesWithHead() asm("Placed_GoesWithHead");
    u16 Rotation() asm("Placed_Rotation");
    void SetRotation(u16 v) asm("Placed_SetRotation");
    s32 GetScaleY() asm("Placed_GetScaleY");
    s32 GetScaleX() asm("Placed_GetScaleX");
    void SetScaleY(s32 v) asm("Placed_SetScaleY");
    void SetScaleX(s32 v) asm("Placed_SetScaleX");
    void SetScaleOnly(s32 v) asm("Placed_SetScaleOnly");
    s32 GetBaseScaleY() asm("Placed_GetBaseScaleY");
    s32 GetBaseScaleX() asm("Placed_GetBaseScaleX");
    void SetBaseScaleY(s32 v) asm("Placed_SetBaseScaleY");
    void SetBaseScaleX(s32 v) asm("Placed_SetBaseScaleX");
    void SetBaseScale(s32 v) asm("Placed_SetBaseScale");
    u8 FlipY() asm("GetEntityFlipY");
    u8 FlipX() asm("GetEntityFacing");
    void MoveTo(s16 x, s16 y) asm("SetEntityWorldPosition");
    void SetY(s16 y) asm("SetEntityWorldY");
    void SetX(s16 x) asm("SetEntityWorldX");
    void UnscaleRect(Rect *r) asm("Placed_UnscaleRect");
    s32 UnscaleY(s32 v) asm("Placed_UnscaleY");
    s32 UnscaleX(s32 v) asm("Placed_UnscaleX");
    s16 GetWorldY() asm("GetEntityYPosition");
    s16 GetWorldX() asm("GetEntityXPosition");
    s16 GetY() asm("GetEntityWorldYRaw");
    s16 GetX() asm("GetEntityWorldXRaw");
    SpriteContext *Context() asm("GetEntitySpriteContext");
    void SetYformTo(CoordFn fn) asm("SetEntityMoveCallbackY");
    s16 TransformY(s16 y) asm("TransformYCoord");
    void SetXformTo(CoordFn fn) asm("SetEntityMoveCallbackX");
    s16 TransformX(s16 x) asm("TransformXCoord");
    void SetRenderTo(TickFn fn) asm("SetEntityRenderCallbackSlot");
    void CallRender() asm("InvokeEntityRenderCallback");
    void MakeContext(s16 w, s16 h, s16 z, u8 f) asm("CreateEntityRenderContext");
    void GetScreenBox(Rect *r) asm("GetEntityScreenBounds");
    void GetDrawnBox(Rect *r) asm("CalculateEntityRenderBounds");
    void SetFlipX(u8 to) asm("SetEntityFacingDirection");
    void SetFlipY(u8 to) asm("Entity_SetFlipY");
    u8 Contains(s16 x, s16 y) asm("CheckPointInBox");
    u8 Overlaps(Point lo, Point hi) asm("CheckBoxOverlap");
    s32 Play(u32 id) asm("PlayEntityPositionSound");
    void PanVoice(s32 voice) asm("UpdateEntitySoundPanning");
    u8 IsOffScreen() asm("IsEntityOffScreen");
    void UpdateScreenBox() asm("CalculateEntityScreenBounds");
    u8 IsOffLeft() asm("IsEntityOffScreenLeft");
    u8 IsOffRight() asm("IsEntityOffScreenRight");
    u8 IsOffY() asm("IsEntityOffScreenY");
};
/* A Placed thing drawn from an animated sprite. */
struct Entity : Placed {
    SpriteRef sprite; FrameRef frames; Unpacker *unpacker; TickFn *sequence; /* 78, 8C, 90 */ TickFn queued, state, onExit; /* 98, A0, A8 */
    void *pixels; s32 stepX, stepY; u32 newSprite; s32 newFrame, newLoop, newLast; u32 spriteId; /* BC */ u32 aheadSprite; s32 pixelBytes; u16 frameCount; s16 frame, loopFrame, lastFrame; /* D8 */ u16 animFlags; s16 seqPos, seqLen; volatile s16 stepDX, stepDY; s16 aheadFrame; u16 animFrame, aheadStep; u8 backwards, loops, animating, newBackwards, newLoops, newAnimating, useBlend, sharedPixels, paletteChanged, decoding, aheadFlipX, aheadFlipY, cleared, drawAlways, halfRate, pFF;
    Entity(s16 z);
    Entity(u32 sprite, s16 z, s16 x, s16 y, u8 flag);
    Entity(u32 *sprites, s16 z, s16 x, s16 y);
    ~Entity();
    void Place() asm("UpdateEntityRender");
    void Flush() asm("UploadEntityTextureIfDirty");
    void ResetAnimation() asm("InitEntityAnimationState");
    void AllocShared(s16 z) asm("AllocateSpriteContext");
    void AllocOwn(s16 z, u32 sprite) asm("AllocSpriteRenderContext");
    void AllocForAll(s16 z, u32 *sprites) asm("CreateMultiFrameRenderContext");
    void Update() asm("EntityUpdateCallback");
    void ProcessQueue() asm("EntityProcessCallbackQueue");
    void StepSequence() asm("StepAnimationSequence");
    void SetQueued(TickFn f) { queued = f; }
    /* The kind of tile at a point. */
    u8 TileAt(s16 x, s16 y) asm("Entity_TileAt");
    void SetState(TickFn fn) asm("EntitySetState");
    void SetFrame(s16 frame) asm("SetAnimationFrameIndex");
    void SetFrameByCue(s32 event) asm("SetAnimationFrameCallback");
    void SetLoopFrame(u16 frame) asm("SetAnimationLoopFrameIndex");
    void SetLoopByCue(s32 event) asm("SetAnimationLoopFrame");
    void SetLastFrame(s16 frame) asm("SetAnimationTargetFrameIndex");
    void SetLastByCue(s32 event) asm("Entity_SetLastByCue");
    void SetAnimating(u8 on) asm("SetAnimationActive");
    void SetLoops(u8 on) asm("Entity_SetLoops");
    void SetBackwards(u8 back) asm("SetAnimationDirection");
    void NextFrame() asm("AdvanceAnimationFrame");
    s16 FindCue(s32 event) asm("FindFrameIndexByValue");
    void StartSequence(TickFn *states, s16 count) asm("Entity_StartSequence");
    void SetOnExit(TickFn fn) asm("Entity_SetOnExit");
    void *Pixels() asm("GetEntityPixelBuffer");
    void SetUseBlend(u8 v) asm("Entity_SetUseBlend");
    void QueueState(TickFn fn) asm("QueueEntityStateCallback");
    s16 CurrentFrame() asm("GetEntityCurrentFrame");
    u32 SpriteId() asm("GetEntityCurrentSpriteId");
    s32 HitBox(u16 mask, u16 ev, s32 arg) asm("CollisionCheckWrapper");
    void HitAllInBox(u16 mask, u16 ev, s32 arg) asm("EntityBroadcastBoxCollision");
    u8 Touches(u16 mask) asm("CheckEntityBoxCollision");
    void AllocPixels() asm("AllocateEntityPixelBuffer");
    void MoveByFrame() asm("ApplyAnimationPositionOffsets");
    void MakeContextAndPixels(s16 w, s16 h, s16 z, u8 f) asm("InitEntitySpriteAndPixelBuffer");
    void HitAllAtPoint(u16 mask, u16 ev, s32 arg) asm("EntityBroadcastPointCollision");
    s32 HitAtPoint(u16 mask, u16 ev, s32 arg) asm("CheckEntityPointCollisionWithOffsets");
    void UseWorldScale() asm("SetupEntityScaleCallbacks");
    void ApplyChanges() asm("ApplyPendingSpriteState");
    void StepAnimation() asm("TickEntityAnimation");
    void LoadFrame() asm("UpdateSpriteFrameData");
    void MoveByStep() asm("ApplyEntityPositionUpdate");
    void SetSprite(u32 sprite, u16 flags) asm("SetEntitySpriteId");
    void SwapSprite(u32 sprite, u16 flags) asm("SetAnimationSpriteFlags");
};
/* An invisible stand-in at the centre of the screen, where a level has no player. */
struct HiddenActor : Entity {
    HiddenActor();
    ~HiddenActor();
};
/* Drawable with its constructor called, not inlined. */
struct PlainObject : Drawable { PlainObject(s16 z) asm("InitBasicEntityWithVtable"); };
/* InitScrollingLayerEntity calls the ScreenSprite constructor, then
   replaces just the destructor and Flush slots (800103CC -> 80010A88). */
struct StripFrame { void **shapes; u8 duration, p5; Rect box; u16 pE; };
struct StripContext : SpriteContext { u8 p3C[0x18], blend, p55[3]; StripContext(s16 z); };
struct ScreenSprite : EntityBase {
    StripFrame *frames; StripContext *ctx; /* 1C, 20 */
    Rect box; s16 x, y; u8 frame, timer, fixed; /* 24, 2C, 30 */
    ScreenSprite(StripFrame *f, s16 z, s16 px, s16 py, u8 onScreen);
    ~ScreenSprite();
    void Place() asm("UpdateEntityScreenPosition");
    void Tick() asm("EntityTick_AnimationFrameAdvance");
};

#endif
