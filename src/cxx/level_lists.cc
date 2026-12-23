/*
 * The level's lists: what ticks, what can be hit, and what is still to be made.
 *
 * @symbol __11HiddenActor     InitPlayerEntity
 * @symbol __10PathEntityP7PathDef InitAlternateEntity
 */
#include "game.hh"
#include "screen.hh"
#include "effects.hh"
struct HiddenActor : Entity { HiddenActor(); };
struct PaletteMotion { u8 flags, from, to, speed; };
struct Corner { u8 u, v; };
/* Functions of GameState that this file has inline. */
struct LevelLists : GameState {
    void ProcessRemoval() {
        if (!removing) return;
        if (!removingShape) RemoveEntityFromAllLists(this, removing);
        else {
            RemoveEntityFromUpdateQueue(this, removing);
            if (removingShape != (Drawable *)1) RemoveFromRenderList(this, removingShape);
            RemoveFromTickList(this, removing);
            delete removing;
        }
        removing = 0;
        removingShape = 0;
    }
    void AddTickHere(EntityBase *e) {
        if (!ticking) {
            TickNode *made = new TickNode;
            ticking = made;
            made->next = 0;
            made->item = e;
            return;
        }
        TickNode *n = ticking;
        TickNode *before = 0;
        u8 done = 0;
        s32 key = e->allocSize;
        while (n) {
            if (n->item->allocSize >= key) {
                TickNode *made = new TickNode;
                if (!before) ticking = made;
                else before->next = made;
                made->next = n;
                made->item = e;
                done = 1;
                break;
            } else {
                before = n;
                n = n->next;
            }
        }
        if (!done) {
            TickNode *made = new TickNode;
            before->next = made;
            made->next = 0;
            made->item = e;
        }
    }
};
extern "C" {
u8 CheckPointInBox(Entity *e, s16 x, s16 y);
void UpdateCameraPositionSmooth(GameState *gs);
void DeferredEntityRemoval(GameState *gs);
u16 GetEntityCount(LevelData *level);
SpawnDef *GetEntityDataPtr(LevelData *level);
u8 *GetTileSizeFlags(LevelData *level);
u32 GetAnimatedTileData(LevelData *level, s32 i);
PaletteMotion *GetPaletteAnimData(LevelData *level);
u8 HasTileAttributes(LevelData *level);
Point GetTileAttributeUnknown(LevelData *level);
Point GetTileAttributeDimensions(LevelData *level);
u8 *GetTileAttributeData(LevelData *level);

void SendMessageToPlayer(GameState *gs, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && gs->subject) {
        gs->subject->Send(ev, arg, from);
        return;
    }
    for (SolidNode *n = gs->solids; n; n = n->next) n->item->Send(ev, arg, from);
}
void SendMessageToPlayerVariant(LevelLists *gs, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && gs->subject) {
        gs->subject->Send(ev, arg, from);
        return;
    }
    for (TickNode *n = gs->ticking; n; n = n->next) n->item->Send(ev, arg, from);
}
u8 TestPointAgainstEntities(GameState *gs, s16 x, s16 y, u16 mask) {
    if (mask == 2 && gs->subject) {
        if (CheckPointInBox(gs->subject, x, y)) return 1;
    } else {
        for (SolidNode *n = gs->solids; n; n = n->next) {
            Entity *e = n->item;
            s32 hit = 0;
            if (e->mask & mask) hit = CheckPointInBox(e, x, y) != 0;
            if (hit) return 1;
        }
    }
    return 0;
}
void EntityTickLoopWithCamera(LevelLists *gs) {
    TickNode *n = gs->ticking;
    u8 moved = 0;
    while (n) {
        EntityBase *e = n->item;
        if (!moved && e->allocSize >= 2000) {
            UpdateCameraPositionSmooth(gs);
            moved = 1;
        }
        if (e->tick) (e->*e->tick)();
        n = n->next;
        DeferredEntityRemoval(gs);
    }
    if (!moved) UpdateCameraPositionSmooth(gs);
    if (gs->shake) gs->shake--;
    gs->frame++;
}
void CleanupDeadEntities(LevelLists *gs) {
    DefNode *before = 0;
    DefNode *n = gs->defs;
    while (n) {
        if (n->item->flags & 2) {
            if (before) before->next = n->next;
            else gs->defs = n->next;
            FreeFromHeap(g_pBlbHeapBase, n->item, 0, 0);
            DefNode *dead = n;
            n = n->next;
            FreeFromHeap(g_pBlbHeapBase, dead, 8, 0);
        } else {
            before = n;
            n->item->flags = 0;
            n = n->next;
        }
    }
}
void LoadEntitiesFromAsset501(LevelLists *gs) {
    if (gs->defs) {
        do {
        DefNode *n = gs->defs;
        FreeFromHeap(g_pBlbHeapBase, n->item, 0, 0);
        gs->defs = n->next;
        FreeFromHeap(g_pBlbHeapBase, n, 8, 0);
        } while (gs->defs);
    }
    u16 count = GetEntityCount(&gs->level);
    if (count) {
        SpawnDef *from = GetEntityDataPtr(&gs->level);
        for (u16 i = 0; i < count; i++) {
            SpawnDef *f = (SpawnDef *)(i * sizeof(SpawnDef) + (u32)from);
            SpawnDef *d = (SpawnDef *)AllocateFromHeap(g_pBlbHeapBase, sizeof(SpawnDef), 1, 0);
            *d = *f;
            DefNode *n = new DefNode;
            n->next = gs->defs;
            n->item = d;
            gs->defs = n;
        }
    }
}
void AddPreInitEntitiesToList(LevelLists *gs) {
    PaletteMotion *motion = GetPaletteAnimData(&gs->level);
    if (motion) {
        for (s16 i = 0; i < gs->paletteCount; i++) {
            PaletteMotion *m = motion + i;
            if (m->flags & 1) gs->AddTickHere(((EntityBase **)gs->palettes)[i]);
        }
    }
}
void InitTileAttributeState(GameState *gs) {
    if (HasTileAttributes(&gs->level)) {
        Point at = GetTileAttributeUnknown(&gs->level);
        Point size = GetTileAttributeDimensions(&gs->level);
        VramRect r;
        r.x = at.x;
        r.y = at.y;
        r.w = size.x;
        r.h = size.y;
        gs->SetAttributes(GetTileAttributeData(&gs->level), r);
    } else gs->attributes = 0;
}
u8 CheckTriggerZoneCollision(GameState *gs, s16 x, s16 y, u32 *kind, s32 *arg) {
    Zone *z = gs->zones;
    for (u16 i = 0; i < gs->zoneCount; z++, i++) {
        if (x >= z->area.l && x < z->area.r && y >= z->area.t && y < z->area.b) {
            *kind = z->kind;
            *arg = z->arg;
            return 1;
        }
    }
    return 0;
}
void CleanupRespawnEntities(LevelLists *gs) {
    TickNode *n = gs->ticking;
again:
    if (n) {
        Entity *e = (Entity *)n->item;
        Entity *gone = 0;
        if (e->mask == 8) gone = (u16)e->p70 == 1 ? e : 0;
        if (e->mask == 0x20 && (u16)e->p70 == 1) gone = e;
        n = n->next;
        RemoveEntityFromAllLists(gs, gone);
        goto again;
    }
    DefNode *d = gs->defs;
    if (d) {
        do {
            SpawnDef *s = d->item;
            if (s->type == 0x39 || s->type == 0x3A || s->type == 0x3B || s->type == 0x1C || s->type == 0x1D) s->flags = 0;
            d = d->next;
        } while (d);
    }
}
void SpawnEntitiesAlternateSystem(GameState *gs) {
    u32 odd = gs->frame & 1;
    PathDef *d = (PathDef *)gs->vehicleData + odd;
    for (u16 i = odd; i < gs->pathCount; d += 2, i += 2) {
    u32 sx = (u32)(gs->camX * d->parallaxX) >> 16;
    u32 sy = (u32)(gs->camY * d->parallaxY) >> 16;
    s16 w = SCREEN->w, h = SCREEN->h;
    Rect r;
        Rect spare;
    r.l = sx - 16;
    r.t = sy - 16;
    r.r = w + sx + 16;
    r.b = h + sy + 16;
        if (d->area.l < r.r && r.l < d->area.r && !d->shown && d->area.t < r.b && r.t < d->area.b) {
            AddEntityToSortedRenderList(gs, new PathEntity(d));
            d->shown = 1;
        }
    }
}
}

/* Each animated tile gets its picture from one hidden sprite. */
static inline void GetUV(SpriteContext *c, u8 *u, u8 *v) { *u = c->texU; *v = c->texV; }
extern "C" void InitAnimatedTileEntities(GameState *gs) {
    Entity *maker = 0;
    SpriteContext *c = 0;
    u8 across;
    u8 *flags = GetTileSizeFlags(&gs->level);
    for (s16 i = 1; i < gs->tileCount; i++) {
        if (flags[i - 1] & 4) {
            u32 n = GetAnimatedTileData(&gs->level, i) - 1;
            if (!maker) {
                maker = new HiddenActor;
                AddEntityToSortedRenderList(gs, maker);
                c = maker->ctx;
                across = (u32)(c->width + 15) >> 4;
            }
            u32 row = n / across;
            u32 col = n % across;
            gs->tiles[i].tpage = c->tpage;
            gs->tiles[i].clut = c->clutUsed;
            Corner at;
            GetUV(c, &at.u, &at.v);
            gs->tiles[i].u = at.u + col * 16;
            gs->tiles[i].v = at.v + row * 16;
            gs->tiles[i].semi = 1;
        }
    }
}
