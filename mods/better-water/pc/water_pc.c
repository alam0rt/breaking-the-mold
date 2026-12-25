/* water_pc.c  --  the setting, and what happens in each step. */
#include <stdlib.h>

#include "evil.h"
#include "water.h"
#include "canal.h"

static int s_water = 1, s_bends = 1, s_canal = 0, s_push = 1;

/* PORT_WATER: 0 to 15 for tests, where it is off otherwise. 1 = water, 2 = bends, 4 = canals,
 * 8 = they push Klaymen. */
static int wanted(int bit, int setting) {
    static int forced = -2;
    if (forced == -2) {
        const char *env = getenv("PORT_WATER");
        forced = env ? atoi(env) : -1;
    }
    return !evil_classic() && (forced >= 0 ? (forced & bit) != 0 : !evil_test_plain() && setting);
}
int water_wanted(void) { return wanted(1, s_water); }
int smooth_bends(void) { return wanted(2, s_bends); }
int canal_wanted(void) { return wanted(4, s_canal); }
int canal_push_wanted(void) { return wanted(8, s_push); }

static void frame(void) {
    if (canal_wanted()) canal_frame();
    else canal_forget();
    if (!water_wanted()) return;
    water_bodies();
    water_sim_step();
}

static const PortSetting k_settings[] = {
    { "better_water", &s_water, 0, 1, "reflections have waves, which answer to what lands in the water",
      SETTING_PICTURE, "BETTER WATER", "REFLECTIONS WITH WAVES THAT ANSWER TO WHAT LANDS IN THEM", .looks = 1, .locked = evil_locked, .play = EVIL_PART },
    { "smooth_bends", &s_bends, 0, 1, "the lava lamp and the slime falls bend without kinks",
      SETTING_PICTURE, "SMOOTH BENDS", "THE LAVA LAMP AND THE SLIME FALLS WITHOUT KINKS", .looks = 1, .locked = evil_locked, .play = EVIL_PART },
    { "canal_water", &s_canal, 0, 1, "there is water where Klaymen dives with Finn, with waves that things float on",
      SETTING_PICTURE, "WATER IN THE CANALS", "WAVES, WAKES AND THINGS THAT FLOAT, WHERE KLAYMEN SWIMS WITH FINN", .locked = evil_locked, .play = EVIL_BOX + 3 },
    { "canal_push", &s_push, 0, 1, "the water in the canals moves Klaymen too",
      SETTING_GAME, "WAVES PUSH KLAYMEN", "THE WATER IN THE CANALS CARRIES HIM ALONG AND THROWS HIM ABOUT", .locked = evil_locked, .play = EVIL_FIXED },
};
/* Mines and clayballs float away even when he is not pushed. The same word in all stages, not
 * only where there are canals, so that a whole game is played under one rule. */
static const char *rule(void) { return !canal_wanted() ? 0 : canal_push_wanted() ? "canals-push" : "canals"; }

static void event(const EvilEvent *e) { if (e->what == EVIL_STAGE_START) canal_begin(); }

const EvilMod evil_better_water = { .name = "better-water", .settings = k_settings, .settingCount = 4, .frame = frame, .rule = rule, .event = event };
