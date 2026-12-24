/* water_pc.c  --  the setting, and what happens in each step. */
#include <stdlib.h>

#include "evil.h"
#include "water.h"

static int s_water = 1;

/* PORT_WATER: 0 or 1 for tests, where it is off otherwise. */
int water_wanted(void) {
    static int forced = -2;
    if (forced == -2) {
        const char *env = getenv("PORT_WATER");
        forced = env ? atoi(env) != 0 : host_options_scripted() ? 0 : -1;
    }
    return forced >= 0 ? forced : s_water;
}

static void frame(void) {
    if (!water_wanted()) return;
    water_bodies();
    water_sim_step();
}

static const PortSetting k_settings[] = {
    { "better_water", &s_water, 0, 1, "reflections have waves, which answer to what lands in the water",
      SETTING_PICTURE, "BETTER WATER", "REFLECTIONS WITH WAVES THAT ANSWER TO WHAT LANDS IN THEM" },
};
const EvilMod evil_better_water = { .name = "better-water", .settings = k_settings, .settingCount = 1, .frame = frame };
