/*
 * The heads-up display: icons and counters that slide in from the screen edge.
 *
 * @symbol __6EntityUisssUc                  InitEntitySprite
 * @symbol __6EntityPUisss                   InitEntityWithSprite
 * @symbol __10EntityBases                   InitMenuEntityWithVtable
 * @symbol _vt.6Entity                       g_EntityVtable_Destroyed
 * @symbol _vt.10EntityBase                  D_8001060C
 * @symbol _vt.7HudItem                      D_800105CC
 * @symbol _vt.8HudDigit                     D_800105AC
 * @symbol _vt.8HudPiece                     D_8001058C
 * @symbol _vt.7HudGlow                      D_8001056C
 * @symbol _vt.7HudSpin                      D_8001054C
 * @symbol _vt.8PauseArt                     D_800105EC
 * @symbol _vt.3Hud                          D_8001050C
 * @symbol _vt.8HudShade                     D_8001052C
 * @symbol __8HudDigitsssUsUsSc              InitDigitDisplayEntity
 * @symbol __8HudPiecessUiUcUc               InitHUDItemEntity
 * @symbol __7HudGlow                        InitEntity_8c510186
 * @symbol __7HudSpin                        InitTimerDisplayEntity
 * @symbol __8HudShade                       InitFadeOverlayEntity
 * @symbol _._8HudShade                      EntityDestructor_RemoveFromRenderList
 * @symbol __12ColorOverlayUcUcUcis          InitColoredOverlayEntity
 * @symbol __3HudPv                          CreateMenuEntities
 * @symbol __7HudItemsssUiUc                 InitCountdownTimerEntity
 * @symbol __8PauseArtPUis                   InitLevelTitleEntity
 * @symbol _._3Hud                           EntityDestructor_DestroyAllChildEntities
 * @switch EntityCollision_HUDItemActivate   jtbl_8001062C
 * @const PlatformRideComplete               D_800A5988
 * @const PlatformRideStartUp                D_800A5990
 * @const PlatformRideStartDown              D_800A5998
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"

struct ScreenSize { s16 w, h; };
#define SCREEN ((ScreenSize *)g_pBlbHeapBase)
extern "C" {
void AddToZOrderList(GameState *gs, EntityBase *e);
void AddToXPositionList(GameState *gs, Drawable *d);
extern u32 D_8009B174[], D_8009B180[], D_8009B18C[];
}
/* This file owns the pointer, so it reaches it through $gp. */
PlayerState *g_pPlayerState = 0;

/* Slides between a shown and a hidden height. */
struct HudItem : Entity {
    s16 toY, fromY, deltaY, shownY, hiddenY; /* 100 .. 108 */
    u8 duration, step; u16 timer;           /* 10A, 10B, 10C */
    u8 shown, arrived, gone, held;          /* 10E .. 111 */
    s32 Ignore(u16 ev, s32 arg, Entity *from) asm("StubReturnZero");
    s16 WorldX(s16 v) asm("GetWorldPositionX");
    s16 WorldY(s16 v) asm("GetWorldPositionY");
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
struct HudGlow : HudItem {
    void Tick() asm("PlatformOscillateWithBobbingTick");
    HudGlow();
    ~HudGlow();
};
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
};
struct PauseArt : Entity {
    u8 p100, p101;
    void Grow() asm("EntityTick_ScaleFadeOut");
    void Shrink() asm("EntityTick_ScaleFadeIn");
    void Appear() asm("SetEntityScaleFadeOut");
    void Vanish() asm("SetEntityScaleFadeIn");
    PauseArt(u32 *sprites, s16 py);
    ~PauseArt();
};
struct Hud : EntityBase {
    void *input;                            /* 1C */
    HudItem *a[9], *b[3], *c[3], *d[13];    /* 20, 44, 50, 5C */
    HudShade *shade;                        /* 90 */
    PauseArt *e[3];                         /* 94 */
    u8 option, confirming, flags[11];       /* A0, A1, A2: which groups are up */
    void Tick() asm("HUD_UpdateVisibilityWrapper");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityCollision_HUDItemActivate");
    void PauseOn() asm("ShowPauseMenuHUD");
    void PauseOff() asm("HidePauseMenuHUD");
    void Refresh() asm("UpdateHUDEntityVisibility");
    Hud(void *pad);
    ~Hud();
};

