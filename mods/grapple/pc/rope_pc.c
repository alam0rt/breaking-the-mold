/* rope_pc.c  --  the settings and the key of the rope. */
#include <stdlib.h>

#include <SDL2/SDL.h>

#include "evil.h"
#include "port_runtime.h"
#include "rope.h"

static int s_rope, s_reach = 260;

int rope_wanted(void) {
    static int forced = -1;
    if (forced < 0) {
        const char *env = getenv("PORT_ROPE");
        forced = env && atoi(env);
    }
    return forced || s_rope;
}
int rope_reach(void) { return s_reach; }

static int key(int sym) {
    if (sym != SDLK_F3) return 0;
    s_rope = !s_rope;
    host_options_changed();
    port_log("rope %s", s_rope ? "on" : "off");
    return 1;
}

static const PortSetting k_settings[] = {
    { "rope", &s_rope, 0, 1, "a rope with a hook, to swing from the hooks in Science Center (F3 while playing; from the next life or level on)",
      SETTING_GAME, "ROPE", "A ROPE WITH A HOOK, TO SWING FROM THE HOOKS IN THE SCENERY. FROM THE NEXT LIFE OR LEVEL ON", "F3" },
    { "rope_reach", &s_reach, 100, 400, "with rope: how long it is, in pixels" },
};
const EvilMod evil_grapple = { .name = "grapple", .settings = k_settings, .settingCount = 2, .key = key };
