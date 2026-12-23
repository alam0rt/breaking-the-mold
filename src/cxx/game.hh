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
#include "types.hh"
#include "level_data.hh"
struct Screen; struct Drawable; struct EntityBase; struct Placed; struct Entity; struct World; struct GameState; struct Player;
struct BigLayer; struct MidLayer; struct SmallLayer; struct PolyGT4; struct Hud;
typedef s16 (Placed::*CoordFn)(s16);
typedef void (EntityBase::*TickFn)();
typedef s32 (EntityBase::*EventFn)(u16, s32, Entity *);

/* A recording: which buttons, for how many frames. */
struct PadStep { u16 buttons, frames; };
struct Pad {
    u16 held, pressed; u8 recording, playing, p06[2];
    u16 *count; PadStep *steps; u16 index, timer; /* 08, 0C, 10, 12 */
    Pad();
    void Update(u16 now) asm("UpdateInputState");
    void SetRecording(void *where) asm("InitEntityDataPointers");
    void Record(u8 on) asm("EnableDemoRecordingMode");
    void Play(u8 on) asm("EnableDemoPlaybackMode");
};
struct PlayerState {
    u8 p00[2]; u16 total;
    u8 secrets, secretsFound, secretSeen[10]; /* 04: of this level */
    u8 levelsDone;                          /* 10 */
    u8 lives, orbs, bullets, phoenixHands, phartHeads, universeEnemas; /* 11 */
    u8 powerups;                            /* 17: 1 = Halo, 2 = Yellow Bird */
    u8 small, icons1970, swirlyQs, swirlyQTotal, superWillies; /* 18 */
    u8 bossHP, p1E[6];
    void StartValues() {
        p00[0] = 1;
        p00[1] = 1;
        lives = 5;
        orbs = 0;
        phoenixHands = 0;
        phartHeads = 0;
        universeEnemas = 0;
        superWillies = 0;
        bullets = 0;
        icons1970 = 0;
        swirlyQs = 0;
        swirlyQTotal = 0;
        powerups = 0;
        small = 0;
        bossHP = 0;
        levelsDone = 1;
        total = 0;
        secrets = 0;
        secretsFound = 0;
        for (s16 i = 0; i < 10; i++) secretSeen[i] = 0;
    }
    void AddBullets(u8 n) asm("AddGreenBullets");
    void AddLives(u8 n) asm("AddPlayerLives");
    void AddOrbs(u8 n) asm("AddPlayerOrbs");
    void AddPhoenixHands(u8 n) asm("AddPhoenixHands");
    void AddPhartHeads(u8 n) asm("AddPhartHeads");
    void AddUniverseEnemas(u8 n) asm("AddUniverseEnemas");
    void Add1970Icons(u8 n) asm("Add1970Icons");
    void AddSwirlyQs(u8 n) asm("AddSwirlyQs");
    void AddSuperWillies(u8 n) asm("AddSuperWillies");
    void Reset() asm("initPlayerState");
    void LeaveLevel() asm("ResetPlayerCollectibles");
    void LimitToLevel(u8 level) asm("ResetPlayerUnlocksByLevel");
    void MakePassword(u8 *letters, u8 *count) asm("BuildPasswordFromPlayerState");
    u8 ReadPassword(u8 *buttons, u8 n) asm("DecodePassword");
    void NoSwirlyQs() asm("ClearSwirlyQCount");
    void Init() asm("InitializePlayerState");
    void LevelDone() asm("MarkLevelCompleteAndClearCollectibles");
    void LoseLife() asm("DecrementPlayerLives");
};
extern "C" {
extern Screen *g_pBlbHeapBase; extern GameState *g_pGameState; extern PlayerState *g_pPlayerState asm("D_800A597C");
void FreeFromHeap(Screen *heap, void *p, s32 a, s32 b);
s32 rand();
void EntityUpdateCallback(Entity *e);
void EntitySetState(Entity *e, TickFn fn);
void EntitySetRenderFlags(Entity *e, s32 f);
void SetAnimationTargetFrameIndex(Entity *e, s16 frame);
u8 IsEntityOffScreen(Placed *e);
u8 EntityApplyMovementCallbacks(Entity *e, s16 x, s16 y);
void PlayerProcessBounceCollision(Player *e, u8 tile);
void FreeVRAMSlot(Screen *heap, VramRect r);
void *AllocateFromHeap(Screen *heap, s32 size, s32 count, s32 mode);
s32 GetTPage(u8 depth, s32 blend, s32 x, s32 y);
s32 PlaySoundEffect(u32 id, s32 pan, s32 force);
void SetAnimationLoopFrame(Entity *e, s32 cue);
void SetAnimationSpriteCallback(Entity *e, s32 cue);
void SetAnimationFrameCallback(Entity *e, s32 cue);
s16 CalcEntityYFromTileHeight(Entity *e, u8 tile, s16 x, s16 y);
u8 IsEntityOffScreen_EntityLoop(GameState *gs, void *box);
void InterpolateTimedPathPosition(s16 *time, Point *out, Point *path, s16 count, s16 ticks);
s32 DrawSync(s32 mode);
s32 VSync(s32 mode);
}
#define HEAP_NEW void *operator new(u32 size) { return AllocateFromHeap(g_pBlbHeapBase, size, 1, 0); }
#define HEAP_DELETE HEAP_NEW \
    void operator delete(void *p) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
