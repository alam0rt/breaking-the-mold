/*
 * The heads-up display: icons and counters that slide in from the screen edge.
 *
 * @symbol __6EntityUisssUc         InitEntitySprite
 * @symbol __6EntityPUisss          InitEntityWithSprite
 * @symbol __10EntityBases          InitMenuEntityWithVtable
 * @symbol _vt.6Entity              g_EntityVtable_Destroyed
 * @symbol _vt.10EntityBase         D_8001060C
 * @symbol _vt.7HudItem             D_800105CC
 * @symbol _vt.8HudDigit            D_800105AC
 * @symbol _vt.8HudPiece            D_8001058C
 * @symbol _vt.7HudGlow             D_8001056C
 * @symbol _vt.7HudSpin             D_8001054C
 * @symbol _vt.8PauseArt            D_800105EC
 * @symbol _vt.3Hud                 D_8001050C
 * @symbol _vt.8HudShade            D_8001052C
 * @symbol __8HudDigitsssUsUsSc     InitDigitDisplayEntity
 * @symbol __8HudPiecessUiUcUc      InitHUDItemEntity
 * @symbol __7HudGlow               InitEntity_8c510186
 * @symbol __7HudSpin               InitTimerDisplayEntity
 * @symbol __8HudShade              InitFadeOverlayEntity
 * @symbol _._8HudShade             EntityDestructor_RemoveFromRenderList
 * @symbol __12ColorOverlayUcUcUcis InitColoredOverlayEntity
 * @symbol __3HudP3Pad              CreateMenuEntities
 * @symbol __7HudItemsssUiUc        InitCountdownTimerEntity
 * @symbol __8PauseArtPUis          InitLevelTitleEntity
 * @symbol _._3Hud                  EntityDestructor_DestroyAllChildEntities
 * @switch EntityCollision_HUDItemActivate   jtbl_8001062C
 * @const PlatformRideComplete               D_800A5988
 * @const PlatformRideStartUp                D_800A5990
 * @const PlatformRideStartDown              D_800A5998
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "screen.hh"
#include "hud.hh"

extern "C" {
void AddToZOrderList(GameState *gs, EntityBase *e);
extern u32 D_8009B174[], D_8009B180[], D_8009B18C[];
}
/* This file owns the pointer, so it reaches it through $gp. */
PlayerState *g_pPlayerState = 0;

PauseArt::PauseArt(u32 *sprites, s16 py) : Entity(sprites, 10010, 160, py) {
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    active = 0;
    ctx->SetBlend(1);
    hidden = 1;
}

/* Grow to full size over twenty frames. */
void PauseArt::Grow() {
    hidden = 0;
    if (--left) {
        SetSize(baseScaleX + 0xCCC);
    } else {
        SetSize(0x10000);
        SetTick((TickFn)&Entity::Update);
    }
    Update();
}
/* Shrink to nothing over twenty frames. */
void PauseArt::Shrink() {
    if (--left) {
        SetSize(baseScaleX - 0xCCC);
    } else {
        SetSize(0);
        SetTick((TickFn)&Entity::Update);
        hidden = 1;
    }
    Update();
}
void PauseArt::Appear() {
    SetTick((TickFn)&PauseArt::Grow);
    SetSize(0);
    left = 20;
}
void PauseArt::Vanish() {
    SetTick((TickFn)&PauseArt::Shrink);
    SetSize(0x10000);
    left = 20;
}

