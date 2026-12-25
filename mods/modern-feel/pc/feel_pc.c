/* feel_pc.c  --  the setting and the key of the modern feel. */
#include <stdlib.h>

#include <SDL2/SDL.h>

#include "evil.h"
#include "feel.h"
#include "native_art.h"
#include "port_runtime.h"

static int s_feel, s_double = 1, s_weight = 1;

int feel_wanted(void) {
    static int forced = -1;
    if (forced < 0) {
        const char *env = getenv("PORT_FEEL");
        forced = env && atoi(env);
    }
    return (forced || s_feel) && !evil_classic();
}

int feel_double_jump(void) { return s_double; }

int feel_weight(void) {
    static int forced = -2;
    if (forced == -2) {
        const char *env = getenv("PORT_WEIGHT");
        forced = env ? atoi(env) : -1;
    }
    return forced >= 0 && forced <= 2 ? forced : s_weight;
}

void *feel_dust(void) {
    enum { CLOUDS = 16, CLOUD_PUFF = 0x422A0225 };     /* the level, and SPR_FX_CLOUD_PUFF */
    static U8 *sprite;
    static int tried;
    const U8 *level = tried ? NULL : art_disc_header();
    if (level) {
        level += CLOUDS * LEVEL_BYTES;
        sprite = art_copy_sprite(get16(level), get16(level + 2), CLOUD_PUFF, FEEL_DUST);
        if (!sprite) port_log("modern feel: no dust on this disc");
    }
    tried = 1;
    return sprite;
}

static int key(int sym) {
    if (sym != SDLK_F9) return 0;
    if (evil_locked()) {
        port_log("modern feel cannot be changed in this game");
        return 1;
    }
    s_feel = !s_feel;
    host_options_changed();
    port_log("modern feel %s", s_feel ? "on" : "off");
    return 1;
}

static const PortSetting k_settings[] = {
    { "modern_feel", &s_feel, 0, 1, "Klaymen moves like in a modern platformer: quicker, and more forgiving jumps (F9 while playing)",
      SETTING_GAME, "MODERN FEEL", "QUICKER TURNS, STEERING IN THE AIR, MORE FORGIVING JUMPS", "F9", .locked = evil_locked, .play = EVIL_BOX + 0 },
    { "double_jump", &s_double, 0, 1, "with modern_feel: jump once more in the air",
      SETTING_GAME, "DOUBLE JUMP", "WITH MODERN FEEL: JUMP ONCE MORE IN THE AIR. MAY LEAD PAST PARTS OF A LEVEL", .locked = evil_locked, .play = EVIL_BOX + 1 + EVIL_UNDER },
    { "weight", &s_weight, 0, 2, "with modern_feel: 0 = stops and turns at once, 1 = slides a little, 2 = heavy",
      SETTING_GAME, "WEIGHT", "WITH MODERN FEEL: 0 STOPS AND TURNS AT ONCE, 1 SLIDES A LITTLE, 2 IS HEAVY", .locked = evil_locked, .play = EVIL_FIXED },
};
static void event(const EvilEvent *e) {
    if (e->what == EVIL_STAGE_START) feel_forget();
    if (e->what == EVIL_JUMP && e->kind != 2) feel_jumped(e->who);
}

static const char *rule(void) {
    static const char *const k[2][3] = {
        { "modern-feel-weight-0", "modern-feel", "modern-feel-weight-2" },
        { "modern-feel-weight-0,double-jump", "modern-feel,double-jump", "modern-feel-weight-2,double-jump" },
    };
    return feel_wanted() ? k[feel_double_jump() != 0][feel_weight()] : 0;
}

const EvilMod evil_modern_feel = { .name = "modern-feel", .settings = k_settings, .settingCount = 3, .key = key, .event = event, .rule = rule };
