/* clay_pc.c  --  the settings and the key of the clay. */
#include <stdlib.h>

#include <SDL2/SDL.h>

#include "clay.h"
#include "evil.h"
#include "port_runtime.h"
#include "view.h"

static int s_clay, s_colours = 1;

static int forced(void) {
    static int value = -1;
    if (value < 0) {
        const char *env = getenv("PORT_CLAY");
        value = env ? atoi(env) : 0;
    }
    return value;
}

int clay_wanted(void) { return forced() || s_clay; }
int clay_start(void) { return forced() > 1 ? forced() : 0; }

int clay_colours(void) { return s_colours; }
int clay_margin_x(void) { return g_viewMargin; }
int clay_margin_y(void) { return g_viewMarginY; }

static int key(int sym) {
    if (sym != SDLK_F4) return 0;
    s_clay = !s_clay;
    host_options_changed();
    port_log("clay physics %s", s_clay ? "on" : "off");
    return 1;
}

static const PortSetting k_settings[] = {
    { "clay_physics", &s_clay, 0, 1, "clayballs fall, roll and bounce, and shoot throws the ones you have (F4 while playing)",
      SETTING_GAME, "CLAY PHYSICS", "CLAYBALLS FALL, ROLL AND BOUNCE. COLLECT THEM AND THROW THEM WITH SHOOT", "F4" },
    { "clay_colours", &s_colours, 0, 1, "with clay_physics: clayballs of all colours",
      SETTING_GAME, "CLAY COLOURS", "WITH CLAY PHYSICS: CLAYBALLS OF ALL COLOURS" },
};
const EvilMod evil_clay_physics = { .name = "clay-physics", .settings = k_settings, .settingCount = 2, .key = key, .frame = clay_frame };
