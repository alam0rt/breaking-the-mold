/*
 * The heads-up display: counters that slide in from the edge of the screen when
 * they change, and the pause menu.
 */
#ifndef HUD_HH
#define HUD_HH
#include "screen.hh"
#include "game.hh"
#include "hud_groups.hh"
#include "effects.hh"

/* The words of the pause menu: PAUSED, CONTINUE, QUIT. */
struct PauseArt : Entity {
    u8 left, hidden;                        /* 100 */
    void Grow();
    void Shrink();
    void Appear();
    void Vanish();
    PauseArt(u32 *sprites, s16 py);
};
/* Slides between a shown and a hidden height. */
struct HudItem : Entity {
    s16 toY, fromY, deltaY, shownY, hiddenY; /* 100 .. 108 */
    u8 duration, step; u16 timer;           /* 10A, 10B, 10C */
    u8 shown, arrived, gone, held;          /* 10E .. 111 */
    void Tick();
    void SlideIn();
    void SlideOut();
    void Stop();
    HudItem(s16 px, s16 inY, s16 outY, u32 id, u8 share);
    void Move();
    void Wake();
    void Hold();
    void Release();
};
/* One decimal place of a counter that counts towards its new value. */
struct HudDigit : HudItem {
    u16 value, target, place; u8 countdown; s8 shift; u16 baseX; /* 114 .. 11C */
    void Tick();
    void Show();
    void CountTo(u16 n) { target = n; }
    void SetNow(u16 n) { value = n; }
    HudDigit(s16 px, s16 inY, s16 outY, u16 n, u16 unit, s8 s);
};
/* One of up to three pieces of a set. */
struct HudPiece : HudItem {
    u8 have, target, index, countdown;      /* 114 .. 117 */
    void Tick();
    void Show();
    void CountTo(u16 n) { target = n; }
    void SetNow(u16 n) { have = n; }
    HudPiece(s16 px, s16 inY, u32 id, u8 n, u8 i);
};
/* The green glow of the Phart Head. */
struct HudGlow : HudItem {
    void Tick();
    HudGlow();
};
/* The Universe Enema, which turns and wobbles. */
struct HudSpin : HudItem {
    void Tick();
    HudSpin();
};
/* Darkens the screen behind the pause menu. */
struct HudShade : EntityBase {
    Shade *overlay; u8 on;                  /* 1C, 20 */
    HudShade();
    void Flush();
    ~HudShade();
    void Raise();
};
struct Hud : EntityBase {
    Pad *pad;                               /* 1C */
    HudItem *clay; HudDigit *clayTens, *clayOnes; /* 20 */
    HudItem *life; HudDigit *lifeTens, *lifeOnes; /* 2C */
    HudItem *bullet; HudDigit *bulletTens, *bulletOnes; /* 38 */
    HudPiece *icons1970[3], *swirlyQs[3];   /* 44, 50 */
    HudItem *phoenixHand; HudDigit *phoenixTens, *phoenixOnes; /* 5C */
    HudItem *phartBody; HudGlow *phartHead; HudDigit *phartTens, *phartOnes; /* 68 */
    HudSpin *enema; HudDigit *enemaTens, *enemaOnes; /* 78 */
    HudItem *willie; HudDigit *willieTens, *willieOnes; /* 84 */
    HudShade *shade;                        /* 90 */
    PauseArt *title, *choices[2];           /* 94, 98 */
    u8 choice, asking, up[HUD_GROUPS];      /* A0, A1, A2: which groups are up */
    Hud(Pad *p);
    ~Hud();
    void Tick();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    void PauseOn();
    void PauseOff();
    void Refresh();
    void MoveChoice();
    s32 Choose();
};
#endif
