/* The animation half of Entity: bounds, frame stepping and rendering. */
#include "game.hh"
#include "events.hh"
#include "screen.hh"
extern "C" s32 FindOrderingTableSlotById(FrameRef *r, u32 id);
extern "C" u16 GetSpriteFrameCount(FrameRef *r);
extern "C" Frame *GetSpriteFrameDataByIndex(FrameRef *r, u16 i);

u8 Placed::IsOffScreen() {
    Rect r;
    GetDrawBox(&r);
    s16 cx = ScrollX();
    s16 cy = ScrollY();
    return ToWorldX(r.r) - cx < -0x10 || ToWorldX(r.l) - cx > SCREEN->w + 0x10 ||
           ToWorldY(r.b) - cy < -0x10 || ToWorldY(r.t) - cy > SCREEN->h + 0x10;
}

void Placed::UpdateScreenBox() {
    if (!boundsValid) {
        if (flipX) {
            screen.l = ToWorldX(x - bx0 - bx1 + 1);
            screen.r = ToWorldX(x - bx0);
        } else {
            screen.l = ToWorldX(x + bx0);
            screen.r = ToWorldX(bx1 + (x + bx0) - 1);
        }
        if (flipY) {
            screen.t = ToWorldY(y - by0 - by1 + 1);
            screen.b = ToWorldY(y - by0);
        } else {
            screen.t = ToWorldY(y + by0);
            screen.b = ToWorldY(by1 + (y + by0) - 1);
        }
        boundsValid = 1;
    }
}

void Entity::ApplyChanges() {
    if (animFlags & 4) {
        spriteId = newSprite;
        if (!sharedPixels) {
            sprite.Load(spriteId);
            frameCount = sprite.count;
        } else {
            FindOrderingTableSlotById(&frames, spriteId);
            frameCount = GetSpriteFrameCount(&frames);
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

void Entity::LoadFrame() {
    Frame *f;
    if (!sharedPixels) f = sprite.frames + (u16)frame;
    else f = GetSpriteFrameDataByIndex(&frames, frame);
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

extern "C" void SetupSpriteFromFrame(FrameRef *f, SpriteContext *ctx, u16 frame);
extern "C" void memset_entrypoint(void *p, s32 size, s32 v);

/* Places the sprite on screen and keeps its pixels up to date. After showing
 * a frame it starts decoding the next one, a few rows per call. */
void Entity::Place() {
    s16 cx = ScrollX();
    s16 cy = ScrollY();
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
        SetupSpriteFromFrame(&frames, ctx, frame);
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

/* Places a sprite that has no animation of its own. */
void Placed::Place() {
    if (!ctx) return;
    s16 cx = ScrollX();
    s16 cy = ScrollY();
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