/* Anything on the render list; vtable pointer at +0x0C, draw first. */
struct Drawable {
    s16 drawX, drawY, width, height, z; u8 visible, p0B;
    Drawable() { }
    Drawable(s16 depthKey) { z = depthKey; drawX = 0; drawY = 0; width = 0; height = 0; visible = 1; }
    virtual void Draw();
};
struct SpriteContext : Drawable {
    VramRect vram;                          /* 10 */
    Point clut; s32 sx, sy;                 /* 18, 1C */
    u16 tpage, clutUsed; u16 angle; s16 pivotX, pivotY; /* 24, 26 */
    u8 ownsVram, ownsAny;                   /* 2E, 2F */
    u8 texU, texV, depth, shaded;                  /* 32 */
    u8 r, g, b, seeThrough, ghost, p39[3];           /* 34 */
    s32 VramX() { return vram.x; }
    s32 VramY() { return vram.y; }
    void SetSeeThrough(u8 on) { seeThrough = on; }
    void SetBlend(s32 mode) { tpage = GetTPage(depth, mode, VramX() & ~0x3F, VramY() & ~0xFF); }
    void Setup(u8 a, u8 red, u8 green, u8 blue, s16 depthKey) { seeThrough = a; r = red; g = green; b = blue; z = depthKey; }
    void SetColour(u8 red, u8 green, u8 blue) { r = red; g = green; b = blue; }
    HEAP_DELETE
    SpriteContext(s16 depthKey);
    SpriteContext(s16 depthKey, s16 w, s16 h, u8 bits);
    void Draw() asm("RenderSpriteOrScaledQuad");
    virtual ~SpriteContext();
    u16 Clut() asm("GetRenderSpriteClut");
    void GetTexturePlace(u8 *u, u8 *v) asm("GetRenderSpriteTexPageBytes");
    u16 TexturePage() asm("GetRenderSpriteTPage");
    u8 SeeThrough() asm("GetRenderSpriteSemiTrans");
    u8 Ghost() asm("GetRenderSpriteSemiTrans2");
    void SetSeeThroughTo(u8 on) asm("SetRenderSpriteSemiTrans");
    void SetGhost(u8 on) asm("SetRenderSpriteSemiTrans2");
    void SetPivot(s16 x, s16 y) asm("SetRenderSpriteRotationPivot");
    u16 Angle() asm("GetRenderSpriteRotation");
    void SetAngle(u16 angle) asm("SetRenderSpriteRotation");
    s32 ScaleY() asm("GetRenderSpriteScaleY");
    s32 ScaleX() asm("GetRenderSpriteScaleX");
    void SetScaleY(s32 scale) asm("SetRenderSpriteScaleY");
    void SetScaleX(s32 scale) asm("SetRenderSpriteScaleX");
    void SetScale(s32 scale) asm("SetRenderSpriteScaleUniform");
    void SetShaded(u8 on) asm("SetRenderSpriteColorModulate");
    void GetColour(u8 *r, u8 *g, u8 *b) asm("GetRenderSpriteColor");
    void SetColourTo(u8 r, u8 g, u8 b) asm("SetRenderSpriteColor");
    void SetClut(u16 clut) asm("SetRenderSpriteClut");
    void SetTexture(u16 tpage, u8 u, u8 v) asm("SetRenderSpriteTPageAndTexBytes");
    void SetBlendMode(u8 mode) asm("SetSpriteTPageFromVRAMCoords");
    void UploadPixels(void *pixels) asm("UploadTextureToVRAM");
    void UploadPalette(void *palette) asm("UploadCLUTToVRAM");
};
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
    void Place() asm("UpdateParallaxLayerPosition");
    void Flush() asm("func_8001B344");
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
    u16 GoesWithHead() asm("GetEntityTargetX");
    u16 Rotation() asm("GetEntityTargetY");
    void SetRotation(u16 v) asm("SetEntityTargetY");
    s32 GetScaleY() asm("GetEntityScalePowerupY");
    s32 GetScaleX() asm("GetEntityScalePowerupX");
    void SetScaleY(s32 v) asm("SetEntityScalePowerupY");
    void SetScaleX(s32 v) asm("SetEntityScalePowerupX");
    void SetScaleOnly(s32 v) asm("SetEntityScalePowerupUniform");
    s32 GetBaseScaleY() asm("GetEntityScaleRender2");
    s32 GetBaseScaleX() asm("GetEntityScaleRender");
    void SetBaseScaleY(s32 v) asm("SetEntityScaleRender2");
    void SetBaseScaleX(s32 v) asm("SetEntityScaleRender");
    void SetBaseScale(s32 v) asm("SetEntityScaleRenderUniform");
    u8 FlipY() asm("GetEntityFlipY");
    u8 FlipX() asm("GetEntityFacing");
    void MoveTo(s16 x, s16 y) asm("SetEntityWorldPosition");
    void SetY(s16 y) asm("SetEntityWorldY");
    void SetX(s16 x) asm("SetEntityWorldX");
    void UnscaleRect(Rect *r) asm("ScaleRectByEntityPowerup");
    s32 UnscaleY(s32 v) asm("InverseScaleYByEntityPowerup");
    s32 UnscaleX(s32 v) asm("InverseScaleXByEntityPowerup");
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
    void SetFlipY(u8 to) asm("func_8001AAE4");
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
/* What an Entity knows about its sprite, and about the frame being shown. */
/* One picture of an animation. */
struct Frame { s32 event; u16 duration; Rect box; s16 dx, dy; Rect hit; u8 p1A[2]; u32 flags; u32 pixels;
    s16 Stride() { return (u16)(box.r + 3) & 0xFFFC; } };
