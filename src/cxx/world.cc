/*
 * The level being played: its lists of entities, who touches whom, what the
 * ground is made of, the camera, and loading tiles, palettes and layers.
 */
#include "events.hh"
#include "layers.hh"
#include "screen.hh"
#include "world.hh"

extern "C" {
u8 CdBLB_ReadSectors(u16 sector, u16 count, void *to);
void FreeBuffer(void *p) asm("builtin_delete");
}
World *g_pWorld = 0;

/* How far the picture jumps while the screen shakes, by frames left. */
s16 shakeOffsets[30] asm("D_8009B038") = {
    0, -1, 0, 1, 1, -1, -2, 0, 2, 2,
    1, -1, -3, -2, 0, 2, 4, 2, 0, -2,
    -3, -6, -1, 1, 4, 8, 2, -1, -2, -5
};
/* How fast the camera moves, by eighths of the distance left: a pixel is 0x10000. */
s32 slowSpeeds[18] asm("D_8009B074") = {
    0x10000, 0x18000, 0x18000, 0x20000, 0x20000, 0x28000,
    0x28000, 0x30000, 0x30000, 0x38000, 0x40000, 0x48000,
    0x50000, 0x58000, 0x60000, 0x70000, 0x80000, 0x90000
};
s32 fallingSpeeds[18] asm("D_8009B0BC") = {
    0x10000, 0x20000, 0x30000, 0x50000, 0x80000, 0xA0000,
    0xA0000, 0xA0000, 0xA0000, 0xA0000, 0xA0000, 0xA0000,
    0xA0000, 0xA0000, 0xA0000, 0xA0000, 0xA0000, 0xA0000
};
s32 movingSpeeds[18] asm("D_8009B104") = {
    0x10000, 0x18000, 0x20000, 0x24000, 0x30000, 0x30000,
    0x40000, 0x40000, 0x50000, 0x50000, 0x50000, 0x60000,
    0x60000, 0x70000, 0x70000, 0x80000, 0x90000, 0x90000
};
extern u32 magicCopy asm("D_801FC400");
extern "C" void InitSPUDefaults();
extern "C" u8 BLB_ReadSectorsWrapper(u16 sector, u16 count, void *to);
extern "C" void InitLevelDataContext(LevelData *level, void *header, u8 (*read)(u32, u32));
extern "C" void SetSpriteTables(void *a, LevelData *level);
struct TexturePlace { u8 u, v; };

/* The most 16-pixel tiles that can be on screen at once. */
#define ON_SCREEN (((SCREEN->h >> 4) + 1) * 21)
struct Corner : Point { s32 X() { return x; } s32 Y() { return y; } };
extern "C" void LoadImage(VramRect *r, void *p);

extern "C" u8 BLB_ReadSectorsWrapper(u16 sector, u16 count, void *to) { return CdBLB_ReadSectors(sector, count, to); }
World::World() : EntityBase(0) { }
void World::LoadHeader() {
    InitSPUDefaults();
    g_pWorld = this;
    paletteCount = 0;
    newBackground = 0;
    worldScale = 0x10000;
    defs = 0;
    tileCount = 0;
    tiles = 0;
    palettes = 0;
    look.x = 0;
    look.y = 0;
    magic = 0x1234567;
    magicCopy = 0x1234567;
    header = SCREEN->work;
    buffer = header + 0x1000;
    CdBLB_ReadSectors(0, 2, header);
    level.Init((Header *)header, BLB_ReadSectorsWrapper);
    SetSpriteTables(0, &level);
}
World::~World() {
    FreeTiles();
    FreePalettes();
    ClearDefs();
    FreeLists();
    if (buffer) FreeBuffer(buffer);
}
void World::FreeTiles() {
    SCREEN->nextCell = 0;
    if (tiles) {
        FreeFromHeap(g_pBlbHeapBase, tiles, 0, 0);
        tiles = 0;
        tileCount = 0;
    }
}

