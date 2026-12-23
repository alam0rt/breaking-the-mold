/*
 * The level: the sorted lists of what to update, draw and test for collisions,
 * the tile map lookup, and small accessors.
 *
 * @symbol __10EntityBases  InitMenuEntityWithVtable
 * @symbol _vt.10EntityBase g_EntityVtable_LevelDestroy
 * @symbol _vt.5World       g_EntityVtable_SimpleDestruct
 * @symbol __5World         InitEntityWithTable
 * @symbol _._5World        DestroyEntity
 * @symbol __9LevelData     PassThroughFunction
 * @symbol _._9LevelData    ConditionalDelete
 * @symbol __builtin_delete builtin_delete
 * @symbol _vt.5Plain       g_EntityVtable_LevelDestroy
 * @symbol _._5Plain        EntityDestructor_Simple2
 * @symbol __dl__5PlainPvUi FreeEntityNoTeardown_80025964
 */
#include "game.hh"
#include "events.hh"
#include "screen.hh"
#include "layers.hh"

extern "C" {
u8 CdBLB_ReadSectors(u16 sector, u16 count);
void FreeBuffer(void *p) asm("builtin_delete");

u8 BLB_ReadSectorsWrapper(u16 sector, u16 count) { return CdBLB_ReadSectors(sector, count); }
}
World::World() : EntityBase(0) { }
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
s32 GameState::Event(u16 ev, s32 arg, Entity *from) {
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
void World::AddSprite(LayerSprite *e) {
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
    /* CleanupRespawnEntities passes 0 for whatever stays. The PlayStation then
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
u8 GameState::IsOffScreen(void *area) {
    Rect *box = (Rect *)area;
    u8 off = 0;
    if (box->r < camX - 16 || camX + SCREEN->w + 16 < box->l
        || box->b < camY - 16 || camY + SCREEN->h + 16 < box->t) off = 1;
    return off;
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
void GameState::SwitchMap(u16 layer, void *data, void *width) {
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
u8 World::Tint1B() { return tint1[2]; }
u8 World::Tint1G() { return tint1[1]; }
u8 World::Tint1R() { return tint1[0]; }
u8 World::TintB() { return tint[2]; }
u8 World::TintG() { return tint[1]; }
u8 World::TintR() { return tint[0]; }
void World::SetLookAhead(u8 on) { lookAhead = on; }
s32 World::Scale() { return worldScale; }
void World::SetScale(s32 scale) { worldScale = scale; }
void World::Shake() { shake = 20; }
void World::ShakeHard() { shake = 29; }
Point World::SpawnPoint() { return spawnPoint; }
void World::SetSpawnPoint(Point p) { spawnPoint = p; }
void World::SetFrame(u32 frame) { this->frame = frame; }
u32 World::Frame() { return frame; }
extern "C" void SetGameStateEntityTypeTable(World *w, void *makers, u16 count) {
    w->makers = (MakeFn *)makers;
    w->makerCount = count;
}
void World::SetTileKinds(u8 *tiles, VramRect area) {
    attributes = tiles;
    attributeArea = area;
}
void World::SetLook(s16 x, s16 y) {
    look.x = x;
    look.y = y;
}
void World::SetLookBehind(u8 dir) { lookBehind = dir; }
void World::SetCamLow(u8 mode) { camLow = mode; }
void World::SetBouncing(u8 on) { bouncing = on; }
Entity *World::Subject() { return subject; }
void World::SetSubject(Entity *e) { subject = e; }
void World::SetPlayer(Entity *e) { player = e; }
s16 World::LevelBottom() { return levelBottom; }
s16 World::LevelRight() { return levelRight; }
void World::SetLevelBottom(s16 v) { levelBottom = v; }
void World::SetLevelRight(s16 v) { levelRight = v; }
s16 World::CameraY() { return camY; }
s16 World::CameraX() { return camX; }
void World::SetCameraY(s16 v) { camY = v; }
void World::SetCameraX(s16 v) { camX = v; }
SolidNode *World::Solids() { return solids; }
void World::Nothing1() { }
void World::Nothing2() { }

#include "plain.hh"
