/* =============================================================================
 * host_options.c  --  the settings file of the PC port
 * =============================================================================
 * skullmonkeys.ini, in the folder SDL gives for this program (on Linux
 * ~/.local/share/skullmonkeys/). PORT_CONFIG=path uses another file. The first
 * run writes one with every setting in it, so there is no list to look up.
 * ========================================================================== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_runtime.h"
#include "host_options.h"
#include "super.h"
#include "view.h"

#if defined(PORT_HAVE_SDL2)
#  include <SDL2/SDL.h>
#endif

HostOptions g_host_options = {
    0,      /* fullscreen */
    2,      /* window_scale */
    1,      /* wide */
    0,      /* zoom */
    0,      /* integer_scale */
    1,      /* vsync */
    1,      /* smooth */
    1,      /* pause_unfocused */
    0,      /* super */
    1,      /* films */
    100,    /* volume */
    1,      /* menu */
    4, 4,   /* music, effects */
    1,      /* stereo */
    0,      /* layout */
    1,      /* menu_font */
    0,      /* menu_song */
};

static const struct {
    const char *name;
    int        *value;
    int         min, max;
    const char *help;
} k_options[] = {
    { "fullscreen",      &g_host_options.fullscreen,      0, 1,   "start in fullscreen (F11 or Alt+Enter while playing)" },
    { "window_scale",    &g_host_options.window_scale,    1, 16,  "window size, in multiples of 320x240" },
    { "wide",            &g_host_options.wide,            0, 1,   "a wide window shows more of the level (F10 while playing); 0 = always 4:3" },
    { "zoom",            &g_host_options.zoom,            0, 16,  "window pixels to one of the game's (F6 while playing): 1 = tiny sprites and the most of the level; 0 = as high as the original's picture" },
    { "integer_scale",   &g_host_options.integer_scale,   0, 1,   "only whole multiples of 320x240: even pixels, wider bars" },
    { "vsync",           &g_host_options.vsync,           0, 1,   "wait for the monitor, which prevents tearing" },
    { "smooth",          &g_host_options.smooth,          0, 1,   "move smoothly on a monitor above 50 Hz (F7 while playing); shows everything up to 1/50 s later" },
    { "pause_unfocused", &g_host_options.pause_unfocused, 0, 1,   "freeze while another window has the focus" },
    { "super",           &g_host_options.super,           0, 1,   "\"Super Clay Boy\": run, stop and jump off walls like Super Meat Boy (F9 while playing)" },
    { "films",           &g_host_options.films,           0, 1,   "show the films; any button skips one, Start the whole introduction" },
    { "volume",          &g_host_options.volume,          0, 100, "- and = while playing" },
    { "menu",            &g_host_options.menu,            0, 1,   "title menu: 1 = over a tour of the levels, 0 = the original's" },
    { "music",           &g_host_options.music,           0, 4,   "how loud the music is" },
    { "effects",         &g_host_options.effects,         0, 4,   "how loud everything else is" },
    { "stereo",          &g_host_options.stereo,          0, 1,   "0 = mono" },
    { "layout",          &g_host_options.layout,          0, 4,   "which button does what: the original's five layouts" },
    { "menu_font",       &g_host_options.menu_font,       0, 1,   "lettering of the title menu: 0 = the pen of the game's pages, 1 = the plain one of its debug menu" },
    { "menu_song",       &g_host_options.menu_song,       0, 99,  "music of the title menu: 0 = the title song, 1 = the shown level's own, from 2 the game's other songs" },
};
#define OPTION_COUNT ((int)(sizeof(k_options) / sizeof(k_options[0])))

static char s_dir[1024];
static char s_path[1024];
static int  s_changed;

int port_view_forced(void) {
    static int width = -1;
    if (width < 0) {
        const char *env = getenv("PORT_VIEW");
        width = env ? atoi(env) & ~1 : 0;
        if (width < VIEW_W) width = 0;
    }
    return width;
}

int super_wanted(void) {
    static int forced = -1;
    if (forced < 0) {
        const char *env = getenv("PORT_SUPER");
        forced = env && atoi(env);
    }
    return forced || g_host_options.super;
}

