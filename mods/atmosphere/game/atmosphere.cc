/*
 * The fall from space, see include/atmosphere.h. In YNT he is three quarters of his size, and his
 * own x, y and speed are those from before that: WorldX() and WorldY() are where he is. He hardly weighs anything at first and
 * turns over slowly, glows where the air begins, drops through the clouds and lands hard.
 *
 * @symbol _vt.4Glow D_80010BA8
 * @symbol _vt.5Flame D_80010BA8
 * @symbol _vt.10EntityBase EntityBase_vtable
 * @symbol _vt.4Trip EntityBase_vtable
 */
#include "game.hh"
#include "player.hh"
#include "asset_names.hh"
#include "atmosphere.h"
#include "lights.hh"

extern "C" { volatile Fall g_fall; }

/* 0 at a, 256 at b, in a straight line. */
static s32 Between(s32 v, s32 a, s32 b) { return v <= a ? 0 : v >= b ? 256 : (v - a) * 256 / (b - a); }
static s32 Heat(s32 y) { return y < AIR_BURNS ? Between(y, AIR_BEGINS, AIR_BURNS) : 256 - Between(y, AIR_BURNS, AIR_THICK); }
static u8 Here() { return own_stage_here() == FALL_LEVEL; }

extern "C" int fall_speed(int speed, int y) {
    if (!Here() || y >= AIR_CALM || speed < 0) return speed;
    if (y < AIR_BEGINS) return speed - 0x3C00;                  /* a quarter of his weight */
    s32 fast = y < CLOUDS ? Between(y, AIR_BEGINS, AIR_BURNS) : 256 - Between(y, CLOUDS, AIR_CALM);
    return speed >= 0x80000 ? 0x80000 + fast * 0x480 : speed;   /* up to 9.4 pixels: the camera can do 10 */
}

/* Stays with him while the air is on fire. */
struct Glow : Light {
    s32 below;
    Glow(s32 scale, s32 down) : Light(SPR_FX_UNIVERSE_ENEMA_GLOW, 0, 0, ONE, down > 0 ? 1100 : 940, scale) {
        below = down;
        ctx->visible = 0;
        SetLoops(1);
        SetTick((TickFn)&Glow::Tick);
        SetEvent((EventFn)&Placed::Ignore);
    }
    void Tick() {
        Entity *who = g_pGameState->player;
        s32 heat = who ? Heat(who->WorldY()) : 0;
        ctx->visible = heat > 0;
        Update();
        if (!heat) return;
        middle = At(who->WorldX(), who->WorldY() - 24 + below);
        Resize((size >> 8) * (heat / 2 + 128 + (g_pGameState->frame * 7 & 31)));
        /* First red, then nearly white. */
        SetHue(50 + heat * 90 / 256, 12 + heat * 58 / 256, 8 + heat * 26 / 256);
        Glow_(heat);
    }
    void Glow_(s32 heat) { Light::Glow(heat); }
};

/* Falls behind him slowly. */
struct Flame : Flash {
    s32 down;
    Flame(s16 px, s16 py, s32 scale, s32 steps, s16 z, s32 speed) : Flash(SPR_FX_UNIVERSE_ENEMA_GLOW, px, py, ONE, scale, 0x8000, steps, 0, z) {
        down = speed;
        SetTick((TickFn)&Flame::Tick);
    }
    void Tick() {
        middle.y += down;
        Flash::Tick();
    }
};

struct Trip : EntityBase {
    s32 speed, lastY; u8 landed, hurry;
    Trip() : EntityBase(1) {
        speed = lastY = 0;
        landed = hurry = 0;
        mask = 0;
        SetTick((TickFn)&Trip::Tick);
    }
    void Tick();
};
void Trip::Tick() {
    GameState *g = g_pGameState;
    Player *who = (Player *)g->player;
    if (!who) return;
    s32 x = who->WorldX(), y = who->WorldY(), heat = Heat(y);
    speed = y - lastY;
    lastY = y;
    g_fall.steps++;
    g_fall.space = 1 - Between(y, AIR_BEGINS, AIR_THICK) / 256.0f;
    g_fall.heat = heat / 256.0f;
    g_fall.wind = speed > 3 && speed < 40 ? Between(y, AIR_BEGINS, AIR_THICK) / 256.0f * speed / 9.5f : 0;
    if (!landed) g->camLow = y < FALL_HEIGHT * 16 - 500;         /* one looks where he is going */
    if (y < AIR_CALM && !landed) {
        /* Three times over, and upright when the air takes hold of him. */
        who->SetRotation(y < AIR_BEGINS ? (y * 3 * 1024 / AIR_BEGINS * 4) & 0xFFC : 0);
        /* A tail of fire: what he leaves behind stays where it is, and so rushes up. */
        for (s32 i = 0; i < 2 && heat > 24 && HasRoom(); i++) {
            u32 n = g->frame * 2 + i;
            s16 px = x + (s16)((n * 11 & 15) - 8), py = y - 6 - (s16)(n * 13 & 15);
            AddLight(new Flame(px, py, 0x18000 + heat * 0x240, 18 + (n & 7), i ? 930 : 1090, speed * (10 + (n & 3)) / 16),
                     16 + heat * 60 / 256, 10 + heat * 66 / 256, 4 + heat * 20 / 256);
        }
        if (heat > 150 && g->shake < 2) g->shake = 4;
    }
    if (speed > 4) hurry = 6;
    else if (hurry) hurry--;
    if (!landed && y > AIR_CALM && hurry && speed <= 0) {
        landed = 1;
        who->SetState((TickFn)&Player::Stunned);
        g->shake = 29;
        if (HasRoom()) {
            AddLight(new Flash(SPR_FX_UNIVERSE_ENEMA_SHOCK, x, y - 4, ONE, 0x8000, 0x38000, 30, 0, 940), 90, 120, 140);
            AddLight(new Flash(SPR_FX_UNIVERSE_ENEMA_GLOW, x, y - 8, ONE, 0x60000, 0x10000, 18, 0, 1100), 90, 110, 110);
        }
    }
}

extern "C" void fall_begun() {
    GameState *g = g_pGameState;
    g->Add(new Glow(0x38000, -4));
    g->Add(new Glow(0x20000, 22));
    g->AddTicking(new Trip);
}