HudItem::HudItem(s16 px, s16 inY, s16 outY, u32 id, u8 share) : Entity(id, 10000, px, outY, share) {
    SetEvent((EventFn)&HudItem::Ignore);
    SetTick((TickFn)&HudItem::Tick);
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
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

Hud::Hud(Pad *p) : EntityBase(30000) {
    SpriteContext *sc;
    pad = p;
    SetTick((TickFn)&Hud::Tick);
    SetEvent((EventFn)&Hud::OnEvent);
    clay = new HudItem(24, 22, -32, SPR_OBJECT_BALL_COLLECT_ONE, 1);
    clay->ctx->SetBlend(1);
    clayTens = new HudDigit(37, 32, -32, g_pPlayerState->orbs, 10, 0);
    clayOnes = new HudDigit(49, 32, -32, g_pPlayerState->orbs, 0, 12);
    life = new HudItem(280, 15, -32, SPR_PREFIX_ONE_UP, 1);
    lifeTens = new HudDigit(255, 32, -32, g_pPlayerState->lives, 10, 0);
    lifeOnes = new HudDigit(267, 32, -32, g_pPlayerState->lives, 0, 0);
    life->pF6 = 0;
    sc = life->ctx;
    sc->seeThrough = 0;
    bullet = new HudItem(152, 22, -32, SPR_OBJECT_BALL_SHOOT, 1);
    bullet->ctx->SetBlend(1);
    bulletTens = new HudDigit(146, 40, -32, g_pPlayerState->bullets, 10, 0);
    bulletOnes = new HudDigit(158, 40, -32, g_pPlayerState->bullets, 0, 6);
    for (u8 i = 0; i < 3; i++) {
        icons1970[i] = new HudPiece(96, i * 16 + 22, SPR_OBJECT_1970S_LEVEL, g_pPlayerState->icons1970, i);
        swirlyQs[i] = new HudPiece(208, i * 20 + 28, SPR_OBJECT_CURLY_BONUS_EXIT, g_pPlayerState->swirlyQs, i);
    }
    phoenixHand = new HudItem(24, 200, SCREEN->h + 32, SPR_PROJECTILE_PHOENIX_FLY, 1);
    phoenixHand->SetSize(0x8000);
    phoenixTens = new HudDigit(37, 210, SCREEN->h + 32, g_pPlayerState->phoenixHands, 10, 0);
    phoenixOnes = new HudDigit(49, 210, SCREEN->h + 32, g_pPlayerState->phoenixHands, 0, 12);
    phartHead = new HudGlow;
    phartBody = new HudItem(14, 136, SCREEN->h + 32, SPR_PREFIX_ONE_UP, 1);
    phartBody->pF6 = 0;
    sc = phartBody->ctx;
    sc->Setup(0, 0x20, 0x60, 0x30, 10010);
    phartTens = new HudDigit(37, 162, SCREEN->h + 32, g_pPlayerState->phartHeads, 10, 0);
    phartOnes = new HudDigit(49, 162, SCREEN->h + 32, g_pPlayerState->phartHeads, 0, 12);
    enema = new HudSpin;
    enemaTens = new HudDigit(255, 210, SCREEN->h + 32, g_pPlayerState->universeEnemas, 10, 0);
    enemaOnes = new HudDigit(267, 210, SCREEN->h + 32, g_pPlayerState->universeEnemas, 0, 0);
    willie = new HudItem(280, 136, SCREEN->h + 32, SPR_PREFIX_WILLIE, 1);
    willieTens = new HudDigit(255, 162, SCREEN->h + 32, g_pPlayerState->superWillies, 10, 0);
    willieOnes = new HudDigit(267, 162, SCREEN->h + 32, g_pPlayerState->superWillies, 0, 0);
    title = new PauseArt(D_8009B174, 120);
    choices[0] = new PauseArt(D_8009B180, 120);
    choices[1] = new PauseArt(D_8009B18C, 120);
    up[HUD_CLAY] = 0;
    up[HUD_LIVES] = 0;
    up[HUD_BULLETS] = 0;
    up[HUD_ICONS_1970] = 0;
    up[HUD_SWIRLY_QS] = 0;
    up[HUD_PHOENIX_HANDS] = 0;
    up[HUD_PHART_HEADS] = 0;
    up[HUD_ENEMAS] = 0;
    up[HUD_WILLIES] = 0;
    up[HUD_PAUSE] = 0;
    up[HUD_HELD] = 0;
}

static inline void Hide(Entity *e) { RemoveFromRenderList(g_pGameState, e->ctx); }
static inline void Stop(Entity *e) { RemoveFromTickList(g_pGameState, e); }

void Hud::Tick() { Refresh(); }

/* Take away what has slid out; pass the counters on to what is still there. */
void Hud::Refresh() {
    if (up[HUD_PAUSE] && title->hidden) {
        Hide(title); Stop(title);
        Hide(choices[0]); Stop(choices[0]);
        Hide(choices[1]); Stop(choices[1]);
        up[HUD_PAUSE] = 0;
    }
    if (up[HUD_CLAY]) {
        if (clay->gone) {
            Hide(clay);
            Hide(clayTens);
            Hide(clayOnes);
            Stop(clay);
            Stop(clayTens);
            Stop(clayOnes);
            up[HUD_CLAY] = 0;
        } else {
            clayTens->CountTo(g_pPlayerState->orbs);
            clayOnes->CountTo(g_pPlayerState->orbs);
        }
    }
    if (up[HUD_LIVES]) {
        if (life->gone) {
            Hide(life);
            Hide(lifeTens);
            Hide(lifeOnes);
            Stop(life);
            Stop(lifeTens);
            Stop(lifeOnes);
            up[HUD_LIVES] = 0;
        } else {
            lifeTens->CountTo(g_pPlayerState->lives);
            lifeOnes->CountTo(g_pPlayerState->lives);
        }
    }
    if (up[HUD_BULLETS]) {
        if (bullet->gone) {
            Hide(bullet);
            Hide(bulletTens);
            Hide(bulletOnes);
            Stop(bullet);
            Stop(bulletTens);
            Stop(bulletOnes);
            up[HUD_BULLETS] = 0;
        } else {
            bulletTens->CountTo(g_pPlayerState->bullets);
            bulletOnes->CountTo(g_pPlayerState->bullets);
        }
    }
    if (up[HUD_ICONS_1970]) {
        if (icons1970[0]->gone) {
            for (u8 i = 0; i < 3; i++) {
                Hide(icons1970[i]);
                Stop(icons1970[i]);
            }
            up[HUD_ICONS_1970] = 0;
        } else {
            for (u8 i = 0; i < 3; i++) icons1970[i]->CountTo(g_pPlayerState->icons1970);
        }
    }
    if (up[HUD_SWIRLY_QS]) {
        if (swirlyQs[0]->gone) {
            for (u8 i = 0; i < 3; i++) {
                Hide(swirlyQs[i]);
                Stop(swirlyQs[i]);
            }
            up[HUD_SWIRLY_QS] = 0;
        } else {
            for (u8 i = 0; i < 3; i++) swirlyQs[i]->CountTo(g_pPlayerState->swirlyQs);
        }
    }
    if (up[HUD_PHOENIX_HANDS]) {
        if (phoenixHand->gone) {
            Hide(phoenixHand);
            Hide(phoenixTens);
            Hide(phoenixOnes);
            Stop(phoenixHand);
            Stop(phoenixTens);
            Stop(phoenixOnes);
            up[HUD_PHOENIX_HANDS] = 0;
        } else {
            phoenixTens->CountTo(g_pPlayerState->phoenixHands);
            phoenixOnes->CountTo(g_pPlayerState->phoenixHands);
        }
    }
    if (up[HUD_PHART_HEADS]) {
        if (phartBody->gone) {
            Hide(phartBody);
            Hide(phartHead);
            Hide(phartTens);
            Hide(phartOnes);
            Stop(phartBody);
            Stop(phartHead);
            Stop(phartTens);
            Stop(phartOnes);
            up[HUD_PHART_HEADS] = 0;
        } else {
            phartTens->CountTo(g_pPlayerState->phartHeads);
            phartOnes->CountTo(g_pPlayerState->phartHeads);
        }
    }
    if (up[HUD_ENEMAS]) {
        if (enema->gone) {
            Hide(enema);
            Hide(enemaTens);
            Hide(enemaOnes);
            Stop(enema);
            Stop(enemaTens);
            Stop(enemaOnes);
            up[HUD_ENEMAS] = 0;
        } else {
            enemaTens->CountTo(g_pPlayerState->universeEnemas);
            enemaOnes->CountTo(g_pPlayerState->universeEnemas);
        }
    }
    if (up[HUD_WILLIES]) {
        if (willie->gone) {
            Hide(willie);
            Hide(willieTens);
            Hide(willieOnes);
            Stop(willie);
            Stop(willieTens);
            Stop(willieOnes);
            up[HUD_WILLIES] = 0;
        } else {
            willieTens->CountTo(g_pPlayerState->superWillies);
            willieOnes->CountTo(g_pPlayerState->superWillies);
        }
    }
}

/* A counter changed: bring its group in, or keep it in for longer. */
s32 Hud::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_COUNTER) {
        switch (arg) {
        case HUD_CLAY:
            if (!up[HUD_CLAY]) {
                AddEntityToSortedRenderList(g_pGameState, clay);
                AddEntityToSortedRenderList(g_pGameState, clayTens);
                AddEntityToSortedRenderList(g_pGameState, clayOnes);
                up[HUD_CLAY] = 1;
            }
            clay->Wake();
            clayTens->Wake();
            clayOnes->Wake();
            break;
        case HUD_LIVES:
            if (!up[HUD_LIVES]) {
                AddEntityToSortedRenderList(g_pGameState, life);
                AddEntityToSortedRenderList(g_pGameState, lifeTens);
                AddEntityToSortedRenderList(g_pGameState, lifeOnes);
                up[HUD_LIVES] = 1;
            }
            life->Wake();
            lifeTens->Wake();
            lifeOnes->Wake();
            break;
        case HUD_BULLETS:
            if (!up[HUD_BULLETS]) {
                AddEntityToSortedRenderList(g_pGameState, bullet);
                AddEntityToSortedRenderList(g_pGameState, bulletTens);
                AddEntityToSortedRenderList(g_pGameState, bulletOnes);
                up[HUD_BULLETS] = 1;
            }
            bullet->Wake();
            bulletTens->Wake();
            bulletOnes->Wake();
            break;
        case HUD_ICONS_1970:
            if (!up[HUD_ICONS_1970]) {
                for (u8 i = 0; i < 3; i++) AddEntityToSortedRenderList(g_pGameState, icons1970[i]);
                up[HUD_ICONS_1970] = 1;
            }
            for (u8 i = 0; i < 3; i++) icons1970[i]->Wake();
            break;
        case HUD_SWIRLY_QS:
            if (!up[HUD_SWIRLY_QS]) {
                for (u8 i = 0; i < 3; i++) AddEntityToSortedRenderList(g_pGameState, swirlyQs[i]);
                up[HUD_SWIRLY_QS] = 1;
            }
            for (u8 i = 0; i < 3; i++) swirlyQs[i]->Wake();
            break;
        case HUD_PHOENIX_HANDS:
            if (!up[HUD_PHOENIX_HANDS]) {
                AddEntityToSortedRenderList(g_pGameState, phoenixHand);
                AddEntityToSortedRenderList(g_pGameState, phoenixTens);
                AddEntityToSortedRenderList(g_pGameState, phoenixOnes);
                up[HUD_PHOENIX_HANDS] = 1;
            }
            phoenixHand->Wake();
            phoenixTens->Wake();
            phoenixOnes->Wake();
            break;
        case HUD_PHART_HEADS:
            if (!up[HUD_PHART_HEADS]) {
                AddEntityToSortedRenderList(g_pGameState, phartBody);
                AddEntityToSortedRenderList(g_pGameState, phartHead);
                AddEntityToSortedRenderList(g_pGameState, phartTens);
                AddEntityToSortedRenderList(g_pGameState, phartOnes);
                up[HUD_PHART_HEADS] = 1;
            }
            phartBody->Wake();
            phartHead->Wake();
            phartTens->Wake();
            phartOnes->Wake();
            break;
        case HUD_ENEMAS:
            if (!up[HUD_ENEMAS]) {
                AddEntityToSortedRenderList(g_pGameState, enema);
                AddEntityToSortedRenderList(g_pGameState, enemaTens);
                AddEntityToSortedRenderList(g_pGameState, enemaOnes);
                up[HUD_ENEMAS] = 1;
            }
            enema->Wake();
            enemaTens->Wake();
            enemaOnes->Wake();
            break;
        case HUD_WILLIES:
            if (!up[HUD_WILLIES]) {
                AddEntityToSortedRenderList(g_pGameState, willie);
                AddEntityToSortedRenderList(g_pGameState, willieTens);
                AddEntityToSortedRenderList(g_pGameState, willieOnes);
                up[HUD_WILLIES] = 1;
            }
            willie->Wake();
            willieTens->Wake();
            willieOnes->Wake();
            break;
        }
    }
    return 0;
}