void World::FreePalettes() {
    for (s16 i = 0; i < paletteCount; i++) delete (EntityBase *)palettes[i];
    if (palettes) {
        FreeFromHeap(g_pBlbHeapBase, palettes, 0, 0);
        palettes = 0;
        paletteCount = 0;
    }
}
void World::TickAll() {
    TickNode *n = ticking;
    u8 moved = 0;
    while (n) {
        EntityBase *e = n->item;
        if (!moved && e->allocSize >= 2000) {
            MoveCamera();
            moved = 1;
        }
        if (e->tick) (e->*e->tick)();
        n = n->next;
        ProcessRemoval();
    }
    if (!moved) MoveCamera();
    if (shake) shake--;
    frame++;
}

void World::ProcessRemoval() {
    if (!removing) return;
    if (!removingShape) {
        Remove((Placed *)removing);
    } else {
        RemoveSolid(removing);
        if (removingShape != (Drawable *)1) RemoveDrawing(removingShape);
        RemoveTicking(removing);
        delete removing;
    }
    removing = 0;
    removingShape = 0;
}

/* A child can request its own removal during Flush. Advance before unlinking. */
void World::Flush() {
    TickNode *n = ticking;
    while (n) {
        n->item->Flush();
        n = n->next;
        ProcessRemoval();
    }
}

