/*
 * A level: the things in it, its tiles and its camera. GameState, which adds the
 * rules of the game, is in game.hh.
 *
 * Names are guesses; layouts mirror include/Game/, which this must be kept in
 * step with. Inline methods must be defined before the methods that use them,
 * or gcc emits a call.
 */
#ifndef WORLD_HH
#define WORLD_HH
#include "entity.hh"
#include "audio.hh"
#include "layers.hh"
#include "level_data.hh"

struct BigLayer; struct MidLayer; struct SmallLayer; struct World;
/* Where and what to spawn, from the level data. */
/* One link of a list. */
template <class T> struct Link {
    Link *next; T *item;
    void *operator new(u32 size) { return AllocateFromHeap(g_pBlbHeapBase, size, 1, 0); }
};
/* One object of a level file. flags: 1 = made, 2 = added by the game. */
struct SpawnDef {
    Rect area; s16 x, y; s32 group; u16 once, type; u8 layer, channel, flags; /* 00, 08, 0C, 10, 14 */
    void *operator new(u32 size) { return AllocateFromHeap(g_pBlbHeapBase, size, 1, 0); }
};
typedef Link<EntityBase> TickNode;
typedef Link<Entity> SolidNode;
typedef Link<Drawable> DrawNode;
typedef Link<SpawnDef> DefNode;
typedef void (World::*MakeFn)(SpawnDef *);
struct Zone { Rect area; u32 kind; s32 arg; };
/* The level: what is in it, and in which order it is updated, drawn and
   tested for collisions. 800104CC and 80012100 share Flush, but each uses its
   own file's empty Place. */
struct World : EntityBase {
    TickNode *ticking; DrawNode *drawing;   /* 1C, 20 */
    SolidNode *solids; DefNode *defs;       /* 24, 28 */
    Entity *subject, *player;               /* 2C */
    EntityBase *removing;                   /* 34 */
    Drawable *removingShape;                /* 38: 0 = an Entity, 1 = none */
    u8 *buffer, *header;                    /* 3C */
    s16 camX, camY, levelRight, levelBottom; s32 camVelX, camVelY; Point lastSeen; /* 44, 4C, 54 */
    u8 limitLeft, limitTop, limitRight, limitBottom; u16 camSubX, camSubY; /* 58, 5C */
    u8 bouncing, camLow, lookBehind, camFrozen; Point look; /* 60, 64 */
    u8 *attributes; VramRect attributeArea; /* 68: what each tile of the level is */
    Zone *zones; u16 zoneCount;             /* 74 */
    MakeFn *makers; u16 makerCount;         /* 7C: by SpawnDef::type */
    LevelData level;                        /* 84 */
    u16 tileCount; TileInfo *tiles; u32 frame; /* 104 */
    struct AnimatedPalette **palettes; u8 paletteCount; /* 110 */
    Point spawnPoint; u8 shake, p11B; s32 worldScale; Point lead; /* 116, 11A, 120 */
    u8 tint[3], tint1[3], lookAhead, p12B;  /* 124 */
    u32 magic; u8 newBackground, back[3];   /* 12C */

