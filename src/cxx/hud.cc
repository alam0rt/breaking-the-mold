/*
 * The heads-up display: the counters along the edges of the screen, the pause
 * menu and the passwords.
 */
#include "game.hh"
#include "password.hh"
#include "asset_names.hh"
#include "hud.hh"
#include "events.hh"
#include "screen.hh"
#include "cues.hh"
#include "hud_counters.hh"

u32 pausedSprites[] asm("D_8009B174") = { SPR_PAUSED, SPR_QUIT_GAME, 0 };
u32 continueSprites[] asm("D_8009B180") = { SPR_CONTINUE, SPR_YES, 0 };
u32 quitSprites[] asm("D_8009B18C") = { SPR_QUIT, SPR_NO, 0 };
BitPlace passwordBits[] asm("D_8009B198") = {
    {1, 0}, {1, 1}, {1, 2}, {1, 3}, {0, 0}, {7, 0}, {0, 1}, {7, 1}, {1, 4}, {6, 0}, {0, 2}, {7, 2},
    {2, 0}, {3, 0}, {4, 0}, {5, 0}, {1, 5}, {7, 3}, {0, 3}, {2, 1}, {3, 1}, {4, 1}, {5, 1}, {6, 1},
    {7, 4}, {1, 6}, {0, 4}, {7, 5}, {2, 2}, {3, 2}, {4, 2}, {5, 2}
};
PlayerState playerState asm("D_8009B1D8") = { 0 };
PlayerState *g_pPlayerState = &playerState;
/* The highest number a password may give of each item. */
u8 mostOfEach[8] asm("D_800A5980") = { 31, 99, 7, 7, 7, 7, 3, 48 };

void PlayerState::MakePassword(u8 *letters, u8 *count) {
    u8 values[8];
    u8 now = level;
    u8 world = now + 1;
    if (world == 5) world = now + 2;
    if (world == 17) world++;
    values[0] = world;
    values[1] = lives;
    values[2] = phoenixHands;
    values[3] = phartHeads;
    values[4] = universeEnemas;
    values[5] = superWillies;
    values[6] = icons1970;
    values[7] = swirlyQTotal;
    for (u8 i = 0; i < 12; i++) letters[i] = 0;
    u8 n = 0;
    world = 0;
    for (u8 i = 0; i < 32; i++) {
        if (values[passwordBits[i].item] >> passwordBits[i].bit & 1) letters[n] |= 1 << world;
        world++;
        if (world >= 3) {
            world = 0;
            n++;
        }
    }
    world = 0;
    for (u8 i = 0; i < 12; i++) world += letters[i];
    world &= 7;
    u8 last = 11;
    if (!letters[11]) {
        last = 10;
        while (last && !letters[last]) last--;
    }
    letters[last + 1] = world;
    *count = last + 2;
}
u8 PlayerState::ReadPassword(u8 *buttons, u8 n) {
    u8 code[12];
    u8 item[8];
    if (n == 0) return 0;
    for (u8 i = 0; i < n; i++) code[i] = buttons[i];
    u8 sum = 0;
    for (u8 i = 0; i < n - 1; i++) sum += code[i];
    if ((sum & 7) != code[n - 1]) return 0;
    for (u8 i = n - 1; i < 12; i++) code[i] = 0;
    for (u8 i = 0; i < 8; i++) item[i] = 0;
    u8 at = 0, bit = 0;
    for (u8 i = 0; i < 32; i++) {
        if ((code[at] >> bit) & 1) item[passwordBits[i].item] |= 1 << passwordBits[i].bit;
        bit++;
        if (bit >= 3) {
            bit = 0;
            at++;
        }
    }
    for (u8 i = 0; i < 8; i++) if (item[i] > mostOfEach[i]) return 0;
    u8 level = item[0];
    if (level < 13 && item[5]) return 0;
    if (level < 10 && item[4]) return 0;
    if (level < 3 && (item[3] || item[2])) return 0;
    lives = item[1];
    phoenixHands = item[2];
    phartHeads = item[3];
    universeEnemas = item[4];
    superWillies = item[5];
    icons1970 = item[6];
    swirlyQTotal = item[7];
    return level;
}

void PlayerState::Reset() { StartValues(); }
void PlayerState::NoSwirlyQs() { swirlyQs = 0; }

