/*
 * Small access functions of the game state. The game itself mostly reads the
 * fields directly, so nearly all of these are never called.
 *
 * @symbol _._5Plain      SpecialEntityDestroyCallback_2120
 * @symbol __dl__5PlainPvUi FreeSpecialEntity2120Memory
 * @symbol _vt.5Plain     D_80012120
 */
#include "game.hh"

extern "C" {
u16 GetLevelFlags(u8 *level);
s32 FindSaveSlotByName(u8 *level, u8 *name);
extern u8 saveName[] asm("D_800A608C");

void GetGameStateBgColor(GameState *gs, u8 *r, u8 *g, u8 *b) {
    *r = gs->resumeTint[0];
    *g = gs->resumeTint[1];
    *b = gs->resumeTint[2];
}
void SetGameStateBgColor(GameState *gs, u8 r, u8 g, u8 b) {
    gs->resumeTint[0] = r;
    gs->resumeTint[1] = g;
    gs->resumeTint[2] = b;
}
u8 GetGameStateReserved198(GameState *gs) { return gs->resumeMode; }
void SetGameStateReserved198(GameState *gs, u8 mode) { gs->resumeMode = mode; }
s32 FindSaveSlotForCurrentLevel(GameState *gs) { return FindSaveSlotByName(gs->level, saveName); }
void SetGameStateBossDefeatRecord(GameState *gs, u8 won, u8 target) {
    gs->bonusLevel = won;
    gs->bonusTarget = target;
}
u8 GetGameStateBossDefeated(GameState *gs) { return gs->bonusLevel; }
u8 GetLevelDebugFlag(GameState *gs) { return GetLevelFlags(gs->level) >> 15; }
u8 GetLevelShowHUDFlag(GameState *gs) { return (GetLevelFlags(gs->level) >> 14) & 1; }
u8 GetGameStateCheckpointActive(GameState *gs) { return gs->worldFrozen; }
void SetGameStateDemoReturnFlag(GameState *gs, u8 on) { gs->demo = on; }
void SetGameStateLevelActive(GameState *gs, u8 on) { gs->canPause = on; }
u8 GetGameStateSpawnFreezeFlag(GameState *gs) { return gs->resumed; }
void SetGameStateSpawnFreezeFlag(GameState *gs, u8 on) { gs->resumed = on; }
void SetGameStateAlternateEntityList(GameState *gs, void *list, u16 count) {
    gs->vehicleData = list;
    gs->pathCount = count;
}
Entity *GetGameStateHudEntityPtr(GameState *gs) { return gs->hud; }
u8 GetGameStateCheckpointPowerupState(GameState *gs) { return gs->resumeSmall; }
void SetGameStateCheckpointPowerupState(GameState *gs, u8 on) { gs->resumeSmall = on; }
void SetGameStateLevelClearPending(GameState *gs, u8 on) { gs->playerDead = on; }
u8 GetGameStateCheckpointRestorePending(GameState *gs) { return gs->freezeWorld; }
void SetGameStateCheckpointRestorePending(GameState *gs, u8 on) { gs->freezeWorld = on; }
void SetGameStateDirectLevelLoad(GameState *gs, u8 level) { gs->nextLevel = level; }
void SetGameStateAdvanceLevelFlag(GameState *gs, u8 on) { gs->levelOver = on; }
u8 GetLevelAutoScrollFlag(GameState *gs) { return (GetLevelFlags(gs->level) >> 11) & 1; }
void MainNoopCallback_8008283C() { }
void MainNoopCallback_80082844() { }
}
#include "plain.hh"
