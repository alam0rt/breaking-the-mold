/*
 * The results screen: rows of counters and the password as twelve letters.
 *
 * @symbol __6EntityUisssUc         InitEntitySprite
 * @symbol _vt.6Entity              g_EntityVtable_Destroyed
 * @symbol _vt.11ResultDigit        D_80011E74
 * @symbol _vt.13ResultsScreen      D_80011E54
 * @symbol __11ResultDigitPUsUsssUc InitHUDDigitDisplay
 * @symbol __13ResultsScreenP3PadUc CreateResultsScreenEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "results.hh"

extern "C" {
void BuildPasswordFromPlayerState(PlayerState *p, u8 *letters, u8 *count);
void MarkLevelCompleteAndClearCollectibles(PlayerState *p);
extern Point D_8009CB7C[12];
}

ResultDigit::ResultDigit(u16 *counter, u16 unit, s16 x, s16 y, u8 zero) : Entity(0xE4AC9451, 2000, x, y, 0) {
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    ctx->SetBlend(2);
    SetTick((TickFn)&ResultDigit::Tick);
    value = counter;
    place = unit;
    showZero = zero;
}

void ResultDigit::Tick() {
    u16 n = *value;
    if (place) n = n / place;
    SetAnimationFrameIndex(this, n % 10);
    if ((!*value && !showZero) || *value < place) ctx->visible = 0;
    else ctx->visible = 1;
    Update();
}

ResultsScreen::ResultsScreen(Pad *p, u8 last) : Entity(SPR_OPTION_PASSWORD_BUTTONS, 1000, 160, 120, 0) {
    delay = 300;
    sound = -1;
    ending = last;
    ctx->visible = 0;
    done = 0;
    step = 0;
    allocSize = 1000;
    pad = p;
    secretPoints = g_pPlayerState->secretsFound;
    secretsFound = g_pPlayerState->secretsFound;
    secrets = g_pPlayerState->secrets;
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&secretPoints, 0, 150, 60, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&secretPoints, 10, 140, 60, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&secretsFound, 0, 42, 60, 1));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&secretsFound, 10, 34, 60, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&secrets, 0, 75, 60, 1));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&secrets, 10, 67, 60, 0));
    levelPoints = g_pPlayerState->levelsDone;
    levelsDone = g_pPlayerState->levelsDone;
    levels = 17;
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&levelPoints, 0, 150, 80, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&levelPoints, 10, 140, 80, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&levelsDone, 0, 42, 80, 1));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&levelsDone, 10, 34, 80, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&levels, 0, 75, 80, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&levels, 10, 67, 80, 0));
    lifePoints = g_pPlayerState->lives;
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&lifePoints, 0, 150, 100, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&lifePoints, 10, 140, 100, 0));
    total = g_pPlayerState->total;
    newTotal = g_pPlayerState->total + secretPoints + lifePoints + levelPoints;
    if (!ending) g_pPlayerState->total = newTotal;
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&total, 0, 150, 120, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&total, 10, 140, 120, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&total, 100, 130, 120, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&total, 1000, 120, 120, 0));
    if (!ending) {
        u8 code[12];
        BuildPasswordFromPlayerState(g_pPlayerState, code, &letterCount);
        lettersShown = 0;
        for (u8 i = 0; i < 12; i++) {
            letters[i] = new Entity(SPR_OPTION_PASSWORD_BUTTONS, 2000, D_8009CB7C[i].x, D_8009CB7C[i].y, 0);
            letters[i]->SetXform(&Placed::FixedX);
            letters[i]->SetYform(&Placed::FixedY);
            AddEntityToSortedRenderList(g_pGameState, letters[i]);
            if (i < letterCount) SetAnimationFrameIndex(letters[i], code[i]);
            letters[i]->ctx->visible = 0;
            SetAnimationActive(letters[i], 0);
        }
    }
    if (ending) {
        if (g_pPlayerState->swirlyQTotal >= 48)
            AddEntityToSortedRenderList(g_pGameState, new Entity(0xAA0DA270, 1000, 0, 0, 0));
    }
    if (ending) {
        SetTick((TickFn)&ResultsScreen::AddSecrets);
        sound = PlaySoundEffect(0x121941C4, 160, 0);
    } else SetTick((TickFn)&ResultsScreen::Reveal);
    if (!ending) MarkLevelCompleteAndClearCollectibles(g_pPlayerState);
}
