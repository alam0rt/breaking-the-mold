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
struct TileInfo { u16 tpage, clut; u8 u, v, semi, p07; };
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
    void AddSprite(struct LayerSprite *e) asm("AddEntityToBothLists");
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
    void SetAttributes(u8 *kinds, VramRect r) { attributes = kinds; attributeArea = r; }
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
    u8 Tint1B() asm("GetGameStateLayer1TintB");
    u8 Tint1G() asm("GetGameStateLayer1TintG");
    u8 Tint1R() asm("GetGameStateLayer1TintR");
    u8 TintB() asm("GetGameStateLayer0TintB");
    u8 TintG() asm("GetGameStateLayer0TintG");
    u8 TintR() asm("GetGameStateLayer0TintR");
    void SetLookAhead(u8 on) asm("SetGameStateGlideBossFlag");
    s32 Scale() asm("GetGameStateWorldScale");
    void SetScale(s32 scale) asm("SetGameStateWorldScale");
    void Shake() asm("StartScreenShakeFrom20");
    void ShakeHard() asm("StartScreenShakeFrom29");
    Point SpawnPoint() asm("GetGameStateSpawnPoint");
    void SetSpawnPoint(Point p) asm("SetGameStateSpawnPoint");
    void SetFrame(u32 frame) asm("SetGameStateFrameCounter");
    u32 Frame() asm("GetGameStateFrameCounter");
    void SetTileKinds(u8 *tiles, VramRect area) asm("SetGameStateTileCollision");
    void SetLook(s16 x, s16 y) asm("World_SetLook");
    void SetLookBehind(u8 dir) asm("SetGameStateCameraFollowDirection");
    void SetCamLow(u8 mode) asm("SetGameStateCameraModeFlags");
    void SetBouncing(u8 on) asm("SetGameStateBounceActive");
    Entity *Subject() asm("GetGameStateSubject");
    void SetSubject(Entity *e) asm("SetGameStateSubject");
    void SetPlayer(Entity *e) asm("SetGameStatePlayer");
    s16 LevelBottom() asm("GetGameStateCameraLimitY");
    s16 LevelRight() asm("GetGameStateCameraLimitX");
    void SetLevelBottom(s16 v) asm("SetGameStateCameraLimitY");
    void SetLevelRight(s16 v) asm("SetGameStateCameraLimitX");
    s16 CameraY() asm("GetGameStateCameraY");
    s16 CameraX() asm("GetGameStateCameraX");
    void SetCameraY(s16 v) asm("SetGameStateCameraY");
    void SetCameraX(s16 v) asm("SetGameStateCameraX");
    SolidNode *Solids() asm("GetGameStateCollisionList");
    void Nothing1() asm("GameStateEmpty1");
    void Nothing2() asm("GameStateEmpty2");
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
    s32 CamX() { return camX; }
    s32 CamY() { return camY; }
    u8 StageIndex() { return level.Stage(); }
    void SetMakers(void *makers, u16 count) asm("World_SetMakers");
};
/* The level being played. It is the GameState, which this file knows nothing of. */
extern "C" World *g_pWorld asm("g_pGameState");
/* The camera position as this layer depth sees it. */
inline s16 Placed::ScrollX() {
    if (parallax == 0x10000) return g_pWorld->camX;
    return (g_pWorld->camX * parallax) >> 16;
}
inline s16 Placed::ScrollY() {
    if (parallaxY == 0x10000) return g_pWorld->camY;
    return (g_pWorld->camY * parallaxY) >> 16;
}

#endif
