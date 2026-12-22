/*
 * Changing an entity's animation, the animated strip's clock, and the small
 * accessors of Entity and the tile layers.
 *
 * @symbol _vt.10EntityBase    g_EntityVtable_Destroyed
 * @symbol _vt.10WithSprite    g_EntityVtable_PartialDestroy
 * @symbol _vt.8Animated       g_EntityVtable_SpriteBase
 * @symbol _vt.6Hidden         D_800103AC
 * @symbol _._6Hidden          EntityDestructor_FreeWithChildRef
 * @symbol _vt.5Plain          g_EntityVtable_Destroyed
 * @symbol _._5Plain           EntityDestructor_Simple
 * @symbol __dl__5PlainPvUi    FreeEntityNoTeardown_80020818
 */
#include "game.hh"

/* Entity::animFlags: what is waiting to change, and when it may. */
enum {
    WHEN_SET = 3, AT_LAST_FRAME = 4,
    NEW_FRAME = 8, NEW_LOOP = 0x10, NEW_LAST = 0x20, NEW_DIR = 0x40, NEW_LOOPS = 0x80, NEW_ACTIVE = 0x100,
    FRAME_BY_EVENT = 0x200, LOOP_BY_EVENT = 0x400, LAST_BY_EVENT = 0x800
};
#define SOON(e) if (!((e)->animFlags & WHEN_SET)) (e)->animFlags |= 1

struct SpriteFrame { s32 event; u8 p04[0x20]; };

extern "C" {
u8 IsEntityOffScreen(Placed *e);
void UploadCLUTToVRAM(SpriteContext *c, void *palette);
void UploadTextureToVRAM(SpriteContext *c, void *pixels);
void DrawSync(s32 mode);
SpriteFrame *GetSpriteFrameDataByIndex(FrameRef *r, u16 i);

/* game.hh declares these for their callers. */
void SetFrame(Entity *e, u16 frame) asm("SetAnimationFrameIndex");
void SetLast(Entity *e, u16 frame) asm("SetAnimationTargetFrameIndex");
void SetLoops(Entity *e, u8 on) asm("EntitySetRenderFlags");

void SetFrame(Entity *e, u16 frame) {
    e->newFrame = frame;
    e->animFlags |= NEW_FRAME;
    e->animFlags &= ~FRAME_BY_EVENT;
    SOON(e);
}
void SetAnimationFrameCallback(Entity *e, s32 event) {
    e->newFrame = event;
    e->animFlags |= NEW_FRAME | FRAME_BY_EVENT;
    SOON(e);
}
void SetAnimationLoopFrameIndex(Entity *e, u16 frame) {
    e->newLoop = frame;
    e->animFlags |= NEW_LOOP;
    e->animFlags &= ~LOOP_BY_EVENT;
    if (e->animFlags & AT_LAST_FRAME) {
        e->newFrame = e->newLoop;
        e->animFlags |= NEW_FRAME;
        e->animFlags &= ~FRAME_BY_EVENT;
    }
    SOON(e);
}
void SetAnimationLoopFrame(Entity *e, s32 event) {
    e->newLoop = event;
    e->animFlags |= NEW_LOOP | LOOP_BY_EVENT;
    if (e->animFlags & AT_LAST_FRAME) {
        e->newFrame = e->newLoop;
        e->animFlags |= NEW_FRAME | FRAME_BY_EVENT;
    }
    SOON(e);
}
void SetLast(Entity *e, u16 frame) {
    e->newLast = frame;
    e->animFlags |= NEW_LAST;
    e->animFlags &= ~LAST_BY_EVENT;
    SOON(e);
}
void SetAnimationSpriteCallback(Entity *e, s32 event) {
    e->newLast = event;
    e->animFlags |= NEW_LAST | LAST_BY_EVENT;
    SOON(e);
}
void SetAnimationActive(Entity *e, u8 on) { e->newF2 = on; e->animFlags |= NEW_ACTIVE; SOON(e); }
void SetLoops(Entity *e, u8 on) { e->newF1 = on; e->animFlags |= NEW_LOOPS; SOON(e); }
void SetAnimationDirection(Entity *e, u8 back) { e->newF0 = back; e->animFlags |= NEW_DIR; SOON(e); }

#define COUNT(e) (*(s16 *)&(e)->frameCount)
void AdvanceAnimationFrame(Entity *e) {
    if (e->frame == e->lastFrame) {
        if (e->pF1) e->frame = e->loopFrame;
    } else if (!e->pF0) {
        if (++e->frame >= COUNT(e)) e->frame = 0;
    } else {
        if (--e->frame < 0) e->frame = e->frameCount - 1;
    }
}

void UploadEntityTextureIfDirty(Entity *e) {
    if (!e->ctx) return;
    if (e->pF8 && (e->drawAlways || !IsEntityOffScreen(e)) && !e->sharedPixels) {
        UploadCLUTToVRAM(e->ctx, *(void **)e->sprite.p04);
        DrawSync(0);
        e->pF8 = 0;
    }
    if (e->p76 && (e->drawAlways || !IsEntityOffScreen(e))) {
        if (!e->sharedPixels) {
            UploadTextureToVRAM(e->ctx, e->pixels);
            DrawSync(0);
        }
        e->p76 = 0;
    }
}

/* The frame that carries this event, or -1. */
s16 FindFrameIndexByValue(Entity *e, s32 event) {
    if (!e->sharedPixels) {
        s16 i = 0;
        s32 n = COUNT(e);
    next:
        if (i >= n) return -1;
        SpriteFrame *f = (SpriteFrame *)e->sprite.header + (u16)i;
        if (f->event == event) return i;
        i++;
        goto next;
    } else {
        for (s16 i = 0; i < COUNT(e); i++)
            if (GetSpriteFrameDataByIndex(&e->frames, i)->event == event) return i;
    }
    return -1;
}

void StartAnimationSequence(Entity *e, s32 states, s16 count) {
    e->seqPos = 0;
    e->seqLen = count;
    e->p94 = states;
    e->StepSequence();
}

void EntitySetCallback(Entity *e, TickFn fn) {
    if (e->onExit) (e->*e->onExit)();
    e->onExit = fn;
}
}

