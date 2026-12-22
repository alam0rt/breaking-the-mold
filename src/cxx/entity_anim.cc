/* The animation half of Entity: bounds, frame stepping and rendering. */
#include "game.hh"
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
            if (!(e->animFlags & 3)) e->Send(2, 0, e);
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
        e->ctx->d06 = e->box.b;
        e->ctx->d04 = (e->box.r + 3) & 0xFFFC;
    }
    e->p76 = 1;
    if (f->event) {
        if (f->flags & 1) PlayEntityPositionSound(e, f->event);
        e->Send(1, f->event, e);
    }
}

u8 DecodeRLESpriteChecked(SpriteRef *s, void *state, u16 rows);
void RenderSprite(SpriteRef *s, u16 frame, u8 *dst, s16 stride, s32 flipX, s32 flipY);
void GetFrameMetadata(SpriteRef *s, void *state, u16 frame, u8 *dst, s32 stride, s32 flipX, s32 flipY);
void SetupSpriteFromFrame(FrameRef *f, SpriteContext *ctx, u16 frame);
void memset_entrypoint(void *p, s32 size, s32 v);

/* Places the sprite on screen and keeps its pixels up to date. After showing
 * a frame it starts decoding the next one, a few rows per call. */
void UpdateEntityRender(Entity *e) {
    s16 cx = e->ScrollX();
    s16 cy = e->ScrollY();
    if (!e->ctx) return;
    if (e->baseScaleX == 0x10000) {
        if (e->flipX) e->ctx->d00 = e->WorldX() - cx - ((u16)(e->box.r + 3) & 0xFFFC) - e->box.l + 1;
        else e->ctx->d00 = e->box.l + (e->WorldX() - cx);
    } else {
        if (e->flipX) e->ctx->d00 = e->WorldX() - cx - ((((e->box.r + 3) & ~3) * e->baseScaleX) >> 16) - ((e->box.l * e->baseScaleX) >> 16) + 1;
        else e->ctx->d00 = e->WorldX() - cx + ((e->box.l * e->baseScaleX) >> 16);
    }
    if (e->baseScaleY == 0x10000) {
        if (e->flipY) e->ctx->d02 = e->WorldY() - cy - e->box.b - e->box.t + 1;
        else e->ctx->d02 = e->box.t + (e->WorldY() - cy);
    } else {
        if (e->flipY) e->ctx->d02 = e->WorldY() - cy - ((e->box.b * e->baseScaleY) >> 16) - ((e->box.t * e->baseScaleY) >> 16) + 1;
        else e->ctx->d02 = e->WorldY() - cy + ((e->box.t * e->baseScaleY) >> 16);
    }
    e->ctx->sx = e->baseScaleX;
    e->ctx->sy = e->baseScaleY;
    e->ctx->p28 = e->rotation;
    if (*(u16 *)&e->rotation) {
        s16 px = e->WorldX() - cx;
        s16 wy = e->WorldY();
        s16 py = wy - cy;
        SpriteContext *c = e->ctx;
        c->p2A = px;
        c->p2C = py;
    }
    if (e->sharedPixels) {
        if (!e->p76) return;
        if (!e->drawAlways && IsEntityOffScreen(e)) return;
        SetupSpriteFromFrame(&e->frames, e->ctx, e->frame);
        if (e->pF6) { u8 b = ((u8 *)e->frames.data)[0x14]; e->ctx->f37 = b; }
        e->p76 = 0;
        e->pF8 = 0;
        return;
    }
    if (!e->pixels) return;
    if (!e->drawAlways && IsEntityOffScreen(e)) return;
    if (e->p76) {
        if (e->aheadSprite == e->spriteId && e->aheadFrame == e->frame && e->aheadFlipX == e->flipX && e->aheadFlipY == e->flipY) {
            if (e->decoding) {
                if (!e->cleared) {
                    Frame *f = (Frame *)e->sprite.header + (u16)e->aheadFrame;
                    memset_entrypoint(e->pixels, (f->Stride() * f->box.b) & 0xFFFC, 0);
                    e->cleared = 1;
                }
                DecodeRLESpriteChecked(&e->sprite, e->anim, 0xFFFF);
                e->decoding = 0;
                if (e->pF6) { u8 b = e->sprite.blend; e->ctx->f37 = b; }
            }
        } else {
            s16 w = (u16)(e->box.r + 3) & 0xFFFC;
            s16 off = e->flipX ? w - e->box.r : 0;
            memset_entrypoint(e->pixels, (w * e->box.b) & 0xFFFC, 0);
            RenderSprite(&e->sprite, e->frame, (u8 *)e->pixels + off, w, e->flipX, e->flipY);
            if (e->pF6) { u8 b = e->sprite.blend; e->ctx->f37 = b; }
        }
        e->aheadSprite = e->spriteId;
        e->aheadFrame = e->frame + 1;
        if (e->aheadFrame >= e->sprite.count) e->aheadFrame = 0;
        Frame *n = (Frame *)e->sprite.header + (u16)e->aheadFrame;
        if (e->animFrame) e->aheadStep = n->box.b / e->animFrame;
        else e->aheadStep = n->box.b;
        if (e->aheadStep < 5) e->aheadStep = 5;
        e->cleared = 0;
        e->aheadFlipX = e->flipX;
        e->aheadFlipY = e->flipY;
        s16 w = (u16)(n->box.r + 3) & 0xFFFC;
        s16 off = e->flipX ? w - n->box.r : 0;
        GetFrameMetadata(&e->sprite, e->anim, e->aheadFrame, (u8 *)e->pixels + off, w, e->aheadFlipX, e->aheadFlipY);
        e->decoding = 1;
    } else if (e->decoding) {
        if (!e->cleared) {
            Frame *f = (Frame *)e->sprite.header + (u16)e->aheadFrame;
            memset_entrypoint(e->pixels, (f->Stride() * f->box.b) & 0xFFFC, 0);
            e->cleared = 1;
        }
        e->decoding = DecodeRLESpriteChecked(&e->sprite, e->anim, e->aheadStep) == 0;
    }
}

