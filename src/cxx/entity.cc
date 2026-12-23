/*
 * What everything in a level is built on: EntityBase, Placed (it has a place, a
 * scale and a box) and Entity (it plays the pictures of a sprite). Also here:
 * the palettes that change, the layers of tiles and the ScreenSprite.
 */
#include "asset_names.hh"
#include "events.hh"
#include "layers.hh"
#include "screen.hh"
#include "sprite_slots.hh"
#include "world.hh"

extern "C" {
u16 GetClut(s32 x, s32 y);
void LoadImage(void *rect, void *pixels);
u16 LoadClut(void *colours, s32 x, s32 y);
void memset_entrypoint(void *p, s32 size, s32 v);
void memmove(void *d, void *s, s32 n);
}

struct Pal16 { u16 c[16]; };
struct Pal256 { u16 c[256]; };
extern "C" {
void SetVoicePanning(s32 voice, s32 pan);
/* game.hh declares these for their callers, with wider arguments. */
}
#define CORNER_LO(e) (*(Point *)&(e)->screen.l)
#define CORNER_HI(e) (*(Point *)&(e)->screen.r)

/* Entity::animFlags: what is waiting to change, and when it may. */
enum {
    WHEN_SET = 3, AT_LAST_FRAME = 4,
    NEW_FRAME = 8, NEW_LOOP = 0x10, NEW_LAST = 0x20, NEW_DIR = 0x40, NEW_LOOPS = 0x80, NEW_ACTIVE = 0x100,
    FRAME_BY_EVENT = 0x200, LOOP_BY_EVENT = 0x400, LAST_BY_EVENT = 0x800
};
#define SOON(e) if (!((e)->animFlags & WHEN_SET)) (e)->animFlags |= 1

#define COUNT(e) (*(s16 *)&(e)->frameCount)

EntityBase::EntityBase(s16 z) {
    tick = 0;
    event = 0;
    allocSize = z;
    active = 1;
    mask = 0;
}

AnimatedPalette::AnimatedPalette(u8 d) : EntityBase(0) {
    depth = d;
    g_pBlbHeapBase->TakePalette(&clut, depth);
    clutId = GetClut(clut.x, clut.y);
    colours = 0;
    first = 0;
    last = 0xFF;
    backwards = 0;
    period = 1;
    timer = 0;
    shown = 0;
    tints = 0;
    steps = 0;
    step = 0;
    lastStep = 0;
    active = 0;
}

AnimatedPalette::~AnimatedPalette() {
    g_pBlbHeapBase->FreePalette(&clut);
    if (colours) FreeFromHeap(g_pBlbHeapBase, colours, 0, 0);
    if (shown) FreeFromHeap(g_pBlbHeapBase, shown, 0, 0);
}

void AnimatedPalette::Cycle() {
    if (--timer == 0) {
        if (colours) {
            if (!backwards) {
                u16 c = colours[first];
                memmove(&colours[first], &colours[first + 1], (last - first) * 2);
                colours[last] = c;
            } else {
                u16 c = colours[last];
                memmove(&colours[first + 1], &colours[first], (last - first) * 2);
                colours[first] = c;
            }
            Upload(colours);
        }
        timer = period;
    }
}

void AnimatedPalette::Tint() {
    if (--timer == 0) {
        lastStep = step;
        if (++step >= steps) step = 0;
        timer = period;
    }
    s32 p = period;
    s8 dr = tints[lastStep].r + (s16)(tints[step].r - tints[lastStep].r) * (p - timer + 1) / (u8)p;
    s8 dg = tints[lastStep].g + (s16)(tints[step].g - tints[lastStep].g) * (p - timer + 1) / (u8)p;
    s8 db = tints[lastStep].b + (s16)(tints[step].b - tints[lastStep].b) * (p - timer + 1) / (u8)p;
    for (u8 i = first; i < last; i++) {
        u16 c = colours[i];
        s16 r = c & 0x1F;
        s16 cg = (c >> 5) & 0x1F;
        s16 cb = (c >> 10) & 0x1F;
        r += dr;
        if (r > 31) r = 31;
        if (r < 0) r = 0;
        s16 g = cg + dg;
        if (g > 31) g = 31;
        if (g < 0) g = 0;
        s16 bl = cb + db;
        if (bl > 31) bl = 31;
        if (bl < 0) bl = 0;
        shown[i] = r | (c & 0x8000 | bl << 10 | g << 5);
    }
    Upload(shown);
}

