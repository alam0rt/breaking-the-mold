/*
 * Changing an entity's animation, the animated strip's clock, and the small
 * accessors of Entity and the tile layers.
 *
 * @symbol _vt.10EntityBase  g_EntityVtable_Destroyed
 * @symbol _vt.6Placed       g_EntityVtable_PartialDestroy
 * @symbol _vt.6Entity       g_EntityVtable_SpriteBase
 * @symbol _vt.11HiddenActor D_800103AC
 * @symbol _._11HiddenActor  EntityDestructor_FreeWithChildRef
 * @symbol _vt.5Plain        g_EntityVtable_Destroyed
 * @symbol _._5Plain         EntityDestructor_Simple
 * @symbol __dl__5PlainPvUi  FreeEntityNoTeardown_80020818
 */
#include "game.hh"
#include "layers.hh"

/* Entity::animFlags: what is waiting to change, and when it may. */
enum {
    WHEN_SET = 3, AT_LAST_FRAME = 4,
    NEW_FRAME = 8, NEW_LOOP = 0x10, NEW_LAST = 0x20, NEW_DIR = 0x40, NEW_LOOPS = 0x80, NEW_ACTIVE = 0x100,
    FRAME_BY_EVENT = 0x200, LOOP_BY_EVENT = 0x400, LAST_BY_EVENT = 0x800
};
#define SOON(e) if (!((e)->animFlags & WHEN_SET)) (e)->animFlags |= 1

extern "C" Frame *GetSpriteFrameDataByIndex(FrameRef *r, u16 i);

/* game.hh declares these for their callers. */

void Entity::SetFrame(s16 frame) {
    newFrame = (u16)frame;
    animFlags |= NEW_FRAME;
    animFlags &= ~FRAME_BY_EVENT;
    SOON(this);
}
void Entity::SetFrameByCue(s32 event) {
    newFrame = event;
    animFlags |= NEW_FRAME | FRAME_BY_EVENT;
    SOON(this);
}
void Entity::SetLoopFrame(u16 frame) {
    newLoop = frame;
    animFlags |= NEW_LOOP;
    animFlags &= ~LOOP_BY_EVENT;
    if (animFlags & AT_LAST_FRAME) {
        newFrame = newLoop;
        animFlags |= NEW_FRAME;
        animFlags &= ~FRAME_BY_EVENT;
    }
    SOON(this);
}
void Entity::SetLoopByCue(s32 event) {
    newLoop = event;
    animFlags |= NEW_LOOP | LOOP_BY_EVENT;
    if (animFlags & AT_LAST_FRAME) {
        newFrame = newLoop;
        animFlags |= NEW_FRAME | FRAME_BY_EVENT;
    }
    SOON(this);
}
void Entity::SetLastFrame(s16 frame) {
    newLast = (u16)frame;
    animFlags |= NEW_LAST;
    animFlags &= ~LAST_BY_EVENT;
    SOON(this);
}
void Entity::SetLastByCue(s32 event) {
    newLast = event;
    animFlags |= NEW_LAST | LAST_BY_EVENT;
    SOON(this);
}
void Entity::SetAnimating(u8 on) { newAnimating = on; animFlags |= NEW_ACTIVE; SOON(this); }
void Entity::SetLoops(u8 on) { newLoops = on; animFlags |= NEW_LOOPS; SOON(this); }
void Entity::SetBackwards(u8 back) { newBackwards = back; animFlags |= NEW_DIR; SOON(this); }

#define COUNT(e) (*(s16 *)&(e)->frameCount)
void Entity::NextFrame() {
    if (frame == lastFrame) {
        if (loops) frame = loopFrame;
    } else if (!backwards) {
        if (++frame >= COUNT(this)) frame = 0;
    } else {
        if (--frame < 0) frame = frameCount - 1;
    }
}

void Entity::Flush() {
    if (!ctx) return;
    if (paletteChanged && (drawAlways || !IsOffScreen()) && !sharedPixels) {
        ctx->UploadPalette(sprite.palette);
        DrawSync(0);
        paletteChanged = 0;
    }
    if (changed && (drawAlways || !IsOffScreen())) {
        if (!sharedPixels) {
            ctx->UploadPixels(pixels);
            DrawSync(0);
        }
        changed = 0;
    }
}

/* The frame that carries this event, or -1. */
s16 Entity::FindCue(s32 event) {
    if (!sharedPixels) {
        s16 i = 0;
        s32 n = COUNT(this);
    next:
        if (i >= n) return -1;
        Frame *f = sprite.frames + (u16)i;
        if (f->event == event) return i;
        i++;
        goto next;
    } else {
        for (s16 i = 0; i < COUNT(this); i++)
            if (GetSpriteFrameDataByIndex(&frames, i)->event == event) return i;
    }
    return -1;
}

void Entity::StartSequence(TickFn *states, s16 count) {
    seqPos = 0;
    seqLen = count;
    sequence = states;
    StepSequence();
}

void Entity::SetOnExit(TickFn fn) {
    if (onExit) (this->*onExit)();
    onExit = fn;
}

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

inline Placed::~Placed() { delete ctx; }
inline Entity::~Entity() {
    if (pixels) FreeFromHeap(g_pBlbHeapBase, pixels, 0, 0);
    FreeFromHeap(g_pBlbHeapBase, unpacker, 4, 0);
}
HiddenActor::~HiddenActor() { }

