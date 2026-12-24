/* super_pc.c  --  the setting and the key of "Super Clay Boy". */
#include <stdlib.h>

#include <SDL2/SDL.h>

#include "evil.h"
#include "port_runtime.h"
#include "super.h"

static int s_super;

int super_wanted(void) {
    static int forced = -1;
    if (forced < 0) {
        const char *env = getenv("PORT_SUPER");
        forced = env && atoi(env);
    }
    return forced || s_super;
}

static int key(int sym) {
    if (sym != SDLK_F9) return 0;
    s_super = !s_super;
    host_options_changed();
    port_log("Super Clay Boy %s", s_super ? "on" : "off");
    return 1;
}

static const PortSetting k_settings[] = {
    { "super", &s_super, 0, 1, "\"Super Clay Boy\": run, stop and jump off walls like Super Meat Boy (F9 while playing)",
      SETTING_GAME, "SUPER CLAY BOY", "RUN FASTER, STEER IN THE AIR, JUMP OFF WALLS, LOSE NO LIVES", "F9" },
};
const EvilMod evil_super_clay_boy = { .name = "super-clay-boy", .settings = k_settings, .settingCount = 1, .key = key };