PauseArt::PauseArt(u32 *sprites, s16 py) : Entity(sprites, 10010, 160, py) {
    SetXform((CoordFn)&HudItem::WorldX);
    SetYform((CoordFn)&HudItem::WorldY);
    active = 0;
    ctx->SetBlend(1);
    p101 = 1;
}

/* Grow to full size over twenty frames. */
void PauseArt::Grow() {
    p101 = 0;
    if (--p100) {
        SetSize(baseScaleX + 0xCCC);
    } else {
        SetSize(0x10000);
        SetTick((TickFn)&Entity::Update);
    }
    Update();
}
/* Shrink to nothing over twenty frames. */
void PauseArt::Shrink() {
    if (--p100) {
        SetSize(baseScaleX - 0xCCC);
    } else {
        SetSize(0);
        SetTick((TickFn)&Entity::Update);
        p101 = 1;
    }
    Update();
}
void PauseArt::Appear() {
    SetTick((TickFn)&PauseArt::Grow);
    SetSize(0);
    p100 = 20;
}
void PauseArt::Vanish() {
    SetTick((TickFn)&PauseArt::Shrink);
    SetSize(0x10000);
    p100 = 20;
}

HudItem::HudItem(s16 px, s16 inY, s16 outY, u32 id, u8 share) : Entity(id, 10000, px, outY, share) {
    SetEvent((EventFn)&HudItem::Ignore);
    SetTick((TickFn)&HudItem::Tick);
    SetXform((CoordFn)&HudItem::WorldX);
    SetYform((CoordFn)&HudItem::WorldY);
    active = 0;
    shown = 0;
    timer = 0;
    shownY = inY;
    hiddenY = outY;
    gone = 1;
    EntitySetState(this, (TickFn)&HudItem::Stop);
    held = 0;
}

void HudItem::Tick() {
    Update();
    Slide();
}

/* Halve the distance left each frame, slow at both ends. */
void HudItem::Move() {
    step++;
    if (step > duration) {
        y = toY;
        ProcessQueue();
    } else {
        u8 half = duration >> 1;
        if (step <= half) y = fromY + (deltaY >> (half - step + 1));
        else y = fromY + (deltaY - (deltaY >> (step - half + 1)));
    }
}
void HudItem::SlideIn() {
    arrived = 0;
    gone = 0;
    duration = 20;
    step = 0;
    fromY = y;
    toY = shownY;
    deltaY = toY - y;
    SetRender((TickFn)&HudItem::Move);
    shown = 1;
    SetQueued((TickFn)&HudItem::Stop);
}
void HudItem::SlideOut() {
    arrived = 0;
    gone = 0;
    duration = 20;
    step = 0;
    fromY = y;
    toY = hiddenY;
    deltaY = toY - y;
    SetRender((TickFn)&HudItem::Move);
    shown = 0;
    SetQueued((TickFn)&HudItem::Stop);
}
void HudItem::Stop() {
    SetRender(0);
    arrived = 1;
    if (!shown) gone = 1;
}

/* These three are inlined at every call; the copies here are never called. */
void HudItem::Wake() {
    gone = 0;
    if (timer < 120) timer = 120;
}
void HudItem::Hold() { held = 1; }
void HudItem::Release() {
    held = 0;
    timer = 0;
}

HudDigit::HudDigit(s16 px, s16 inY, s16 outY, u16 n, u16 unit, s8 s) : HudItem(px, inY, outY, 0xE2F188, 1) {
    baseX = px;
    shift = s;
    value = n;
    target = n;
    place = unit;
    SetTick((TickFn)&HudDigit::Tick);
    Show();
    countdown = 10;
}