void PlayerState::LeaveLevel() {
    g_pPlayerState->small = 0;
    powerups &= ~HAS_BIRD;
    for (s16 i = 0; i < 10; i++) {
        if (secretSeen[i]) {
            secretsFound++;
            secretSeen[i] = 0;
        }
    }
}
void PlayerState::Init() { StartValues(); }
void PlayerState::LevelDone() {
    secretsFound = 0;
    secrets = 0;
    levelsDone++;
    for (s16 i = 0; i < 10; i++) secretSeen[i] = 0;
}
void PlayerState::LoseLife() {
    powerups = 0;
    bossHP = 0;
    if (lives) lives--;
}

void PlayerState::AddBullets(u8 n) { HUDCounters::Bullets(bullets, n); }
void PlayerState::AddLives(u8 n) { HUDCounters::Lives(lives, n); }
void PlayerState::AddOrbs(u8 n) { HUDCounters::Orbs(orbs, lives, n); }
void PlayerState::AddPhoenixHands(u8 n) { HUDCounters::PhoenixHands(phoenixHands, n); }
void PlayerState::AddPhartHeads(u8 n) { HUDCounters::PhartHeads(phartHeads, n); }
void PlayerState::AddUniverseEnemas(u8 n) { HUDCounters::UniverseEnemas(universeEnemas, n); }
void PlayerState::Add1970Icons(u8 n) { HUDCounters::Icons1970(icons1970, n); }
void PlayerState::AddSwirlyQs(u8 n) { HUDCounters::SwirlyQs(swirlyQTotal, swirlyQs, n); }
void PlayerState::AddSuperWillies(u8 n) { HUDCounters::SuperWillies(superWillies, n); }
/* Take back what the player cannot have found yet. */
void PlayerState::LimitToLevel(u8 level) {
    if (level < 3) {
        g_pPlayerState->phoenixHands = 0;
        g_pPlayerState->phartHeads = 0;
    }
    if (level < 10) g_pPlayerState->universeEnemas = 0;
    if (level < 13) g_pPlayerState->superWillies = 0;
}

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
        SetBaseScale(baseScaleX + 0xCCC);
    } else {
        SetBaseScale(0x10000);
        SetTick((TickFn)&Entity::Update);
    }
    Update();
}
/* Shrink to nothing over twenty frames. */
void PauseArt::Shrink() {
    if (--left) {
        SetBaseScale(baseScaleX - 0xCCC);
    } else {
        SetBaseScale(0);
        SetTick((TickFn)&Entity::Update);
        hidden = 1;
    }
    Update();
}
void PauseArt::Appear() {
    SetTick((TickFn)&PauseArt::Grow);
    SetBaseScale(0);
    left = 20;
}
void PauseArt::Vanish() {
    SetTick((TickFn)&PauseArt::Shrink);
    SetBaseScale(0x10000);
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
    SetState((TickFn)&HudItem::Stop);
    held = 0;
}

/* Slide in while the timer runs or the item is held, then back out. */
static inline void Slide(HudItem *const item) {
    if ((item->timer || item->held) && !item->shown) item->SetState((TickFn)&HudItem::SlideIn);
    else if (!item->timer && !item->held && item->shown) item->SetState((TickFn)&HudItem::SlideOut);
    if (item->timer && !item->held) item->timer--;
}
void HudItem::Tick() {
    Update();
    Slide(this);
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
    QueueState((TickFn)&HudItem::Stop);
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
    QueueState((TickFn)&HudItem::Stop);
}
static inline void Stop(Entity *e) { g_pGameState->RemoveTicking(e); }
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

HudDigit::HudDigit(s16 px, s16 inY, s16 outY, u16 n, u16 unit, s8 s) : HudItem(px, inY, outY, SPR_UNNAMED_HUD_DIGITS, 1) {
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
    Slide(this);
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
    SetFrame(n);
    SetLastFrame(n);
    SetLoops(0);
}

HudPiece::HudPiece(s16 px, s16 inY, u32 id, u8 n, u8 i) : HudItem(px, inY, -32, id, 1) {
    have = n;
    target = n;
    index = i;
    SetTick((TickFn)&HudPiece::Tick);
    Show();
    countdown = 10;
    useBlend = 0;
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
    Slide(this);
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
    Slide(this);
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
    Slide(this);
}

