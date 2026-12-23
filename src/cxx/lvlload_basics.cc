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
GameState::~GameState() { if (pool) FreeFromHeap(g_pBlbHeapBase, pool, 0, 0); }
extern "C" {
void SaveCheckpointState(GameState *g) {
    g->savedFrame = g->frame;
    g->savedTicking = g->ticking;
    g->worldFrozen = 1;
    g->camFrozen = 1;
    g->ticking = 0;
    g->AddTicking(g->subject);
}
void RestoreCheckpointEntities(GameState *g) {
    g->worldFrozen = 0;
    g->camFrozen = 0;
    g->frame = g->savedFrame;
    g->RemoveTicking(g->subject);
    TickNode *l = g->ticking;
    g->ticking = g->savedTicking;
    g->savedTicking = 0;
    while (l) {
        TickNode *done = l;
        g->AddTicking(l->item);
        l = l->next;
        FreeFromHeap(g_pBlbHeapBase, done, sizeof *done, 0);
    }
}
u8 RemoveCheckpointEntityById(GameState *g, EntityBase *e) {
    TickNode *prev = 0;
    for (TickNode *l = g->savedTicking; l; l = l->next) {
        if (l->item == e) {
            if (!prev) g->savedTicking = l->next;
            else prev->next = l->next;
            FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
            return 1;
        }
        prev = l;
    }
    return 0;
}
void PauseGameWithFadeOut(GameState *g) {
    PlaySoundEffect(FX_BUTTON_UNPAUSE, 0xA0, 1);
    g->unpauseAtZero = 1;
    HidePauseMenuHUD(g->hud);
    g->pauseTimer = 22;
}
void SetNextLevelFlagWithFade(GameState *g) {
    g->unpauseAtZero = 1;
    g->pauseTimer = 22;
    g->quit = 1;
}
void UnpauseGameAndRestoreEntities(GameState *g) {
    ResumeAllVoicePitches();
    g->frame = g->pausedFrame;
    g->camFrozen = g->pausedFrozen;
    g->unpauseAtZero = 0;
    g->paused = 0;
    g->ClearTicking();
    g->ticking = g->pausedTicking;
    g->pausedTicking = 0;
    if (g->addPlayer) {
        g->AddTicking(g->subject);
        g->addPlayer = 0;
    }
}
void ClearEntitiesAndFadeToBlack(GameState *g) {
    g->deathShown = 1;
    g->newBackground = 1;
    g->back[0] = 0;
    g->back[1] = 0;
    g->back[2] = 0;
    g->RemoveTicking(g->subject);
    g->FreeLists();
    g->Add(g->subject);
    g->savedDefs = g->defs;
    g->defs = 0;
}
u8 HandleGenericTriggerZone(GameState *gs, u8 zone, u8 *r, u8 *g, u8 *b) {
    if ((u8)(zone - 0x15) < 20) {
        u8 i = zone - 0x15;
        *r = zoneTints[i].r;
        *g = zoneTints[i].g;
        *b = zoneTints[i].b;
        return 1;
    }
    return 0;
}
}
