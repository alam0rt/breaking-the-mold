/*
 * Pausing, and the picture shown between levels.
 *
 * @symbol __6EntityUisssUc       InitEntitySprite
 */
#include "game.hh"
#include "asset_names.hh"
#include "screen.hh"

extern "C" {
void SaveAndMuteAllVoicePitches();
void ShowPauseMenuHUD(Entity *hud);
}

/* Only the pause menu and what must keep running stay on the tick list. */
void GameState::Pause() {
    SaveAndMuteAllVoicePitches();
    PlaySoundEffect(FX_BUTTON_PAUSE, 0xA0, 1);
    TickNode *before;
    pauseTimer = 22;
    unpauseAtZero = 0;
    paused = 1;
    pausedFrame = frame;
    pausedFrozen = camFrozen;
    camFrozen = 1;
    pausedTicking = ticking;
    ticking = 0;
    AddTicking(hud);
    before = 0;
    ShowPauseMenuHUD(hud);
    TickNode *gone = 0;
    TickNode *n = pausedTicking;
    while (1) {
        if (n == 0) return;
        if (n->item->mask == 0x10) {
            AddTicking((Entity *)n->item);
            if (!before) pausedTicking = n->next;
            else before->next = n->next;
            gone = n;
        } else {
            before = n;
        }
        n = n->next;
        if (gone) {
            FreeFromHeap(g_pBlbHeapBase, gone, 8, 0);
            gone = 0;
        }
    }
}

/* Draw one sprite by hand, outside the lists, before a level loads. */
void GameState::ShowLoadingPicture() {
    Entity *e = new Entity(SPR_LOADING_SPRITE, 30000, 160, 124, 0);
    e->SetXform(&Placed::FixedX);
    e->SetYform(&Placed::FixedY);
    e->ctx->SetColour(0x40, 0x40, 0x40);
    if (e->tick) (e->*(e->tick))();
    e->Place();
    e->Flush();
    e->ctx->Draw();
    DrawSync(0);
    e->Flush();
    DrawSync(0);
    SCREEN->SetBackground(0, 0, 0);
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    WaitForVBlankIfNeeded(g_pBlbHeapBase);
    delete e;
}
