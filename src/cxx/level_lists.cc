/*
 * The level's lists: what ticks, what can be hit, and what is still to be made.
 *
 * @symbol __11HiddenActor         InitPlayerEntity
 * @symbol __10PathEntityP7PathDef InitAlternateEntity
 */
#include "layers.hh"
#include "effects.hh"
struct TexturePlace { u8 u, v; };
/* Functions of GameState that this file has inline. */
struct LevelLists : GameState {
    void ProcessRemoval() {
        if (!removing) return;
        if (!removingShape) Remove((Placed *)removing);
        else {
            RemoveSolid(removing);
            if (removingShape != (Drawable *)1) RemoveDrawing(removingShape);
            RemoveTicking(removing);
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
extern "C" u8 CheckPointInBox(Entity *e, s16 x, s16 y);

void GameState::SendToSubject(u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && subject) {
        subject->Send(ev, arg, from);
        return;
    }
    for (SolidNode *n = solids; n; n = n->next) n->item->Send(ev, arg, from);
}
extern "C" void SendMessageToPlayerVariant(LevelLists *gs, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && gs->subject) {
        gs->subject->Send(ev, arg, from);
        return;
    }
    for (TickNode *n = gs->ticking; n; n = n->next) n->item->Send(ev, arg, from);
}
u8 GameState::AnyAt(s16 x, s16 y, u16 mask) {
    if (mask == 2 && subject) {
        if (CheckPointInBox(subject, x, y)) return 1;
    } else {
        for (SolidNode *n = solids; n; n = n->next) {
            Entity *e = n->item;
            s32 hit = 0;
            if (e->mask & mask) hit = CheckPointInBox(e, x, y) != 0;
            if (hit) return 1;
        }
    }
    return 0;
}
extern "C" void EntityTickLoopWithCamera(LevelLists *gs) {
    TickNode *n = gs->ticking;
    u8 moved = 0;
    while (n) {
        EntityBase *e = n->item;
        if (!moved && e->allocSize >= 2000) {
            gs->MoveCamera();
            moved = 1;
        }
        if (e->tick) (e->*e->tick)();
        n = n->next;
        gs->World::ProcessRemoval();
    }
    if (!moved) gs->MoveCamera();
    if (gs->shake) gs->shake--;
    gs->frame++;
}
extern "C" void CleanupDeadEntities(LevelLists *gs) {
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
extern "C" void LoadEntitiesFromAsset501(LevelLists *gs) {
    if (gs->defs) {
        do {
        DefNode *n = gs->defs;
        FreeFromHeap(g_pBlbHeapBase, n->item, 0, 0);
        gs->defs = n->next;
        FreeFromHeap(g_pBlbHeapBase, n, 8, 0);
        } while (gs->defs);
    }
    u16 count = gs->level.ObjectCount();
    if (count) {
        SpawnDef *from = gs->level.Objects();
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
extern "C" void AddPreInitEntitiesToList(LevelLists *gs) {
    PaletteMotion *motion = gs->level.PaletteAnims();
    if (motion) {
        for (s16 i = 0; i < gs->paletteCount; i++) {
            PaletteMotion *m = motion + i;
            if (m->flags & 1) gs->AddTickHere(gs->palettes[i]);
        }
    }
}
void GameState::LoadTileKinds() {
    if (level.HasTileKinds()) {
        Point at = level.TileKindsAt();
        Point size = level.TileKindsSize();
        VramRect r;
        r.x = at.x;
        r.y = at.y;
        r.w = size.x;
        r.h = size.y;
        SetAttributes(level.TileKinds(), r);
    } else attributes = 0;
}
u8 GameState::FindZone(s16 x, s16 y, u32 *kind, s32 *arg) {
    Zone *z = zones;
    for (u16 i = 0; i < zoneCount; z++, i++) {
        if (x >= z->area.l && x < z->area.r && y >= z->area.t && y < z->area.b) {
            *kind = z->kind;
            *arg = z->arg;
            return 1;
        }
    }
    return 0;
}
extern "C" void CleanupRespawnEntities(LevelLists *gs) {
    TickNode *n = gs->ticking;
again:
    if (n) {
        Entity *e = (Entity *)n->item;
        Entity *gone = 0;
        if (e->mask == 8) gone = (u16)e->p70 == 1 ? e : 0;
        if (e->mask == 0x20 && (u16)e->p70 == 1) gone = e;
        n = n->next;
        gs->Remove((Placed *)gone);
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
void GameState::MakePathEntities() {
    u32 odd = frame & 1;
    PathDef *d = paths + odd;
    for (u16 i = odd; i < pathCount; d += 2, i += 2) {
    u32 sx = (u32)(camX * d->parallaxX) >> 16;
    u32 sy = (u32)(camY * d->parallaxY) >> 16;
    s16 w = SCREEN->w, h = SCREEN->h;
    Rect r;
        Rect spare;
    r.l = sx - 16;
    r.t = sy - 16;
    r.r = w + sx + 16;
    r.b = h + sy + 16;
        if (d->area.l < r.r && r.l < d->area.r && !d->shown && d->area.t < r.b && r.t < d->area.b) {
            Add(new PathEntity(d));
            d->shown = 1;
        }
    }
}

/* Each animated tile gets its picture from one hidden sprite. */
static inline void GetUV(SpriteContext *c, u8 *u, u8 *v) { *u = c->texU; *v = c->texV; }
void GameState::MakeMovingTiles() {
    Entity *maker = 0;
    SpriteContext *c = 0;
    u8 across;
    u8 *flags = level.TileFlags();
    for (s16 i = 1; i < tileCount; i++) {
        if (flags[i - 1] & 4) {
            u32 n = level.MovingTile(i) - 1;
            if (!maker) {
                maker = new HiddenActor;
                Add(maker);
                c = maker->ctx;
                across = (u32)(c->width + 15) >> 4;
            }
            u32 row = n / across;
            u32 col = n % across;
            tiles[i].tpage = c->tpage;
            tiles[i].clut = c->clutUsed;
            TexturePlace at;
            GetUV(c, &at.u, &at.v);
            tiles[i].u = at.u + col * 16;
            tiles[i].v = at.v + row * 16;
            tiles[i].semi = 1;
        }
    }
}