void World::PlaceEntities() {
    for (TickNode *n = ticking; n; n = n->next) n->item->Place();
}
void World::Render() {
    if (newBackground) {
        SCREEN->SetBackground(back[0], back[1], back[2]);
        newBackground = 0;
    }
    TickNode *u = ticking;
    while (u) u = u->next;
    for (DrawNode *l = drawing; l; l = l->next) l->item->Draw();
}
/* Something asks to be taken out: an Entity sends 0, others 1 or their shape. */
s32 World::Event(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_REMOVE) {
        removing = from;
        removingShape = (Drawable *)arg;
    }
    return 0;
}
/* Lowest key first. */
void World::AddTicking(EntityBase *e) {
    if (!ticking) {
        TickNode *n = new TickNode;
        ticking = n;
        n->next = 0;
        n->item = e;
    } else {
        TickNode *l = ticking, *prev = 0;
        u8 done = 0;
        s16 key = e->allocSize;
        while (l) {
            if (l->item->allocSize >= key) {
                TickNode *n = new TickNode;
                if (!prev) ticking = n;
                else prev->next = n;
                n->next = l;
                n->item = e;
                done = 1;
                break;
            }
            prev = l;
            l = l->next;
        }
        if (!done) {
            TickNode *n = new TickNode;
            prev->next = n;
            n->next = 0;
            n->item = e;
        }
    }
}
/* Highest depth first. */
void World::AddDrawing(Drawable *d) {
    if (!drawing) {
        DrawNode *n = new DrawNode;
        drawing = n;
        n->next = 0;
        n->item = d;
    } else {
        DrawNode *l = drawing, *prev = 0;
        u8 done = 0;
        s16 depth = d->z;
        while (l) {
            if (l->item->z <= depth) {
                DrawNode *n = new DrawNode;
                if (!prev) drawing = n;
                else prev->next = n;
                n->next = l;
                n->item = d;
                done = 1;
                break;
            }
            prev = l;
            l = l->next;
        }
        if (!done) {
            DrawNode *n = new DrawNode;
            prev->next = n;
            n->next = 0;
            n->item = d;
        }
    }
}
void World::AddSolid(EntityBase *e) {
    if (!solids) {
        SolidNode *n = new SolidNode;
        solids = n;
        n->next = 0;
        n->item = (Entity *)e;
    } else {
        SolidNode *l = solids, *prev = 0;
        u8 done = 0;
        s16 key = e->allocSize;
        while (l) {
            if (l->item->allocSize >= key) {
                SolidNode *n = new SolidNode;
                if (!prev) solids = n;
                else prev->next = n;
                n->next = l;
                n->item = (Entity *)e;
                done = 1;
                break;
            }
            prev = l;
            l = l->next;
        }
        if (!done) {
            SolidNode *n = new SolidNode;
            prev->next = n;
            n->next = 0;
            n->item = (Entity *)e;
        }
    }
}
void World::AddDefCopy(SpawnDef *s) {
    SpawnDef *copy = new SpawnDef;
    *copy = *s;
    DefNode *l = new DefNode;
    l->next = defs;
    l->item = copy;
    defs = l;
}
void World::AddDef(SpawnDef *s) {
    DefNode *l = new DefNode;
    l->next = defs;
    l->item = s;
    defs = l;
}
void World::Add(Placed *e) {
    AddTicking(e);
    AddDrawing(e->ctx);
}
void World::AddLayer(BigLayer *e) {
    AddTicking(e);
    AddDrawing(e->grid);
}
void World::AddLayer(MidLayer *e) {
    AddTicking(e);
    AddDrawing(e->grid);
}
void World::AddLayer(SmallLayer *e) {
    AddTicking(e);
    AddDrawing(e->grid);
}
void World::AddSprite(ScreenSprite *e) {
    AddTicking(e);
    AddDrawing(e->ctx);
}
u8 World::RemoveTicking(EntityBase *e) {
    TickNode *prev = 0;
    for (TickNode *l = ticking; l; l = l->next) {
        if (l->item == e) {
            if (!prev) ticking = l->next;
            else prev->next = l->next;
            FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
            return 1;
        }
        prev = l;
    }
    return 0;
}
u8 World::RemoveDrawing(Drawable *d) {
    DrawNode *prev = 0;
    for (DrawNode *l = drawing; l; l = l->next) {
        if (l->item == d) {
            if (!prev) drawing = l->next;
            else prev->next = l->next;
            FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
            return 1;
        }
        prev = l;
    }
    return 0;
}
void World::RemoveSolid(EntityBase *e) {
    SolidNode *prev = 0;
    for (SolidNode *l = solids; l; l = l->next) {
        if (l->item == e) {
            if (!prev) solids = l->next;
            else prev->next = l->next;
            FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
            return;
        }
        prev = l;
    }
}
void World::ChangeDepth(Drawable *d, s16 z) {
    RemoveDrawing(d);
    d->z = z;
    AddDrawing(d);
}
void World::Remove(Placed *e) {
#ifdef TARGET_PC
    /* GameState_RemoveHeadThings passes 0 for whatever stays. The PlayStation then
     * reads low memory and finds nothing to unlink; a PC would crash. */
    if (!e) return;
#endif
    RemoveSolid(e);
    RemoveDrawing(e->ctx);
    RemoveTicking(e);
    delete e;
}
void World::ClearTicking() {
    TickNode *l;
    while (ticking) {
        l = ticking;
        ticking = l->next;
        FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
    }
}
void World::ClearDrawing() {
    DrawNode *l;
    while (drawing) {
        l = drawing;
        drawing = l->next;
        FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
    }
}
void World::ClearSolids() {
    SolidNode *l;
    while (solids) {
        l = solids;
        solids = l->next;
        FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
    }
}
void World::ClearDefs() {
    DefNode *l;
    while (defs) {
        l = defs;
        FreeFromHeap(g_pBlbHeapBase, l->item, 0, 0);
        defs = l->next;
        FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
    }
}
void World::FreeLists() {
    ClearDrawing();
    ClearSolids();
    while (ticking) {
        TickNode *l = ticking;
        ticking = l->next;
        EntityBase *e = l->item;
        if (e->active) delete e;
        FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
    }
}
/* The same for a point. Mask 2 means the player alone. */
s32 World::SendAt(s16 x, s16 y, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && subject) {
        if (subject->Contains(x, y)) return subject->Send(ev, arg, from);
        return 0;
    }
    for (SolidNode *n = solids; n; n = n->next) {
        Entity *e = n->item;
        s32 hit = 0;
        if (e != from && (e->mask & mask)) hit = e->Contains(x, y) != 0;
        if (hit) return e->Send(ev, arg, from);
    }
    return 0;
}

