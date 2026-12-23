/*
 * Small access functions of the game state. The game itself mostly reads the
 * fields directly, so nearly all of these are never called.
 *
 * @symbol _._5Plain      SpecialEntityDestroyCallback_2120
 * @symbol __dl__5PlainPvUi FreeSpecialEntity2120Memory
 * @symbol _vt.5Plain     D_80012120
 */
#include "game.hh"

extern char saveName[] asm("D_800A608C");

void GameState::GetResumeTint(u8 *r, u8 *g, u8 *b) {
    *r = resumeTint[0];
    *g = resumeTint[1];
    *b = resumeTint[2];
}
void GameState::SetResumeTintTo(u8 r, u8 g, u8 b) {
    resumeTint[0] = r;
    resumeTint[1] = g;
    resumeTint[2] = b;
}
u8 GameState::ResumeMode() { return resumeMode; }
void GameState::SetResumeMode(u8 mode) { resumeMode = mode; }
void GameState::SeekEnding() { level.SeekMovie(saveName); }
void GameState::SetBonus(u8 won, u8 target) {
    bonusLevel = won;
    bonusTarget = target;
}
u8 GameState::IsBonus() { return bonusLevel; }
u8 GameState::HasSplashes() { return level.Splashes(); }
u8 GameState::HasDust() { return level.Dust(); }
u8 GameState::WorldFrozen() { return worldFrozen; }
void GameState::SetDemo(u8 on) { demo = on; }
void GameState::SetCanPause(u8 on) { canPause = on; }
u8 GameState::Resumed() { return resumed; }
void GameState::SetResumed(u8 on) { resumed = on; }
void GameState::SetPaths(void *list, u16 count) {
    paths = (PathDef *)list;
    pathCount = count;
}
Entity *GameState::GetHud() { return hud; }
u8 GameState::ResumeSmall() { return resumeSmall; }
void GameState::SetResumeSmall(u8 on) { resumeSmall = on; }
void GameState::SetPlayerDead(u8 on) { playerDead = on; }
u8 GameState::FreezeWorld() { return freezeWorld; }
void GameState::SetFreezeWorld(u8 on) { freezeWorld = on; }
void GameState::SetNextLevel(u8 level) { nextLevel = level; }
void GameState::SetLevelOver(u8 on) { levelOver = on; }
u8 GameState::FullSizeObjects() { return level.FullSizeObjects(); }
extern "C" void MainNoopCallback_8008283C() { }
extern "C" void MainNoopCallback_80082844() { }
#include "plain.hh"
