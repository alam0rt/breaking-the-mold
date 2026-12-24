/* water_pc.c  --  the setting, and what happens in each step. */
#include <stdlib.h>

#include "evil.h"
#include "water.h"

static int s_water = 1, s_bends = 1;

/* PORT_WATER: 0 to 3 for tests, where it is off otherwise. 1 = water, 2 = bends. */
static int wanted(int bit, int setting) {
    static int forced = -2;
    if (forced == -2) {
        const char *env = getenv("PORT_WATER");
        forced = env ? atoi(env) : host_options_scripted() ? 0 : -1;
    }
    return forced >= 0 ? (forced & bit) != 0 : setting;
}
int water_wanted(void) { return wanted(1, s_water); }
int smooth_bends(void) { return wanted(2, s_bends); }

static void frame(void) {
    if (!water_wanted()) return;
    water_bodies();
    water_sim_step();
}

static const PortSetting k_settings[] = {
    { "better_water", &s_water, 0, 1, "reflections have waves, which answer to what lands in the water",
      SETTING_PICTURE, "BETTER WATER", "REFLECTIONS WITH WAVES THAT ANSWER TO WHAT LANDS IN THEM" },
    { "smooth_bends", &s_bends, 0, 1, "the lava lamp and the slime falls bend without kinks",
      SETTING_PICTURE, "SMOOTH BENDS", "THE LAVA LAMP AND THE SLIME FALLS WITHOUT KINKS" },
};
const EvilMod evil_better_water = { .name = "better-water", .settings = k_settings, .settingCount = 2, .frame = frame };
