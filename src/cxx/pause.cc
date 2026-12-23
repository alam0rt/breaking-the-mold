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
extern "C" void PauseGameAndShowMenu(GameState *gs) {
    SaveAndMuteAllVoicePitches();
    PlaySoundEffect(FX_BUTTON_PAUSE, 0xA0, 1);
    TickNode *before;
    gs->pauseTimer = 22;
    gs->unpauseAtZero = 0;
    gs->paused = 1;
    gs->pausedFrame = gs->frame;
    gs->pausedFrozen = gs->camFrozen;
    gs->camFrozen = 1;
    gs->pausedTicking = gs->ticking;
    gs->ticking = 0;
    AddToZOrderList(gs, gs->hud);
    before = 0;
    ShowPauseMenuHUD(gs->hud);
    TickNode *gone = 0;
    TickNode *n = gs->pausedTicking;
    while (1) {
        if (n == 0) return;
        if (n->item->mask == 0x10) {
            AddToZOrderList(gs, (Entity *)n->item);
            if (!before) gs->pausedTicking = n->next;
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

struct Picture : Entity {
    s16 WorldX(s16 v) asm("GetWorldPositionX");
    s16 WorldY(s16 v) asm("GetWorldPositionY");
};

/* Draw one sprite by hand, outside the lists, before a level loads. */
extern "C" void DisplayTransitionSprite(GameState *gs) {
    Entity *e = new Entity(SPR_LOADING_SPRITE, 30000, 160, 124, 0);
    e->SetXform((CoordFn)&Picture::WorldX);
    e->SetYform((CoordFn)&Picture::WorldY);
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
