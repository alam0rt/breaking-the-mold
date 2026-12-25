/* Better enemies: the setting. What else a mod can do is in mods/evil-engine/include/evil.h. */
#include <stdlib.h>

#include "evil.h"
#include "better_enemies.h"

static int s_on;

int better_enemies_wanted(void) {
    static int forced = -1;
    if (forced < 0) {
        const char *env = getenv("PORT_BETTER_ENEMIES");
        forced = env && atoi(env);
    }
    return (forced || s_on) && !evil_classic();
}

static const PortSetting k_settings[] = {
    { "better_enemies", &s_on, 0, 1, "shots and dogs that follow Klaymen turn the short way round",
      SETTING_GAME, "BETTER ENEMIES", "SHOTS AND DOGS THAT FOLLOW KLAYMEN TURN THE SHORT WAY ROUND", .locked = evil_locked, .play = EVIL_BOX + 2 },
};
static const char *rule(void) { return better_enemies_wanted() ? "better-enemies" : 0; }
const EvilMod evil_better_enemies = { .name = "better-enemies", .settings = k_settings, .settingCount = 1, .rule = rule };