extern "C" s32 GetObjectField20(Layer *l) { return l->scrollX; }
extern "C" void SetLayerReverseScrollY(Layer *l, u8 v) { l->fromBottom = v; }
extern "C" void SetLayerReverseScrollX(Layer *l, u8 v) { l->fromRight = v; }
extern "C" void SetLayerAutoScrollSpeedY(Layer *l, s16 v) { l->speedY = v; }
extern "C" void SetLayerAutoScrollSpeedX(Layer *l, s16 v) { l->speedX = v; }
extern "C" void SetLayerScrollFactorY(Layer *l, s32 v) { l->scrollY = v; }
extern "C" void SetLayerScrollFactorX(Layer *l, s32 v) { l->scrollX = v; }
extern "C" Drawable *GetLayerField1C(Layer *l) { return l->grid; }
extern "C" void SetLayerReverseScrollY_80020124(Layer *l, u8 v) { l->fromBottom = v; }
extern "C" void SetLayerReverseScrollX_8002012c(Layer *l, u8 v) { l->fromRight = v; }
extern "C" void SetLayerAutoScrollSpeedY_80020134(Layer *l, s16 v) { l->speedY = v; }
extern "C" void SetLayerAutoScrollSpeedX_8002013c(Layer *l, s16 v) { l->speedX = v; }
extern "C" void SetLayerScrollFactorY_80020144(Layer *l, s32 v) { l->scrollY = v; }
extern "C" void SetLayerScrollFactorX_8002014c(Layer *l, s32 v) { l->scrollX = v; }
extern "C" Drawable *GetLayerField1C_80020154(Layer *l) { return l->grid; }
extern "C" void SetLayerReverseScrollY_80020160(Layer *l, u8 v) { l->fromBottom = v; }
extern "C" void SetLayerReverseScrollX_80020168(Layer *l, u8 v) { l->fromRight = v; }
extern "C" void SetLayerAutoScrollSpeedY_80020170(Layer *l, s16 v) { l->speedY = v; }
extern "C" void SetLayerAutoScrollSpeedX_80020178(Layer *l, s16 v) { l->speedX = v; }
extern "C" void SetLayerScrollFactorY_80020180(Layer *l, s32 v) { l->scrollY = v; }
extern "C" void SetLayerScrollFactorX_80020188(Layer *l, s32 v) { l->scrollX = v; }
extern "C" Drawable *GetLayerField1C_80020190(Layer *l) { return l->grid; }

void *Entity::Pixels() { return pixels; }
void Entity::SetUseBlend(u8 v) { useBlend = v; }
void Entity::QueueState(TickFn fn) { queued = fn; }
s16 Entity::CurrentFrame() { return frame; }
u32 Entity::SpriteId() { return spriteId; }
u16 Placed::GoesWithHead() { return *(u16 *)&goesWithHead; }
u16 Placed::Rotation() { return *(u16 *)&rotation; }
void Placed::SetRotation(u16 v) { rotation = v; }
s32 Placed::GetScaleY() { return scaleY; }
s32 Placed::GetScaleX() { return scaleX; }
void Placed::SetScaleY(s32 v) { PlainScaleY() = v; }
void Placed::SetScaleX(s32 v) { PlainScaleX() = v; }
void Placed::SetScaleOnly(s32 v) { scaleX = v; PlainScaleY() = v; }
s32 Placed::GetBaseScaleY() { return baseScaleY; }
s32 Placed::GetBaseScaleX() { return baseScaleX; }
void Placed::SetBaseScaleY(s32 v) { baseScaleY = v; }
void Placed::SetBaseScaleX(s32 v) { baseScaleX = v; }
void Placed::SetBaseScale(s32 v) { SetSize(v); }
u8 Placed::FlipY() { return flipY; }
u8 Placed::FlipX() { return flipX; }
extern "C" s32 StubReturnZero(void) { return 0; }
void Placed::MoveTo(s16 x, s16 y) { this->x = x; this->y = y; }
void Placed::SetY(s16 y) { this->y = y; }
void Placed::SetX(s16 x) { this->x = x; }

void Placed::UnscaleRect(Rect *r) {
    r->l = (r->l << 16) / scaleX;
    r->r = (r->r << 16) / scaleX;
    r->t = (r->t << 16) / scaleY;
    r->b = (r->b << 16) / scaleY;
}
s32 Placed::UnscaleY(s32 v) { return (v << 16) / scaleY; }
s32 Placed::UnscaleX(s32 v) { return (v << 16) / scaleX; }
extern "C" Rect *CopyEntityRenderBounds(Rect *r, Entity *e) { *r = e->box; return r; }

s16 Placed::GetWorldY() { return WorldY(); }
s16 Placed::GetWorldX() { return WorldX(); }
s16 Placed::GetY() { return y; }
s16 Placed::GetX() { return x; }
SpriteContext *Placed::Context() { return ctx; }
void Placed::SetYformTo(CoordFn fn) { yform = fn; }
s16 Placed::TransformY(s16 y) { if (yform) return (this->*yform)(y); return y; }
void Placed::SetXformTo(CoordFn fn) { xform = fn; }
s16 Placed::TransformX(s16 x) { if (xform) return (this->*xform)(x); return x; }
void Placed::SetRenderTo(TickFn fn) { render = fn; }
void Placed::CallRender() { Render(); }
extern "C" u16 GetEntityMoveMarkerYOffset(Entity *e) { return *(u16 *)&e->yform; }
extern "C" void NopStub_800207d4(void) { }
extern "C" void NopStub_800207dc(void) { }

#include "plain.hh"