/* Unpacking: runs of clear and solid pixels, then the solid ones. */
struct Unpacker {
    u32 runs; s32 stride; u8 *to; u16 *run; u8 *pixels; u16 flipX;
    void *operator new(u32 size);
};
/* A sprite in a level file: its pictures and the colours of its first animation. */
struct SpriteRef {
    Frame *frames; void *palette; u8 *pixels; /* 00 .. 08 */
    Point size; u16 count; u8 blend, found; /* 0C .. 13 */
    SpriteRef();
    SpriteRef(u32 id);
    s32 Load(u32 id) asm("InitSpriteContext");
    void Draw(u16 frame, u8 *to, s32 stride, u8 flipX, u8 flipY) asm("RenderSprite");
    Point Size() { return size; }
    u8 Blend() { return blend; }
    void Clear() asm("ClearSpriteContext");
    void StartUnpacking(Unpacker *u, u16 frame, u8 *to, s32 stride, u8 flipX, u8 flipY) asm("GetFrameMetadata");
    u8 Unpack(Unpacker *u, u16 rows) asm("DecodeRLESpriteChecked");
};
struct FrameRef { void *data; FrameRef(); FrameRef(u32 id); void Set(u32 id) asm("FindOrderingTableSlotById"); u8 IsSet() asm("SpriteSlotRefIsSet"); Point Size() asm("SpriteSlotRefGetSize"); };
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
    void SetState(TickFn fn) asm("EntitySetState");
    void SetFrame(s16 frame) asm("SetAnimationFrameIndex");
    void SetFrameByCue(s32 event) asm("SetAnimationFrameCallback");
    void SetLoopFrame(u16 frame) asm("SetAnimationLoopFrameIndex");
    void SetLoopByCue(s32 event) asm("SetAnimationLoopFrame");
    void SetLastFrame(s16 frame) asm("SetAnimationTargetFrameIndex");
    void SetLastByCue(s32 event) asm("SetAnimationSpriteCallback");
    void SetAnimating(u8 on) asm("SetAnimationActive");
    void SetLoops(u8 on) asm("EntitySetRenderFlags");
    void SetBackwards(u8 back) asm("SetAnimationDirection");
    void NextFrame() asm("AdvanceAnimationFrame");
    s16 FindCue(s32 event) asm("FindFrameIndexByValue");
    void StartSequence(TickFn *states, s16 count) asm("StartAnimationSequence");
    void SetOnExit(TickFn fn) asm("EntitySetCallback");
    void *Pixels() asm("GetEntityPixelBuffer");
    void SetUseBlend(u8 v) asm("SetEntityHidden");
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
struct Player : Entity {
    Pad *pInput; TickFn input; s32 carryX, velY, velX, cushion; u8 landingTimer, jumpBuf, bounceLock, jumpHold; s32 altSpeed, maxVel;
    u8 invuln, p129[3]; Entity *plat; s16 offX, offY; u8 shotQueued, isShooting; s16 shotY; u8 p138, fidgetShort; u16 fidgetLong; u8 timer13C, p13D[3]; Entity *poleFront; u16 phartHeadTimer; Point headPos; /* 146 */ u8 p14A[2]; Entity *headBody; u8 headR, headG, headB, headMode, headSmall, p155; s16 runTicks; u8 deathLoops, mustDie, rgb[3], savedR, savedG, savedB; s16 push, driftY; u8 bounces, p165; u16 wakeTimer;
    struct Halo *halo; struct PlayerBird *bird; u8 drifting, p171[3]; s32 soundHandle; u8 dying, glowStep, trailStep, blastStep, loops, tintHold, p17E[2]; u32 idleSprites[7]; u8 idleCount, lastIdle; Entity *attached; u8 attachedYOff, p1A5; s16 leadX, leadY, headLeadX, headLeadY; u8 keepTint, afterimages, tiny, fireHeads, levelExit, gameMode;
    Player(Pad *p, s16 px, s16 py, u8 hidden);
    void SetInput(TickFn f) { input = f; }
    void SetHandlers(TickFn t, EventFn e, TickFn i, TickFn r) { SetTick(t); SetEvent(e); SetInput(i); SetRender(r); }
    void Update() asm("EntityUpdateCallback");
    s32 OnZoneTrigger(u16 ev, s32 arg, Entity *from) asm("PlayerEvent_ZoneTriggerHandler");
    void RandomIdle() asm("PlayerState_PlayRandomIdleAnimation");
    void IdleLookAround() asm("PlayerState_IdleLookAround");
    void ClearBounceFlag() asm("PlayerState_ClearBounceFlag");
    void PlayerState_CooldownTick() asm("PlayerState_CooldownTick");
    void PlayerCallback_JumpInputAndCounters() asm("PlayerCallback_JumpInputAndCounters");
    void PlayerCallback_FallingPhysicsMain() asm("PlayerCallback_FallingPhysicsMain");
    void PlayerStateInit_BounceActive() asm("PlayerStateInit_BounceActive");
    void PlayerCallback_WalkingCollisionHandler() asm("PlayerCallback_WalkingCollisionHandler");
    void PlayerCallback_IdleOnPlatform() asm("PlayerCallback_IdleOnPlatform");
    void PlayerState_ClearBounceAndShooting() asm("PlayerState_ClearBounceAndShooting");
    void PlayerTickCallback() asm("PlayerTickCallback");
    void PlayerCallback_IdleInputHandler() asm("PlayerCallback_IdleInputHandler");
    void PlayerCallback_HandleMovementAndCollision() asm("PlayerCallback_HandleMovementAndCollision");
    void PlayerCallback_WalkingOnPlatform() asm("PlayerCallback_WalkingOnPlatform");
    void PlayerStateInit_Idle() asm("PlayerStateInit_Idle");
    s32 PlayerCallback_EventHandlerWithQueue(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_EventHandlerWithQueue");
    s32 PlayerEntityCollisionHandler(u16 ev, s32 arg, Entity *from) asm("PlayerEntityCollisionHandler");
    s32 PlayerCallback_ShootJumpingEventHandler(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_ShootJumpingEventHandler");
    s32 PlayerBounceCallback(u16 ev, s32 arg, Entity *from) asm("PlayerBounceCallback");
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
    s16 GroundY(u8 tile, s16 px, s16 py) asm("PlayerApplyPositionWithCollision");
    u8 NearGround(u8 tile, s16 px, s16 py, s16 at) asm("IsEntityNearSoundTrigger");
    s16 SnapY(s16 v) asm("TransformYCoordWithScaleSnapped");
    s16 SnapDownX(s16 v) asm("TransformXCoordWithScale");
    s16 SnapUpX(s16 v) asm("TransformXCoordWithScaleSnapped");
    s16 SnapDownY(s16 v) asm("TransformYCoordWithScale");
    s32 IsLethal(u8 *t) asm("CheckTileCollisionOverride");
    u8 CanMove(u8 left) asm("CheckWallCollision");
};
static inline u8 IsSolid(u8 tile) { return tile != 0 && tile < 0x3C; }
static inline s32 SnapLeft(Entity *e, s16 x) { return (s16)(((e->ToWorldX(x) & ~0xF) << 16) / e->scaleX); }


extern "C" {
void AddEntityToSortedRenderList(GameState *gs, Entity *e);
void SetAnimationFrameIndex(Entity *e, s16 frame);
}

/* A piece of debris. Leaving out the motion picks a random one. */
enum { RANDOM_MOTION = 0x7FFFFFFF };
struct Debris : Entity {
    u8 p100[0xC];
    Debris(u32 sprite, s16 x, s16 y, s32 scale, s32 vx = RANDOM_MOTION, s32 vy = RANDOM_MOTION, s32 gravity = RANDOM_MOTION);
};
/* A one-shot sprite, gone when its animation or its timer ends. */
struct Particle : Entity {
    u16 left; u8 done; Entity *owner;       /* 100, 102, 104 */
    void Tick() asm("EntityTimerTickAndNotify");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("DecorHandleCallback");
    Particle(u32 sprite, Point pos, u8 flip, s32 scale, s16 z, u8 flag);
    ~Particle();
};
/* Drawable with its constructor called, not inlined. */
struct PlainObject : Drawable { PlainObject(s16 z) asm("InitBasicEntityWithVtable"); };
/* InitScrollingLayerEntity calls the ScreenSprite constructor, then
   replaces just the destructor and Flush slots (800103CC -> 80010A88). */
struct StripFrame { s32 texture; u8 duration, p5; Rect box; u16 pE; };
struct StripContext : SpriteContext { u8 p3C[0x18], blend, p55[3]; StripContext(s16 z); };
struct ScreenSprite : EntityBase {
    StripFrame *frames; StripContext *ctx; /* 1C, 20 */
    Rect box; s16 x, y; u8 frame, timer, fixed; /* 24, 2C, 30 */
    ScreenSprite(StripFrame *f, s16 z, s16 px, s16 py, u8 onScreen);
    ~ScreenSprite();
    void Place() asm("UpdateEntityScreenPosition");
    void Tick() asm("EntityTick_AnimationFrameAdvance");
};
struct LayerSprite : ScreenSprite {
    u8 done;                               /* 34 */
    void Flush() asm("DispatchGsEventOnFlag34");
    LayerSprite(u32 *sprites, Point pos, s16 z, u8 flag);
};
/* A projectile sprite. */
struct Shot : Entity { Shot(s16 x, s16 y, u8 flip, s32 scale, u32 sprite); };
extern "C" {
void StopSPUVoice(s32 voice);
extern u32 D_8009C288[], D_8009C9C4[];
/* What the player does with which button; the options page has five layouts. */
extern u16 jumpButton asm("D_800A596C"), shootButton asm("D_800A596E"), runButton asm("D_800A5970");
s32 csin(s32 a);
s32 ccos(s32 a);
}
extern "C" {
}
/* Where and what to spawn, from the level data. */
/* One link of a list. */
template <class T> struct Link {
    Link *next; T *item;
    void *operator new(u32 size) { return AllocateFromHeap(g_pBlbHeapBase, size, 1, 0); }
};
/* One object of a level file. flags: 1 = made, 2 = added by the game. */
struct SpawnDef {
    Rect area; s16 x, y; s32 group; u16 once, type; u8 layer, channel, flags; /* 00, 08, 0C, 10, 14 */
    void *operator new(u32 size) { return AllocateFromHeap(g_pBlbHeapBase, size, 1, 0); }
};
typedef Link<EntityBase> TickNode;
typedef Link<Entity> SolidNode;
typedef Link<Drawable> DrawNode;
typedef Link<SpawnDef> DefNode;
typedef void (World::*MakeFn)(SpawnDef *);
struct TileInfo { u16 tpage, clut; u8 u, v, semi, p07; };
struct Zone { Rect area; u32 kind; s32 arg; };
/* The level: what is in it, and in which order it is updated, drawn and
   tested for collisions. 800104CC and 80012100 share Flush, but each uses its
   own file's empty Place. */
struct World : EntityBase {
    TickNode *ticking; DrawNode *drawing;   /* 1C, 20 */
    SolidNode *solids; DefNode *defs;       /* 24, 28 */
    Entity *subject, *player;               /* 2C */
    EntityBase *removing;                   /* 34 */
    Drawable *removingShape;                /* 38: 0 = an Entity, 1 = none */
    u8 *buffer, *header;                    /* 3C */
    s16 camX, camY, levelRight, levelBottom; s32 camVelX, camVelY; Point lastSeen; /* 44, 4C, 54 */
    u8 limitLeft, limitTop, limitRight, limitBottom; u16 camSubX, camSubY; /* 58, 5C */
    u8 bouncing, camLow, lookBehind, camFrozen; Point look; /* 60, 64 */
    u8 *attributes; VramRect attributeArea; /* 68: what each tile of the level is */
    Zone *zones; u16 zoneCount;             /* 74 */
    MakeFn *makers; u16 makerCount;         /* 7C: by SpawnDef::type */
    LevelData level;                        /* 84 */
    u16 tileCount; TileInfo *tiles; u32 frame; /* 104 */
    struct AnimatedPalette **palettes; u8 paletteCount; /* 110 */
    Point spawnPoint; u8 shake, p11B; s32 worldScale; Point lead; /* 116, 11A, 120 */
    u8 tint[3], tint1[3], lookAhead, p12B;  /* 124 */
    u32 magic; u8 newBackground, back[3];   /* 12C */

    World();
    ~World();
    void Flush() asm("EntityRemoval");
    void ProcessRemoval() asm("DeferredEntityRemoval");
    void PlaceEntities() asm("EntityTickLoop");
    void Render() asm("RenderEntities");
    void Add(Placed *e) asm("AddEntityToSortedRenderList");
    void AddLayer(BigLayer *e) asm("AddLayerToRenderList_Standard");
    void AddLayer(MidLayer *e) asm("AddLayerToRenderList_Medium");
    void AddLayer(SmallLayer *e) asm("AddLayerToRenderList_Small");
    void AddSprite(LayerSprite *e) asm("AddEntityToBothLists");
    void AddTicking(EntityBase *e) asm("AddToZOrderList");
    void AddDrawing(Drawable *d) asm("AddToXPositionList");
    void AddSolid(EntityBase *e) asm("AddToUpdateQueue");
    void AddDefCopy(SpawnDef *s) asm("AddToEntityList");
    void AddDef(SpawnDef *s) asm("AddToEntityDefList");
    void Remove(Placed *e) asm("RemoveEntityFromAllLists");
    u8 RemoveTicking(EntityBase *e) asm("RemoveFromTickList");
    u8 RemoveDrawing(Drawable *d) asm("RemoveFromRenderList");
    void RemoveSolid(EntityBase *e) asm("RemoveEntityFromUpdateQueue");
    void ChangeDepth(Drawable *d, s16 z) asm("ChangeRenderZOrder");
    void ClearTicking() asm("ClearTickList");
    void ClearDrawing() asm("FreeEntityListA");
    void ClearSolids() asm("FreeEntityListB");
    void ClearDefs() asm("ClearEntityDefList");
    void FreeLists() asm("FreeEntityLists");
    void FreeTiles() asm("RemoveFromUpdateQueue");
    void FreePalettes() asm("RemoveFromZOrderList");
    void SetAttributes(u8 *kinds, VramRect r) { attributes = kinds; attributeArea = r; }
    s32 TileAt(s16 px, s16 py) asm("GetTileAttributeAtPosition");
    void LoadBackColour() asm("LoadBGColorFromTileHeader");
    void LoadSecondColour() asm("LoadSecondaryColorFromTileHeader");
    void LoadStart() asm("InitPlayerSpawnPosition");
    Point SwitchMapAt(u16 layer) asm("SetEntitySpawnData");
    void SetLeadX(u8 dir) asm("SetSpawnOffsetGroup1");
    void SetLeadY(u8 dir) asm("SetSpawnOffsetGroup2");
    u8 Level() asm("GetLevelAssetIndexFromGameState");
    char *LevelId() asm("GetLevelNameFromGameState");
    u8 Stage() asm("GetStageIndexFromGameState");
    LevelData *Data() asm("GetGameStateLevelContext");
    u8 Tint1B() asm("GetGameStateLayer1TintB");
    u8 Tint1G() asm("GetGameStateLayer1TintG");
    u8 Tint1R() asm("GetGameStateLayer1TintR");
    u8 TintB() asm("GetGameStateLayer0TintB");
    u8 TintG() asm("GetGameStateLayer0TintG");
    u8 TintR() asm("GetGameStateLayer0TintR");
    void SetLookAhead(u8 on) asm("SetGameStateGlideBossFlag");
    s32 Scale() asm("GetGameStateWorldScale");
    void SetScale(s32 scale) asm("SetGameStateWorldScale");
    void Shake() asm("StartScreenShakeFrom20");
    void ShakeHard() asm("StartScreenShakeFrom29");
    Point SpawnPoint() asm("GetGameStateSpawnPoint");
    void SetSpawnPoint(Point p) asm("SetGameStateSpawnPoint");
    void SetFrame(u32 frame) asm("SetGameStateFrameCounter");
    u32 Frame() asm("GetGameStateFrameCounter");
    void SetTileKinds(u8 *tiles, VramRect area) asm("SetGameStateTileCollision");
    void SetLook(s16 x, s16 y) asm("SetGameStatePlayerHitbox");
    void SetLookBehind(u8 dir) asm("SetGameStateCameraFollowDirection");
    void SetCamLow(u8 mode) asm("SetGameStateCameraModeFlags");
    void SetBouncing(u8 on) asm("SetGameStateBounceActive");
    Entity *Subject() asm("GetGameStateSubject");
    void SetSubject(Entity *e) asm("SetGameStateSubject");
    void SetPlayer(Entity *e) asm("SetGameStatePlayer");
    s16 LevelBottom() asm("GetGameStateCameraLimitY");
    s16 LevelRight() asm("GetGameStateCameraLimitX");
    void SetLevelBottom(s16 v) asm("SetGameStateCameraLimitY");
    void SetLevelRight(s16 v) asm("SetGameStateCameraLimitX");
    s16 CameraY() asm("GetGameStateCameraY");
    s16 CameraX() asm("GetGameStateCameraX");
    void SetCameraY(s16 v) asm("SetGameStateCameraY");
    void SetCameraX(s16 v) asm("SetGameStateCameraX");
    SolidNode *Solids() asm("GetGameStateCollisionList");
    void Nothing1() asm("GameStateEmpty1");
    void Nothing2() asm("GameStateEmpty2");
    void LoadSprites() asm("LoadLevelSpriteAssets");
    u8 SlopeHeight(u32 tile, u32 x) asm("GetSlopeHeightAtSubpixel");
    s32 IsPlatformLevel() asm("IsNormalPlatformLevel");
};
/* The game on top of it. */
struct GameState : World {
    /* What the player left behind on turning into a Phart Head. */
    TickNode *savedTicking; u32 savedFrame; DefNode *savedDefs; Pad *pad; /* 134, 138, 13C, 140 */
    u8 playerDead, deathShown, levelOver, quit, nextLevel; /* 144 */
    u8 freezeWorld, worldFrozen;            /* 149: for an Enema, Phart Head or Super Willie */
    u8 resumeSmall; Hud *hud;               /* 14B, 14C */
    u8 paused, unpauseAtZero, demo, p153;   /* 150 */
    u32 pausedFrame; u8 pausedFrozen; TickNode *pausedTicking; u8 pauseTimer, resumed; /* 154 .. 160 */
    PathDef *paths; u16 pathCount; PolyGT4 **polygons; /* 164 .. 16C */
    u8 canPause, password[10], menuStage; u16 keys[8]; u8 keyPos, addPlayer, bossPlayer, frameStep, frozen, p191[7]; /* 170, 17C, 18C */
    u8 resumeMode, resumeTint[3], bonusLevel, bonusTarget; /* 198, 199, 19C */
    void SetResumeTint(u8 r, u8 g, u8 b) { resumeTint[0] = r; resumeTint[1] = g; resumeTint[2] = b; }
    GameState();
    ~GameState();
    void Start(Pad *p) asm("InitGameState");
    void Tick() asm("GameModeCallback");
    s32 Event(u16 ev, s32 arg, Entity *from) asm("EntityDestructCallback");
    s32 CamX() { return camX; }
    u8 StageIndex() { return level.Stage(); }
    u8 IsOffScreen(void *area) asm("IsEntityOffScreen_EntityLoop");
    void SwitchMap(u16 layer, void *data, void *width) asm("GetEntitySpawnData");
    s32 SendInBox(Point a, Point b, u16 mask, u16 ev, s32 arg, Entity *from) asm("DispatchEventToCollidingEntity");
    void SendToAllInBox(Point a, Point b, u16 mask, u16 ev, s32 arg, Entity *from) asm("BroadcastBoxCollision");
    s32 SendAt(s16 x, s16 y, u16 mask, u16 ev, s32 arg, Entity *from) asm("CheckPointCollisionAndNotify");
    void SendToAllAt(s16 x, s16 y, u16 mask, u16 ev, s32 arg, Entity *from) asm("BroadcastPointCollision");
    u8 AnyInBox(Point a, Point b, u16 mask) asm("CheckBoxCollision");
    u8 AnyAt(s16 x, s16 y, u16 mask) asm("TestPointAgainstEntities");
    void SendToSubject(u16 mask, u16 ev, s32 arg, Entity *from) asm("SendMessageToPlayer");
    void MoveCamera() asm("UpdateCameraPositionSmooth");
    void PlaceCamera(s16 dx, s16 dy) asm("SetCameraPositionDirect");
    s32 SlowSpeed(s16 distance) asm("GetCameraSpeedSlow");
    s32 FallSpeed(s16 distance) asm("GetCameraSpeedFalling");
    s32 MoveSpeed(s16 distance) asm("GetCameraSpeedMoving");
    u8 CheckCodes() asm("CheckCheatCodeInput");
    void GetResumeTint(u8 *r, u8 *g, u8 *b) asm("GetGameStateBgColor");
    void SetResumeTintTo(u8 r, u8 g, u8 b) asm("SetGameStateBgColor");
    u8 ResumeMode() asm("GetGameStateReserved198");
    void SetResumeMode(u8 mode) asm("SetGameStateReserved198");
    void SeekEnding() asm("FindSaveSlotForCurrentLevel");
    void SetBonus(u8 won, u8 target) asm("SetGameStateBossDefeatRecord");
    u8 IsBonus() asm("GetGameStateBossDefeated");
    u8 HasSplashes() asm("GetLevelDebugFlag");
    u8 HasDust() asm("GetLevelShowHUDFlag");
    u8 WorldFrozen() asm("GetGameStateCheckpointActive");
    void SetDemo(u8 on) asm("SetGameStateDemoReturnFlag");
    void SetCanPause(u8 on) asm("SetGameStateLevelActive");
    u8 Resumed() asm("GetGameStateSpawnFreezeFlag");
    void SetResumed(u8 on) asm("SetGameStateSpawnFreezeFlag");
    void SetPaths(void *list, u16 count) asm("SetGameStateAlternateEntityList");
    Hud *GetHud() asm("GetGameStateHudEntityPtr");
    u8 ResumeSmall() asm("GetGameStateCheckpointPowerupState");
    void SetResumeSmall(u8 on) asm("SetGameStateCheckpointPowerupState");
    void SetPlayerDead(u8 on) asm("SetGameStateLevelClearPending");
    u8 FreezeWorld() asm("GetGameStateCheckpointRestorePending");
    void SetFreezeWorld(u8 on) asm("SetGameStateCheckpointRestorePending");
    void SetNextLevel(u8 level) asm("SetGameStateDirectLevelLoad");
    void SetLevelOver(u8 on) asm("SetGameStateAdvanceLevelFlag");
    u8 FullSizeObjects() asm("GetLevelAutoScrollFlag");
    void SetPad(Pad *pad) asm("SetGameStateInput");
    void ForgetShownPaths() asm("ClearAlternateEntitySpawnFlags");
    void AddPolygon(PolyGT4 *p) asm("AddToDepthBucket");
    void DrawPolygons() asm("FlushDepthBuckets");
    void ClearPolygons() asm("ClearEntityPoolArray");
    void LoadHeader() asm("LoadBLBHeader");
    void Respawn() asm("RespawnAfterDeath");
    void StartOver(u8 next) asm("StartLevelWithResetOrAdvance");
    void MakeLayers() asm("InitLayersAndTileState");
    void LoadTileKinds() asm("InitTileAttributeState");
    u8 FindZone(s16 x, s16 y, u32 *kind, s32 *arg) asm("CheckTriggerZoneCollision");
    void MakePathEntities() asm("SpawnEntitiesAlternateSystem");
    void MakeMovingTiles() asm("InitAnimatedTileEntities");
    u8 LoadLevel(u8 stage) asm("InitializeAndLoadLevel");
    u8 StartLevel(u8 stage) asm("SetupAndStartLevel");
    void MakePlayer() asm("SpawnPlayerAndEntities");
    void Freeze() asm("SaveCheckpointState");
    void Unfreeze() asm("RestoreCheckpointEntities");
    u8 KeepTicking(EntityBase *e) asm("RemoveCheckpointEntityById");
    void StartUnpause() asm("PauseGameWithFadeOut");
    void QuitLevel() asm("SetNextLevelFlagWithFade");
    void Unpause() asm("UnpauseGameAndRestoreEntities");
    void Clear() asm("ClearEntitiesAndFadeToBlack");
    u8 ZoneTint(u8 zone, u8 *r, u8 *g, u8 *b) asm("HandleGenericTriggerZone");
    void Pause() asm("PauseGameAndShowMenu");
    void ShowLoadingPicture() asm("DisplayTransitionSprite");
    void MakeNearObjects() asm("SpawnOnScreenEntities");
    void LoadTiles() asm("LoadTileDataToVRAM");
};
/* The camera position as this layer depth sees it. */
inline s16 Placed::ScrollX() {
    if (parallax == 0x10000) return g_pGameState->camX;
    return (g_pGameState->camX * parallax) >> 16;
}
inline s16 Placed::ScrollY() {
    if (parallaxY == 0x10000) return g_pGameState->camY;
    return (g_pGameState->camY * parallaxY) >> 16;
}
/* Fades the screen out. */
struct FadeOverlay : EntityBase { u8 p1C[8]; FadeOverlay(); };


#endif