void HudDigit::Tick() {
    if ((timer || held) && !shown) {
        countdown = 20;
        Show();
    }
    if (--countdown == 0) {
        countdown = 10;
        if (target > value) {
            value++;
            Show();
        } else if (value > target) {
            if (value > target + 10) value = target;
            else value--;
            Show();
        }
    }
    if (!place) {
        if (value < 10) x = baseX - shift;
        else x = baseX;
    }
    Update();
    Slide();
}

void HudDigit::Show() {
    u8 n;
    ctx->visible = 1;
    if (!place) n = value % 10;
    else {
        u32 v = (u8)(value / place);
        if (!v) ctx->visible = 0;
        n = v % 10;
    }
    SetAnimationFrameIndex(this, n);
    SetAnimationTargetFrameIndex(this, n);
    EntitySetRenderFlags(this, 0);
}

HudPiece::HudPiece(s16 px, s16 inY, u32 id, u8 n, u8 i) : HudItem(px, inY, -32, id, 1) {
    have = n;
    target = n;
    index = i;
    SetTick((TickFn)&HudPiece::Tick);
    Show();
    countdown = 10;
    pF6 = 0;
    ctx->seeThrough = 1;
}

void HudPiece::Tick() {
    if ((timer || held) && !shown) {
        countdown = 20;
        Show();
    }
    if (--countdown == 0) {
        countdown = 10;
        if (have < target) {
            have++;
            Show();
        } else if (have > target) {
            have--;
            Show();
        }
    }
    Update();
    Slide();
}

void HudPiece::Show() {
    if (have >= index + 1) ctx->seeThrough = 0;
    else ctx->seeThrough = 1;
}

HudGlow::HudGlow() : HudItem(24, 0x98, SCREEN->h + 32, SPR_PREFIX_FARTHEAD, 0) {
    SetTick((TickFn)&HudGlow::Tick);
    ctx->SetColour(0x20, 0x60, 0x30);
    ctx->SetBlend(3);
}

/* Up to 0x2000 and back, every 0x4000. */
static inline s32 Triangle(u32 v) {
    u32 t = v & 0x3FFF;
    if (t > 0x2000) t = 0x4000 - t;
    return t;
}

void HudGlow::Tick() {
    s32 frame = g_pGameState->frame;
    u16 t = frame;
    s16 turn = (frame << 4) & 0xFFF;
    rotation = turn;
    baseScaleX = Triangle(t << 9) + 0x10000;
    baseScaleY = Triangle(t << 8) + 0x10000;
    Update();
    Slide();
}

HudSpin::HudSpin() : HudItem(0x120, 0xC8, SCREEN->h + 32, SPR_PREFIX_UNIVERSE_ENEMA_1, 0) {
    ctx->z = 10010;
    SetTick((TickFn)&HudSpin::Tick);
    ctx->SetBlend(1);
}

void HudSpin::Tick() {
    s32 frame = g_pGameState->frame;
    u16 t = frame;
    s16 turn = (frame << 2) & 0xFFF;
    rotation = turn;
    baseScaleX = Triangle(t << 9) + 0x10000;
    baseScaleY = Triangle(t << 8) + 0x10000;
    Update();
    Slide();
}

HudShade::HudShade() : EntityBase(1100) {
    overlay = new ColorOverlay(32, 32, 32, 2, 9000);
    AddToXPositionList(g_pGameState, overlay);
    on = 0;
}

HudShade::~HudShade() {
    RemoveFromRenderList(g_pGameState, overlay);
    FreeFromHeap(g_pBlbHeapBase, overlay, 0, 0);
}
void HudShade::Flush() {
    if (on) g_pGameState->Send(EV_GAME, 1, (Entity *)this);
}

