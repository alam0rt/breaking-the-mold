/*
 * The heads-up display: counters that slide in from the edge of the screen when
 * they change, and the pause menu.
 */
#ifndef HUD_HH
#define HUD_HH
#include "screen.hh"
#include "game.hh"

/* Slides between a shown and a hidden height. */
struct HudItem : Entity {
    s16 toY, fromY, deltaY, shownY, hiddenY; /* 100 .. 108 */
    u8 duration, step; u16 timer;           /* 10A, 10B, 10C */
    u8 shown, arrived, gone, held;          /* 10E .. 111 */
    s32 Ignore(u16 ev, s32 arg, Entity *from) asm("StubReturnZero");
    void Tick() asm("EntityTick_PlatformRideIdle");
    void SlideIn() asm("PlatformRideStartUp");
    void SlideOut() asm("PlatformRideStartDown");
    void Stop() asm("PlatformRideComplete");
    HudItem(s16 px, s16 inY, s16 outY, u32 id, u8 share);
    /* Slide in while the timer runs or the item is held, then back out. */
    void Slide() {
        if ((timer || held) && !shown) EntitySetState(this, (TickFn)&HudItem::SlideIn);
        else if (!timer && !held && shown) EntitySetState(this, (TickFn)&HudItem::SlideOut);
        if (timer && !held) timer--;
    }
    void Move() asm("PlatformInterpolatePosition");
    void Wake() asm("func_80027210");
    void Hold() asm("func_80027234");
    void Release() asm("func_80027240");
    ~HudItem();
};
/* One decimal place of a counter that counts towards its new value. */
struct HudDigit : HudItem {
    u16 value, target, place; u8 countdown; s8 shift; u16 baseX; /* 114 .. 11C */
    void Tick() asm("EntityTick_DigitDisplayUpdate");
    void Show() asm("UpdateDigitDisplay");
    void CountTo(u16 n) { target = n; }
    void SetNow(u16 n) { value = n; }
    HudDigit(s16 px, s16 inY, s16 outY, u16 n, u16 unit, s8 s);
    ~HudDigit();
};
/* One of up to three pieces of a set. */
struct HudPiece : HudItem {
    u8 have, target, index, countdown;      /* 114 .. 117 */
    void Tick() asm("EntityTick_HUDItemUpdate");
    void Show() asm("UpdateHUDItemVisibility");
    void CountTo(u16 n) { target = n; }
    void SetNow(u16 n) { have = n; }
    HudPiece(s16 px, s16 inY, u32 id, u8 n, u8 i);
    ~HudPiece();
};
/* The green glow of the Phart Head. */
struct HudGlow : HudItem {
    void Tick() asm("PlatformOscillateWithBobbingTick");
    HudGlow();
    ~HudGlow();
};
/* The Universe Enema, which turns and wobbles. */
struct HudSpin : HudItem {
    void Tick() asm("PlatformOscillateWithRotationTick");
    HudSpin();
    ~HudSpin();
};
struct ColorOverlay : Drawable {
    u8 p10[0x34];
    HEAP_DELETE
    ColorOverlay(u8 r, u8 g, u8 b, s32 mode, s16 depth);
    ~ColorOverlay();
};
/* Darkens the screen behind the pause menu. */
struct HudShade : EntityBase {
    ColorOverlay *overlay; u8 on, p21[3];   /* 1C, 20 */
    HudShade();
    void Lift() { on = 1; overlay->visible = 0; }
    void Flush() asm("TriggerFadeTransition");
    ~HudShade();
    void Raise() asm("func_8002C528");
};
/* The words of the pause menu: PAUSED, CONTINUE, QUIT. */
struct PauseArt : Entity {
    u8 left, hidden;                        /* 100 */
    void Grow() asm("EntityTick_ScaleFadeOut");
    void Shrink() asm("EntityTick_ScaleFadeIn");
    void Appear() asm("SetEntityScaleFadeOut");
    void Vanish() asm("SetEntityScaleFadeIn");
    PauseArt(u32 *sprites, s16 py);
    ~PauseArt();
};
/* The counters, by the number EV_COUNTER gives. */
enum { HUD_PAUSE, HUD_CLAY, HUD_LIVES, HUD_BULLETS, HUD_ICONS_1970, HUD_SWIRLY_QS,
       HUD_PHOENIX_HANDS, HUD_PHART_HEADS, HUD_ENEMAS, HUD_WILLIES, HUD_HELD, HUD_GROUPS };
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
    void Tick() asm("HUD_UpdateVisibilityWrapper");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityCollision_HUDItemActivate");
    void PauseOn() asm("ShowPauseMenuHUD");
    void PauseOff() asm("HidePauseMenuHUD");
    void Refresh() asm("UpdateHUDEntityVisibility");
    void Light(u8 which, u8 level) { choices[which]->ctx->SetColour(level, level, level); }
    void MoveChoice() asm("ToggleMenuSelectionHighlight");
    s32 Choose() asm("ToggleMenuOptionState");
};
#endif
