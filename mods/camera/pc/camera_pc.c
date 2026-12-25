/* Camera: the setting. What else a mod can do is in mods/evil-engine/include/evil.h. */
#include <stdlib.h>

#include "evil.h"
#include "camera.h"

static int s_on;

int camera_wanted(void) {
    static int forced = -1;
    if (forced < 0) {
        const char *env = getenv("PORT_CAMERA");
        forced = env && atoi(env);
    }
    return (forced || s_on) && !evil_classic();
}

static const PortSetting k_settings[] = {
    { "camera", &s_on, 0, 1, "the camera moves smoothly, and stays calm while he jumps and turns",
      SETTING_PICTURE, "CALM CAMERA", "SMOOTHER, AND STEADY WHILE KLAYMEN JUMPS AND TURNS", .locked = evil_locked, .play = EVIL_PART },
};
/* Things begin when they come into the picture, and shots end when they leave it. */
static const char *unofficial(void) { return camera_wanted() ? "CALM CAMERA" : 0; }
static void event(const EvilEvent *e) { if (e->what == EVIL_STAGE_START) camera_forget(); }
const EvilMod evil_camera = { .name = "camera", .settings = k_settings, .settingCount = 1, .unofficial = unofficial, .event = event };