Hud::Hud(void *pad) : EntityBase(30000) {
    SpriteContext *sc;
    input = pad;
    SetTick((TickFn)&Hud::Tick);
    SetEvent((EventFn)&Hud::OnEvent);
    a[0] = new HudItem(24, 22, -32, SPR_OBJECT_BALL_COLLECT_ONE, 1);
    a[0]->ctx->SetBlend(1);
    a[1] = new HudDigit(37, 32, -32, g_pPlayerState->orbs, 10, 0);
    a[2] = new HudDigit(49, 32, -32, g_pPlayerState->orbs, 0, 12);
    a[3] = new HudItem(280, 15, -32, SPR_PREFIX_ONE_UP, 1);
    a[4] = new HudDigit(255, 32, -32, g_pPlayerState->lives, 10, 0);
    a[5] = new HudDigit(267, 32, -32, g_pPlayerState->lives, 0, 0);
    a[3]->pF6 = 0;
    sc = a[3]->ctx;
    sc->seeThrough = 0;
    a[6] = new HudItem(152, 22, -32, SPR_OBJECT_BALL_SHOOT, 1);
    a[6]->ctx->SetBlend(1);
    a[7] = new HudDigit(146, 40, -32, g_pPlayerState->bullets, 10, 0);
    a[8] = new HudDigit(158, 40, -32, g_pPlayerState->bullets, 0, 6);
    for (u8 i = 0; i < 3; i++) {
        b[i] = new HudPiece(96, i * 16 + 22, SPR_OBJECT_1970S_LEVEL, g_pPlayerState->icons1970, i);
        c[i] = new HudPiece(208, i * 20 + 28, SPR_OBJECT_CURLY_BONUS_EXIT, g_pPlayerState->swirlyQs, i);
    }
    d[0] = new HudItem(24, 200, SCREEN->h + 32, SPR_PROJECTILE_PHOENIX_FLY, 1);
    d[0]->SetSize(0x8000);
    d[1] = new HudDigit(37, 210, SCREEN->h + 32, g_pPlayerState->phoenixHands, 10, 0);
    d[2] = new HudDigit(49, 210, SCREEN->h + 32, g_pPlayerState->phoenixHands, 0, 12);
    d[4] = new HudGlow;
    d[3] = new HudItem(14, 136, SCREEN->h + 32, SPR_PREFIX_ONE_UP, 1);
    d[3]->pF6 = 0;
    sc = d[3]->ctx;
    sc->Setup(0, 0x20, 0x60, 0x30, 10010);
    d[5] = new HudDigit(37, 162, SCREEN->h + 32, g_pPlayerState->phartHeads, 10, 0);
    d[6] = new HudDigit(49, 162, SCREEN->h + 32, g_pPlayerState->phartHeads, 0, 12);
    d[7] = new HudSpin;
    d[8] = new HudDigit(255, 210, SCREEN->h + 32, g_pPlayerState->universeEnemas, 10, 0);
    d[9] = new HudDigit(267, 210, SCREEN->h + 32, g_pPlayerState->universeEnemas, 0, 0);
    d[10] = new HudItem(280, 136, SCREEN->h + 32, SPR_PREFIX_WILLIE, 1);
    d[11] = new HudDigit(255, 162, SCREEN->h + 32, g_pPlayerState->superWillies, 10, 0);
    d[12] = new HudDigit(267, 162, SCREEN->h + 32, g_pPlayerState->superWillies, 0, 0);
    e[0] = new PauseArt(D_8009B174, 120);
    e[1] = new PauseArt(D_8009B180, 120);
    e[2] = new PauseArt(D_8009B18C, 120);
    flags[1] = 0;
    flags[2] = 0;
    flags[3] = 0;
    flags[4] = 0;
    flags[5] = 0;
    flags[6] = 0;
    flags[7] = 0;
    flags[8] = 0;
    flags[9] = 0;
    flags[0] = 0;
    flags[10] = 0;
}

static inline void Hide(Entity *e) { RemoveFromRenderList(g_pGameState, e->ctx); }
static inline void Stop(Entity *e) { RemoveFromTickList(g_pGameState, e); }

void Hud::Tick() { Refresh(); }

