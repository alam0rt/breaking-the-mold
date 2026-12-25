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
#include "port_hooks.h"
#include "view.h"

#if defined(PORT_HAVE_SDL2)
#  include <SDL2/SDL.h>
#endif

HostOptions g_host_options = {
    .window_scale = 2, .vsync = 1, .pause_unfocused = 1, .films = 1, .volume = 100,
};

static int  move_fullscreen(int by) { (void)by; port_window_toggle_fullscreen(); return 1; }
static void set_vsync(void) { port_gpu_set_vsync(g_host_options.vsync); }
static void set_volume(void) { port_spu_set_volume(g_host_options.volume); }

static const PortSetting k_settings[] = {
    { "fullscreen", &g_host_options.fullscreen, 0, 1, "start in fullscreen (F11 or Alt+Enter while playing)",
      SETTING_PICTURE, "FULL SCREEN", "FILLS THE SCREEN", "F11", .move = move_fullscreen },
    { "window_scale", &g_host_options.window_scale, 1, 16, "window size, in multiples of 320x240" },
    { "integer_scale", &g_host_options.integer_scale, 0, 1, "only whole multiples of 320x240: even pixels, wider bars",
      SETTING_PICTURE, "EVEN PIXELS", "ONLY WHOLE MULTIPLES OF THE ORIGINAL PICTURE. BARS MAY BE WIDER" },
    { "vsync", &g_host_options.vsync, 0, 1, "wait for the monitor, which prevents tearing",
      SETTING_PICTURE, "WAIT FOR MONITOR", "PREVENTS TEARING", .changed = set_vsync },
    { "pause_unfocused", &g_host_options.pause_unfocused, 0, 1, "freeze while another window has the focus",
      SETTING_GAME, "PAUSE WHEN AWAY", "STOPS WHILE ANOTHER WINDOW IS IN USE" },
    { "films", &g_host_options.films, 0, 1, "show the films; any button skips one, Start the whole introduction",
      SETTING_GAME, "FILMS", "SHOWS THE FILMS. ANY BUTTON SKIPS ONE" },
    { "volume", &g_host_options.volume, 0, 100, "- and = while playing",
      SETTING_SOUND, "VOLUME", "EVERYTHING TOGETHER", .step = 5, .changed = set_volume },
};
enum { OWN_SETTINGS = sizeof(k_settings) / sizeof(k_settings[0]) };

const PortSetting *host_setting(int i) {
    if (i < OWN_SETTINGS) return &k_settings[i];
    return g_portHooks.setting ? g_portHooks.setting(i - OWN_SETTINGS) : 0;
}

int host_setting_move(const PortSetting *s, int by) {
    int old = *s->value, now = old;
    if (s->locked && s->locked()) return 0;
    if (s->move) {
        if (!s->move(by)) return 0;
    } else {
        if (s->min == 0 && s->max == 1) now = !old;
        else now += by * (s->step ? s->step : 1);
        if (now < s->min) now = s->min;
        if (now > s->max) now = s->max;
        if (now == old) return 0;
        *s->value = now;
    }
    if (s->changed) s->changed();
    host_options_changed();
    return 1;
}

void host_setting_text(const PortSetting *s, char *out, unsigned size) {
    if (s->locked && s->locked() == 1) snprintf(out, size, "OFF");
    else if (s->text) s->text(out, size);
    else if (s->min == 0 && s->max == 1) snprintf(out, size, "%s", *s->value ? "ON" : "OFF");
    else snprintf(out, size, "%d", *s->value);
}

/* Lines for settings that are not in this build: they stay in the file. */
static char s_others[4096];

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

int host_options_keeps(void) { return !g_portJob && !host_options_scripted(); }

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
    const PortSetting *s;
    int i;
    for (i = 0; (s = host_setting(i)); i++) {
        char *end;
        long n;
        if (strcmp(name, s->name) != 0) continue;
        n = strtol(value, &end, 10);
        if (end == value || *end || n < s->min || n > s->max) {
            port_log("options: %s must be %d to %d, not '%s'", name, s->min, s->max, value);
        } else {
            *s->value = (int)n;
        }
        return 1;
    }
    return 0;
}

static int write_file(void) {
    char tmp[1040];
    const PortSetting *s;
    FILE *f;
    int i, ok;

    if (!s_path[0]) return 0;
    /* To a second file first: a crash here must not lose the player's keys. */
    snprintf(tmp, sizeof(tmp), "%s.new", s_path);
    f = fopen(tmp, "w");
    if (!f) {
        port_log("options: cannot write %s", tmp);
        return 0;
    }
    fprintf(f, "# Settings of the Skullmonkeys PC port. Delete this file to get the defaults back.\n"
               "# The game writes it again when you change a setting while playing.\n\n");
    fprintf(f, "# Your copy of the game: an image of the disc, GAME.BLB, or library: and the checksum of an\n"
               "# imported one (Options, Game files). Without one the game asks.\ngame = %s\n\n", g_host_options.game);
    for (i = 0; (s = host_setting(i)); i++) {
        int value = *s->value;
        if (g_portHooks.kept) g_portHooks.kept(s, &value);
        fprintf(f, "%s = %d    # %s\n", s->name, value, s->help);
    }
    if (s_others[0]) fprintf(f, "\n# Not in this build.\n%s", s_others);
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
        return 0;
    }
    return 1;
}

void host_options_load(void) {
    const char *env = getenv("PORT_CONFIG");
    char line[1200];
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
        name = trim(line);
        if (strncmp(name, "game", 4) == 0 && *(value = name + 4 + strspn(name + 4, " \t")) == '=') {
            snprintf(g_host_options.game, sizeof(g_host_options.game), "%s", trim(value + 1));   /* with any # */
            continue;
        }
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
            size_t used = strlen(s_others);
            port_log("options: this build has no setting '%s'", name);
            if (used + strlen(name) + strlen(value) + 5 < sizeof(s_others)) {
                snprintf(s_others + used, sizeof(s_others) - used, "%s = %s\n", name, value);
            }
        }
    }
    fclose(f);
    port_log("options: %s", s_path);
}

void host_options_changed(void) {
    s_changed = 1;
}

int host_options_save(void) {
    int ok = !s_changed || write_file();
    s_changed = 0;
    return ok;
}