struct StripFrame { s32 texture; u8 duration, p5; Rect box; u16 pE; };
struct ScreenSprite : EntityBase {
    StripFrame *frames; SpriteContext *ctx; /* 1C, 20 */
    Rect box; s16 x, y; u8 frame, timer, fixed; /* 24, 2C, 30 */
    void Tick() asm("EntityTick_AnimationFrameAdvance");
};
void ScreenSprite::Tick() {
    if (--timer == 0) {
        if (!frames[++frame].texture) {
            if (event) (this->*event)(2, 0, (Entity *)this);
            frame = 0;
        }
        timer = frames[frame].duration;
        box = frames[frame].box;
    }
}

/* Placed and Entity as their destructors see them. */
struct WithSprite : EntityBase {
    u8 p1C[0x18]; SpriteContext *ctx; u8 p38[0x40]; /* 34 */
    ~WithSprite() { delete ctx; }
};
struct Animated : WithSprite {
    u8 p78[0x18]; void *asset; u8 p94[0x1C]; void *pixels; /* 90, B0 */
    ~Animated() {
        if (pixels) FreeFromHeap(g_pBlbHeapBase, pixels, 0, 0);
        FreeFromHeap(g_pBlbHeapBase, asset, 4, 0);
    }
};
struct Hidden : Animated { ~Hidden(); };
Hidden::~Hidden() { }