/* Take away what has slid out; pass the counters on to what is still there. */
void Hud::Refresh() {
    if (flags[0] && e[0]->p101) {
        Hide(e[0]); Stop(e[0]);
        Hide(e[1]); Stop(e[1]);
        Hide(e[2]); Stop(e[2]);
        flags[0] = 0;
    }
    if (flags[1]) {
        if (a[0]->gone) {
            Hide(a[0]);
            Hide(a[1]);
            Hide(a[2]);
            Stop(a[0]);
            Stop(a[1]);
            Stop(a[2]);
            flags[1] = 0;
        } else {
            ((HudDigit *)a[1])->CountTo(g_pPlayerState->orbs);
            ((HudDigit *)a[2])->CountTo(g_pPlayerState->orbs);
        }
    }
    if (flags[2]) {
        if (a[3]->gone) {
            Hide(a[3]);
            Hide(a[4]);
            Hide(a[5]);
            Stop(a[3]);
            Stop(a[4]);
            Stop(a[5]);
            flags[2] = 0;
        } else {
            ((HudDigit *)a[4])->CountTo(g_pPlayerState->lives);
            ((HudDigit *)a[5])->CountTo(g_pPlayerState->lives);
        }
    }
    if (flags[3]) {
        if (a[6]->gone) {
            Hide(a[6]);
            Hide(a[7]);
            Hide(a[8]);
            Stop(a[6]);
            Stop(a[7]);
            Stop(a[8]);
            flags[3] = 0;
        } else {
            ((HudDigit *)a[7])->CountTo(g_pPlayerState->bullets);
            ((HudDigit *)a[8])->CountTo(g_pPlayerState->bullets);
        }
    }
    if (flags[4]) {
        if (b[0]->gone) {
            for (u8 i = 0; i < 3; i++) {
                Hide(b[i]);
                Stop(b[i]);
            }
            flags[4] = 0;
        } else {
            for (u8 i = 0; i < 3; i++) ((HudPiece *)b[i])->CountTo(g_pPlayerState->icons1970);
        }
    }
    if (flags[5]) {
        if (c[0]->gone) {
            for (u8 i = 0; i < 3; i++) {
                Hide(c[i]);
                Stop(c[i]);
            }
            flags[5] = 0;
        } else {
            for (u8 i = 0; i < 3; i++) ((HudPiece *)c[i])->CountTo(g_pPlayerState->swirlyQs);
        }
    }
    if (flags[6]) {
        if (d[0]->gone) {
            Hide(d[0]);
            Hide(d[1]);
            Hide(d[2]);
            Stop(d[0]);
            Stop(d[1]);
            Stop(d[2]);
            flags[6] = 0;
        } else {
            ((HudDigit *)d[1])->CountTo(g_pPlayerState->phoenixHands);
            ((HudDigit *)d[2])->CountTo(g_pPlayerState->phoenixHands);
        }
    }
    if (flags[7]) {
        if (d[3]->gone) {
            Hide(d[3]);
            Hide(d[4]);
            Hide(d[5]);
            Hide(d[6]);
            Stop(d[3]);
            Stop(d[4]);
            Stop(d[5]);
            Stop(d[6]);
            flags[7] = 0;
        } else {
            ((HudDigit *)d[5])->CountTo(g_pPlayerState->phartHeads);
            ((HudDigit *)d[6])->CountTo(g_pPlayerState->phartHeads);
        }
    }
    if (flags[8]) {
        if (d[7]->gone) {
            Hide(d[7]);
            Hide(d[8]);
            Hide(d[9]);
            Stop(d[7]);
            Stop(d[8]);
            Stop(d[9]);
            flags[8] = 0;
        } else {
            ((HudDigit *)d[8])->CountTo(g_pPlayerState->universeEnemas);
            ((HudDigit *)d[9])->CountTo(g_pPlayerState->universeEnemas);
        }
    }
    if (flags[9]) {
        if (d[10]->gone) {
            Hide(d[10]);
            Hide(d[11]);
            Hide(d[12]);
            Stop(d[10]);
            Stop(d[11]);
            Stop(d[12]);
            flags[9] = 0;
        } else {
            ((HudDigit *)d[11])->CountTo(g_pPlayerState->superWillies);
            ((HudDigit *)d[12])->CountTo(g_pPlayerState->superWillies);
        }
    }
}