/* The first one touched answers. Mask 2 means the player alone. */
s32 World::SendInBox(Point a, Point b, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && subject) {
        if (subject->Overlaps(a, b)) return subject->Send(ev, arg, from);
        return 0;
    }
    for (SolidNode *n = solids; n; n = n->next) {
        Entity *e = n->item;
        s32 hit = 0;
        if (e != from && (e->mask & mask)) hit = e->Overlaps(a, b) != 0;
        if (hit) return e->Send(ev, arg, from);
    }
    return 0;
}
void World::SendToAllAt(s16 x, s16 y, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && subject) {
        if (subject->Contains(x, y)) subject->Send(ev, arg, from);
        return;
    }
    for (SolidNode *n = solids; n; n = n->next) {
        Entity *e = n->item;
        s32 hit = 0;
        if (e != from && (e->mask & mask)) hit = e->Contains(x, y) != 0;
        if (hit) e->Send(ev, arg, from);
    }
}
/* Everything touched is told. */
void World::SendToAllInBox(Point a, Point b, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && subject) {
        if (subject->Overlaps(a, b)) subject->Send(ev, arg, from);
        return;
    }
    for (SolidNode *n = solids; n; n = n->next) {
        Entity *e = n->item;
        s32 hit = 0;
        if (e != from && (e->mask & mask)) hit = e->Overlaps(a, b) != 0;
        if (hit) e->Send(ev, arg, from);
    }
}

void World::SendToSubject(u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && subject) {
        subject->Send(ev, arg, from);
        return;
    }
    for (SolidNode *n = solids; n; n = n->next) n->item->Send(ev, arg, from);
}
void World::SendToAll(u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && subject) {
        subject->Send(ev, arg, from);
        return;
    }
    for (TickNode *n = ticking; n; n = n->next) n->item->Send(ev, arg, from);
}
u8 World::AnyAt(s16 x, s16 y, u16 mask) {
    if (mask == 2 && subject) {
        if (subject->Contains(x, y)) return 1;
    } else {
        for (SolidNode *n = solids; n; n = n->next) {
            Entity *e = n->item;
            s32 hit = 0;
            if (e->mask & mask) hit = e->Contains(x, y) != 0;
            if (hit) return 1;
        }
    }
    return 0;
}
u8 World::AnyInBox(Point a, Point b, u16 mask) {
    if (mask == 2 && subject) {
        if (subject->Overlaps(a, b)) return 1;
    } else {
        for (SolidNode *n = solids; n; n = n->next) {
            Entity *e = n->item;
            s32 hit = 0;
            if (e->mask & mask) hit = e->Overlaps(a, b) != 0;
            if (hit) return 1;
        }
    }
    return 0;
}

/* The two halves of each curve: how fast to go for a distance left. */
static inline s32 Slow(s16 distance) {
    s32 speed;
    if (distance < 0x90) speed = slowSpeeds[((u16)distance >> 3) & 0x1F];
    else speed = 0xA0000;
    return speed;
}
static inline s32 SlowSigned(s16 distance) {
    u8 back = 0;
    if (distance < 0) {
        back = 1;
        distance = -distance;
    }
    s32 speed = Slow(distance);
    if (back) speed = -speed;
    return speed;
}

/* The curves as GameState methods; nothing calls these copies. */
s32 World::SlowSpeed(s16 distance) { return SlowSigned(distance); }
static inline s32 Falling(s16 distance) {
    s32 speed;
    if (distance < 0x90) speed = fallingSpeeds[((u16)distance >> 3) & 0x1F];
    else speed = 0xA0000;
    return speed;
}
static inline s32 FallingSigned(s16 distance) {
    u8 back = 0;
    if (distance < 0) {
        back = 1;
        distance = -distance;
    }
    s32 speed = Falling(distance);
    if (back) speed = -speed;
    return speed;
}
s32 World::FallSpeed(s16 distance) { return FallingSigned(distance); }
static inline s32 Moving(s16 distance) {
    s32 speed;
    if (distance < 0x90) speed = movingSpeeds[((u16)distance >> 3) & 0x1F];
    else speed = 0xA0000;
    return speed;
}
static inline s32 MovingSigned(s16 distance) {
    u8 back = 0;
    if (distance < 0) {
        back = 1;
        distance = -distance;
    }
    s32 speed = Moving(distance);
    if (back) speed = -speed;
    return speed;
}
s32 World::MoveSpeed(s16 distance) { return MovingSigned(distance); }

