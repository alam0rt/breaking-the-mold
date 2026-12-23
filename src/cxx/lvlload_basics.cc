/*
 * The game on top of the level: leaving the body behind as a Phart Head,
 * pausing, and changing level.
 *
 * @symbol _vt.9GameState           D_80012100
 * @symbol _._9GameState            DestroyEntityAndFreeResources
 * @symbol _._5World           DestroyEntity
 */
#include "game.hh"
#include "asset_names.hh"

struct ZoneTint { u8 r, g, b; };
extern "C" {
extern ZoneTint zoneTints[] asm("D_8009D9C0");
void HidePauseMenuHUD(Entity *hud);
void ResumeAllVoicePitches();
}
GameState::~GameState() { if (polygons) FreeFromHeap(g_pBlbHeapBase, polygons, 0, 0); }
void GameState::Freeze() {
    savedFrame = frame;
    savedTicking = ticking;
    worldFrozen = 1;
    camFrozen = 1;
    ticking = 0;
    AddTicking(subject);
}
void GameState::Unfreeze() {
    worldFrozen = 0;
    camFrozen = 0;
    frame = savedFrame;
    RemoveTicking(subject);
    TickNode *l = ticking;
    ticking = savedTicking;
    savedTicking = 0;
    while (l) {
        TickNode *done = l;
        AddTicking(l->item);
        l = l->next;
        FreeFromHeap(g_pBlbHeapBase, done, sizeof *done, 0);
    }
}
u8 GameState::KeepTicking(EntityBase *e) {
    TickNode *prev = 0;
    for (TickNode *l = savedTicking; l; l = l->next) {
        if (l->item == e) {
            if (!prev) savedTicking = l->next;
            else prev->next = l->next;
            FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
            return 1;
        }
        prev = l;
    }
    return 0;
}
void GameState::StartUnpause() {
    PlaySoundEffect(FX_BUTTON_UNPAUSE, 0xA0, 1);
    unpauseAtZero = 1;
    HidePauseMenuHUD(hud);
    pauseTimer = 22;
}
void GameState::QuitLevel() {
    unpauseAtZero = 1;
    pauseTimer = 22;
    quit = 1;
}
void GameState::Unpause() {
    ResumeAllVoicePitches();
    frame = pausedFrame;
    camFrozen = pausedFrozen;
    unpauseAtZero = 0;
    paused = 0;
    ClearTicking();
    ticking = pausedTicking;
    pausedTicking = 0;
    if (addPlayer) {
        AddTicking(subject);
        addPlayer = 0;
    }
}
void GameState::Clear() {
    deathShown = 1;
    newBackground = 1;
    back[0] = 0;
    back[1] = 0;
    back[2] = 0;
    RemoveTicking(subject);
    FreeLists();
    Add(subject);
    savedDefs = defs;
    defs = 0;
}
u8 GameState::ZoneTint(u8 zone, u8 *r, u8 *g, u8 *b) {
    if ((u8)(zone - 0x15) < 20) {
        u8 i = zone - 0x15;
        *r = zoneTints[i].r;
        *g = zoneTints[i].g;
        *b = zoneTints[i].b;
        return 1;
    }
    return 0;
}