/* A counter changed: bring its group in, or keep it in for longer. */
s32 Hud::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_COUNTER) {
        switch (arg) {
        case 1:
            if (!flags[1]) {
                AddEntityToSortedRenderList(g_pGameState, a[0]);
                AddEntityToSortedRenderList(g_pGameState, a[1]);
                AddEntityToSortedRenderList(g_pGameState, a[2]);
                flags[1] = 1;
            }
            a[0]->Wake();
            a[1]->Wake();
            a[2]->Wake();
            break;
        case 2:
            if (!flags[2]) {
                AddEntityToSortedRenderList(g_pGameState, a[3]);
                AddEntityToSortedRenderList(g_pGameState, a[4]);
                AddEntityToSortedRenderList(g_pGameState, a[5]);
                flags[2] = 1;
            }
            a[3]->Wake();
            a[4]->Wake();
            a[5]->Wake();
            break;
        case 3:
            if (!flags[3]) {
                AddEntityToSortedRenderList(g_pGameState, a[6]);
                AddEntityToSortedRenderList(g_pGameState, a[7]);
                AddEntityToSortedRenderList(g_pGameState, a[8]);
                flags[3] = 1;
            }
            a[6]->Wake();
            a[7]->Wake();
            a[8]->Wake();
            break;
        case 4:
            if (!flags[4]) {
                for (u8 i = 0; i < 3; i++) AddEntityToSortedRenderList(g_pGameState, b[i]);
                flags[4] = 1;
            }
            for (u8 i = 0; i < 3; i++) b[i]->Wake();
            break;
        case 5:
            if (!flags[5]) {
                for (u8 i = 0; i < 3; i++) AddEntityToSortedRenderList(g_pGameState, c[i]);
                flags[5] = 1;
            }
            for (u8 i = 0; i < 3; i++) c[i]->Wake();
            break;
        case 6:
            if (!flags[6]) {
                AddEntityToSortedRenderList(g_pGameState, d[0]);
                AddEntityToSortedRenderList(g_pGameState, d[1]);
                AddEntityToSortedRenderList(g_pGameState, d[2]);
                flags[6] = 1;
            }
            d[0]->Wake();
            d[1]->Wake();
            d[2]->Wake();
            break;
        case 7:
            if (!flags[7]) {
                AddEntityToSortedRenderList(g_pGameState, d[3]);
                AddEntityToSortedRenderList(g_pGameState, d[4]);
                AddEntityToSortedRenderList(g_pGameState, d[5]);
                AddEntityToSortedRenderList(g_pGameState, d[6]);
                flags[7] = 1;
            }
            d[3]->Wake();
            d[4]->Wake();
            d[5]->Wake();
            d[6]->Wake();
            break;
        case 8:
            if (!flags[8]) {
                AddEntityToSortedRenderList(g_pGameState, d[7]);
                AddEntityToSortedRenderList(g_pGameState, d[8]);
                AddEntityToSortedRenderList(g_pGameState, d[9]);
                flags[8] = 1;
            }
            d[7]->Wake();
            d[8]->Wake();
            d[9]->Wake();
            break;
        case 9:
            if (!flags[9]) {
                AddEntityToSortedRenderList(g_pGameState, d[10]);
                AddEntityToSortedRenderList(g_pGameState, d[11]);
                AddEntityToSortedRenderList(g_pGameState, d[12]);
                flags[9] = 1;
            }
            d[10]->Wake();
            d[11]->Wake();
            d[12]->Wake();
            break;
        }
    }
    return 0;
}