void Hud::PauseOn() {
    AddEntityToSortedRenderList(g_pGameState, title);
    AddEntityToSortedRenderList(g_pGameState, choices[0]);
    AddEntityToSortedRenderList(g_pGameState, choices[1]);
    choice = 0;
    asking = 0;
    choices[0]->ctx->SetColour(0x80, 0x80, 0x80);
    choices[1]->ctx->SetColour(0x40, 0x40, 0x40);
    title->Appear();
    choices[0]->Appear();
    choices[1]->Appear();
    up[HUD_PAUSE] = 1;
    shade = new HudShade;
    AddToZOrderList(g_pGameState, shade);
    if (!up[HUD_CLAY]) {
        AddEntityToSortedRenderList(g_pGameState, clay);
        AddEntityToSortedRenderList(g_pGameState, clayTens);
        AddEntityToSortedRenderList(g_pGameState, clayOnes);
        clayTens->SetNow(g_pPlayerState->orbs);
        clayOnes->SetNow(g_pPlayerState->orbs);
        up[HUD_CLAY] = 1;
    } else {
        AddToZOrderList(g_pGameState, clay);
        AddToZOrderList(g_pGameState, clayTens);
        AddToZOrderList(g_pGameState, clayOnes);
    }
    if (!up[HUD_LIVES]) {
        AddEntityToSortedRenderList(g_pGameState, life);
        AddEntityToSortedRenderList(g_pGameState, lifeTens);
        AddEntityToSortedRenderList(g_pGameState, lifeOnes);
        lifeTens->SetNow(g_pPlayerState->lives);
        lifeOnes->SetNow(g_pPlayerState->lives);
        up[HUD_LIVES] = 1;
    } else {
        AddToZOrderList(g_pGameState, life);
        AddToZOrderList(g_pGameState, lifeTens);
        AddToZOrderList(g_pGameState, lifeOnes);
    }
    if (!up[HUD_BULLETS]) {
        AddEntityToSortedRenderList(g_pGameState, bullet);
        AddEntityToSortedRenderList(g_pGameState, bulletTens);
        AddEntityToSortedRenderList(g_pGameState, bulletOnes);
        bulletTens->SetNow(g_pPlayerState->bullets);
        bulletOnes->SetNow(g_pPlayerState->bullets);
        up[HUD_BULLETS] = 1;
    } else {
        AddToZOrderList(g_pGameState, bullet);
        AddToZOrderList(g_pGameState, bulletTens);
        AddToZOrderList(g_pGameState, bulletOnes);
    }
    if (!up[HUD_ICONS_1970]) {
        for (u8 i = 0; i < 3; i++) {
            AddEntityToSortedRenderList(g_pGameState, icons1970[i]);
            icons1970[i]->SetNow(g_pPlayerState->icons1970);
        }
        up[HUD_ICONS_1970] = 1;
    } else {
        for (u8 i = 0; i < 3; i++) AddToZOrderList(g_pGameState, icons1970[i]);
    }
    if (!up[HUD_SWIRLY_QS]) {
        for (u8 i = 0; i < 3; i++) {
            AddEntityToSortedRenderList(g_pGameState, swirlyQs[i]);
            swirlyQs[i]->SetNow(g_pPlayerState->swirlyQs);
        }
        up[HUD_SWIRLY_QS] = 1;
    } else {
        for (u8 i = 0; i < 3; i++) AddToZOrderList(g_pGameState, swirlyQs[i]);
    }
    if (!up[HUD_PHOENIX_HANDS]) {
        AddEntityToSortedRenderList(g_pGameState, phoenixHand);
        AddEntityToSortedRenderList(g_pGameState, phoenixTens);
        AddEntityToSortedRenderList(g_pGameState, phoenixOnes);
        phoenixTens->SetNow(g_pPlayerState->phoenixHands);
        phoenixOnes->SetNow(g_pPlayerState->phoenixHands);
        up[HUD_PHOENIX_HANDS] = 1;
    } else {
        AddToZOrderList(g_pGameState, phoenixHand);
        AddToZOrderList(g_pGameState, phoenixTens);
        AddToZOrderList(g_pGameState, phoenixOnes);
    }
    if (!up[HUD_PHART_HEADS]) {
        AddEntityToSortedRenderList(g_pGameState, phartBody);
        AddEntityToSortedRenderList(g_pGameState, phartHead);
        AddEntityToSortedRenderList(g_pGameState, phartTens);
        AddEntityToSortedRenderList(g_pGameState, phartOnes);
        phartTens->SetNow(g_pPlayerState->phartHeads);
        phartOnes->SetNow(g_pPlayerState->phartHeads);
        up[HUD_PHART_HEADS] = 1;
    } else {
        AddToZOrderList(g_pGameState, phartBody);
        AddToZOrderList(g_pGameState, phartHead);
        AddToZOrderList(g_pGameState, phartTens);
        AddToZOrderList(g_pGameState, phartOnes);
    }
    if (!up[HUD_ENEMAS]) {
        AddEntityToSortedRenderList(g_pGameState, enema);
        AddEntityToSortedRenderList(g_pGameState, enemaTens);
        AddEntityToSortedRenderList(g_pGameState, enemaOnes);
        enemaTens->SetNow(g_pPlayerState->universeEnemas);
        enemaOnes->SetNow(g_pPlayerState->universeEnemas);
        up[HUD_ENEMAS] = 1;
    } else {
        AddToZOrderList(g_pGameState, enema);
        AddToZOrderList(g_pGameState, enemaTens);
        AddToZOrderList(g_pGameState, enemaOnes);
    }
    if (!up[HUD_WILLIES]) {
        AddEntityToSortedRenderList(g_pGameState, willie);
        AddEntityToSortedRenderList(g_pGameState, willieTens);
        AddEntityToSortedRenderList(g_pGameState, willieOnes);
        willieTens->SetNow(g_pPlayerState->superWillies);
        willieOnes->SetNow(g_pPlayerState->superWillies);
        up[HUD_WILLIES] = 1;
    } else {
        AddToZOrderList(g_pGameState, willie);
        AddToZOrderList(g_pGameState, willieTens);
        AddToZOrderList(g_pGameState, willieOnes);
    }
    clay->Hold();
    clayTens->Hold();
    clayOnes->Hold();
    life->Hold();
    lifeTens->Hold();
    lifeOnes->Hold();
    bullet->Hold();
    bulletTens->Hold();
    bulletOnes->Hold();
    for (u8 i = 0; i < 3; i++) {
        icons1970[i]->Hold();
        swirlyQs[i]->Hold();
    }
    phoenixHand->Hold();
    phoenixTens->Hold();
    phoenixOnes->Hold();
    phartBody->Hold();
    phartHead->Hold();
    phartTens->Hold();
    phartOnes->Hold();
    enema->Hold();
    enemaTens->Hold();
    enemaOnes->Hold();
    willie->Hold();
    willieTens->Hold();
    willieOnes->Hold();
    up[HUD_HELD] = 1;
}

