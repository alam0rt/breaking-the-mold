/* The animation half of Entity: bounds, frame stepping and rendering. */
#include "game.hh"
#include "events.hh"
struct ScreenSize { s16 w, h; };
#define SCREEN ((ScreenSize *)g_pBlbHeapBase)
struct Frame { s32 event; u16 duration; Rect box; s16 dx, dy; Rect hit; u8 p1A[2]; u32 flags; u8 p20[4];
    s16 Stride() { return (u16)(box.r + 3) & 0xFFFC; } };
extern "C" {
s32 FindOrderingTableSlotById(FrameRef *r, u32 id);
u16 GetSpriteFrameCount(FrameRef *r);
Frame *GetSpriteFrameDataByIndex(FrameRef *r, u16 i);
s16 FindFrameIndexByValue(Entity *e, s32 v);
void AdvanceAnimationFrame(Entity *e);
void ApplyPendingSpriteState(Entity *e);
void UpdateSpriteFrameData(Entity *e);
void TickEntityAnimation(Entity *e);
void CalculateEntityScreenBounds(Placed *e);

u8 IsEntityOffScreen(Placed *e) {
    Rect r;
    e->GetDrawBox(&r);
    s16 cx = e->ScrollX();
    s16 cy = e->ScrollY();
    return e->ToWorldX(r.r) - cx < -0x10 || e->ToWorldX(r.l) - cx > SCREEN->w + 0x10 ||
           e->ToWorldY(r.b) - cy < -0x10 || e->ToWorldY(r.t) - cy > SCREEN->h + 0x10;
}

void CalculateEntityScreenBounds(Placed *e) {
    if (!e->boundsValid) {
        if (e->flipX) {
            e->screen.l = e->ToWorldX(e->x - e->bx0 - e->bx1 + 1);
            e->screen.r = e->ToWorldX(e->x - e->bx0);
        } else {
            e->screen.l = e->ToWorldX(e->x + e->bx0);
            e->screen.r = e->ToWorldX(e->bx1 + (e->x + e->bx0) - 1);
        }
        if (e->flipY) {
            e->screen.t = e->ToWorldY(e->y - e->by0 - e->by1 + 1);
            e->screen.b = e->ToWorldY(e->y - e->by0);
        } else {
            e->screen.t = e->ToWorldY(e->y + e->by0);
            e->screen.b = e->ToWorldY(e->by1 + (e->y + e->by0) - 1);
        }
        e->boundsValid = 1;
    }
}

void ApplyPendingSpriteState(Entity *e) {
    if (e->animFlags & 4) {
        e->spriteId = e->newSprite;
        if (!e->sharedPixels) {
            e->sprite.Load(e->spriteId);
            e->frameCount = e->sprite.count;
        } else {
            FindOrderingTableSlotById(&e->frames, e->spriteId);
            e->frameCount = GetSpriteFrameCount(&e->frames);
        }
        e->pF8 = 1;
    }
    if (e->animFlags & 8) {
        if (e->animFlags & 0x200) e->frame = FindFrameIndexByValue(e, e->newFrame);
        else if ((s16)e->newFrame == -1) e->frame = e->frameCount - 1;
        else e->frame = e->newFrame;
    }
    if (e->animFlags & 0x10) {
        if (e->animFlags & 0x400) e->loopFrame = FindFrameIndexByValue(e, e->newLoop);
        else if ((s16)e->newLoop == -1) e->loopFrame = e->frameCount - 1;
        else e->loopFrame = e->newLoop;
    }
    if (e->animFlags & 0x20) {
        if (e->animFlags & 0x800) e->lastFrame = FindFrameIndexByValue(e, e->newLast);
        else if ((s16)e->newLast == -1) e->lastFrame = e->frameCount - 1;
        else e->lastFrame = e->newLast;
    }
    if (e->animFlags & 0x40) e->pF0 = e->newF0;
    if (e->animFlags & 0x80) e->pF1 = e->newF1;
    if (e->animFlags & 0x100) e->pF2 = e->newF2;
    e->animFlags = 0;
}

void TickEntityAnimation(Entity *e) {
    u8 changed = 0;
    if (e->pF2 && (e->animFrame == 0 || --e->animFrame == 0)) {
        if (e->frame == e->lastFrame) {
            if (!(e->animFlags & 3)) e->Send(EV_ANIM_END, 0, e);
            if ((e->animFlags & 3) == 3) {
                changed = (e->animFlags >> 3) & 1;
                ApplyPendingSpriteState(e);
            }
        }
        if ((e->animFlags & 3) == 2) {
            changed = (e->animFlags >> 3) & 1;
            ApplyPendingSpriteState(e);
        }
    }
    if ((e->animFlags & 3) == 1) {
        changed = (e->animFlags >> 3) & 1;
        ApplyPendingSpriteState(e);
    }
    u8 ended = 0;
    if (e->frame == e->lastFrame) ended = e->pF1 == 0;
    if (e->pF2 && !changed && !e->animFrame) AdvanceAnimationFrame(e);
    if (changed || (!e->animFrame && e->pF2 && !ended)) {
        UpdateSpriteFrameData(e);
        if ((e->animFlags & 3) == 1) {
            changed = (e->animFlags >> 3) & 1;
            ApplyPendingSpriteState(e);
            if (changed) UpdateSpriteFrameData(e);
        }
    }
}

void UpdateSpriteFrameData(Entity *e) {
    Frame *f;
    if (!e->sharedPixels) f = (Frame *)e->sprite.header + (u16)e->frame;
    else f = GetSpriteFrameDataByIndex(&e->frames, e->frame);
    e->animFrame = f->duration;
    if (e->pFE) e->animFrame *= 2;
    e->box = f->box;
    e->stepDX = f->dx;
    s32 sx = ((*(s16 *)&e->stepDX) << 16) / e->animFrame;
    e->stepDY = f->dy;
    s32 sy = ((*(s16 *)&e->stepDY) << 16) / e->animFrame;
    e->stepX = sx;
    e->stepY = sy;
    *(Rect *)&e->bx0 = f->hit;
    if (e->ctx) {
        e->ctx->height = e->box.b;
        e->ctx->width = (e->box.r + 3) & 0xFFFC;
    }
    e->p76 = 1;
    if (f->event) {
        if (f->flags & 1) PlayEntityPositionSound(e, f->event);
        e->Send(EV_ANIM_CUE, f->event, e);
    }
}

u8 DecodeRLESpriteChecked(SpriteRef *s, void *state, u16 rows);
void RenderSprite(SpriteRef *s, u16 frame, u8 *dst, s16 stride, s32 flipX, s32 flipY);
void GetFrameMetadata(SpriteRef *s, void *state, u16 frame, u8 *dst, s32 stride, s32 flipX, s32 flipY);
void SetupSpriteFromFrame(FrameRef *f, SpriteContext *ctx, u16 frame);
void memset_entrypoint(void *p, s32 size, s32 v);
}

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
        if (!p76) return;
        if (!drawAlways && IsEntityOffScreen(this)) return;
        SetupSpriteFromFrame(&frames, ctx, frame);
        if (pF6) { u8 b = ((u8 *)frames.data)[0x14]; ctx->seeThrough = b; }
        p76 = 0;
        pF8 = 0;
        return;
    }
    if (!pixels) return;
    if (!drawAlways && IsEntityOffScreen(this)) return;
    if (p76) {
        if (aheadSprite == spriteId && aheadFrame == frame && aheadFlipX == flipX && aheadFlipY == flipY) {
            if (decoding) {
                if (!cleared) {
                    Frame *f = (Frame *)sprite.header + (u16)aheadFrame;
                    memset_entrypoint(pixels, (f->Stride() * f->box.b) & 0xFFFC, 0);
                    cleared = 1;
                }
                DecodeRLESpriteChecked(&sprite, anim, 0xFFFF);
                decoding = 0;
                if (pF6) { u8 b = sprite.blend; ctx->seeThrough = b; }
            }
        } else {
            s16 w = (u16)(box.r + 3) & 0xFFFC;
            s16 off = flipX ? w - box.r : 0;
            memset_entrypoint(pixels, (w * box.b) & 0xFFFC, 0);
            RenderSprite(&sprite, frame, (u8 *)pixels + off, w, flipX, flipY);
            if (pF6) { u8 b = sprite.blend; ctx->seeThrough = b; }
        }
        aheadSprite = spriteId;
        aheadFrame = frame + 1;
        if (aheadFrame >= sprite.count) aheadFrame = 0;
        Frame *n = (Frame *)sprite.header + (u16)aheadFrame;
        if (animFrame) aheadStep = n->box.b / animFrame;
        else aheadStep = n->box.b;
        if (aheadStep < 5) aheadStep = 5;
        cleared = 0;
        aheadFlipX = flipX;
        aheadFlipY = flipY;
        s16 w = (u16)(n->box.r + 3) & 0xFFFC;
        s16 off = flipX ? w - n->box.r : 0;
        GetFrameMetadata(&sprite, anim, aheadFrame, (u8 *)pixels + off, w, aheadFlipX, aheadFlipY);
        decoding = 1;
    } else if (decoding) {
        if (!cleared) {
            Frame *f = (Frame *)sprite.header + (u16)aheadFrame;
            memset_entrypoint(pixels, (f->Stride() * f->box.b) & 0xFFFC, 0);
            cleared = 1;
        }
        decoding = DecodeRLESpriteChecked(&sprite, anim, aheadStep) == 0;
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