void Hud::PauseOn() {
    AddEntityToSortedRenderList(g_pGameState, e[0]);
    AddEntityToSortedRenderList(g_pGameState, e[1]);
    AddEntityToSortedRenderList(g_pGameState, e[2]);
    option = 0;
    confirming = 0;
    e[1]->ctx->SetColour(0x80, 0x80, 0x80);
    e[2]->ctx->SetColour(0x40, 0x40, 0x40);
    e[0]->Appear();
    e[1]->Appear();
    e[2]->Appear();
    flags[0] = 1;
    shade = new HudShade;
    AddToZOrderList(g_pGameState, shade);
    if (!flags[1]) {
        AddEntityToSortedRenderList(g_pGameState, a[0]);
        AddEntityToSortedRenderList(g_pGameState, a[1]);
        AddEntityToSortedRenderList(g_pGameState, a[2]);
        ((HudDigit *)a[1])->SetNow(g_pPlayerState->orbs);
        ((HudDigit *)a[2])->SetNow(g_pPlayerState->orbs);
        flags[1] = 1;
    } else {
        AddToZOrderList(g_pGameState, a[0]);
        AddToZOrderList(g_pGameState, a[1]);
        AddToZOrderList(g_pGameState, a[2]);
    }
    if (!flags[2]) {
        AddEntityToSortedRenderList(g_pGameState, a[3]);
        AddEntityToSortedRenderList(g_pGameState, a[4]);
        AddEntityToSortedRenderList(g_pGameState, a[5]);
        ((HudDigit *)a[4])->SetNow(g_pPlayerState->lives);
        ((HudDigit *)a[5])->SetNow(g_pPlayerState->lives);
        flags[2] = 1;
    } else {
        AddToZOrderList(g_pGameState, a[3]);
        AddToZOrderList(g_pGameState, a[4]);
        AddToZOrderList(g_pGameState, a[5]);
    }
    if (!flags[3]) {
        AddEntityToSortedRenderList(g_pGameState, a[6]);
        AddEntityToSortedRenderList(g_pGameState, a[7]);
        AddEntityToSortedRenderList(g_pGameState, a[8]);
        ((HudDigit *)a[7])->SetNow(g_pPlayerState->bullets);
        ((HudDigit *)a[8])->SetNow(g_pPlayerState->bullets);
        flags[3] = 1;
    } else {
        AddToZOrderList(g_pGameState, a[6]);
        AddToZOrderList(g_pGameState, a[7]);
        AddToZOrderList(g_pGameState, a[8]);
    }
    if (!flags[4]) {
        for (u8 i = 0; i < 3; i++) {
            AddEntityToSortedRenderList(g_pGameState, b[i]);
            ((HudPiece *)b[i])->SetNow(g_pPlayerState->icons1970);
        }
        flags[4] = 1;
    } else {
        for (u8 i = 0; i < 3; i++) AddToZOrderList(g_pGameState, b[i]);
    }
    if (!flags[5]) {
        for (u8 i = 0; i < 3; i++) {
            AddEntityToSortedRenderList(g_pGameState, c[i]);
            ((HudPiece *)c[i])->SetNow(g_pPlayerState->swirlyQs);
        }
        flags[5] = 1;
    } else {
        for (u8 i = 0; i < 3; i++) AddToZOrderList(g_pGameState, c[i]);
    }
    if (!flags[6]) {
        AddEntityToSortedRenderList(g_pGameState, d[0]);
        AddEntityToSortedRenderList(g_pGameState, d[1]);
        AddEntityToSortedRenderList(g_pGameState, d[2]);
        ((HudDigit *)d[1])->SetNow(g_pPlayerState->phoenixHands);
        ((HudDigit *)d[2])->SetNow(g_pPlayerState->phoenixHands);
        flags[6] = 1;
    } else {
        AddToZOrderList(g_pGameState, d[0]);
        AddToZOrderList(g_pGameState, d[1]);
        AddToZOrderList(g_pGameState, d[2]);
    }
    if (!flags[7]) {
        AddEntityToSortedRenderList(g_pGameState, d[3]);
        AddEntityToSortedRenderList(g_pGameState, d[4]);
        AddEntityToSortedRenderList(g_pGameState, d[5]);
        AddEntityToSortedRenderList(g_pGameState, d[6]);
        ((HudDigit *)d[5])->SetNow(g_pPlayerState->phartHeads);
        ((HudDigit *)d[6])->SetNow(g_pPlayerState->phartHeads);
        flags[7] = 1;
    } else {
        AddToZOrderList(g_pGameState, d[3]);
        AddToZOrderList(g_pGameState, d[4]);
        AddToZOrderList(g_pGameState, d[5]);
        AddToZOrderList(g_pGameState, d[6]);
    }
    if (!flags[8]) {
        AddEntityToSortedRenderList(g_pGameState, d[7]);
        AddEntityToSortedRenderList(g_pGameState, d[8]);
        AddEntityToSortedRenderList(g_pGameState, d[9]);
        ((HudDigit *)d[8])->SetNow(g_pPlayerState->universeEnemas);
        ((HudDigit *)d[9])->SetNow(g_pPlayerState->universeEnemas);
        flags[8] = 1;
    } else {
        AddToZOrderList(g_pGameState, d[7]);
        AddToZOrderList(g_pGameState, d[8]);
        AddToZOrderList(g_pGameState, d[9]);
    }
    if (!flags[9]) {
        AddEntityToSortedRenderList(g_pGameState, d[10]);
        AddEntityToSortedRenderList(g_pGameState, d[11]);
        AddEntityToSortedRenderList(g_pGameState, d[12]);
        ((HudDigit *)d[11])->SetNow(g_pPlayerState->superWillies);
        ((HudDigit *)d[12])->SetNow(g_pPlayerState->superWillies);
        flags[9] = 1;
    } else {
        AddToZOrderList(g_pGameState, d[10]);
        AddToZOrderList(g_pGameState, d[11]);
        AddToZOrderList(g_pGameState, d[12]);
    }
    a[0]->Hold();
    a[1]->Hold();
    a[2]->Hold();
    a[3]->Hold();
    a[4]->Hold();
    a[5]->Hold();
    a[6]->Hold();
    a[7]->Hold();
    a[8]->Hold();
    for (u8 i = 0; i < 3; i++) {
        b[i]->Hold();
        c[i]->Hold();
    }
    d[0]->Hold();
    d[1]->Hold();
    d[2]->Hold();
    d[3]->Hold();
    d[4]->Hold();
    d[5]->Hold();
    d[6]->Hold();
    d[7]->Hold();
    d[8]->Hold();
    d[9]->Hold();
    d[10]->Hold();
    d[11]->Hold();
    d[12]->Hold();
    flags[10] = 1;
}

