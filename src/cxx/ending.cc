/*
 * The screen after each level: the letters of the password appear one by one,
 * then it waits for a button.
 */
#include "game.hh"
#include "asset_names.hh"
#include "results.hh"
extern "C" {
extern char D_800A603C[];
void FindSaveSlotByName(void *level, char *name);
}
void ResultsScreen::Reveal() {
    if ((g_pGameState->frame & 3) == 0) {
        if (lettersShown < letterCount) {
            PlaySoundEffect(FX_MENU_PASSWORD, 160, 0);
            letters[lettersShown]->ctx->visible = 1;
            lettersShown++;
        } else {
            wait = 60;
            SetTick((TickFn)&ResultsScreen::Pause);
        }
    }
    Tick();
}

void ResultsScreen::Tick() {
    u8 restart = 0;
    u8 secret = 0;
    if (delay) delay--;
    if (pad->pressed & 0x800) {
        if (done) restart = 1;
        else Skip();
    } else if ((pad->pressed & 0x10) && ending && g_pPlayerState->swirlyQTotal >= 48) {
        if (done) {
            restart = 0;
            secret = 1;
        } else Skip();
    }
    if (!delay) {
        if (restart) {
            g_pGameState->nextLevel = 99;
            if (ending) initPlayerState(g_pPlayerState);
        } else if (secret) {
            FindSaveSlotByName(&g_pGameState->level, D_800A603C);
            g_pGameState->nextLevel = 99;
        }
    }
    EntityUpdateCallback(this);
}

void ResultsScreen::Skip() {
    done = 1;
    if (!ending) {
        SetTick((TickFn)&ResultsScreen::SlideOut);
        PlaySoundEffect(0x02990901, 160, 0);
        u8 i = 0;
        while (1) {
            if (i >= letterCount) break;
            letters[i]->ctx->visible = 1;
            i++;
        }
    } else SetTick((TickFn)&ResultsScreen::Tick);
    secretPoints = 0;
    levelPoints = 0;
    lifePoints = 0;
    total = newTotal;
    StopSPUVoice(sound);
    sound = -1;
    PlaySoundEffect(FX_PICKUP_PRESENT_BALL, 160, 0);
}
