/*
 * The screen after each level.
 */
#ifndef RESULTS_HH
#define RESULTS_HH
#include "game.hh"

/* One decimal place of a counter. */
struct ResultDigit : Entity {
    u16 *value, place; u8 showZero;         /* 100, 104, 106 */
    void Tick() asm("HUDDigitDisplayTickCallback");
    ResultDigit(u16 *counter, u16 unit, s16 x, s16 y, u8 zero);
    ~ResultDigit();
};
/* Counts what was found into the total, and gives the password. After the last
 * level it is the ending instead. */
struct ResultsScreen : Entity {
    Pad *pad; Entity *letters[12];          /* 100, 104 */
    u8 lettersShown, letterCount;           /* 134 */
    /* What the digits on the screen show. The first column counts down to 0 as
     * it is added to the total. */
    u16 secretPoints, secretsFound, secrets, levelsDone, levels; /* 136 .. 13E */
    u16 lifePoints, levelPoints, total, newTotal; /* 140 .. 146 */
    u8 wait, done, step, p14B, ending, p14D[3]; /* 148 .. 14C */
    s32 sound; u16 delay;                   /* 150, 154 */
    ResultsScreen(Pad *p, u8 last);
    ~ResultsScreen();
    void Tick() asm("EndingTickCallback");
    void Reveal() asm("EndingCreditsRevealTick");
    void Pause() asm("EndingCreditsDelayTick");
    void AddSecrets() asm("EndingCreditsScrollTick");
    void AddLevels() asm("EndingCreditsScrollTick2");
    void AddLives() asm("EndingCreditsCompleteTick");
    void SlideOut() asm("EndingCreditsFadeOutTick");
    void Skip() asm("TriggerEndingSequence");
    Pad *GetInput() asm("GetEndingEntityStateValue_80079d74");
    void SetInput(Pad *p) asm("SetEndingEntityStateValue_80079d80");
};
#endif
