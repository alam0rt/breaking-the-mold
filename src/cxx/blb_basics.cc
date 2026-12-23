/*
 * The level: the sorted lists of what to update, draw and test for collisions,
 * the tile map lookup, and small accessors.
 *
 * @symbol __10EntityBases          InitMenuEntityWithVtable
 * @symbol _vt.10EntityBase         g_EntityVtable_LevelDestroy
 * @symbol _vt.5Lists               g_EntityVtable_SimpleDestruct
 * @symbol __5Lists                 InitEntityWithTable
 * @symbol _._5Lists                DestroyEntity
 * @symbol __9LevelData             PassThroughFunction
 * @symbol _._9LevelData            ConditionalDelete
 * @symbol __builtin_delete         builtin_delete
 * @symbol _vt.5Plain               g_EntityVtable_LevelDestroy
 * @symbol _._5Plain                EntityDestructor_Simple2
 * @symbol __dl__5PlainPvUi         FreeEntityNoTeardown_80025964
 */
#include "world.hh"
#include "events.hh"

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
Lists::Lists() : EntityBase(0) { }
Lists::~Lists() {
    FreeTileState();
    FreePalettes();
    FreeSpawns();
    FreeLists();
    if (spawnBuffer) FreeBuffer(spawnBuffer);
}
void Lists::FreeTileState() {
    HEAP->busy = 0;
    if (tileState) {
        FreeFromHeap(g_pBlbHeapBase, tileState, 0, 0);
        tileState = 0;
        tileStateCount = 0;
    }
}
void Lists::Render() {
    if (newBackground) {
        Heap *heap = HEAP;
        u8 r = back[0], g = back[1], b = back[2];
        heap->r0 = r;
        heap->g0 = g;
        heap->b0 = b;
        heap->r1 = r;
        heap->g1 = g;
        heap->b1 = b;
        newBackground = 0;
    }
    EntityLink *u = updates;
    while (u) u = u->next;
    for (DrawLink *l = drawings; l; l = l->next) l->item->Draw();
}
extern "C" s32 EntityDestructCallback(Lists *w, u16 ev, Drawable *shape, EntityBase *e) {
    if (ev == EV_GAME) {
        w->removing = e;
        w->removingShape = shape;
    }
    return 0;
}
/* Lowest key first. */
void Lists::AddUpdate(EntityBase *e) {
    if (!updates) {
        EntityLink *n = new EntityLink;
        updates = n;
        n->next = 0;
        n->item = e;
    } else {
        EntityLink *l = updates, *prev = 0;
        u8 done = 0;
        s16 key = e->allocSize;
        while (l) {
            if (l->item->allocSize >= key) {
                EntityLink *n = new EntityLink;
                if (!prev) updates = n;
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
            EntityLink *n = new EntityLink;
            prev->next = n;
            n->next = 0;
            n->item = e;
        }
    }
}
/* Highest depth first. */
void Lists::AddDrawing(Drawable *d) {
    if (!drawings) {
        DrawLink *n = new DrawLink;
        drawings = n;
        n->next = 0;
        n->item = d;
    } else {
        DrawLink *l = drawings, *prev = 0;
        u8 done = 0;
        s16 depth = d->z;
        while (l) {
            if (l->item->z <= depth) {
                DrawLink *n = new DrawLink;
                if (!prev) drawings = n;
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
            DrawLink *n = new DrawLink;
            prev->next = n;
            n->next = 0;
            n->item = d;
        }
    }
}
void Lists::AddSolid(EntityBase *e) {
    if (!solids) {
        EntityLink *n = new EntityLink;
        solids = n;
        n->next = 0;
        n->item = e;
    } else {
        EntityLink *l = solids, *prev = 0;
        u8 done = 0;
        s16 key = e->allocSize;
        while (l) {
            if (l->item->allocSize >= key) {
                EntityLink *n = new EntityLink;
                if (!prev) solids = n;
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
            EntityLink *n = new EntityLink;
            prev->next = n;
            n->next = 0;
            n->item = e;
        }
    }
}
void Lists::AddSpawn(Spawn *s) {
    Spawn *copy = new Spawn;
    *copy = *s;
    SpawnLink *l = new SpawnLink;
    l->next = spawns;
    l->item = copy;
    spawns = l;
}
void Lists::LinkSpawn(Spawn *s) {
    SpawnLink *l = new SpawnLink;
    l->next = spawns;
    l->item = s;
    spawns = l;
}
void Lists::Add(Placed *e) {
    AddUpdate(e);
    AddDrawing(e->ctx);
}
void Lists::AddLayer1(Layered *e) {
    AddUpdate(e);
    AddDrawing(e->shape);
}
void Lists::AddLayer2(Layered *e) {
    AddUpdate(e);
    AddDrawing(e->shape);
}
void Lists::AddLayer3(Layered *e) {
    AddUpdate(e);
    AddDrawing(e->shape);
}
void Lists::AddLayer4(Layered20 *e) {
    AddUpdate(e);
    AddDrawing(e->shape);
}
u8 Lists::RemoveUpdate(EntityBase *e) {
    EntityLink *prev = 0;
    for (EntityLink *l = updates; l; l = l->next) {
        if (l->item == e) {
            if (!prev) updates = l->next;
            else prev->next = l->next;
            FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
            return 1;
        }
        prev = l;
    }
    return 0;
}
u8 Lists::RemoveDrawing(Drawable *d) {
    DrawLink *prev = 0;
    for (DrawLink *l = drawings; l; l = l->next) {
        if (l->item == d) {
            if (!prev) drawings = l->next;
            else prev->next = l->next;
            FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
            return 1;
        }
        prev = l;
    }
    return 0;
}
void Lists::RemoveSolid(EntityBase *e) {
    EntityLink *prev = 0;
    for (EntityLink *l = solids; l; l = l->next) {
        if (l->item == e) {
            if (!prev) solids = l->next;
            else prev->next = l->next;
            FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
            return;
        }
        prev = l;
    }
}
void Lists::ChangeDepth(Drawable *d, s16 z) {
    RemoveDrawing(d);
    d->z = z;
    AddDrawing(d);
}
void Lists::Remove(Placed *e) {
#ifdef TARGET_PC
    /* CleanupRespawnEntities passes 0 for whatever stays. The PlayStation then
     * reads low memory and finds nothing to unlink; a PC would crash. */
    if (!e) return;
#endif
    RemoveSolid(e);
    RemoveDrawing(e->ctx);
    RemoveUpdate(e);
    delete e;
}
void Lists::ClearUpdates() {
    EntityLink *l;
    while (updates) {
        l = updates;
        updates = l->next;
        FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
    }
}
void Lists::ClearDrawings() {
    DrawLink *l;
    while (drawings) {
        l = drawings;
        drawings = l->next;
        FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
    }
}
void Lists::ClearSolids() {
    EntityLink *l;
    while (solids) {
        l = solids;
        solids = l->next;
        FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
    }
}
void Lists::FreeSpawns() {
    SpawnLink *l;
    while (spawns) {
        l = spawns;
        FreeFromHeap(g_pBlbHeapBase, l->item, 0, 0);
        spawns = l->next;
        FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
    }
}
void Lists::FreeLists() {
    ClearDrawings();
    ClearSolids();
    while (updates) {
        EntityLink *l = updates;
        updates = l->next;
        EntityBase *e = l->item;
        if (e->active) delete e;
        FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
    }
}
extern "C" {
u8 GetTileAttributeAtPosition(Lists *w, s16 px, s16 py) {
    if (w->tiles) {
        s32 sx = px >> 4, sy = py >> 4;
        s16 tx = sx - w->tileArea.x;
        s16 ty = sy - w->tileArea.y;
        if (tx >= 0 && tx < w->tileArea.w && ty >= 0 && ty < w->tileArea.h) {
            u8 *row = w->tiles + ty * w->tileArea.w;
            return row[tx];
        }
    }
    return 0;
}
u8 IsEntityOffScreen_EntityLoop(Lists *w, Rect *box) {
    u8 off = 0;
    if (box->r < w->camX - 16 || w->camX + HEAP->w + 16 < box->l
        || box->b < w->camY - 16 || w->camY + HEAP->h + 16 < box->t) off = 1;
    return off;
}
void LoadBGColorFromTileHeader(Lists *w) {
    u8 *c = GetTileHeaderPtr(&w->level);
    w->newBackground = 1;
    w->back[0] = c[0];
    w->back[1] = c[1];
    w->back[2] = c[2];
}
void LoadSecondaryColorFromTileHeader(Lists *w) {
    u8 *c = GetSecondaryColorPtr(&w->level);
    w->tint1[0] = c[0];
    w->tint1[1] = c[1];
    w->tint1[2] = c[2];
}
void InitPlayerSpawnPosition(Lists *w) {
    TilePos p = GetSpawnPosition(&w->level);
    w->spawn.x = p.x * 16 + 8;
    w->spawn.y = p.y * 16 + 15;
}
void GetEntitySpawnData(Lists *w, u16 layer, void **data, u16 *width) {
    *data = GetTilemapLayerDataPtr(&w->level, layer);
    *width = GetTilemapLayerWidth(&w->level, layer);
}
Point SetEntitySpawnData(Lists *w, u16 layer) { return CopyTilemapLayerIndex(&w->level, layer); }
void SetLead1(Lists *w, u8 dir) asm("SetSpawnOffsetGroup1");
void SetLead1(Lists *w, u8 dir) {
    switch (dir) {
    case 0: w->lead.x = 0; break;
    case 1: w->lead.x = -0x30; break;
    case 2: w->lead.x = 0x30; break;
    }
}
void SetLead2(Lists *w, u8 dir) asm("SetSpawnOffsetGroup2");
void SetLead2(Lists *w, u8 dir) {
    switch (dir) {
    case 0: w->lead.y = 0; break;
    case 1: w->lead.y = -0x30; break;
    case 2: w->lead.y = 0x30; break;
    }
}
u8 GetLevelAssetIndexFromGameState(Lists *w) { return GetCurrentLevelAssetIndex(&w->level); }
char *GetLevelNameFromGameState(Lists *w) { return GetCurrentLevelDisplayName(&w->level); }
u8 GetStageIndexFromGameState(Lists *w) { return StageIndexOf(&w->level); }
LevelData *GetGameStateLevelContext(Lists *w) { return &w->level; }
u8 GetGameStateLayer1TintB(Lists *w) { return w->tint1[2]; }
u8 GetGameStateLayer1TintG(Lists *w) { return w->tint1[1]; }
u8 GetGameStateLayer1TintR(Lists *w) { return w->tint1[0]; }
u8 GetGameStateLayer0TintB(Lists *w) { return w->tint0[2]; }
u8 GetGameStateLayer0TintG(Lists *w) { return w->tint0[1]; }
u8 GetGameStateLayer0TintR(Lists *w) { return w->tint0[0]; }
void SetGameStateGlideBossFlag(Lists *w, u8 on) { w->lookAhead = on; }
s32 GetGameStateWorldScale(Lists *w) { return w->scale; }
void SetGameStateWorldScale(Lists *w, s32 scale) { w->scale = scale; }
void StartScreenShakeFrom20(Lists *w) { w->shake = 20; }
void StartScreenShakeFrom29(Lists *w) { w->shake = 29; }
Point GetGameStateSpawnPoint(Lists *w) { return w->spawn; }
void SetGameStateSpawnPoint(Lists *w, Point p) { w->spawn = p; }
void SetGameStateFrameCounter(Lists *w, u32 frame) { w->frame = frame; }
u32 GetGameStateFrameCounter(Lists *w) { return w->frame; }
void SetGameStateEntityTypeTable(Lists *w, void *makers, u16 count) {
    w->makers = makers;
    w->makerCount = count;
}
void SetGameStateTileCollision(Lists *w, u8 *tiles, VramRect area) {
    w->tiles = tiles;
    w->tileArea = area;
}
void SetGameStatePlayerHitbox(Lists *w, s16 x, s16 y) {
    w->look.x = x;
    w->look.y = y;
}
void SetGameStateCameraFollowDirection(Lists *w, u8 dir) { w->camFollow = dir; }
void SetGameStateCameraModeFlags(Lists *w, u8 mode) { w->camMode = mode; }
void SetGameStateBounceActive(Lists *w, u8 on) { w->bouncing = on; }
Entity *GetGameStateSubject(Lists *w) { return w->subject; }
void SetGameStateSubject(Lists *w, Entity *e) { w->subject = e; }
void SetGameStatePlayer(Lists *w, Entity *e) { w->player = e; }
s16 GetGameStateCameraLimitY(Lists *w) { return w->limitY; }
s16 GetGameStateCameraLimitX(Lists *w) { return w->limitX; }
void SetGameStateCameraLimitY(Lists *w, s16 v) { w->limitY = v; }
void SetGameStateCameraLimitX(Lists *w, s16 v) { w->limitX = v; }
s16 GetGameStateCameraY(Lists *w) { return w->camY; }
s16 GetGameStateCameraX(Lists *w) { return w->camX; }
void SetGameStateCameraY(Lists *w, s16 v) { w->camY = v; }
void SetGameStateCameraX(Lists *w, s16 v) { w->camX = v; }
EntityLink *GetGameStateCollisionList(Lists *w) { return w->solids; }
void GameStateEmpty1(Lists *w) { }
void GameStateEmpty2(Lists *w) { }
}

/* EntityBase with its delete operator called, not inlined. */
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
