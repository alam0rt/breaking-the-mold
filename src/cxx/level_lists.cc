/*
 * The level's lists: what ticks, what can be hit, and what is still to be made.
 *
 * @symbol __11HiddenActor     InitPlayerEntity
 * @symbol __10PathEntityP7PathDef InitAlternateEntity
 */
#include "game.hh"
struct HiddenActor : Entity { HiddenActor(); };
struct PaletteMotion { u8 flags, from, to, speed; };
struct TileInfo { u16 tpage, clut; u8 u, v, semi, p07; };
struct Corner { u8 u, v; };
struct ZoneRect { Rect area; u32 kind; s32 arg; };
struct PathDef { s32 look, path; Rect area; Point at; s32 parallaxX, parallaxY; u8 p1C[0x20]; s32 alive; };
struct PathEntity : Entity { u8 p100[0xC]; PathEntity(PathDef *d); };
struct DefNode { DefNode *next; SpawnDef *def; HEAP_DELETE };
struct TickNode { TickNode *next; EntityBase *entity; HEAP_DELETE };
struct Screen { s16 w, h; u8 p04[0xA64C]; u8 *work; };
#define SCREEN ((Screen *)g_pBlbHeapBase)
extern "C" void RemoveEntityFromAllLists(GameState *gs, EntityBase *e);
/* GameState as this file sees it. */
struct World : GameState {
    TickNode *&Ticks() { return *(TickNode **)((u8 *)this + 0x1C); }
    DefNode *&Defs() { return *(DefNode **)((u8 *)this + 0x28); }
    /* What asked to be removed, and what draws it: 1 for nothing. */
    EntityBase *&Leaving() { return *(EntityBase **)((u8 *)this + 0x34); }
    void *&LeavingDrawn() { return *(void **)((u8 *)this + 0x38); }
    void ProcessRemoval() {
        if (!Leaving()) return;
        if (!LeavingDrawn()) RemoveEntityFromAllLists(this, Leaving());
        else {
            RemoveEntityFromUpdateQueue(this, Leaving());
            if (LeavingDrawn() != (void *)1) RemoveFromRenderList(this, LeavingDrawn());
            RemoveFromTickList(this, Leaving());
            delete Leaving();
        }
        Leaving() = 0;
        LeavingDrawn() = 0;
    }
    void AddTick(EntityBase *e) {
        if (!Ticks()) {
            TickNode *made = new TickNode;
            Ticks() = made;
            made->next = 0;
            made->entity = e;
            return;
        }
        TickNode *n = Ticks();
        TickNode *before = 0;
        u8 done = 0;
        s32 key = e->allocSize;
        while (n) {
            if (n->entity->allocSize >= key) {
                TickNode *made = new TickNode;
                if (!before) Ticks() = made;
                else before->next = made;
                made->next = n;
                made->entity = e;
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
            made->entity = e;
        }
    }
};
struct Tiles { u8 p00[0x68]; void *data; Rect area; void Set(void *d, Rect r) { data = d; area = r; } };
extern "C" {
u8 CheckPointInBox(Entity *e, s16 x, s16 y);
void UpdateCameraPositionSmooth(GameState *gs);
void DeferredEntityRemoval(GameState *gs);
void RemoveEntityFromAllLists(GameState *gs, EntityBase *e);
u16 GetEntityCount(u8 *level);
SpawnDef *GetEntityDataPtr(u8 *level);
u8 *GetTileSizeFlags(u8 *level);
u32 GetAnimatedTileData(u8 *level, s32 i);
PaletteMotion *GetPaletteAnimData(u8 *level);
u8 HasTileAttributes(u8 *level);
Point GetTileAttributeUnknown(u8 *level);
Point GetTileAttributeDimensions(u8 *level);
void *GetTileAttributeData(u8 *level);

void SendMessageToPlayer(GameState *gs, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && gs->subject) {
        gs->subject->Send(ev, arg, from);
        return;
    }
    for (ListNode *n = gs->updateList; n; n = n->next) n->entity->Send(ev, arg, from);
}
void SendMessageToPlayerVariant(World *gs, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && gs->subject) {
        gs->subject->Send(ev, arg, from);
        return;
    }
    for (ListNode *n = (ListNode *)gs->Ticks(); n; n = n->next) n->entity->Send(ev, arg, from);
}
u8 TestPointAgainstEntities(GameState *gs, s16 x, s16 y, u16 mask) {
    if (mask == 2 && gs->subject) {
        if (CheckPointInBox(gs->subject, x, y)) return 1;
    } else {
        for (ListNode *n = gs->updateList; n; n = n->next) {
            Entity *e = n->entity;
            s32 hit = 0;
            if (e->mask & mask) hit = CheckPointInBox(e, x, y) != 0;
            if (hit) return 1;
        }
    }
    return 0;
}
void EntityTickLoopWithCamera(World *gs) {
    TickNode *n = gs->Ticks();
    u8 moved = 0;
    while (n) {
        EntityBase *e = n->entity;
        if (!moved && e->allocSize >= 2000) {
            UpdateCameraPositionSmooth(gs);
            moved = 1;
        }
        if (e->tick) (e->*e->tick)();
        n = n->next;
        DeferredEntityRemoval(gs);
    }
    if (!moved) UpdateCameraPositionSmooth(gs);
    if (gs->f11A) gs->f11A--;
    gs->frame++;
}
/* After drawing: each one uploads what changed. It may ask to be removed. */
struct Drawn : EntityBase { virtual void Place(); virtual void Flush(); };
void EntityRemoval(World *gs) {
    TickNode *n = gs->Ticks();
    while (n) {
        ((Drawn *)n->entity)->Flush();
        n = n->next;
        gs->ProcessRemoval();
    }
}
void CleanupDeadEntities(World *gs) {
    DefNode *before = 0;
    DefNode *n = gs->Defs();
    while (n) {
        if (n->def->flags & 2) {
            if (before) before->next = n->next;
            else gs->Defs() = n->next;
            FreeFromHeap(g_pBlbHeapBase, n->def, 0, 0);
            DefNode *dead = n;
            n = n->next;
            FreeFromHeap(g_pBlbHeapBase, dead, 8, 0);
        } else {
            before = n;
            n->def->flags = 0;
            n = n->next;
        }
    }
}
void LoadEntitiesFromAsset501(World *gs) {
    if (gs->defs) {
        do {
        ListNode *n = gs->defs;
        FreeFromHeap(g_pBlbHeapBase, n->entity, 0, 0);
        gs->defs = n->next;
        FreeFromHeap(g_pBlbHeapBase, n, 8, 0);
        } while (gs->defs);
    }
    u16 count = GetEntityCount(gs->level);
    if (count) {
        SpawnDef *from = GetEntityDataPtr(gs->level);
        for (u16 i = 0; i < count; i++) {
            SpawnDef *f = (SpawnDef *)(i * sizeof(SpawnDef) + (u32)from);
            SpawnDef *d = (SpawnDef *)AllocateFromHeap(g_pBlbHeapBase, sizeof(SpawnDef), 1, 0);
            *d = *f;
            ListNode *n = (ListNode *)new DefNode;
            n->next = gs->defs;
            n->entity = (Entity *)d;
            gs->defs = n;
        }
    }
}
void AddPreInitEntitiesToList(World *gs) {
    PaletteMotion *motion = GetPaletteAnimData(gs->level);
    if (motion) {
        for (s16 i = 0; i < gs->f114; i++) {
            PaletteMotion *m = motion + i;
            if (m->flags & 1) gs->AddTick(((EntityBase **)gs->f110)[i]);
        }
    }
}
void InitTileAttributeState(GameState *gs) {
    if (HasTileAttributes(gs->level)) {
        Point at = GetTileAttributeUnknown(gs->level);
        Point size = GetTileAttributeDimensions(gs->level);
        Rect r;
        r.l = at.x;
        r.t = at.y;
        r.r = size.x;
        r.b = size.y;
        ((Tiles *)gs)->Set(GetTileAttributeData(gs->level), r);
    } else ((Tiles *)gs)->data = 0;
}
u8 CheckTriggerZoneCollision(GameState *gs, s16 x, s16 y, u32 *kind, s32 *arg) {
    ZoneRect *z = (ZoneRect *)gs->f74;
    for (u16 i = 0; i < gs->f78; z++, i++) {
        if (x >= z->area.l && x < z->area.r && y >= z->area.t && y < z->area.b) {
            *kind = z->kind;
            *arg = z->arg;
            return 1;
        }
    }
    return 0;
}
void CleanupRespawnEntities(World *gs) {
    TickNode *n = gs->Ticks();
again:
    if (n) {
        Entity *e = (Entity *)n->entity;
        Entity *gone = 0;
        if (e->mask == 8) gone = (u16)e->p70 == 1 ? e : 0;
        if (e->mask == 0x20 && (u16)e->p70 == 1) gone = e;
        n = n->next;
        RemoveEntityFromAllLists(gs, gone);
        goto again;
    }
    DefNode *d = gs->Defs();
    if (d) {
        do {
            SpawnDef *s = d->def;
            if (s->type == 0x39 || s->type == 0x3A || s->type == 0x3B || s->type == 0x1C || s->type == 0x1D) s->flags = 0;
            d = d->next;
        } while (d);
    }
}
void SpawnEntitiesAlternateSystem(GameState *gs) {
    u32 odd = gs->frame & 1;
    PathDef *d = (PathDef *)gs->vehicleData + odd;
    for (u16 i = odd; i < gs->f168; d += 2, i += 2) {
    u32 sx = (u32)(gs->camX * d->parallaxX) >> 16;
    u32 sy = (u32)(gs->camY * d->parallaxY) >> 16;
    s16 w = SCREEN->w, h = SCREEN->h;
    Rect r;
        Rect spare;
    r.l = sx - 16;
    r.t = sy - 16;
    r.r = w + sx + 16;
    r.b = h + sy + 16;
        if (d->area.l < r.r && r.l < d->area.r && !d->alive && d->area.t < r.b && r.t < d->area.b) {
            AddEntityToSortedRenderList(gs, new PathEntity(d));
            d->alive = 1;
        }
    }
}
}

