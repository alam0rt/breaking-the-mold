/*
 * The level: the sorted lists of what to update, draw and test for collisions,
 * the tile map lookup, and small accessors.
 *
 * @symbol __10EntityBases          InitMenuEntityWithVtable
 * @symbol _vt.10EntityBase         g_EntityVtable_LevelDestroy
 * @symbol _vt.5World               g_EntityVtable_SimpleDestruct
 * @symbol __5World                 InitEntityWithTable
 * @symbol _._5World                DestroyEntity
 * @symbol __9LevelData             PassThroughFunction
 * @symbol _._9LevelData            ConditionalDelete
 * @symbol __builtin_delete         builtin_delete
 * @symbol _vt.5Plain               g_EntityVtable_LevelDestroy
 * @symbol _._5Plain                EntityDestructor_Simple2
 * @symbol __dl__5PlainPvUi         FreeEntityNoTeardown_80025964
 */
#include "game.hh"
#include "events.hh"
#include "screen.hh"

struct TilePos { u16 x, y; };
extern "C" {
u8 CdBLB_ReadSectors(u16 sector, u16 count);
void FreeBuffer(void *p) asm("builtin_delete");
u8 *GetTileHeaderPtr(LevelData *l);
u8 *GetSecondaryColorPtr(LevelData *l);
TilePos GetSpawnPosition(LevelData *l);
void *GetTilemapLayerDataPtr(LevelData *l, u16 layer);
u16 GetTilemapLayerWidth(LevelData *l, u16 layer);
Point CopyTilemapLayerIndex(LevelData *l, u16 layer);
u8 GetCurrentLevelAssetIndex(LevelData *l);
char *GetCurrentLevelDisplayName(LevelData *l);
u8 StageIndexOf(LevelData *l) asm("GetCurrentStageIndex");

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
extern "C" s32 EntityDestructCallback(World *w, u16 ev, Drawable *shape, EntityBase *e) {
    if (ev == EV_GAME) {
        w->removing = e;
        w->removingShape = shape;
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
void World::AddLayer1(Layered *e) {
    AddTicking(e);
    AddDrawing(e->shape);
}
void World::AddLayer2(Layered *e) {
    AddTicking(e);
    AddDrawing(e->shape);
}
void World::AddLayer3(Layered *e) {
    AddTicking(e);
    AddDrawing(e->shape);
}
void World::AddLayer4(Layered20 *e) {
    AddTicking(e);
    AddDrawing(e->shape);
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
extern "C" {
u8 GetTileAttributeAtPosition(World *w, s16 px, s16 py) {
    if (w->attributes) {
        s32 sx = px >> 4, sy = py >> 4;
        s16 tx = sx - w->attributeArea.x;
        s16 ty = sy - w->attributeArea.y;
        if (tx >= 0 && tx < w->attributeArea.w && ty >= 0 && ty < w->attributeArea.h) {
            u8 *row = w->attributes + ty * w->attributeArea.w;
            return row[tx];
        }
    }
    return 0;
}
u8 IsEntityOffScreen_EntityLoop(GameState *w, void *area) {
    Rect *box = (Rect *)area;
    u8 off = 0;
    if (box->r < w->camX - 16 || w->camX + SCREEN->w + 16 < box->l
        || box->b < w->camY - 16 || w->camY + SCREEN->h + 16 < box->t) off = 1;
    return off;
}
void LoadBGColorFromTileHeader(World *w) {
    u8 *c = GetTileHeaderPtr(&w->level);
    w->newBackground = 1;
    w->back[0] = c[0];
    w->back[1] = c[1];
    w->back[2] = c[2];
}
void LoadSecondaryColorFromTileHeader(World *w) {
    u8 *c = GetSecondaryColorPtr(&w->level);
    w->tint1[0] = c[0];
    w->tint1[1] = c[1];
    w->tint1[2] = c[2];
}
void InitPlayerSpawnPosition(World *w) {
    TilePos p = GetSpawnPosition(&w->level);
    w->spawnPoint.x = p.x * 16 + 8;
    w->spawnPoint.y = p.y * 16 + 15;
}
void GetEntitySpawnData(GameState *w, u16 layer, void *data, void *width) {
    *(void **)data = GetTilemapLayerDataPtr(&w->level, layer);
    *(u16 *)width = GetTilemapLayerWidth(&w->level, layer);
}
Point SetEntitySpawnData(World *w, u16 layer) { return CopyTilemapLayerIndex(&w->level, layer); }
void SetLead1(World *w, u8 dir) asm("SetSpawnOffsetGroup1");
void SetLead1(World *w, u8 dir) {
    switch (dir) {
    case 0: w->lead.x = 0; break;
    case 1: w->lead.x = -0x30; break;
    case 2: w->lead.x = 0x30; break;
    }
}
void SetLead2(World *w, u8 dir) asm("SetSpawnOffsetGroup2");
void SetLead2(World *w, u8 dir) {
    switch (dir) {
    case 0: w->lead.y = 0; break;
    case 1: w->lead.y = -0x30; break;
    case 2: w->lead.y = 0x30; break;
    }
}
u8 GetLevelAssetIndexFromGameState(World *w) { return GetCurrentLevelAssetIndex(&w->level); }
char *GetLevelNameFromGameState(World *w) { return GetCurrentLevelDisplayName(&w->level); }
u8 GetStageIndexFromGameState(World *w) { return StageIndexOf(&w->level); }
LevelData *GetGameStateLevelContext(World *w) { return &w->level; }
u8 GetGameStateLayer1TintB(World *w) { return w->tint1[2]; }
u8 GetGameStateLayer1TintG(World *w) { return w->tint1[1]; }
u8 GetGameStateLayer1TintR(World *w) { return w->tint1[0]; }
u8 GetGameStateLayer0TintB(World *w) { return w->tint[2]; }
u8 GetGameStateLayer0TintG(World *w) { return w->tint[1]; }
u8 GetGameStateLayer0TintR(World *w) { return w->tint[0]; }
void SetGameStateGlideBossFlag(World *w, u8 on) { w->lookAhead = on; }
s32 GetGameStateWorldScale(World *w) { return w->worldScale; }
void SetGameStateWorldScale(World *w, s32 scale) { w->worldScale = scale; }
void StartScreenShakeFrom20(World *w) { w->shake = 20; }
void StartScreenShakeFrom29(World *w) { w->shake = 29; }
Point GetGameStateSpawnPoint(World *w) { return w->spawnPoint; }
void SetGameStateSpawnPoint(World *w, Point p) { w->spawnPoint = p; }
void SetGameStateFrameCounter(World *w, u32 frame) { w->frame = frame; }
u32 GetGameStateFrameCounter(World *w) { return w->frame; }
void SetGameStateEntityTypeTable(World *w, void *makers, u16 count) {
    w->makers = (MakeFn *)makers;
    w->makerCount = count;
}
void SetGameStateTileCollision(World *w, u8 *tiles, VramRect area) {
    w->attributes = tiles;
    w->attributeArea = area;
}
void SetGameStatePlayerHitbox(World *w, s16 x, s16 y) {
    w->look.x = x;
    w->look.y = y;
}
void SetGameStateCameraFollowDirection(World *w, u8 dir) { w->lookBehind = dir; }
void SetGameStateCameraModeFlags(World *w, u8 mode) { w->camLow = mode; }
void SetGameStateBounceActive(World *w, u8 on) { w->bouncing = on; }
Entity *GetGameStateSubject(World *w) { return w->subject; }
void SetGameStateSubject(World *w, Entity *e) { w->subject = e; }
void SetGameStatePlayer(World *w, Entity *e) { w->player = e; }
s16 GetGameStateCameraLimitY(World *w) { return w->levelBottom; }
s16 GetGameStateCameraLimitX(World *w) { return w->levelRight; }
void SetGameStateCameraLimitY(World *w, s16 v) { w->levelBottom = v; }
void SetGameStateCameraLimitX(World *w, s16 v) { w->levelRight = v; }
s16 GetGameStateCameraY(World *w) { return w->camY; }
s16 GetGameStateCameraX(World *w) { return w->camX; }
void SetGameStateCameraY(World *w, s16 v) { w->camY = v; }
void SetGameStateCameraX(World *w, s16 v) { w->camX = v; }
SolidNode *GetGameStateCollisionList(World *w) { return w->solids; }
void GameStateEmpty1(World *w) { }
void GameStateEmpty2(World *w) { }
}

/* EntityBase with its delete operator called, not inlined. */
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
