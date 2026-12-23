/*
 * The level as an object: what is in it, and in which order it is updated,
 * drawn and tested for collisions. World in game.hh is the same thing with
 * other field names; the two are still to be merged.
 */
#ifndef WORLD_HH
#define WORLD_HH
#include "game.hh"

struct Heap { s16 w, h; u8 p04[0x19], r0, g0, b0; u8 p20[0x503D], r1, g1, b1; u8 p5060[0xA08A - 0x5060]; u16 busy; };
#define HEAP ((Heap *)g_pBlbHeapBase)

/* Has a second virtual function, which the update loop calls. */
struct Updated {
    u8 p00[0x18];
    virtual ~Updated();
    virtual void Run();
};
/* One link of a list; T has its sort key in it. */
template <class T> struct Link {
    Link *next; T *item;
    void *operator new(u32 size) { return AllocateFromHeap(g_pBlbHeapBase, size, 1, 0); }
};
typedef Link<EntityBase> EntityLink;
typedef Link<Drawable> DrawLink;
struct Spawn { u32 w[6]; void *operator new(u32 size) { return AllocateFromHeap(g_pBlbHeapBase, size, 1, 0); } };
typedef Link<Spawn> SpawnLink;
struct Layered : EntityBase { Drawable *shape; };             /* 1C */
struct Layered20 : EntityBase { s32 p1C; Drawable *shape; };  /* 20 */
struct TilePos { u16 x, y; };
struct LevelData { u32 p00[0x20]; LevelData(); ~LevelData(); };

struct Lists : EntityBase {
    EntityLink *updates;                    /* 1C */
    DrawLink *drawings;                     /* 20 */
    EntityLink *solids;                     /* 24 */
    SpawnLink *spawns;                      /* 28 */
    Entity *subject, *player;               /* 2C */
    EntityBase *removing;                   /* 34 */
    Drawable *removingShape;                /* 38: 0 = an Entity, 1 = none */
    u8 *spawnBuffer;                        /* 3C */
    void *header;                           /* 40 */
    s16 camX, camY, limitX, limitY;         /* 44 */
    u8 p4C[0x14];
    u8 bouncing, camLow, lookBehind, camFrozen;   /* 60 */
    Point look;                             /* 64 */
    u8 *tiles;                              /* 68 */
    VramRect tileArea;                      /* 6C */
    void *zones; u16 zoneCount;             /* 74 */
    void *makers; u16 makerCount;           /* 7C */
    LevelData level;                        /* 84 */
    u16 tileStateCount; void *tileState;    /* 104 */
    u32 frame;                              /* 10C */
    void *paletteGroups; u8 paletteGroupCount; /* 110 */
    Point spawn;                            /* 116 */
    u8 shake, p11B; s32 scale;              /* 11A */
    Point lead;                             /* 120 */
    u8 tint0[3], tint1[3], lookAhead, p12B; /* 124 .. 12A */
    s32 p12C;
    u8 newBackground, back[3];              /* 130 */
    /* What the player left behind on turning into a Phart Head. */
    EntityLink *savedUpdates; u32 savedFrame; /* 134 */
    SpawnLink *keptSpawns; Pad *pad;        /* 13C */
    u8 playerDead, deathShown, levelOver, quit, nextLevel, freezeWorld, worldFrozen, resumeSmall; /* 144 */
    struct PauseMenu *menu;                 /* 14C */
    u8 paused, unpausing, f152, f153;       /* 150 */
    u32 pausedFrame; u8 pausedFrozen, p159[3]; /* 154 */
    EntityLink *pausedUpdates;              /* 15C */
    u8 pauseTimer, p161[0xB];               /* 160 */
    void *pool;                             /* 16C */
    u8 p170[0x1D], addPlayer, p18E[2];      /* 18D */

    Lists();
    ~Lists();
    void FreeTileState() asm("RemoveFromUpdateQueue");
    void FreePalettes() asm("RemoveFromZOrderList");
    void FreeSpawns() asm("ClearEntityDefList");
    void FreeLists() asm("FreeEntityLists");
    void DoRemoval() asm("DeferredEntityRemoval");
    void Update() asm("EntityTickLoop");
    void Render() asm("RenderEntities");
    void AddUpdate(EntityBase *e) asm("AddToZOrderList");
    void AddDrawing(Drawable *d) asm("AddToXPositionList");
    void AddSolid(EntityBase *e) asm("AddToUpdateQueue");
    void AddSpawn(Spawn *s) asm("AddToEntityList");
    void LinkSpawn(Spawn *s) asm("AddToEntityDefList");
    void Add(Placed *e) asm("AddEntityToSortedRenderList");
    void AddLayer1(Layered *e) asm("AddLayerToRenderList_Standard");
    void AddLayer2(Layered *e) asm("AddLayerToRenderList_Medium");
    void AddLayer3(Layered *e) asm("AddLayerToRenderList_Small");
    void AddLayer4(Layered20 *e) asm("AddEntityToBothLists");
    u8 RemoveUpdate(EntityBase *e) asm("RemoveFromTickList");
    u8 RemoveDrawing(Drawable *d) asm("RemoveFromRenderList");
    void RemoveSolid(EntityBase *e) asm("RemoveEntityFromUpdateQueue");
    void ChangeDepth(Drawable *d, s16 z) asm("ChangeRenderZOrder");
    void Remove(Placed *e) asm("RemoveEntityFromAllLists");
    void ClearUpdates() asm("ClearTickList");
    void ClearDrawings() asm("FreeEntityListA");
    void ClearSolids() asm("FreeEntityListB");
};

#endif