void AnimatedPalette::Upload(u16 *c) {
    if (depth == 0) {
        VramRect r;
        r.x = clut.x;
        r.y = clut.y;
        r.w = 16;
        r.h = 1;
        LoadImage(&r, c);
    } else if (depth == 1) {
        LoadClut(c, clut.x, clut.y);
    }
}

void AnimatedPalette::SetColours(void *src) {
    if (depth == 0) {
        if (!colours) colours = (u16 *)AllocateFromHeap(g_pBlbHeapBase, 2, 16, 0);
        *(Pal16 *)colours = *(Pal16 *)src;
    } else if (depth == 1) {
        if (!colours) colours = (u16 *)AllocateFromHeap(g_pBlbHeapBase, 2, 256, 0);
        *(Pal256 *)colours = *(Pal256 *)src;
    }
}

void AnimatedPalette::StartCycle(u8 speed, u8 from, u8 to, u8 back) {
    if (colours) {
        first = from;
        last = to;
        backwards = back;
        period = speed;
        timer = speed;
        SetTick((TickFn)&AnimatedPalette::Cycle);
    }
}

void AnimatedPalette::StartTint(Tone *t, u16 n, u8 speed, u8 from, u8 to) {
    if (colours) {
        tints = t;
        steps = n;
        step = 0;
        lastStep = 0;
        first = from;
        last = to;
        period = speed;
        timer = speed;
        SetTick((TickFn)&AnimatedPalette::Tint);
        if (!shown) shown = (u16 *)AllocateFromHeap(g_pBlbHeapBase, 2, 256, 0);
        *(Pal256 *)shown = *(Pal256 *)colours;
    }
}

Placed::Placed(s16 z) : EntityBase(z) {
    SetEvent((EventFn)&Placed::Ignore);
    render = 0;
    xform = 0;
    yform = 0;
    x = 0;
    y = 0;
    ctx = 0;
    flipX = 0;
    flipY = 0;
    box.l = 0; box.t = 0; box.r = 0; box.b = 0;
    bx0 = 0; by0 = 0; bx1 = 0; by1 = 0;
    screen.l = 0; screen.t = 0; screen.r = 0; screen.b = 0;
    boundsValid = 0;
    goesWithHead = 0;
    baseScaleX = 0x10000;
    baseScaleY = 0x10000;
    scaleX = 0x10000;
    scaleY = 0x10000;
    rotation = 0;
    parallax = 0x10000;
    parallaxY = 0x10000;
    xf = 0;
    yf = 0;
    changed = 0;
}

Placed::~Placed() { delete ctx; }

/* One read each: the scales are volatile. */
s16 Placed::ScaleX(s16 v) {
    s32 s = scaleX;
    if (s == 0x10000) return v;
    return v * s >> 16;
}
s16 Placed::ScaleY(s16 v) {
    s32 s = scaleY;
    if (s == 0x10000) return v;
    return v * s >> 16;
}
s16 Placed::FixedX(s16 v) { return v + g_pWorld->camX; }
s16 Placed::FixedY(s16 v) { return v + g_pWorld->camY; }
s16 Placed::ParallaxX(s16 v) {
    s32 s = scaleX;
    if (s == 0x10000) return v + g_pWorld->camX;
    return (v * s >> 16) + g_pWorld->camX;
}
s16 Placed::ParallaxY(s16 v) {
    s32 s = scaleY;
    if (s == 0x10000) return v + g_pWorld->camY;
    return (v * s >> 16) + g_pWorld->camY;
}

void Placed::MakeContext(s16 w, s16 h, s16 z, u8 f) { ctx = new SpriteContext(w, (u16)(h + 3) & 0xFFFC, z, f); }

void Placed::GetScreenBox(Rect *r) {
    UpdateScreenBox();
    *r = screen;
}