void Hud::PauseOff() {
    shade->Lift();
    title->Vanish();
    choices[0]->Vanish();
    choices[1]->Vanish();
    clay->Release();
    clayTens->Release();
    clayOnes->Release();
    life->Release();
    lifeTens->Release();
    lifeOnes->Release();
    bullet->Release();
    bulletTens->Release();
    bulletOnes->Release();
    for (u8 i = 0; i < 3; i++) {
        icons1970[i]->Release();
        swirlyQs[i]->Release();
    }
    phoenixHand->Release();
    phoenixTens->Release();
    phoenixOnes->Release();
    phartBody->Release();
    phartHead->Release();
    phartTens->Release();
    phartOnes->Release();
    enema->Release();
    enemaTens->Release();
    enemaOnes->Release();
    willie->Release();
    willieTens->Release();
    willieOnes->Release();
    up[HUD_HELD] = 0;
}

Hud::~Hud() {
    delete clay;
    delete clayTens;
    delete clayOnes;
    delete life;
    delete lifeTens;
    delete lifeOnes;
    delete bullet;
    delete bulletTens;
    delete bulletOnes;
    for (u8 i = 0; i < 3; i++) {
        delete icons1970[i];
        delete swirlyQs[i];
    }
    delete phoenixHand;
    delete phoenixTens;
    delete phoenixOnes;
    delete phartBody;
    delete phartHead;
    delete phartTens;
    delete phartOnes;
    delete enema;
    delete enemaTens;
    delete enemaOnes;
    delete willie;
    delete willieTens;
    delete willieOnes;
    delete title;
    delete choices[0];
    delete choices[1];
}

extern "C" {
void ResetPlayerCollectibles(PlayerState *p) {
    g_pPlayerState->small = 0;
    p->powerups &= ~2;
    for (s16 i = 0; i < 10; i++) {
        if (p->secretSeen[i]) {
            p->secretsFound++;
            p->secretSeen[i] = 0;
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