void World::MoveCamera() {
    if (!player || camFrozen) return;
    s16 ahead = lookAhead;
    if (player->flipX == 1) ahead = -ahead;
    if (lookBehind) ahead = -ahead;
    s16 down = camLow ? 0x60 : 0;
    s16 toX = look.x + (lead.x + (player->WorldX() + (s16)(ahead - 0xA0)));
    s16 toY = look.y + (lead.y + (player->WorldY() + (s16)(down - 0x78)));
    s16 movedY = player->WorldY() - lastSeen.y;
    s16 movedX = player->WorldX() - lastSeen.x;
    toY += movedY;
    toX += movedX;
    if (limitLeft && toX < 0) toX = 0;
    if (limitRight) {
        if (toX > levelRight - SCREEN->w) toX = levelRight - SCREEN->w;
        if (toX < 0) toX = 0;
    }
    if (limitTop && toY < 5) toY = 5;
    if (limitBottom) {
        if (toY > levelBottom - SCREEN->h - 5) toY = levelBottom - SCREEN->h - 5;
        if (toY < 0) toY = 0;
    }
    Rect near;
    near.l = camX - 50;
    near.t = camY - 0x66;
    near.r = camX + 50;
    near.b = camY + 0x10;

    s16 dx = toX - camX;
    if (dx == 0) camVelX = 0;
    else {
        s32 want;
        if (movedX) want = MovingSigned(dx);
        else want = SlowSigned(dx);
        if (camVelX < want) {
            if (camVelX < 0) camVelX += 0x8000;
            else camVelX += 0x10000;
            if (camVelX > want) camVelX = want;
        } else if (camVelX > want) {
            if (camVelX > 0) camVelX -= 0x8000;
            else camVelX -= 0x10000;
            if (camVelX < want) camVelX = want;
        }
    }

    s16 dy = toY - camY;
    if (dy == 0) camVelY = 0;
    else if (bouncing && toY >= near.t && toY <= near.b) {
        if (camVelY > 0) camVelY = camVelY + (movedY < 0 ? -0x10000 : -0x8000);
        else if (camVelY < 0) camVelY = camVelY + (movedY > 0 ? 0x10000 : 0x8000);
    } else {
        s32 want;
        if (dy > 0) {
            if (movedY) want = Falling(dy);
            else want = Slow(dy);
        } else {
            if (movedY) want = MovingSigned(dy);
            else want = SlowSigned(dy);
        }
        if (camVelY < want) {
            if (camVelY < 0) camVelY += 0x8000;
            else camVelY += 0x10000;
            if (camVelY > want) camVelY = want;
        } else if (camVelY > want) {
            /* Both alike, unlike the other three: probably a slip in the original. */
            if (camVelY > 0) camVelY -= 0x10000;
            else camVelY -= 0x10000;
            if (camVelY < want) camVelY = want;
        }
    }

    s32 px = (camX << 16) + camSubX;
    s32 py = (camY << 16) + camSubY;
    px += camVelX;
    py += camVelY;
    camX = px >> 16;
    camY = py >> 16;
    camSubX = px;
    camSubY = py;
    if (limitLeft && camX < 0) camX = 0;
    if (limitRight) {
        if (camX > levelRight - SCREEN->w) camX = levelRight - SCREEN->w;
        if (camX < 0) camX = 0;
    }
    if (limitTop && camY < 5) camY = 5;
    if (limitBottom) {
        if (camY > levelBottom - SCREEN->h - 5) camY = levelBottom - SCREEN->h - 5;
        if (camY < 0) camY = 0;
    }
    camY += shakeOffsets[shake];
    lastSeen.x = player->WorldX();
    lastSeen.y = player->WorldY();
}

