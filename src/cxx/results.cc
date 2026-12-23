/*
 * The results screen: rows of counters and the password as twelve letters.
 *
 * @symbol __6EntityUisssUc         InitEntitySprite
 * @symbol _vt.6Entity              g_EntityVtable_Destroyed
 * @symbol _vt.11ResultDigit        D_80011E74
 * @symbol _vt.13ResultsScreen      D_80011E54
 * @symbol __11ResultDigitPUsUsssUc InitHUDDigitDisplay
 * @symbol __13ResultsScreenPvUc    CreateResultsScreenEntity
 */
#include "game.hh"
#include "asset_names.hh"

extern "C" {
s32 PlaySoundEffect(u32 id, s32 pan, s32 flag);
void SetAnimationActive(Entity *e, u8 on);
void BuildPasswordFromPlayerState(PlayerState *p, u8 *letters, u8 *count);
void MarkLevelCompleteAndClearCollectibles(PlayerState *p);
extern Point D_8009CB7C[12];
}

/* One decimal place of a counter. */
struct ResultDigit : Entity {
    u16 *value, place; u8 showZero;         /* 100, 104, 106 */
    s16 WorldX(s16 v) asm("GetWorldPositionX");
    s16 WorldY(s16 v) asm("GetWorldPositionY");
    void Tick() asm("HUDDigitDisplayTickCallback");
    ResultDigit(u16 *counter, u16 unit, s16 x, s16 y, u8 zero);
    ~ResultDigit();
};
struct ResultsScreen : Entity {
    void *input; Entity *letters[12];       /* 100, 104 */
    u8 letter, letterCount;                 /* 134, 135 */
    u16 counts[9];                          /* 136 .. 146 */
    u8 p148, p149, p14A, p14B, final;       /* 14C */
    s32 sound; s16 delay;                   /* 150, 154 */
    void Reveal() asm("EndingCreditsRevealTick");
    void Scroll() asm("EndingCreditsScrollTick");
    ResultsScreen(void *pad, u8 last);
    ~ResultsScreen();
};

ResultDigit::ResultDigit(u16 *counter, u16 unit, s16 x, s16 y, u8 zero) : Entity(0xE4AC9451, 2000, x, y, 0) {
    SetXform((CoordFn)&ResultDigit::WorldX);
    SetYform((CoordFn)&ResultDigit::WorldY);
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

ResultsScreen::ResultsScreen(void *pad, u8 last) : Entity(SPR_OPTION_PASSWORD_BUTTONS, 1000, 160, 120, 0) {
    delay = 300;
    sound = -1;
    final = last;
    ctx->visible = 0;
    p149 = 0;
    p14A = 0;
    allocSize = 1000;
    input = pad;
    counts[0] = g_pPlayerState->p05;
    counts[1] = g_pPlayerState->p05;
    counts[2] = g_pPlayerState->p04;
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[0], 0, 150, 60, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[0], 10, 140, 60, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[1], 0, 42, 60, 1));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[1], 10, 34, 60, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[2], 0, 75, 60, 1));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[2], 10, 67, 60, 0));
    counts[6] = g_pPlayerState->p10;
    counts[3] = g_pPlayerState->p10;
    counts[4] = 17;
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[6], 0, 150, 80, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[6], 10, 140, 80, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[3], 0, 42, 80, 1));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[3], 10, 34, 80, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[4], 0, 75, 80, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[4], 10, 67, 80, 0));
    counts[5] = g_pPlayerState->lives;
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[5], 0, 150, 100, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[5], 10, 140, 100, 0));
    counts[7] = g_pPlayerState->total;
    counts[8] = g_pPlayerState->total + counts[0] + counts[5] + counts[6];
    if (!final) g_pPlayerState->total = counts[8];
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[7], 0, 150, 120, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[7], 10, 140, 120, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[7], 100, 130, 120, 0));
    AddEntityToSortedRenderList(g_pGameState, new ResultDigit(&counts[7], 1000, 120, 120, 0));
    if (!final) {
        u8 code[12];
        BuildPasswordFromPlayerState(g_pPlayerState, code, &letterCount);
        letter = 0;
        for (u8 i = 0; i < 12; i++) {
            letters[i] = new Entity(SPR_OPTION_PASSWORD_BUTTONS, 2000, D_8009CB7C[i].x, D_8009CB7C[i].y, 0);
            letters[i]->SetXform((CoordFn)&ResultDigit::WorldX);
            letters[i]->SetYform((CoordFn)&ResultDigit::WorldY);
            AddEntityToSortedRenderList(g_pGameState, letters[i]);
            if (i < letterCount) SetAnimationFrameIndex(letters[i], code[i]);
            letters[i]->ctx->visible = 0;
            SetAnimationActive(letters[i], 0);
        }
    }
    if (final) {
        if (g_pPlayerState->swirlyQTotal >= 48)
            AddEntityToSortedRenderList(g_pGameState, new Entity(0xAA0DA270, 1000, 0, 0, 0));
    }
    if (final) {
        SetTick((TickFn)&ResultsScreen::Scroll);
        sound = PlaySoundEffect(0x121941C4, 160, 0);
    } else SetTick((TickFn)&ResultsScreen::Reveal);
    if (!final) MarkLevelCompleteAndClearCollectibles(g_pPlayerState);
}