int host_options_scripted(void) {
    static const char *const k_test_vars[] = {
        "PORT_MAX_FRAMES", "PORT_AUTOINPUT", "PORT_CAPTURE", "PORT_TRACE_FIFO", "PORT_TRACE_OUT",
    };
    size_t i;
    for (i = 0; i < sizeof(k_test_vars) / sizeof(k_test_vars[0]); i++) {
        if (getenv(k_test_vars[i])) return 1;
    }
    return 0;
}

const char *host_options_dir(void) {
#if defined(PORT_HAVE_SDL2)
    if (!s_dir[0]) {
        char *dir = SDL_GetPrefPath("", "skullmonkeys");
        if (dir) {
            snprintf(s_dir, sizeof(s_dir), "%s", dir);
            SDL_free(dir);
        }
    }
#endif
    return s_dir;
}

/* Cuts the blanks off both ends, in place. */
static char *trim(char *s) {
    char *end;
    while (*s == ' ' || *s == '\t') s++;
    end = s + strlen(s);
    while (end > s && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\n' || end[-1] == '\r')) end--;
    *end = 0;
    return s;
}

static int set_option(const char *name, const char *value) {
    int i;
    for (i = 0; i < OPTION_COUNT; i++) {
        char *end;
        long n;
        if (strcmp(name, k_options[i].name) != 0) continue;
        n = strtol(value, &end, 10);
        if (end == value || *end || n < k_options[i].min || n > k_options[i].max) {
            port_log("options: %s must be %d to %d, not '%s'", name, k_options[i].min, k_options[i].max, value);
        } else {
            *k_options[i].value = (int)n;
        }
        return 1;
    }
    return 0;
}

static void write_file(void) {
    char tmp[1040];
    FILE *f;
    int i, ok;

    if (!s_path[0]) return;
    /* To a second file first: a crash here must not lose the player's keys. */
    snprintf(tmp, sizeof(tmp), "%s.new", s_path);
    f = fopen(tmp, "w");
    if (!f) {
        port_log("options: cannot write %s", tmp);
        return;
    }
    fprintf(f, "# Settings of the Skullmonkeys PC port. Delete this file to get the defaults back.\n"
               "# The game writes it again when you change a setting while playing.\n\n");
    for (i = 0; i < OPTION_COUNT; i++) {
        fprintf(f, "%s = %d    # %s\n", k_options[i].name, *k_options[i].value, k_options[i].help);
    }
    fprintf(f, "\n# Buttons of the PlayStation pad. Up to four names each, with commas between.\n"
               "# key_ takes SDL key names (Space, Left Shift, F5); pad_ takes SDL controller\n"
               "# names (a, b, x, y, dpup, leftshoulder, lefttrigger). The left stick always steers.\n");
    for (i = 0; port_pad_binding_name(i); i++) {
        char text[256];
        port_pad_binding_text(i, text, sizeof(text));
        fprintf(f, "%s = %s\n", port_pad_binding_name(i), text);
    }
    ok = !ferror(f);
    if (fclose(f) != 0) ok = 0;
    if (!ok || rename(tmp, s_path) != 0) {
        port_log("options: cannot write %s", s_path);
        remove(tmp);
    }
}

void host_options_load(void) {
    const char *env = getenv("PORT_CONFIG");
    char line[512];
    FILE *f;

    if (env && *env) {
        snprintf(s_path, sizeof(s_path), "%s", env);
    } else {
        if (host_options_scripted() || !host_options_dir()[0]) return;
        snprintf(s_path, sizeof(s_path), "%sskullmonkeys.ini", host_options_dir());
    }

    f = fopen(s_path, "r");
    if (!f) {
        write_file();
        port_log("options: wrote the defaults to %s", s_path);
        return;
    }
    while (fgets(line, sizeof(line), f)) {
        char *hash = strchr(line, '#');
        char *eq, *name, *value;
        if (hash) *hash = 0;
        name = trim(line);
        if (!*name) continue;
        eq = strchr(name, '=');
        if (!eq) {
            port_log("options: '%s' has no '='", name);
            continue;
        }
        *eq = 0;
        name = trim(name);
        value = trim(eq + 1);
        if (!set_option(name, value) && !port_pad_bind(name, value)) {
            port_log("options: there is no setting '%s'", name);
        }
    }
    fclose(f);
    port_log("options: %s", s_path);
}

void host_options_changed(void) {
    s_changed = 1;
}

void host_options_save(void) {
    if (s_changed) write_file();
    s_changed = 0;
}
