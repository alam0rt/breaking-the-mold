/*
 * The game on top of the level: leaving the body behind as a Phart Head,
 * pausing, and changing level.
 *
 * @symbol _vt.4Game           D_80012100
 * @symbol _._4Game            DestroyEntityAndFreeResources
 * @symbol _._5Lists           DestroyEntity
 */
#include "world.hh"
#include "asset_names.hh"

struct ZoneTint { u8 r, g, b; };
struct Game : Lists { ~Game(); };
extern "C" {
extern ZoneTint zoneTints[] asm("D_8009D9C0");
s32 PlaySoundEffect(u32 id, s32 pan, s32 flag);
void HidePauseMenuHUD(PauseMenu *m);
void ResumeAllVoicePitches();
}
Game::~Game() { if (pool) FreeFromHeap(g_pBlbHeapBase, pool, 0, 0); }
extern "C" {
void SaveCheckpointState(Game *g) {
    g->savedFrame = g->frame;
    g->savedUpdates = g->updates;
    g->worldFrozen = 1;
    g->camFrozen = 1;
    g->updates = 0;
    g->AddUpdate(g->subject);
}
void RestoreCheckpointEntities(Game *g) {
    g->worldFrozen = 0;
    g->camFrozen = 0;
    g->frame = g->savedFrame;
    g->RemoveUpdate(g->subject);
    EntityLink *l = g->updates;
    g->updates = g->savedUpdates;
    g->savedUpdates = 0;
    while (l) {
        EntityLink *done = l;
        g->AddUpdate(l->item);
        l = l->next;
        FreeFromHeap(g_pBlbHeapBase, done, sizeof *done, 0);
    }
}
u8 RemoveCheckpointEntityById(Game *g, EntityBase *e) {
    EntityLink *prev = 0;
    for (EntityLink *l = g->savedUpdates; l; l = l->next) {
        if (l->item == e) {
            if (!prev) g->savedUpdates = l->next;
            else prev->next = l->next;
            FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
            return 1;
        }
        prev = l;
    }
    return 0;
}
void PauseGameWithFadeOut(Game *g) {
    PlaySoundEffect(FX_BUTTON_UNPAUSE, 0xA0, 1);
    g->unpausing = 1;
    HidePauseMenuHUD(g->menu);
    g->pauseTimer = 22;
}
void SetNextLevelFlagWithFade(Game *g) {
    g->unpausing = 1;
    g->pauseTimer = 22;
    g->quit = 1;
}
void UnpauseGameAndRestoreEntities(Game *g) {
    ResumeAllVoicePitches();
    g->frame = g->pausedFrame;
    g->camFrozen = g->pausedFrozen;
    g->unpausing = 0;
    g->paused = 0;
    g->ClearUpdates();
    g->updates = g->pausedUpdates;
    g->pausedUpdates = 0;
    if (g->addPlayer) {
        g->AddUpdate(g->subject);
        g->addPlayer = 0;
    }
}
void ClearEntitiesAndFadeToBlack(Game *g) {
    g->deathShown = 1;
    g->newBackground = 1;
    g->back[0] = 0;
    g->back[1] = 0;
    g->back[2] = 0;
    g->RemoveUpdate(g->subject);
    g->FreeLists();
    g->Add(g->subject);
    g->keptSpawns = g->spawns;
    g->spawns = 0;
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
