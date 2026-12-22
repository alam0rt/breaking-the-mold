/*
 * Pausing, and the picture shown between levels.
 *
 * @symbol __6EntityUisssUc       InitEntitySprite
 */
#include "game.hh"

struct Heap { s16 w, h; u8 p04[0x19], r0, g0, b0; u8 p20[0x503D], r1, g1, b1;
    void SetBackground(u8 r, u8 g, u8 b) { r0 = r; g0 = g; b0 = b; r1 = r; g1 = g; b1 = b; }
};
#define HEAP ((Heap *)g_pBlbHeapBase)
struct PausedState {
    u8 p00[0x1C]; ListNode *ticking; u8 p20[0x43], camFrozen; u8 p64[0xA8]; u32 frame; u8 p110[0x3C]; Entity *hud; /* 1C, 63, 10C, 14C */
    u8 paused, unpauseAtZero, demo, p153; u32 savedFrame; u8 savedFrozen, p159[3]; ListNode *savedTicking; u8 pauseTimer; /* 150 .. 160 */
};
extern "C" {
void SaveAndMuteAllVoicePitches();
void PlaySoundEffect(u32 id, s32 pan, s32 flag);
void ShowPauseMenuHUD(Entity *hud);
void DrawSync(s32 mode);
void FlushDebugFontAndEndFrame(u8 *heap);
void WaitForVBlankIfNeeded(u8 *heap);
}

/* Only the pause menu and what must keep running stay on the tick list. */
extern "C" void PauseGameAndShowMenu(PausedState *gs) {
    SaveAndMuteAllVoicePitches();
    PlaySoundEffect(0x65281E40, 0xA0, 1);
    ListNode *before;
    gs->pauseTimer = 22;
    gs->unpauseAtZero = 0;
    gs->paused = 1;
    gs->savedFrame = gs->frame;
    gs->savedFrozen = gs->camFrozen;
    gs->camFrozen = 1;
    gs->savedTicking = gs->ticking;
    gs->ticking = 0;
    AddToZOrderList((GameState *)gs, gs->hud);
    before = 0;
    ShowPauseMenuHUD(gs->hud);
    ListNode *gone = 0;
    ListNode *n = gs->savedTicking;
    while (1) {
        if (n == 0) return;
        if (n->entity->mask == 0x10) {
            AddToZOrderList((GameState *)gs, n->entity);
            if (!before) gs->savedTicking = n->next;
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
    virtual void Decode();
    virtual void Upload();
};

/* Draw one sprite by hand, outside the lists, before a level loads. */
extern "C" void DisplayTransitionSprite(GameState *gs) {
    Picture *e = (Picture *)new Entity(0x8AB92024, 30000, 160, 124, 0);
    e->SetXform((CoordFn)&Picture::WorldX);
    e->SetYform((CoordFn)&Picture::WorldY);
    e->ctx->SetColour(0x40, 0x40, 0x40);
    if (e->tick) (e->*(e->tick))();
    e->Decode();
    e->Upload();
    e->ctx->Draw();
    DrawSync(0);
    e->Upload();
    DrawSync(0);
    HEAP->SetBackground(0, 0, 0);
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    WaitForVBlankIfNeeded(g_pBlbHeapBase);
    delete e;
}