/* What the three tile layers have in common. */
struct Layer : EntityBase {
    s32 grid, scrollX, scrollY, driftX, driftY; /* 1C */
    s16 speedX, speedY, w, h;               /* 30 */
    u8 wrapX, wrapY, fromRight, fromBottom; /* 38 */
};
extern "C" {
s32 GetObjectField20(Layer *l) { return l->scrollX; }
void SetLayerReverseScrollY(Layer *l, u8 v) { l->fromBottom = v; }
void SetLayerReverseScrollX(Layer *l, u8 v) { l->fromRight = v; }
void SetLayerAutoScrollSpeedY(Layer *l, s16 v) { l->speedY = v; }
void SetLayerAutoScrollSpeedX(Layer *l, s16 v) { l->speedX = v; }
void SetLayerScrollFactorY(Layer *l, s32 v) { l->scrollY = v; }
void SetLayerScrollFactorX(Layer *l, s32 v) { l->scrollX = v; }
s32 GetLayerField1C(Layer *l) { return l->grid; }
void SetLayerReverseScrollY_80020124(Layer *l, u8 v) { l->fromBottom = v; }
void SetLayerReverseScrollX_8002012c(Layer *l, u8 v) { l->fromRight = v; }
void SetLayerAutoScrollSpeedY_80020134(Layer *l, s16 v) { l->speedY = v; }
void SetLayerAutoScrollSpeedX_8002013c(Layer *l, s16 v) { l->speedX = v; }
void SetLayerScrollFactorY_80020144(Layer *l, s32 v) { l->scrollY = v; }
void SetLayerScrollFactorX_8002014c(Layer *l, s32 v) { l->scrollX = v; }
s32 GetLayerField1C_80020154(Layer *l) { return l->grid; }
void SetLayerReverseScrollY_80020160(Layer *l, u8 v) { l->fromBottom = v; }
void SetLayerReverseScrollX_80020168(Layer *l, u8 v) { l->fromRight = v; }
void SetLayerAutoScrollSpeedY_80020170(Layer *l, s16 v) { l->speedY = v; }
void SetLayerAutoScrollSpeedX_80020178(Layer *l, s16 v) { l->speedX = v; }
void SetLayerScrollFactorY_80020180(Layer *l, s32 v) { l->scrollY = v; }
void SetLayerScrollFactorX_80020188(Layer *l, s32 v) { l->scrollX = v; }
s32 GetLayerField1C_80020190(Layer *l) { return l->grid; }

void *GetEntityPixelBuffer(Entity *e) { return e->pixels; }
void SetEntityHidden(Entity *e, u8 v) { e->pF6 = v; }
void QueueEntityStateCallback(Entity *e, TickFn fn) { e->queued = fn; }
s16 GetEntityCurrentFrame(Entity *e) { return e->frame; }
u32 GetEntityCurrentSpriteId(Entity *e) { return e->spriteId; }
u16 GetEntityTargetX(Entity *e) { return *(u16 *)&e->p70; }
u16 GetEntityTargetY(Entity *e) { return *(u16 *)&e->rotation; }
void SetEntityTargetY(Entity *e, u16 v) { e->rotation = v; }
s32 GetEntityScalePowerupY(Entity *e) { return e->scaleY; }
s32 GetEntityScalePowerupX(Entity *e) { return e->scaleX; }
void SetEntityScalePowerupY(Entity *e, s32 v) { e->PlainScaleY() = v; }
void SetEntityScalePowerupX(Entity *e, s32 v) { e->PlainScaleX() = v; }
void SetEntityScalePowerupUniform(Entity *e, s32 v) { e->scaleX = v; e->PlainScaleY() = v; }
s32 GetEntityScaleRender2(Entity *e) { return e->baseScaleY; }
s32 GetEntityScaleRender(Entity *e) { return e->baseScaleX; }
void SetEntityScaleRender2(Entity *e, s32 v) { e->baseScaleY = v; }
void SetEntityScaleRender(Entity *e, s32 v) { e->baseScaleX = v; }
void SetEntityScaleRenderUniform(Entity *e, s32 v) { e->SetSize(v); }
u8 GetEntityFlipY(Entity *e) { return e->flipY; }
u8 GetEntityFacing(Entity *e) { return e->flipX; }
s32 StubReturnZero(void) { return 0; }
void SetEntityWorldPosition(Entity *e, s16 x, s16 y) { e->x = x; e->y = y; }
void SetEntityWorldY(Entity *e, s16 y) { e->y = y; }
void SetEntityWorldX(Entity *e, s16 x) { e->x = x; }

void ScaleRectByEntityPowerup(Entity *e, Rect *r) {
    r->l = (r->l << 16) / e->scaleX;
    r->r = (r->r << 16) / e->scaleX;
    r->t = (r->t << 16) / e->scaleY;
    r->b = (r->b << 16) / e->scaleY;
}
s32 InverseScaleYByEntityPowerup(Entity *e, s32 v) { return (v << 16) / e->scaleY; }
s32 InverseScaleXByEntityPowerup(Entity *e, s32 v) { return (v << 16) / e->scaleX; }
Rect *CopyEntityRenderBounds(Rect *r, Entity *e) { *r = e->box; return r; }

s16 GetEntityYPosition(Entity *e) { return e->WorldY(); }
s16 GetEntityXPosition(Entity *e) { return e->WorldX(); }
s16 GetEntityWorldYRaw(Entity *e) { return e->y; }
s16 GetEntityWorldXRaw(Entity *e) { return e->x; }
SpriteContext *GetEntitySpriteContext(Entity *e) { return e->ctx; }
void SetEntityMoveCallbackY(Entity *e, CoordFn fn) { e->yform = fn; }
s16 TransformYCoord(Entity *e, s16 y) { if (e->yform) return (e->*e->yform)(y); return y; }
void SetEntityMoveCallbackX(Entity *e, CoordFn fn) { e->xform = fn; }
s16 TransformXCoord(Entity *e, s16 x) { if (e->xform) return (e->*e->xform)(x); return x; }
void SetEntityRenderCallbackSlot(Entity *e, TickFn fn) { e->render = fn; }
void InvokeEntityRenderCallback(Entity *e) { e->Render(); }
u16 GetEntityMoveMarkerYOffset(Entity *e) { return *(u16 *)&e->yform; }
void NopStub_800207d4(void) { }
void NopStub_800207dc(void) { }
}

/* EntityBase with its delete operator called, not inlined. */
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
