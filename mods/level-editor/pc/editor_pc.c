/* editor_pc.c  --  when the editor starts. */
#include <stdlib.h>

#include <SDL2/SDL.h>

#include "editor.h"
#include "evil.h"
#include "port_hal.h"
#include "port_runtime.h"
#include "stage.h"

static int s_wanted;

static int key(int sym) {
    if (sym != SDLK_F8) return 0;
    if (evil_classic()) port_log("the level editor is off in classic mode");
    else s_wanted = 1;
    return 1;
}

static void loop(void) {
    static int read;
    static unsigned at;                     /* PORT_EDIT=n: at that step, for tests */
    if (!read) {
        read = 1;
        if (getenv("PORT_EDIT")) at = (unsigned)strtoul(getenv("PORT_EDIT"), 0, 10);
    }
    if (s_wanted || (at && port_bios_vblank_count() >= at)) {
        s_wanted = 0;
        at = 0;
        port_editor_run();
        if (port_pad_quit_requested()) return;
        port_pad_poll();
    }
    if (getenv("PORT_LIST_OBJECTS") && port_bios_vblank_count() >= 5) {
        port_list_objects();
        port_pad_request_quit();
    }
}

static const char *rule(void) { return stage_is_changed() ? "changed-stage" : 0; }

const EvilMod evil_level_editor = { .name = "level-editor", .key = key, .loop = loop, .quit = port_editor_rescue, .rule = rule };