    World();
    ~World();
    void Flush();
    void ProcessRemoval();
    void PlaceEntities();
    void Render();
    void Add(Placed *e);
    void AddLayer(BigLayer *e);
    void AddLayer(MidLayer *e);
    void AddLayer(SmallLayer *e);
    void AddSprite(struct ScreenSprite *e);
    void AddTicking(EntityBase *e);
    void AddDrawing(Drawable *d);
    void AddSolid(EntityBase *e);
    void AddDefCopy(SpawnDef *s);
    void AddDef(SpawnDef *s);
    void Remove(Placed *e);
    u8 RemoveTicking(EntityBase *e);
    u8 RemoveDrawing(Drawable *d);
    void RemoveSolid(EntityBase *e);
    void ChangeDepth(Drawable *d, s16 z);
    void ClearTicking();
    void ClearDrawing();
    void ClearSolids();
    void ClearDefs();
    void FreeLists();
    void FreeTiles();
    void FreePalettes();
    s32 TileAt(s16 px, s16 py);
    void LoadBackColour();
    void LoadSecondColour();
    void LoadStart();
    Point SwitchMapAt(u16 layer);
    void SetLeadX(u8 dir);
    void SetLeadY(u8 dir);
    u8 Level();
    char *LevelId();
    u8 Stage();
    LevelData *Data();
    void LoadHeader();
    void TickAll();
    s32 Event(u16 ev, s32 arg, Entity *from);
    s32 SendAt(s16 x, s16 y, u16 mask, u16 ev, s32 arg, Entity *from);
    s32 SendInBox(Point a, Point b, u16 mask, u16 ev, s32 arg, Entity *from);
    void SendToAllAt(s16 x, s16 y, u16 mask, u16 ev, s32 arg, Entity *from);
    void SendToAllInBox(Point a, Point b, u16 mask, u16 ev, s32 arg, Entity *from);
    void SendToSubject(u16 mask, u16 ev, s32 arg, Entity *from);
    void SendToAll(u16 mask, u16 ev, s32 arg, Entity *from);
    u8 AnyAt(s16 x, s16 y, u16 mask);
    u8 AnyInBox(Point a, Point b, u16 mask);
    s32 SlowSpeed(s16 distance);
    s32 FallSpeed(s16 distance);
    s32 MoveSpeed(s16 distance);
    void MoveCamera();
    void PlaceCamera(s16 dx, s16 dy);
    void MakeNearObjects();
    void ForgetDead();
    u8 IsOffScreen(void *area);
    u8 FindZone(s16 x, s16 y, u32 *kind, s32 *arg);
    void MakeLayers();
    void LoadTileKinds();
    void LoadObjects();
    void MakeMovingTiles();
    void AddPalettes();
    void LoadTiles();
    void SwitchMap(u16 layer, void *data, void *width);
    /* What is written in the class. The compiler left a copy of each at the end of
       world.cc, so this is all of it, in its order. */
    SolidNode *Solids() { return solids; }
    void SetCameraX(s16 v) { camX = v; }
    void SetCameraY(s16 v) { camY = v; }
    s16 CameraX() { return camX; }
    s16 CameraY() { return camY; }
    void SetLevelRight(s16 v) { levelRight = v; }
    void SetLevelBottom(s16 v) { levelBottom = v; }
    s16 LevelRight() { return levelRight; }
    s16 LevelBottom() { return levelBottom; }
    void SetPlayer(Entity *e) { player = e; }
    void SetSubject(Entity *e) { subject = e; }
    Entity *Subject() { return subject; }
    void SetBouncing(u8 on) { bouncing = on; }
    void SetCamLow(u8 on) { camLow = on; }
    void SetLookBehind(u8 on) { lookBehind = on; }
    void SetLook(s16 x, s16 y) { look.x = x; look.y = y; }
    void SetTileKinds(u8 *kinds, VramRect area) { attributes = kinds; attributeArea = area; }
    void SetMakers(void *list, u16 count) { makers = (MakeFn *)list; makerCount = count; }
    u32 Frame() { return frame; }
    void SetFrame(u32 to) { frame = to; }
    void SetSpawnPoint(Point p) { spawnPoint = p; }
    Point SpawnPoint() { return spawnPoint; }
    void ShakeHard() { shake = 29; }
    void Shake() { shake = 20; }
    void SetScale(s32 scale) { worldScale = scale; }
    s32 Scale() { return worldScale; }
    void SetLookAhead(u8 on) { lookAhead = on; }
    u8 TintR() { return tint[0]; }
    u8 TintG() { return tint[1]; }
    u8 TintB() { return tint[2]; }
    u8 Tint1R() { return tint1[0]; }
    u8 Tint1G() { return tint1[1]; }
    u8 Tint1B() { return tint1[2]; }
};
/* The level being played. It is the GameState, which this file knows nothing of. */
extern "C" World *g_pWorld asm("g_pGameState");
static inline u8 StageIndex(World *const w) { return w->level.Stage(); }
/* The camera position as this layer depth sees it. */
static inline s16 ScrollX(Placed *const e) {
    if (e->parallax == 0x10000) return g_pWorld->camX;
    return (g_pWorld->camX * e->parallax) >> 16;
}
static inline s16 ScrollY(Placed *const e) {
    if (e->parallaxY == 0x10000) return g_pWorld->camY;
    return (g_pWorld->camY * e->parallaxY) >> 16;
}

#endif
