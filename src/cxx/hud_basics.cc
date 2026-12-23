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

void Pad::SetRecording(void *where) {
    count = (u16 *)where;
    steps = (PadStep *)((u8 *)where + 4);
}
void Pad::Record(u8 on) {
    if (!playing) {
        recording = on;
        if (on) {
            playing = 0;
            *count = 0;
            index = 0;
            timer = 0;
        }
    }
}
void Pad::Play(u8 on) {
    if (!playing || !on) {
        playing = on;
        if (on) {
            recording = 0;
            index = 0;
            timer = steps->frames;
        }
    }
}
void PlayerState::Reset() { StartValues(); }
void PlayerState::NoSwirlyQs() { swirlyQs = 0; }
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
void Hud::MoveChoice() {
    PlaySoundEffect(FX_MENU_TOGGLE_UP_DOWN, 0xA0, 1);
    choice = (choice + 1) & 1;
    Light(choice, 0x80);
    Light((choice + 1) & 1, 0x40);
}
/* Quitting asks first. 1 = carry on playing, 2 = quit the game. */
s32 Hud::Choose() {
    PlaySoundEffect(FX_MENU_SELECT, 0xA0, 1);
    if (!asking) {
        if (!choice) return 1;
        asking = 1;
        choice = 1;
        SetEntitySpriteId(title, SPR_QUIT_GAME, 1);
        SetEntitySpriteId(choices[0], SPR_YES, 1);
        SetEntitySpriteId(choices[1], SPR_NO, 1);
        choices[0]->ctx->SetColour(0x40, 0x40, 0x40);
        choices[1]->ctx->SetColour(0x80, 0x80, 0x80);
    } else {
        if (!choice) return 2;
        asking = 0;
        choice = 0;
        SetEntitySpriteId(title, SPR_PAUSED, 1);
        SetEntitySpriteId(choices[0], SPR_CONTINUE, 1);
        SetEntitySpriteId(choices[1], SPR_QUIT, 1);
        choices[0]->ctx->SetColour(0x80, 0x80, 0x80);
        choices[1]->ctx->SetColour(0x40, 0x40, 0x40);
    }
    return 0;
}
void HudShade::Raise() {
    on = 1;
    overlay->visible = 0;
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