/* Put the camera straight on the player, with an offset. */
void World::PlaceCamera(s16 dx, s16 dy) {
    if (camFrozen) return;
    s16 ahead = lookAhead;
    if (player->flipX == 1) ahead = -ahead;
    if (lookBehind) ahead = -ahead;
    s16 down = camLow ? 0x60 : 0;
    s16 x = dx + (look.x + (lead.x + (player->WorldX() + (s16)(ahead - 0xA0))));
    s16 y = dy + (look.y + (lead.y + (player->WorldY() + (s16)(down - 0x78))));
    camX = x;
    camY = y;
    if (limitLeft && camX < 0) camX = 0;
    if (limitRight) {
        if (camX > levelRight - SCREEN->w) camX = levelRight - SCREEN->w;
        if (camX < 0) camX = 0;
    }
    if (limitTop && camY < 5) camY = 5;
    if (limitBottom) {
        if (camY > levelBottom - SCREEN->h - 5) camY = levelBottom - SCREEN->h - 5;
        if (camY < 0) camY = 0;
    }
    camY += shakeOffsets[shake];
    lastSeen.x = player->WorldX();
    lastSeen.y = player->WorldY();
}
s32 World::TileAt(s16 px, s16 py) {
    if (attributes) {
        s32 sx = px >> 4, sy = py >> 4;
        s16 tx = sx - attributeArea.x;
        s16 ty = sy - attributeArea.y;
        if (tx >= 0 && tx < attributeArea.w && ty >= 0 && ty < attributeArea.h) {
            u8 *row = attributes + ty * attributeArea.w;
            return row[tx];
        }
    }
    return 0;
}
static inline void SetRect(Rect *q, s16 l, s16 t, s16 r, s16 b) { q->l = l; q->t = t; q->r = r; q->b = b; }
void World::MakeNearObjects() {
    Rect r;
    SetRect(&r, camX - 16, camY - 16, camX + SCREEN->w + 16, camY + SCREEN->h + 16);
    s32 turn = frame & 1;
    DefNode *n = defs;
    if (n) do {
        SpawnDef *d = n->item;
        if ((turn & 1) && d->area.l < r.r && d->area.r > r.l && !(d->flags & 1) && d->area.t < r.b && d->area.b > r.t && d->type < makerCount) {
            MakeFn make = makers[d->type];
            (this->*make)(d);
            d->flags |= 1;
        }
        turn++;
        n = n->next;
    } while (n);
}
void World::ForgetDead() {
    DefNode *before = 0;
    DefNode *n = defs;
    while (n) {
        if (n->item->flags & 2) {
            if (before) before->next = n->next;
            else defs = n->next;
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
u8 World::IsOffScreen(void *area) {
    Rect *box = (Rect *)area;
    u8 off = 0;
    if (box->r < camX - 16 || camX + SCREEN->w + 16 < box->l
        || box->b < camY - 16 || camY + SCREEN->h + 16 < box->t) off = 1;
    return off;
}
u8 World::FindZone(s16 x, s16 y, u32 *kind, s32 *arg) {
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
void World::LoadBackColour() {
    u8 *c = level.BackColour();
    newBackground = 1;
    back[0] = c[0];
    back[1] = c[1];
    back[2] = c[2];
}
void World::LoadSecondColour() {
    u8 *c = level.SecondColour();
    tint1[0] = c[0];
    tint1[1] = c[1];
    tint1[2] = c[2];
}
void World::LoadStart() {
    Point p = level.Start();
    spawnPoint.x = (u16)p.x * 16 + 8;
    spawnPoint.y = (u16)p.y * 16 + 15;
}

void World::MakeLayers() {
    u8 rowsOnScreen = SCREEN->h >> 4;
    Point size = level.MapSize();
    levelRight = size.x << 4;
    levelBottom = size.y << 4;
    zoneCount = level.ZoneCount();
    zones = level.Zones();
    for (u16 i = 0; i < level.LayerCount(); i++) {
        LayerDef *def = level.Layer(i);
        if (i == 0) {
            tint[0] = def->tint.r;
            tint[1] = def->tint.g;
            tint[2] = def->tint.b;
        }
        if (def->skip || def->kind == 3) continue;
        if (def->limitTop) limitTop = 1;
        if (def->limitRight) limitRight = 1;
        if (def->limitLeft) limitLeft = 1;
        if (def->limitBottom) limitBottom = 1;
        Rect area;
        area.l = def->area.l;
        area.t = def->area.t;
        area.r = def->area.r;
        area.b = def->area.b;
        s16 w = def->w;
        s16 h = def->h;
        u8 small = 0;
        s8 wrapX = def->repeatY != 0;
        s8 wrapY = def->repeatX || def->stretchX;
        if ((wrapX && !wrapY) || (!wrapX && wrapY)) {
            if (def->tiles <= ON_SCREEN) small = 1;
        }
        if (w >= 0x40 || h >= 0x40 || (wrapX && w < 21) || (wrapY && h <= rowsOnScreen)) small = 0;
        u8 middling = 0;
        if (!small && w <= 0x80 && h <= 0x80) middling = def->tiles <= ON_SCREEN;
        if (((wrapX && w != 0x40) || (wrapY && h != 0x40)) && w != 0x80) middling = 0;
        if (small) {
            SmallLayer *l = new SmallLayer(&def->tint, def->z, tiles, level.Tilemap(i), area, w, h, def->tiles, wrapX, wrapY, def->kind);
            AddLayer(l);
            l->SetScrollX(def->scrollX);
            l->SetScrollY(def->scrollY);
            l->SetSpeedX(def->speedX);
            l->SetSpeedY(def->speedY);
            l->SetFromRight(def->fromRight);
            l->SetFromBottom(def->fromBottom);
        } else if (middling) {
            MidLayer *l = new MidLayer(&def->tint, def->z, tiles, level.Tilemap(i), area, w, h, def->tiles, wrapX, wrapY, def->kind);
            AddLayer(l);
            l->SetScrollX(def->scrollX);
            l->SetScrollY(def->scrollY);
            l->SetSpeedX(def->speedX);
            l->SetSpeedY(def->speedY);
            l->SetFromRight(def->fromRight);
            l->SetFromBottom(def->fromBottom);
        } else {
            BigLayer *l = new BigLayer(&def->tint, def->z, tiles, level.Tilemap(i), area, w, h, wrapX, wrapY, def->kind);
            AddLayer(l);
            l->SetScrollX(def->scrollX);
            l->SetScrollY(def->scrollY);
            l->SetSpeedX(def->speedX);
            l->SetSpeedY(def->speedY);
            l->SetFromRight(def->fromRight);
            l->SetFromBottom(def->fromBottom);
        }
    }
}
void World::LoadTileKinds() {
    if (level.HasTileKinds()) {
        Point at = level.TileKindsAt();
        Point size = level.TileKindsSize();
        VramRect r;
        r.x = at.x;
        r.y = at.y;
        r.w = size.x;
        r.h = size.y;
        SetTileKinds(level.TileKinds(), r);
    } else attributes = 0;
}
void World::LoadObjects() {
    if (defs) {
        do {
        DefNode *n = defs;
        FreeFromHeap(g_pBlbHeapBase, n->item, 0, 0);
        defs = n->next;
        FreeFromHeap(g_pBlbHeapBase, n, 8, 0);
        } while (defs);
    }
    u16 count = level.ObjectCount();
    if (count) {
        SpawnDef *from = level.Objects();
        for (u16 i = 0; i < count; i++) {
            SpawnDef *f = (SpawnDef *)(i * sizeof(SpawnDef) + (u32)from);
            SpawnDef *d = (SpawnDef *)AllocateFromHeap(g_pBlbHeapBase, sizeof(SpawnDef), 1, 0);
            *d = *f;
            DefNode *n = new DefNode;
            n->next = defs;
            n->item = d;
            defs = n;
        }
    }
}

/* Each animated tile gets its picture from one hidden sprite. */
static inline void GetUV(SpriteContext *c, u8 *u, u8 *v) { *u = c->texU; *v = c->texV; }
void World::MakeMovingTiles() {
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
/* Functions of World that this file has inline. */
static inline void AddTicker(World *const game, EntityBase *e) {
    if (!game->ticking) {
        TickNode *made = new TickNode;
        game->ticking = made;
        made->next = 0;
        made->item = e;
        return;
    }
    TickNode *n = game->ticking;
    TickNode *before = 0;
    u8 done = 0;
    s32 key = e->allocSize;
    while (n) {
        if (n->item->allocSize >= key) {
            TickNode *made = new TickNode;
            if (!before) game->ticking = made;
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
void World::AddPalettes() {
    PaletteMotion *motion = level.PaletteAnims();
    if (motion) {
        for (s16 i = 0; i < paletteCount; i++) {
            PaletteMotion *m = motion + i;
            if (m->flags & 1) AddTicker(this, palettes[i]);
        }
    }
}

void World::LoadTiles() {
    tileCount = level.TileCount() + 1;
    tiles = (TileInfo *)AllocateFromHeap(g_pBlbHeapBase, 8, tileCount, 0);
    paletteCount = level.PaletteCount();
    palettes = (AnimatedPalette **)AllocateFromHeap(g_pBlbHeapBase, 4, paletteCount, 0);
    PaletteMotion *motion = level.PaletteAnims();
    for (s16 i = 0; i < paletteCount; i++) {
        palettes[i] = new AnimatedPalette(1);
        palettes[i]->Upload(level.Palette(i));
        if (motion) {
            PaletteMotion *m = motion + i;
            if (m->flags & 1) {
                palettes[i]->SetColours(level.Palette(i));
                palettes[i]->StartCycle(m->speed, m->from, m->to, m->flags & 2);
            }
        }
    }
    u8 *paletteOf = level.TilePalettes();
    u8 *flags = level.TileFlags();
    u8 *pixels = (u8 *)AllocateFromHeap(g_pBlbHeapBase, 1, 0x100, 0);
    for (s16 i = 1; i < tileCount; i++) {
        if (flags[i - 1] & 4) continue;
        u8 two = flags[i - 1] & 2;
        u8 deep = two == 0;
        u16 clut = palettes[paletteOf[i - 1]]->clutId;
        s32 size = 16;
        if (deep == 0) size = 8;
        level.CopyTile(i, pixels, size);
        Corner at;
        g_pBlbHeapBase->TakeTile(&at, deep);
        VramRect r;
        r.x = at.x;
        r.y = at.y;
        r.w = deep == 1 ? 8 : 4;
        r.h = 16;
        LoadImage(&r, pixels);
        DrawSync(0);
        tiles[i].tpage = GetTPage(deep, 0, at.X() & ~0x3F, at.Y() & ~0xFF);
        tiles[i].clut = clut;
        if (deep == 0) tiles[i].u = (at.x & 0x3F) << 2;
        else if (deep == 1) tiles[i].u = (at.x & 0x3F) << 1;
        tiles[i].v = at.y;
        tiles[i].semi = flags[i - 1] & 1;
    }
    FreeFromHeap(g_pBlbHeapBase, pixels, 0, 0);
}
void World::SwitchMap(u16 layer, void *data, void *width) {
    *(void **)data = level.SwitchMapTiles(layer);
    *(u16 *)width = level.SwitchMapWidth(layer);
}
Point World::SwitchMapAt(u16 layer) { return level.SwitchMapAt(layer); }
void World::SetLeadX(u8 dir) {
    switch (dir) {
    case 0: lead.x = 0; break;
    case 1: lead.x = -0x30; break;
    case 2: lead.x = 0x30; break;
    }
}
void World::SetLeadY(u8 dir) {
    switch (dir) {
    case 0: lead.y = 0; break;
    case 1: lead.y = -0x30; break;
    case 2: lead.y = 0x30; break;
    }
}
u8 World::Level() { return level.Level(); }
char *World::LevelId() { return level.Id(); }
u8 World::Stage() { return level.Stage(); }
LevelData *World::Data() { return &level; }