void Hud::PauseOff() {
    shade->Lift();
    e[0]->Vanish();
    e[1]->Vanish();
    e[2]->Vanish();
    a[0]->Release();
    a[1]->Release();
    a[2]->Release();
    a[3]->Release();
    a[4]->Release();
    a[5]->Release();
    a[6]->Release();
    a[7]->Release();
    a[8]->Release();
    for (u8 i = 0; i < 3; i++) {
        b[i]->Release();
        c[i]->Release();
    }
    d[0]->Release();
    d[1]->Release();
    d[2]->Release();
    d[3]->Release();
    d[4]->Release();
    d[5]->Release();
    d[6]->Release();
    d[7]->Release();
    d[8]->Release();
    d[9]->Release();
    d[10]->Release();
    d[11]->Release();
    d[12]->Release();
    flags[10] = 0;
}

Hud::~Hud() {
    delete a[0];
    delete a[1];
    delete a[2];
    delete a[3];
    delete a[4];
    delete a[5];
    delete a[6];
    delete a[7];
    delete a[8];
    for (u8 i = 0; i < 3; i++) {
        delete b[i];
        delete c[i];
    }
    delete d[0];
    delete d[1];
    delete d[2];
    delete d[3];
    delete d[4];
    delete d[5];
    delete d[6];
    delete d[7];
    delete d[8];
    delete d[9];
    delete d[10];
    delete d[11];
    delete d[12];
    delete e[0];
    delete e[1];
    delete e[2];
}

extern "C" {
void ResetPlayerCollectibles(PlayerState *p) {
    g_pPlayerState->small = 0;
    p->powerups &= ~2;
    for (s16 i = 0; i < 10; i++) {
        if (p->worlds[i]) {
            p->p05++;
            p->worlds[i] = 0;
        }
    }
}
/* Take back what the player cannot have found yet. */
void ResetPlayerUnlocksByLevel(PlayerState *p, u8 level) {
    if (level < 3) {
        g_pPlayerState->phoenixHands = 0;
        g_pPlayerState->phartHeads = 0;
    }
    if (level < 10) g_pPlayerState->universeEnemas = 0;
    if (level < 13) g_pPlayerState->superWillies = 0;
}
}