/* Places a sprite that has no animation of its own. */
void UpdateParallaxLayerPosition(Placed *e) {
    if (!e->ctx) return;
    s16 cx = e->ScrollX();
    s16 cy = e->ScrollY();
    if (e->baseScaleX == 0x10000) {
        if (e->flipX) e->ctx->d00 = e->WorldX() - cx - e->box.r - e->box.l + 1;
        else e->ctx->d00 = e->box.l + (e->WorldX() - cx);
    } else {
        if (e->flipX) e->ctx->d00 = e->WorldX() - cx - ((e->box.r * e->baseScaleX) >> 16) - ((e->box.l * e->baseScaleX) >> 16) + 1;
        else e->ctx->d00 = e->WorldX() - cx + ((e->box.l * e->baseScaleX) >> 16);
    }
    if (e->baseScaleY == 0x10000) {
        if (e->flipY) e->ctx->d02 = e->WorldY() - cy - e->box.b - e->box.t + 1;
        else e->ctx->d02 = e->box.t + (e->WorldY() - cy);
    } else {
        if (e->flipY) e->ctx->d02 = e->WorldY() - cy - ((e->box.b * e->baseScaleY) >> 16) - ((e->box.t * e->baseScaleY) >> 16) + 1;
        else e->ctx->d02 = e->WorldY() - cy + ((e->box.t * e->baseScaleY) >> 16);
    }
    e->ctx->sx = e->baseScaleX;
    e->ctx->sy = e->baseScaleY;
    e->ctx->p28 = e->rotation;
    if (*(u16 *)&e->rotation) {
        s16 px = e->WorldX() - cx;
        s16 wy = e->WorldY();
        s16 py = wy - cy;
        SpriteContext *c = e->ctx;
        c->p2A = px;
        c->p2C = py;
    }
}
}
