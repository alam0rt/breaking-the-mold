/*
 * Counting up on the results screen, and destructors and small functions of
 * the results screen and the menu.
 *
 * @symbol _vt.13ResultsScreen D_80011E54
 * @symbol _._13ResultsScreen  EndingEntityDestroyCallback_1E54
 * @symbol _vt.11ResultDigit   D_80011E74
 * @symbol _._11ResultDigit    EndingEntityDestroyCallback_1E74
 * @symbol _vt.8MenuLogo       D_80011EB4
 * @symbol _._8MenuLogo        EndingEntityDestroyCallback
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol _vt.5Plain          D_800120CC
 * @symbol _._5Plain           EndingEntityDestroyCallback_20CC
 * @symbol __dl__5PlainPvUi    FreeEntityNoTeardown_8007a120
 */
#include "game.hh"
#include "asset_names.hh"
#include "results.hh"
#include "menu.hh"
#include "cues.hh"

extern "C" u8 fadeSteps[] asm("D_8009CBBC");

void ResultsScreen::Pause() {
    if (--wait == 0) {
        SetTick((TickFn)&ResultsScreen::AddSecrets);
        sound = PlaySoundEffect(FX_UNNAMED_RESULTS_COUNT, 0xA0, 0);
    }
    Tick();
}
/* Everything found is added to the total, one point every four frames. */
void ResultsScreen::AddSecrets() {
    if (!(g_pGameState->frame & 3)) {
        if (secretPoints) { secretPoints--; total++; }
        else SetTick((TickFn)&ResultsScreen::AddLevels);
    }
    Tick();
}
void ResultsScreen::AddLevels() {
    if (!(g_pGameState->frame & 3)) {
        if (levelPoints) { levelPoints--; total++; }
        else SetTick((TickFn)&ResultsScreen::AddLives);
    }
    Tick();
}
void ResultsScreen::AddLives() {
    if (!(g_pGameState->frame & 3)) {
        if (lifePoints) { lifePoints--; total++; }
        else {
            StopSPUVoice(sound);
            sound = -1;
            PlaySoundEffect(FX_PICKUP_PRESENT_BALL, 0xA0, 0);
            done = 1;
            if (!ending) {
                SetTick((TickFn)&ResultsScreen::SlideOut);
                PlaySoundEffect(FX_UNNAMED_RESULTS_DONE, 0xA0, 0);
            } else SetTick((TickFn)&ResultsScreen::Tick);
        }
    }
    Tick();
}
void ResultsScreen::SlideOut() {
    x += fadeSteps[step];
    step++;
    if (step >= 32) {
        done = 1;
        SetTick((TickFn)&ResultsScreen::Tick);
    }
    Tick();
}

ResultsScreen::~ResultsScreen() { }
ResultDigit::~ResultDigit() { }
Pad *ResultsScreen::GetInput() { return pad; }
void ResultsScreen::SetInput(Pad *p) { pad = p; }
MenuLogo::~MenuLogo() { }
extern "C" void EndingNoopCallback_80079dec(void) { }
Pad *OptionsMenu::GetInput() { return pad; }
extern "C" void EndingNoopCallback_80079f90(void) { }
extern "C" void EndingNoopCallback_80079f98(void) { }
extern "C" void EndingNoopCallback_80079fa0(void) { }
extern "C" void EndingNoopCallback_80079fa8(void) { }
extern "C" void EndingNoopCallback_8007a0dc(void) { }
extern "C" void EndingNoopCallback_8007a0e4(void) { }

#include "plain.hh"
