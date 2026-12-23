/*
 * The pad's demo recorder, the player's totals, and the pause menu's choices.
 *
 * @symbol _._6Entity       DestroyEntityAndFreeMemory
 * @symbol _._7HudSpin      EntityDestructor_Type0
 * @symbol _._7HudGlow      EntityDestructor_Type1
 * @symbol _._8HudPiece     EntityDestructor_Type2
 * @symbol _._8HudDigit     EntityDestructor_Type3
 * @symbol _vt.7HudItem     D_800105CC
 * @symbol _._7HudItem      EntityDestructor_Type4
 * @symbol _vt.8PauseArt    D_800105EC
 * @symbol _._8PauseArt     EntityDestructor_Type5
 * @symbol _vt.5Plain       D_8001060C
 * @symbol _._5Plain        EntityDestructor_Type6_Simple
 * @symbol __dl__5PlainPvUi FreeEntityNoTeardown_8002c7d8
 */
#include "game.hh"
#include "asset_names.hh"
#include "hud.hh"

struct Totals : PlayerState {
    void Reset() {
        p00[0] = 1;
        p00[1] = 1;
        lives = 5;
        orbs = 0;
        phoenixHands = 0;
        phartHeads = 0;
        universeEnemas = 0;
        superWillies = 0;
        bullets = 0;
        icons1970 = 0;
        swirlyQs = 0;
        swirlyQTotal = 0;
        powerups = 0;
        small = 0;
        bossHP = 0;
        levelsDone = 1;
        total = 0;
        secrets = 0;
        secretsFound = 0;
        for (s16 i = 0; i < 10; i++) secretSeen[i] = 0;
    }
};

extern "C" {
void InitEntityDataPointers(Pad *p, void *where);
}
extern "C" {
void InitEntityDataPointers(Pad *p, void *where) {
    p->count = (u16 *)where;
    p->steps = (PadStep *)((u8 *)where + 4);
}
void EnableDemoRecordingMode(Pad *p, u8 on) {
    if (!p->playing) {
        p->recording = on;
        if (on) {
            p->playing = 0;
            *p->count = 0;
            p->index = 0;
            p->timer = 0;
        }
    }
}
void EnableDemoPlaybackMode(Pad *p, u8 on) {
    if (!p->playing || !on) {
        p->playing = on;
        if (on) {
            p->recording = 0;
            p->index = 0;
            p->timer = p->steps->frames;
        }
    }
}
void initPlayerState(PlayerState *s) { ((Totals *)s)->Reset(); }
void ClearSwirlyQCount(Totals *t) { t->swirlyQs = 0; }
void InitializePlayerState(Totals *t) { t->Reset(); }
void MarkLevelCompleteAndClearCollectibles(Totals *t) {
    t->secretsFound = 0;
    t->secrets = 0;
    t->levelsDone++;
    for (s16 i = 0; i < 10; i++) t->secretSeen[i] = 0;
}
void DecrementPlayerLives(Totals *t) {
    t->powerups = 0;
    t->bossHP = 0;
    if (t->lives) t->lives--;
}
void ToggleMenuSelectionHighlight(Hud *m) {
    PlaySoundEffect(FX_MENU_TOGGLE_UP_DOWN, 0xA0, 1);
    m->choice = (m->choice + 1) & 1;
    m->Light(m->choice, 0x80);
    m->Light((m->choice + 1) & 1, 0x40);
}
/* Quitting asks first. 1 = carry on playing, 2 = quit the game. */
s32 ToggleMenuOptionState(Hud *m) {
    PlaySoundEffect(FX_MENU_SELECT, 0xA0, 1);
    if (!m->asking) {
        if (!m->choice) return 1;
        m->asking = 1;
        m->choice = 1;
        SetEntitySpriteId(m->title, SPR_QUIT_GAME, 1);
        SetEntitySpriteId(m->choices[0], SPR_YES, 1);
        SetEntitySpriteId(m->choices[1], SPR_NO, 1);
        m->choices[0]->ctx->SetColour(0x40, 0x40, 0x40);
        m->choices[1]->ctx->SetColour(0x80, 0x80, 0x80);
    } else {
        if (!m->choice) return 2;
        m->asking = 0;
        m->choice = 0;
        SetEntitySpriteId(m->title, SPR_PAUSED, 1);
        SetEntitySpriteId(m->choices[0], SPR_CONTINUE, 1);
        SetEntitySpriteId(m->choices[1], SPR_QUIT, 1);
        m->choices[0]->ctx->SetColour(0x80, 0x80, 0x80);
        m->choices[1]->ctx->SetColour(0x40, 0x40, 0x40);
    }
    return 0;
}
void func_8002C528(HudShade *r) {
    r->on = 1;
    r->overlay->visible = 0;
}
}
extern "C" {
void func_8002C794(void) { }
void func_8002C79C(void) { }
}

HudItem::~HudItem() { }
HudDigit::~HudDigit() { }
HudPiece::~HudPiece() { }
HudGlow::~HudGlow() { }
HudSpin::~HudSpin() { }
PauseArt::~PauseArt() { }

#include "plain.hh"