/* Each animated tile gets its picture from one hidden sprite. */
static inline void GetUV(SpriteContext *c, u8 *u, u8 *v) { *u = c->p30; *v = c->p31; }
extern "C" void InitAnimatedTileEntities(GameState *gs) {
    Entity *maker = 0;
    SpriteContext *c = 0;
    u8 across;
    u8 *flags = GetTileSizeFlags(gs->level);
    for (s16 i = 1; i < gs->f104; i++) {
        if (flags[i - 1] & 4) {
            u32 n = GetAnimatedTileData(gs->level, i) - 1;
            if (!maker) {
                maker = new HiddenActor;
                AddEntityToSortedRenderList(gs, maker);
                c = maker->ctx;
                across = (u32)(c->d04 + 15) >> 4;
            }
            u32 row = n / across;
            u32 col = n % across;
            ((TileInfo *)gs->tiles)[i].tpage = c->tpage;
            ((TileInfo *)gs->tiles)[i].clut = c->clutUsed;
            Corner at;
            GetUV(c, &at.u, &at.v);
            ((TileInfo *)gs->tiles)[i].u = at.u + col * 16;
            ((TileInfo *)gs->tiles)[i].v = at.v + row * 16;
            ((TileInfo *)gs->tiles)[i].semi = 1;
        }
    }
}
