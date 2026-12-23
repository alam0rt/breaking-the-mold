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
    void Flush() asm("World_Flush");
    void ProcessRemoval() asm("DeferredEntityRemoval");
    void PlaceEntities() asm("World_PlaceEntities");
    void Render() asm("RenderEntities");
    void Add(Placed *e) asm("AddEntityToSortedRenderList");
    void AddLayer(BigLayer *e) asm("AddLayerToRenderList_Standard");
    void AddLayer(MidLayer *e) asm("AddLayerToRenderList_Medium");
    void AddLayer(SmallLayer *e) asm("AddLayerToRenderList_Small");
    void AddSprite(struct ScreenSprite *e) asm("AddEntityToBothLists");
    void AddTicking(EntityBase *e) asm("World_AddTicking");
    void AddDrawing(Drawable *d) asm("AddToXPositionList");
    void AddSolid(EntityBase *e) asm("AddToUpdateQueue");
    void AddDefCopy(SpawnDef *s) asm("AddToEntityList");
    void AddDef(SpawnDef *s) asm("AddToEntityDefList");
    void Remove(Placed *e) asm("RemoveEntityFromAllLists");
    u8 RemoveTicking(EntityBase *e) asm("RemoveFromTickList");
    u8 RemoveDrawing(Drawable *d) asm("RemoveFromRenderList");
    void RemoveSolid(EntityBase *e) asm("RemoveEntityFromUpdateQueue");
    void ChangeDepth(Drawable *d, s16 z) asm("ChangeRenderZOrder");
    void ClearTicking() asm("ClearTickList");
    void ClearDrawing() asm("FreeEntityListA");
    void ClearSolids() asm("FreeEntityListB");
    void ClearDefs() asm("ClearEntityDefList");
    void FreeLists() asm("FreeEntityLists");
    void FreeTiles() asm("RemoveFromUpdateQueue");
    void FreePalettes() asm("World_FreePalettes");
    s32 TileAt(s16 px, s16 py) asm("GetTileAttributeAtPosition");
    void LoadBackColour() asm("LoadBGColorFromTileHeader");
    void LoadSecondColour() asm("LoadSecondaryColorFromTileHeader");
    void LoadStart() asm("InitPlayerSpawnPosition");
    Point SwitchMapAt(u16 layer) asm("SetEntitySpawnData");
    void SetLeadX(u8 dir) asm("World_SetLeadX");
    void SetLeadY(u8 dir) asm("World_SetLeadY");
    u8 Level() asm("GetLevelAssetIndexFromGameState");
    char *LevelId() asm("GetLevelNameFromGameState");
    u8 Stage() asm("GetStageIndexFromGameState");
    LevelData *Data() asm("GetGameStateLevelContext");
    void LoadHeader() asm("GameState_LoadHeader");
    void TickAll() asm("EntityTickLoopWithCamera");
    s32 Event(u16 ev, s32 arg, Entity *from) asm("EntityDestructCallback");
    s32 SendAt(s16 x, s16 y, u16 mask, u16 ev, s32 arg, Entity *from) asm("CheckPointCollisionAndNotify");
    s32 SendInBox(Point a, Point b, u16 mask, u16 ev, s32 arg, Entity *from) asm("DispatchEventToCollidingEntity");
    void SendToAllAt(s16 x, s16 y, u16 mask, u16 ev, s32 arg, Entity *from) asm("BroadcastPointCollision");
    void SendToAllInBox(Point a, Point b, u16 mask, u16 ev, s32 arg, Entity *from) asm("BroadcastBoxCollision");
    void SendToSubject(u16 mask, u16 ev, s32 arg, Entity *from) asm("GameState_SendToSubject");
    void SendToAll(u16 mask, u16 ev, s32 arg, Entity *from) asm("GameState_SendToAll");
    u8 AnyAt(s16 x, s16 y, u16 mask) asm("TestPointAgainstEntities");
    u8 AnyInBox(Point a, Point b, u16 mask) asm("CheckBoxCollision");
    s32 SlowSpeed(s16 distance) asm("GetCameraSpeedSlow");
    s32 FallSpeed(s16 distance) asm("GetCameraSpeedFalling");
    s32 MoveSpeed(s16 distance) asm("GetCameraSpeedMoving");
    void MoveCamera() asm("UpdateCameraPositionSmooth");
    void PlaceCamera(s16 dx, s16 dy) asm("SetCameraPositionDirect");
    void MakeNearObjects() asm("SpawnOnScreenEntities");
    void ForgetDead() asm("CleanupDeadEntities");
    u8 IsOffScreen(void *area) asm("IsEntityOffScreen_EntityLoop");
    u8 FindZone(s16 x, s16 y, u32 *kind, s32 *arg) asm("CheckTriggerZoneCollision");
    void MakeLayers() asm("InitLayersAndTileState");
    void LoadTileKinds() asm("GameState_LoadTileKinds");
    void LoadObjects() asm("GameState_LoadObjects");
    void MakeMovingTiles() asm("InitAnimatedTileEntities");
    void AddPalettes() asm("AddPreInitEntitiesToList");
    void LoadTiles() asm("LoadTileDataToVRAM");
    void SwitchMap(u16 layer, void *data, void *width) asm("GetEntitySpawnData");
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
extern "C" s32 PlaySoundEffect(u32 id, s32 pan, s32 force);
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