void Placed::UpdateScreenBox() {
    if (!boundsValid) {
        if (flipX) {
            screen.l = TransformX(x - bx0 - bx1 + 1);
            screen.r = TransformX(x - bx0);
        } else {
            screen.l = TransformX(x + bx0);
            screen.r = TransformX(bx1 + (x + bx0) - 1);
        }
        if (flipY) {
            screen.t = TransformY(y - by0 - by1 + 1);
            screen.b = TransformY(y - by0);
        } else {
            screen.t = TransformY(y + by0);
            screen.b = TransformY(by1 + (y + by0) - 1);
        }
        boundsValid = 1;
    }
}
void Placed::GetDrawnBox(Rect *r) {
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

/* 0 right, 1 left, 2 turn round. */
void Placed::SetFlipX(u8 to) {
    if (to == 2) to = flipX == 0;
    flipX = to;
    changed = 1;
}
void Placed::SetFlipY(u8 to) {
    if (to == 2) to = flipY == 0;
    flipY = to;
    changed = 1;
}

/* Places a sprite that has no animation of its own. */
void Placed::Place() {
    if (!ctx) return;
    s16 cx = ScrollX(this);
    s16 cy = ScrollY(this);
    if (baseScaleX == 0x10000) {
        if (flipX) ctx->drawX = WorldX() - cx - box.r - box.l + 1;
        else ctx->drawX = box.l + (WorldX() - cx);
    } else {
        if (flipX) ctx->drawX = WorldX() - cx - ((box.r * baseScaleX) >> 16) - ((box.l * baseScaleX) >> 16) + 1;
        else ctx->drawX = WorldX() - cx + ((box.l * baseScaleX) >> 16);
    }
    if (baseScaleY == 0x10000) {
        if (flipY) ctx->drawY = WorldY() - cy - box.b - box.t + 1;
        else ctx->drawY = box.t + (WorldY() - cy);
    } else {
        if (flipY) ctx->drawY = WorldY() - cy - ((box.b * baseScaleY) >> 16) - ((box.t * baseScaleY) >> 16) + 1;
        else ctx->drawY = WorldY() - cy + ((box.t * baseScaleY) >> 16);
    }
    ctx->sx = baseScaleX;
    ctx->sy = baseScaleY;
    ctx->angle = rotation;
    if (*(u16 *)&rotation) {
        s16 px = WorldX() - cx;
        s16 wy = WorldY();
        s16 py = wy - cy;
        SpriteContext *c = ctx;
        c->pivotX = px;
        c->pivotY = py;
    }
}
void Placed::Flush() { if (changed) changed = 0; }

u8 Placed::Contains(s16 x, s16 y) {
    UpdateScreenBox();
    if (x < screen.l) goto out;
    if (screen.r < x) goto out;
    if (y < screen.t) goto out;
    if (screen.b < y) goto out;
    return 1;
out:
    return 0;
}
u8 Placed::Overlaps(Point lo, Point hi) {
    UpdateScreenBox();
    if (screen.l > hi.x) return 0;
    if (screen.r < lo.x) return 0;
    if (screen.t > hi.y) return 0;
    if (screen.b < lo.y) return 0;
    return 1;
}
s32 Entity::HitBox(u16 mask, u16 ev, s32 arg) {
    UpdateScreenBox();
    return g_pWorld->SendInBox(CORNER_LO(this), CORNER_HI(this), mask, ev, arg, this);
}
void Entity::HitAllInBox(u16 mask, u16 ev, s32 arg) {
    UpdateScreenBox();
    g_pWorld->SendToAllInBox(CORNER_LO(this), CORNER_HI(this), mask, ev, arg, this);
}

s32 Entity::HitAtPoint(u16 mask, u16 ev, s32 arg) {
    return g_pWorld->SendAt(WorldX(), WorldY(), mask, ev, arg, this);
}

void Entity::HitAllAtPoint(u16 mask, u16 ev, s32 arg) {
    g_pWorld->SendToAllAt(WorldX(), WorldY(), mask, ev, arg, this);
}
u8 Entity::Touches(u16 mask) {
    UpdateScreenBox();
    return g_pWorld->AnyInBox(CORNER_LO(this), CORNER_HI(this), mask);
}

u8 Placed::IsOffScreen() {
    Rect r;
    GetDrawnBox(&r);
    s16 cx = ScrollX(this);
    s16 cy = ScrollY(this);
    return TransformX(r.r) - cx < -0x10 || TransformX(r.l) - cx > SCREEN->w + 0x10 ||
           TransformY(r.b) - cy < -0x10 || TransformY(r.t) - cy > SCREEN->h + 0x10;
}

/* Off the left, right and bottom of the screen, by more than 16 pixels. */
u8 Placed::IsOffLeft() {
    Rect r;
    GetDrawnBox(&r);
    s16 cam = ScrollX(this);
    return TransformX(r.r) - cam < -0x10;
}
u8 Placed::IsOffRight() {
    Rect r;
    GetDrawnBox(&r);
    s16 cam = ScrollX(this);
    return TransformX(r.l) - cam > SCREEN->w + 0x10;
}
u8 Placed::IsOffY() {
    Rect r;
    GetDrawnBox(&r);
    s16 cam = ScrollY(this);
    return TransformY(r.t) - cam > SCREEN->h + 0x10;
}

void Entity::UseWorldScale() {
    s32 s = g_pWorld->worldScale;
    if (s == 0x10000) {
        SetXform(0);
        SetYform(0);
    } else {
        SetXform(&Entity::ScaleX);
        SetYform(&Entity::ScaleY);
        Rescale(this, s);
    }
}

/* Heard from where the entity is on the screen. */
s32 Placed::Play(u32 id) {
    s16 cam = ScrollX(this);
    return PlaySoundEffect(id, WorldX() - cam, 0);
}
void Placed::PanVoice(s32 voice) {
    if (voice < 0) return;
    s16 cam = ScrollX(this);
    SetVoicePanning(voice, WorldX() - cam);
}

/* With no sprite yet. */
Entity::Entity(s16 z) : Placed(z) { ResetAnimation(); }

Entity::Entity(u32 id, s16 z, s16 px, s16 py, u8 shared) : Placed(0x44C) {
    ResetAnimation();
    sharedPixels = shared;
    SetTick((TickFn)&Entity::Update);
    if (!sharedPixels) AllocOwn(z, id);
    else AllocShared(z);
    x = px;
    y = py;
    SetSprite(id, 1);
    if (ctx) {
        ctx->SetColour(g_pWorld->tint[0], g_pWorld->tint[1], g_pWorld->tint[2]);
        ctx->shaded = 1;
    }
}

Entity::Entity(u32 *ids, s16 z, s16 px, s16 py) : Placed(0x44C) {
    ResetAnimation();
    SetTick((TickFn)&Entity::Update);
    AllocForAll(z, ids);
    x = px;
    y = py;
    SetSprite(*ids, 1);
    if (ctx) {
        ctx->SetColour(g_pWorld->tint[0], g_pWorld->tint[1], g_pWorld->tint[2]);
        ctx->shaded = 1;
    }
}

void Entity::ResetAnimation() {
    halfRate = 1;
    drawAlways = 0;
    useBlend = 1;
    sharedPixels = 0;
    paletteChanged = 0;
    xf = 0;
    yf = 0;
    spriteId = 0;
    frame = 0;
    loopFrame = 0;
    lastFrame = 0;
    backwards = 0;
    loops = 1;
    animating = 1;
    animFrame = 0;
    stepX = 0;
    stepY = 0;
    stepDX = 0;
    stepDY = 0;
    animFlags = 0;
    sequence = 0;
    queued = 0;
    state = 0;
    onExit = 0;
    pixels = 0;
    pixelBytes = 0;
    unpacker = (Unpacker *)AllocateFromHeap(g_pBlbHeapBase, sizeof(Unpacker), 1, 0);
    aheadSprite = 0;
    aheadFrame = 0;
    decoding = 0;
    aheadStep = 0;
    aheadFlipX = 0;
    aheadFlipY = 0;
    cleared = 0;
}
Entity::~Entity() {
    if (pixels) FreeFromHeap(g_pBlbHeapBase, pixels, 0, 0);
    FreeFromHeap(g_pBlbHeapBase, unpacker, 4, 0);
}

void Entity::AllocPixels() {
    pixelBytes = ctx->width * ctx->height;
    pixels = AllocateFromHeap(g_pBlbHeapBase, 1, pixelBytes, 0);
}

void Entity::Update() {
    StepAnimation();
    Render();
    u16 flags = animFlags;
    boundsValid = 0;
    if ((flags & 3) == 1) {
        u8 refresh = (flags >> 3) & 1;
        ApplyChanges();
        if (refresh) LoadFrame();
    }
}
void Entity::MoveByFrame() {
    if (flipX) x -= stepDX; else x += stepDX;
    if (flipY) y -= stepDY; else y += stepDY;
    *(s16 *)&stepDX = 0;
    *(s16 *)&stepDY = 0;
}
void Entity::MakeContextAndPixels(s16 w, s16 h, s16 z, u8 f) {
    ctx = new SpriteContext(w, (u16)(h + 3) & 0xFFFC, z, f);
    pixelBytes = ctx->width * ctx->height;
    pixels = AllocateFromHeap(g_pBlbHeapBase, 1, pixelBytes, 0);
}

void Entity::AllocOwn(s16 z, u32 id) {
    sprite.Load(id);
    s16 w = (u16)(sprite.Size().x + 3) & 0xFFFC;
    s16 h = sprite.Size().y;
    ctx = new SpriteContext(z, w, h, 1);
    pixelBytes = ctx->width * ctx->height;
    pixels = AllocateFromHeap(g_pBlbHeapBase, 1, pixelBytes, 0);
}

/* Sized for the largest of several sprites; the list ends with 0. */
void Entity::AllocForAll(s16 z, u32 *ids) {
    sprite.Load(*ids);
    s16 w = 0;
    s16 h = 0;
    while (*ids) {
        SpriteRef r(*ids);
        if (r.Size().x > w) w = r.Size().x;
        if (r.Size().y > h) h = r.Size().y;
        ids++;
    }
    s16 ww = (u16)(w + 3) & 0xFFFC;
    ctx = new SpriteContext(z, ww, h, 1);
    pixelBytes = ctx->width * ctx->height;
    pixels = AllocateFromHeap(g_pBlbHeapBase, 1, pixelBytes, 0);
}
void Entity::AllocShared(s16 z) { ctx = new SpriteContext(z); }

void Entity::SetSprite(u32 sprite, u16 flags) {
    animFlags = flags | 0x1FC;
    newLast = 0xFFFF;
    newSprite = sprite;
    newFrame = 0;
    newLoop = 0;
    newBackwards = 0;
    newLoops = 1;
    newAnimating = 1;
}
void Entity::SwapSprite(u32 sprite, u16 flags) {
    animFlags = flags | 4;
    newSprite = sprite;
}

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

void Entity::StepAnimation() {
    u8 changed = 0;
    if (animating && (animFrame == 0 || --animFrame == 0)) {
        if (frame == lastFrame) {
            if (!(animFlags & 3)) Send(EV_ANIM_END, 0, this);
            if ((animFlags & 3) == 3) {
                changed = (animFlags >> 3) & 1;
                ApplyChanges();
            }
        }
        if ((animFlags & 3) == 2) {
            changed = (animFlags >> 3) & 1;
            ApplyChanges();
        }
    }
    if ((animFlags & 3) == 1) {
        changed = (animFlags >> 3) & 1;
        ApplyChanges();
    }
    u8 ended = 0;
    if (frame == lastFrame) ended = loops == 0;
    if (animating && !changed && !animFrame) NextFrame();
    if (changed || (!animFrame && animating && !ended)) {
        LoadFrame();
        if ((animFlags & 3) == 1) {
            changed = (animFlags >> 3) & 1;
            ApplyChanges();
            if (changed) LoadFrame();
        }
    }
}
void Entity::NextFrame() {
    if (frame == lastFrame) {
        if (loops) frame = loopFrame;
    } else if (!backwards) {
        if (++frame >= COUNT(this)) frame = 0;
    } else {
        if (--frame < 0) frame = frameCount - 1;
    }
}

void Entity::ApplyChanges() {
    if (animFlags & 4) {
        spriteId = newSprite;
        if (!sharedPixels) {
            sprite.Load(spriteId);
            frameCount = sprite.count;
        } else {
            frames.Set(spriteId);
            frameCount = frames.Count();
        }
        paletteChanged = 1;
    }
    if (animFlags & 8) {
        if (animFlags & 0x200) frame = FindCue(newFrame);
        else if ((s16)newFrame == -1) frame = frameCount - 1;
        else frame = newFrame;
    }
    if (animFlags & 0x10) {
        if (animFlags & 0x400) loopFrame = FindCue(newLoop);
        else if ((s16)newLoop == -1) loopFrame = frameCount - 1;
        else loopFrame = newLoop;
    }
    if (animFlags & 0x20) {
        if (animFlags & 0x800) lastFrame = FindCue(newLast);
        else if ((s16)newLast == -1) lastFrame = frameCount - 1;
        else lastFrame = newLast;
    }
    if (animFlags & 0x40) backwards = newBackwards;
    if (animFlags & 0x80) loops = newLoops;
    if (animFlags & 0x100) animating = newAnimating;
    animFlags = 0;
}

void Entity::LoadFrame() {
    Frame *f;
    if (!sharedPixels) f = sprite.frames + (u16)frame;
    else f = frames.FrameAt(frame);
    animFrame = f->duration;
    if (halfRate) animFrame *= 2;
    box = f->box;
    stepDX = f->dx;
    s32 sx = ((*(s16 *)&stepDX) << 16) / animFrame;
    stepDY = f->dy;
    s32 sy = ((*(s16 *)&stepDY) << 16) / animFrame;
    stepX = sx;
    stepY = sy;
    *(Rect *)&bx0 = f->hit;
    if (ctx) {
        ctx->height = box.b;
        ctx->width = (box.r + 3) & 0xFFFC;
    }
    changed = 1;
    if (f->event) {
        if (f->flags & 1) Play(f->event);
        Send(EV_ANIM_CUE, f->event, this);
    }
}

/* Places the sprite on screen and keeps its pixels up to date. After showing
 * a frame it starts decoding the next one, a few rows per call. */
void Entity::Place() {
    s16 cx = ScrollX(this);
    s16 cy = ScrollY(this);
    if (!ctx) return;
    if (baseScaleX == 0x10000) {
        if (flipX) ctx->drawX = WorldX() - cx - ((u16)(box.r + 3) & 0xFFFC) - box.l + 1;
        else ctx->drawX = box.l + (WorldX() - cx);
    } else {
        if (flipX) ctx->drawX = WorldX() - cx - ((((box.r + 3) & ~3) * baseScaleX) >> 16) - ((box.l * baseScaleX) >> 16) + 1;
        else ctx->drawX = WorldX() - cx + ((box.l * baseScaleX) >> 16);
    }
    if (baseScaleY == 0x10000) {
        if (flipY) ctx->drawY = WorldY() - cy - box.b - box.t + 1;
        else ctx->drawY = box.t + (WorldY() - cy);
    } else {
        if (flipY) ctx->drawY = WorldY() - cy - ((box.b * baseScaleY) >> 16) - ((box.t * baseScaleY) >> 16) + 1;
        else ctx->drawY = WorldY() - cy + ((box.t * baseScaleY) >> 16);
    }
    ctx->sx = baseScaleX;
    ctx->sy = baseScaleY;
    ctx->angle = rotation;
    if (*(u16 *)&rotation) {
        s16 px = WorldX() - cx;
        s16 wy = WorldY();
        s16 py = wy - cy;
        SpriteContext *c = ctx;
        c->pivotX = px;
        c->pivotY = py;
    }
    if (sharedPixels) {
        if (!changed) return;
        if (!drawAlways && IsOffScreen()) return;
        frames.ShowOn(ctx, frame);
        if (useBlend) { u8 b = ((u8 *)frames.data)[0x14]; ctx->seeThrough = b; }
        changed = 0;
        paletteChanged = 0;
        return;
    }
    if (!pixels) return;
    if (!drawAlways && IsOffScreen()) return;
    if (changed) {
        if (aheadSprite == spriteId && aheadFrame == frame && aheadFlipX == flipX && aheadFlipY == flipY) {
            if (decoding) {
                if (!cleared) {
                    Frame *f = sprite.frames + (u16)aheadFrame;
                    memset_entrypoint(pixels, (f->Stride() * f->box.b) & 0xFFFC, 0);
                    cleared = 1;
                }
                sprite.Unpack(unpacker, 0xFFFF);
                decoding = 0;
                if (useBlend) { u8 b = sprite.blend; ctx->seeThrough = b; }
            }
        } else {
            s16 w = (u16)(box.r + 3) & 0xFFFC;
            s16 off = flipX ? w - box.r : 0;
            memset_entrypoint(pixels, (w * box.b) & 0xFFFC, 0);
            sprite.Draw(frame, (u8 *)pixels + off, w, flipX, flipY);
            if (useBlend) { u8 b = sprite.blend; ctx->seeThrough = b; }
        }
        aheadSprite = spriteId;
        aheadFrame = frame + 1;
        if (aheadFrame >= sprite.count) aheadFrame = 0;
        Frame *n = sprite.frames + (u16)aheadFrame;
        if (animFrame) aheadStep = n->box.b / animFrame;
        else aheadStep = n->box.b;
        if (aheadStep < 5) aheadStep = 5;
        cleared = 0;
        aheadFlipX = flipX;
        aheadFlipY = flipY;
        s16 w = (u16)(n->box.r + 3) & 0xFFFC;
        s16 off = flipX ? w - n->box.r : 0;
        sprite.StartUnpacking(unpacker, aheadFrame, (u8 *)pixels + off, w, aheadFlipX, aheadFlipY);
        decoding = 1;
    } else if (decoding) {
        if (!cleared) {
            Frame *f = sprite.frames + (u16)aheadFrame;
            memset_entrypoint(pixels, (f->Stride() * f->box.b) & 0xFFFC, 0);
            cleared = 1;
        }
        decoding = sprite.Unpack(unpacker, aheadStep) == 0;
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
            if (frames.FrameAt(i)->event == event) return i;
    }
    return -1;
}

void Entity::StartSequence(TickFn *states, s16 count) {
    seqPos = 0;
    seqLen = count;
    sequence = states;
    StepSequence();
}

void Entity::StepSequence() {
    if (onExit) {
        TickFn f = onExit;
        onExit = 0;
        (this->*f)();
    }
    state = sequence[seqPos];
    if (++seqPos >= seqLen) sequence = 0;
    (this->*state)();
}

void Entity::ProcessQueue() {
    if (onExit) {
        TickFn f = onExit;
        onExit = 0;
        (this->*f)();
    }
    if (queued) {
        state = queued;
        queued = 0;
        (this->*state)();
    } else if (sequence) {
        StepSequence();
    } else {
        state = 0;
    }
}

void Entity::SetState(TickFn fn) {
    state = 0;
    if (onExit) {
        TickFn f = onExit;
        onExit = 0;
        (this->*f)();
    }
    if (!state) {
        sequence = 0;
        queued = 0;
        state = fn;
        if (state) (this->*state)();
    }
}

void Entity::SetOnExit(TickFn fn) {
    if (onExit) (this->*onExit)();
    onExit = fn;
}

BigLayer::BigLayer(Color *tint, s16 z, TileInfo *tiles, u16 *map, Rect r, s16 pw, s16 ph, u8 wx, u8 wy, u8 f) : EntityBase(30000) {
    w = pw;
    h = ph;
    wrapX = wx;
    wrapY = wy;
    s16 cols = 0;
    if (wrapX) cols = w;
    s16 rows = 0;
    if (wrapY) rows = h;
    grid = new BigGrid(tint, z, tiles, map, r, cols, rows, f);
    scrollX = 0x10000;
    scrollY = 0x10000;
    SetTick((TickFn)&BigLayer::Scroll);
    driftX = 0;
    driftY = 0;
    speedX = 0;
    speedY = 0;
    fromRight = 0;
    fromBottom = 0;
}
BigLayer::~BigLayer() {
    delete (BigGrid *)grid;
}
void BigLayer::Scroll() {
    u16 pos;
    if (!fromRight) pos = (g_pWorld->camX * scrollX) >> 16;
    else pos = -((20 - w) << 4) - ((u32)(g_pWorld->camX * scrollX) >> 16);
    if (wrapX && speedX) {
        s32 span = w << 7;
        span *= 0x7FFFFFFF / span;
        driftX -= speedX;
        if (driftX > span) driftX -= span;
        if (driftX < 0) driftX += span;
        pos += driftX >> 3;
    }
    grid->drawX = -pos;
    if (!fromBottom) pos = (g_pWorld->camY * scrollY) >> 16;
    else pos = -((15 - h) << 4) - ((u32)(g_pWorld->camY * scrollY) >> 16);
    if (wrapY && speedY) {
        s32 span = h << 7;
        span *= 0x7FFFFFFF / span;
        driftY -= speedY;
        if (driftY > span) driftY -= span;
        if (driftY < 0) driftY += span;
        pos += driftY >> 3;
    }
    grid->drawY = -pos;
}
MidLayer::MidLayer(Color *tint, s16 z, TileInfo *tiles, u16 *map, Rect r, s16 pw, s16 ph, s16 n, u8 wx, u8 wy, u8 f) : EntityBase(30000) {
    grid = new MidGrid(tint, z, tiles, map, r, n, wx, wy, f);
    scrollX = 0x10000;
    scrollY = 0x10000;
    w = pw;
    h = ph;
    wrapX = wx;
    wrapY = wy;
    driftX = 0;
    driftY = 0;
    speedX = 0;
    speedY = 0;
    fromRight = 0;
    fromBottom = 0;
    SetTick((TickFn)&MidLayer::Scroll);
}
MidLayer::~MidLayer() {
    delete (MidGrid *)grid;
}
void MidLayer::Scroll() {
    u16 pos;
    if (!fromRight) pos = (g_pWorld->camX * scrollX) >> 16;
    else pos = -((20 - w) << 4) - ((u32)(g_pWorld->camX * scrollX) >> 16);
    if (wrapX && speedX) {
        pos += driftX >> 3;
        driftX -= speedX;
        s32 span = w << 7;
        if (driftX > span) driftX -= span;
        if (driftX < 0) driftX += span;
    }
    grid->drawX = -pos;
    if (!fromBottom) pos = (g_pWorld->camY * scrollY) >> 16;
    else pos = -((15 - h) << 4) - ((u32)(g_pWorld->camY * scrollY) >> 16);
    if (wrapY && speedY) {
        pos += driftY >> 3;
        driftY -= speedY;
        s32 span = h << 7;
        if (driftY > span) driftY -= span;
        if (driftY < 0) driftY += span;
    }
    grid->drawY = -pos;
}
SmallLayer::SmallLayer(Color *tint, s16 z, TileInfo *tiles, u16 *map, Rect r, s16 pw, s16 ph, s16 n, u8 wx, u8 wy, u8 f) : EntityBase(30000) {
    w = pw;
    h = ph;
    wrapX = wx;
    wrapY = wy;
    s16 cols = 0;
    if (wrapX) cols = w;
    s16 rows = 0;
    if (wrapY) rows = h;
    grid = new SmallGrid(tint, z, tiles, map, r, n, cols, rows, f);
    scrollX = 0x10000;
    scrollY = 0x10000;
    SetTick((TickFn)&SmallLayer::Scroll);
    driftX = 0;
    driftY = 0;
    speedX = 0;
    speedY = 0;
    fromRight = 0;
    fromBottom = 0;
}
SmallLayer::~SmallLayer() {
    delete (SmallGrid *)grid;
}
void SmallLayer::Scroll() {
    u16 pos;
    if (!fromRight) pos = (g_pWorld->camX * scrollX) >> 16;
    else pos = -((20 - w) << 4) - ((u32)(g_pWorld->camX * scrollX) >> 16);
    if (wrapX && speedX) {
        pos += driftX >> 3;
        driftX -= speedX;
        s32 span = w << 7;
        if (driftX > span) driftX -= span;
        if (driftX < 0) driftX += span;
    }
    grid->drawX = -pos;
    if (!fromBottom) pos = (g_pWorld->camY * scrollY) >> 16;
    else pos = -((15 - h) << 4) - ((u32)(g_pWorld->camY * scrollY) >> 16);
    if (wrapY && speedY) {
        pos += driftY >> 3;
        driftY -= speedY;
        s32 span = h << 7;
        if (driftY > span) driftY -= span;
        if (driftY < 0) driftY += span;
    }
    grid->drawY = -pos;
}

/* An animated strip placed in the level or fixed to the screen. */
ScreenSprite::ScreenSprite(StripFrame *f, s16 z, s16 px, s16 py, u8 onScreen) : EntityBase(0x44C) {
    x = px;
    fixed = onScreen;
    y = py;
    SetTick((TickFn)&ScreenSprite::Tick);
    frames = f;
    frame = 0;
    timer = frames->duration + 1;
    box = frames[frame].box;
    ctx = new ShapeList(z);
    Context()->SetShapes(frames[frame].shapes);
}

ScreenSprite::~ScreenSprite() {
    if (ctx) FreeFromHeap(g_pBlbHeapBase, ctx, 0, 0);
}

void ScreenSprite::Tick() {
    if (--timer == 0) {
        if (!frames[++frame].shapes) {
            if (event) (this->*event)(2, 0, (Entity *)this);
            frame = 0;
        }
        timer = frames[frame].duration;
        box = frames[frame].box;
    }
}

void ScreenSprite::Place() {
    if (ctx) {
        if (fixed) {
            ctx->drawX = x + box.l;
            ctx->drawY = y + box.t;
        } else {
            s32 cx = g_pWorld->camX;
            ctx->drawX = box.l + (x - cx);
            s32 cy = g_pWorld->camY;
            ctx->drawY = box.t + (y - cy);
        }
        Context()->SetShapes(frames[frame].shapes);
    }
}

HiddenActor::HiddenActor() : Entity(SPR_TILE_ANIM_001, 10000, 160, 120, 0) {
    SetTick((TickFn)&Entity::Update);
    if (ctx) ctx->visible = 0;
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
}

/* Declared u8 in game.hh; the original returns the attribute unmasked. */
u8 Entity::TileAt(s16 x, s16 y) {
    return g_pWorld->TileAt(TransformX(x), TransformY(y));
}
HiddenActor::~HiddenActor() { }