HudShade::HudShade() : EntityBase(1100) {
    overlay = new ColorOverlay(32, 32, 32, 2, 9000);
    g_pGameState->AddDrawing(overlay);
    on = 0;
}

HudShade::~HudShade() {
    g_pGameState->RemoveDrawing(overlay);
    FreeFromHeap(g_pBlbHeapBase, overlay, 0, 0);
}
void HudShade::Flush() {
    if (on) g_pGameState->Send(EV_REMOVE, 1, (Entity *)this);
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
    life->useBlend = 0;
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
    phoenixHand->SetBaseScale(0x8000);
    phoenixTens = new HudDigit(37, 210, SCREEN->h + 32, g_pPlayerState->phoenixHands, 10, 0);
    phoenixOnes = new HudDigit(49, 210, SCREEN->h + 32, g_pPlayerState->phoenixHands, 0, 12);
    phartHead = new HudGlow;
    phartBody = new HudItem(14, 136, SCREEN->h + 32, SPR_PREFIX_ONE_UP, 1);
    phartBody->useBlend = 0;
    sc = phartBody->ctx;
    SetStyle(sc, 0, 0x20, 0x60, 0x30, 10010);
    phartTens = new HudDigit(37, 162, SCREEN->h + 32, g_pPlayerState->phartHeads, 10, 0);
    phartOnes = new HudDigit(49, 162, SCREEN->h + 32, g_pPlayerState->phartHeads, 0, 12);
    enema = new HudSpin;
    enemaTens = new HudDigit(255, 210, SCREEN->h + 32, g_pPlayerState->universeEnemas, 10, 0);
    enemaOnes = new HudDigit(267, 210, SCREEN->h + 32, g_pPlayerState->universeEnemas, 0, 0);
    willie = new HudItem(280, 136, SCREEN->h + 32, SPR_PREFIX_WILLIE, 1);
    willieTens = new HudDigit(255, 162, SCREEN->h + 32, g_pPlayerState->superWillies, 10, 0);
    willieOnes = new HudDigit(267, 162, SCREEN->h + 32, g_pPlayerState->superWillies, 0, 0);
    title = new PauseArt(pausedSprites, 120);
    choices[0] = new PauseArt(continueSprites, 120);
    choices[1] = new PauseArt(quitSprites, 120);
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

void Hud::Tick() { Refresh(); }

static inline void Hide(Entity *e) { g_pGameState->RemoveDrawing(e->ctx); }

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
                g_pGameState->Add(clay);
                g_pGameState->Add(clayTens);
                g_pGameState->Add(clayOnes);
                up[HUD_CLAY] = 1;
            }
            clay->Wake();
            clayTens->Wake();
            clayOnes->Wake();
            break;
        case HUD_LIVES:
            if (!up[HUD_LIVES]) {
                g_pGameState->Add(life);
                g_pGameState->Add(lifeTens);
                g_pGameState->Add(lifeOnes);
                up[HUD_LIVES] = 1;
            }
            life->Wake();
            lifeTens->Wake();
            lifeOnes->Wake();
            break;
        case HUD_BULLETS:
            if (!up[HUD_BULLETS]) {
                g_pGameState->Add(bullet);
                g_pGameState->Add(bulletTens);
                g_pGameState->Add(bulletOnes);
                up[HUD_BULLETS] = 1;
            }
            bullet->Wake();
            bulletTens->Wake();
            bulletOnes->Wake();
            break;
        case HUD_ICONS_1970:
            if (!up[HUD_ICONS_1970]) {
                for (u8 i = 0; i < 3; i++) g_pGameState->Add(icons1970[i]);
                up[HUD_ICONS_1970] = 1;
            }
            for (u8 i = 0; i < 3; i++) icons1970[i]->Wake();
            break;
        case HUD_SWIRLY_QS:
            if (!up[HUD_SWIRLY_QS]) {
                for (u8 i = 0; i < 3; i++) g_pGameState->Add(swirlyQs[i]);
                up[HUD_SWIRLY_QS] = 1;
            }
            for (u8 i = 0; i < 3; i++) swirlyQs[i]->Wake();
            break;
        case HUD_PHOENIX_HANDS:
            if (!up[HUD_PHOENIX_HANDS]) {
                g_pGameState->Add(phoenixHand);
                g_pGameState->Add(phoenixTens);
                g_pGameState->Add(phoenixOnes);
                up[HUD_PHOENIX_HANDS] = 1;
            }
            phoenixHand->Wake();
            phoenixTens->Wake();
            phoenixOnes->Wake();
            break;
        case HUD_PHART_HEADS:
            if (!up[HUD_PHART_HEADS]) {
                g_pGameState->Add(phartBody);
                g_pGameState->Add(phartHead);
                g_pGameState->Add(phartTens);
                g_pGameState->Add(phartOnes);
                up[HUD_PHART_HEADS] = 1;
            }
            phartBody->Wake();
            phartHead->Wake();
            phartTens->Wake();
            phartOnes->Wake();
            break;
        case HUD_ENEMAS:
            if (!up[HUD_ENEMAS]) {
                g_pGameState->Add(enema);
                g_pGameState->Add(enemaTens);
                g_pGameState->Add(enemaOnes);
                up[HUD_ENEMAS] = 1;
            }
            enema->Wake();
            enemaTens->Wake();
            enemaOnes->Wake();
            break;
        case HUD_WILLIES:
            if (!up[HUD_WILLIES]) {
                g_pGameState->Add(willie);
                g_pGameState->Add(willieTens);
                g_pGameState->Add(willieOnes);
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
    g_pGameState->Add(title);
    g_pGameState->Add(choices[0]);
    g_pGameState->Add(choices[1]);
    choice = 0;
    asking = 0;
    choices[0]->ctx->SetColour(0x80, 0x80, 0x80);
    choices[1]->ctx->SetColour(0x40, 0x40, 0x40);
    title->Appear();
    choices[0]->Appear();
    choices[1]->Appear();
    up[HUD_PAUSE] = 1;
    shade = new HudShade;
    g_pGameState->AddTicking(shade);
    if (!up[HUD_CLAY]) {
        g_pGameState->Add(clay);
        g_pGameState->Add(clayTens);
        g_pGameState->Add(clayOnes);
        clayTens->SetNow(g_pPlayerState->orbs);
        clayOnes->SetNow(g_pPlayerState->orbs);
        up[HUD_CLAY] = 1;
    } else {
        g_pGameState->AddTicking(clay);
        g_pGameState->AddTicking(clayTens);
        g_pGameState->AddTicking(clayOnes);
    }
    if (!up[HUD_LIVES]) {
        g_pGameState->Add(life);
        g_pGameState->Add(lifeTens);
        g_pGameState->Add(lifeOnes);
        lifeTens->SetNow(g_pPlayerState->lives);
        lifeOnes->SetNow(g_pPlayerState->lives);
        up[HUD_LIVES] = 1;
    } else {
        g_pGameState->AddTicking(life);
        g_pGameState->AddTicking(lifeTens);
        g_pGameState->AddTicking(lifeOnes);
    }
    if (!up[HUD_BULLETS]) {
        g_pGameState->Add(bullet);
        g_pGameState->Add(bulletTens);
        g_pGameState->Add(bulletOnes);
        bulletTens->SetNow(g_pPlayerState->bullets);
        bulletOnes->SetNow(g_pPlayerState->bullets);
        up[HUD_BULLETS] = 1;
    } else {
        g_pGameState->AddTicking(bullet);
        g_pGameState->AddTicking(bulletTens);
        g_pGameState->AddTicking(bulletOnes);
    }
    if (!up[HUD_ICONS_1970]) {
        for (u8 i = 0; i < 3; i++) {
            g_pGameState->Add(icons1970[i]);
            icons1970[i]->SetNow(g_pPlayerState->icons1970);
        }
        up[HUD_ICONS_1970] = 1;
    } else {
        for (u8 i = 0; i < 3; i++) g_pGameState->AddTicking(icons1970[i]);
    }
    if (!up[HUD_SWIRLY_QS]) {
        for (u8 i = 0; i < 3; i++) {
            g_pGameState->Add(swirlyQs[i]);
            swirlyQs[i]->SetNow(g_pPlayerState->swirlyQs);
        }
        up[HUD_SWIRLY_QS] = 1;
    } else {
        for (u8 i = 0; i < 3; i++) g_pGameState->AddTicking(swirlyQs[i]);
    }
    if (!up[HUD_PHOENIX_HANDS]) {
        g_pGameState->Add(phoenixHand);
        g_pGameState->Add(phoenixTens);
        g_pGameState->Add(phoenixOnes);
        phoenixTens->SetNow(g_pPlayerState->phoenixHands);
        phoenixOnes->SetNow(g_pPlayerState->phoenixHands);
        up[HUD_PHOENIX_HANDS] = 1;
    } else {
        g_pGameState->AddTicking(phoenixHand);
        g_pGameState->AddTicking(phoenixTens);
        g_pGameState->AddTicking(phoenixOnes);
    }
    if (!up[HUD_PHART_HEADS]) {
        g_pGameState->Add(phartBody);
        g_pGameState->Add(phartHead);
        g_pGameState->Add(phartTens);
        g_pGameState->Add(phartOnes);
        phartTens->SetNow(g_pPlayerState->phartHeads);
        phartOnes->SetNow(g_pPlayerState->phartHeads);
        up[HUD_PHART_HEADS] = 1;
    } else {
        g_pGameState->AddTicking(phartBody);
        g_pGameState->AddTicking(phartHead);
        g_pGameState->AddTicking(phartTens);
        g_pGameState->AddTicking(phartOnes);
    }
    if (!up[HUD_ENEMAS]) {
        g_pGameState->Add(enema);
        g_pGameState->Add(enemaTens);
        g_pGameState->Add(enemaOnes);
        enemaTens->SetNow(g_pPlayerState->universeEnemas);
        enemaOnes->SetNow(g_pPlayerState->universeEnemas);
        up[HUD_ENEMAS] = 1;
    } else {
        g_pGameState->AddTicking(enema);
        g_pGameState->AddTicking(enemaTens);
        g_pGameState->AddTicking(enemaOnes);
    }
    if (!up[HUD_WILLIES]) {
        g_pGameState->Add(willie);
        g_pGameState->Add(willieTens);
        g_pGameState->Add(willieOnes);
        willieTens->SetNow(g_pPlayerState->superWillies);
        willieOnes->SetNow(g_pPlayerState->superWillies);
        up[HUD_WILLIES] = 1;
    } else {
        g_pGameState->AddTicking(willie);
        g_pGameState->AddTicking(willieTens);
        g_pGameState->AddTicking(willieOnes);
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

static inline void LiftShade(HudShade *const shade) {
    shade->on = 1;
    shade->overlay->visible = 0;
}
void Hud::PauseOff() {
    LiftShade(shade);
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
void Hud::MoveChoice() {
    PlaySoundEffect(FX_MENU_TOGGLE_UP_DOWN, 0xA0, 1);
    choice = (choice + 1) & 1;
    choices[choice]->ctx->SetColour(0x80, 0x80, 0x80);
    choices[(choice + 1) & 1]->ctx->SetColour(0x40, 0x40, 0x40);
}
/* Quitting asks first. 1 = carry on playing, 2 = quit the game. */
s32 Hud::Choose() {
    PlaySoundEffect(FX_MENU_SELECT, 0xA0, 1);
    if (!asking) {
        if (!choice) return 1;
        asking = 1;
        choice = 1;
        title->SetSprite(SPR_QUIT_GAME, 1);
        choices[0]->SetSprite(SPR_YES, 1);
        choices[1]->SetSprite(SPR_NO, 1);
        choices[0]->ctx->SetColour(0x40, 0x40, 0x40);
        choices[1]->ctx->SetColour(0x80, 0x80, 0x80);
    } else {
        if (!choice) return 2;
        asking = 0;
        choice = 0;
        title->SetSprite(SPR_PAUSED, 1);
        choices[0]->SetSprite(SPR_CONTINUE, 1);
        choices[1]->SetSprite(SPR_QUIT, 1);
        choices[0]->ctx->SetColour(0x80, 0x80, 0x80);
        choices[1]->ctx->SetColour(0x40, 0x40, 0x40);
    }
    return 0;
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
void HudShade::Raise() {
    on = 1;
    overlay->visible = 0;
}
