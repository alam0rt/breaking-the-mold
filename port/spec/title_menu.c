/* =============================================================================
 * title_menu.c  --  the title menu: what is on it, input and drawing
 * =============================================================================
 * White lettering at the bottom left, over a level that the camera goes through.
 * See port/include/title.h.
 * ========================================================================== */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_hal.h"
#include "port_runtime.h"
#include "host_options.h"
#include "port_saves.h"
#include "title.h"

#if defined(PORT_HAVE_SDL2)
#  include <SDL2/SDL.h>
#  include <SDL2/SDL_opengl.h>
#  define TITLE_USE_GL 1
#else
#  define TITLE_USE_GL 0
#endif

int port_gpu_direct_begin(int *w, int *h);
void port_gpu_direct_end(void);
void port_pad_request_quit(void);

/* ---- the levels ----------------------------------------------------------- */

const TitleLevel g_titleLevels[] = {
    { 1, 3, 1, "SKULLMONKEY GATE" },
    { 2, 5, 1, "SCIENCE CENTER" },
    { 3, 4, 1, "MONKEY SHRINES" },
    { 5, 1, 0, "THE AMAZING DRIVEY FINN" },
    { 4, 1, 0, "SHRINEY GUARD" },
    { 6, 6, 1, "HARD BOILER" },
    { 7, 6, 1, "SNO" },
    { 8, 4, 1, "SKULLMONKEY BRAND HOT DOG FACTORY" },
    { 9, 1, 0, "JOE HEAD JOE" },
    { 10, 5, 1, "ELEVATED STRUCTURE OF TERROR" },
    { 11, 6, 1, "YNT DEATH GARDEN" },
    { 12, 5, 1, "YNT MINES" },
    { 13, 4, 1, "YNT WEEDS" },
    { 14, 5, 1, "YNT EGGS" },
    { 15, 1, 0, "GLENN YNTIS" },
    { 16, 6, 1, "MONK RUSHMORE" },
    { 17, 5, 0, "1970S" },
    { 18, 4, 1, "SOAR HEAD" },
    { 19, 6, 1, "SHARDS" },
    { 20, 5, 1, "CASTLE DE LOS MUERTOS" },
    { 21, 1, 0, "MONKEY MAGE" },
    { 22, 2, 1, "THE INCREDIBLE DRIVEY RUNN" },
    { 23, 6, 1, "WORM GRAVEYARD" },
    { 25, 5, 0, "EVIL ENGINE 9" },
    { 24, 1, 0, "KLOGG" },
};
const int g_titleLevelCount = sizeof(g_titleLevels) / sizeof(g_titleLevels[0]);

static int level_index(int number) {
    int i;
    for (i = 0; i < g_titleLevelCount; i++) if (g_titleLevels[i].number == number) return i;
    return 0;
}

/* What the camera shows while nobody is choosing a level. */
static const TitleScene k_tour[] = {
    /* A ride past the Monkey Shrines: the waterfalls by day, then dusk and night. Two
     * pixels a step, so that the layers behind, at half that and less, glide too. */
    { 3, 3, 213, 128, 2, 0 },
    { 3, 1, 213, 128, 2, 0 },
    { 3, 2, 213, 128, 2, 0 },
};
enum { TOUR = sizeof(k_tour) / sizeof(k_tour[0]) };

/* ---- settings ------------------------------------------------------------- */

enum Kind { HEADING, SWITCH, NUMBER, GAME_SWITCH, GAME_NUMBER, BACK };
enum { FULLSCREEN_ROW = 1 };
typedef struct Setting {
    unsigned char kind;
    const char *label, *help;
    int *value;                             /* a setting of the port, or ...       */
    int game;                               /* ... of the game: TITLE_MUSIC etc.   */
    int max, step;
    const char *key;                        /* changes it at any time              */
} Setting;

static const Setting k_settings[] = {
    { HEADING, "PICTURE", 0, 0, 0, 0, 0 },
    { SWITCH, "FULL SCREEN", "FILLS THE SCREEN", &g_host_options.fullscreen, 0, 1, 1, "F11" },
    { SWITCH, "WIDE VIEW", "MORE OF THE LEVEL AT THE SIDES INSTEAD OF BLACK BARS", &g_host_options.wide, 0, 1, 1, "F10" },
    { NUMBER, "VIEW DISTANCE", "HOW FAR BACK THE CAMERA IS. FARTHER SHOWS MORE OF THE LEVEL", &g_host_options.zoom, 0, 4, 1, "F6" },
    { SWITCH, "SMOOTH MOTION", "MORE THAN THE ORIGINAL 50 PICTURES A SECOND, IF THE MONITOR CAN SHOW THEM", &g_host_options.smooth, 0, 1, 1, "F7" },
    { SWITCH, "EVEN PIXELS", "ONLY WHOLE MULTIPLES OF THE ORIGINAL PICTURE. BARS MAY BE WIDER", &g_host_options.integer_scale, 0, 1, 1 },
    { SWITCH, "WAIT FOR MONITOR", "PREVENTS TEARING", &g_host_options.vsync, 0, 1, 1 },
    { SWITCH, "PLAIN LETTERS", "THIS MENU IN THE LETTERS OF THE GAMES OWN DEBUG MENU", &g_host_options.menu_font, 0, 1, 1 },
    { HEADING, "", 0, 0, 0, 0, 0 },
    { HEADING, "GAME", 0, 0, 0, 0, 0 },
    { SWITCH, "SUPER CLAY BOY", "RUN FASTER, STEER IN THE AIR, JUMP OFF WALLS, LOSE NO LIVES", &g_host_options.super, 0, 1, 1, "F9" },
    { SWITCH, "FILMS", "SHOWS THE FILMS. ANY BUTTON SKIPS ONE", &g_host_options.films, 0, 1, 1 },
    { SWITCH, "PAUSE WHEN AWAY", "STOPS WHILE ANOTHER WINDOW IS IN USE", &g_host_options.pause_unfocused, 0, 1, 1 },
    { HEADING, "", 0, 0, 0, 0, 0 },
    { HEADING, "SOUND", 0, 0, 0, 0, 0 },
    { NUMBER, "VOLUME", "EVERYTHING TOGETHER", &g_host_options.volume, 0, 100, 5 },
    { GAME_NUMBER, "MUSIC", "", 0, TITLE_MUSIC, 4, 1 },
    { GAME_NUMBER, "MENU MUSIC", "", 0, TITLE_SONG, 0, 1 },
    { GAME_NUMBER, "EFFECTS", "", 0, TITLE_EFFECTS, 4, 1 },
    { GAME_SWITCH, "STEREO", "", 0, TITLE_STEREO, 1, 1 },
    { HEADING, "", 0, 0, 0, 0, 0 },
    { HEADING, "CONTROLS", 0, 0, 0, 0, 0 },
    { GAME_NUMBER, "LAYOUT", "", 0, TITLE_LAYOUT, 4, 1 },
    { BACK, "BACK", "", 0, 0, 0, 0 },
};
enum { SETTINGS = sizeof(k_settings) / sizeof(k_settings[0]) };

/* The original's five layouts, as in menu.cc: what runs, jumps and shoots. */
enum { UP = 0x1000, RIGHT = 0x2000, DOWN = 0x4000, LEFT = 0x8000, START = 0x800,
       TRIANGLE = 0x10, CIRCLE = 0x20, CROSS = 0x40, SQUARE = 0x80 };
static const unsigned char k_layouts[5][3] = {
    { SQUARE, CROSS, CIRCLE }, { TRIANGLE, CIRCLE, SQUARE }, { CROSS, SQUARE, CIRCLE },
    { CIRCLE, TRIANGLE, SQUARE }, { CIRCLE, CROSS, SQUARE },
};

static int setting_value(const Setting *s) { return s->value ? *s->value : port_title_get(s->game); }

/* How far back: 0 = as the original, up to port_gpu_zoom_steps(). The setting itself is
 * in pixels of the window, so there the farther, the lower the number. */
static int zoom_place(int zoom) {
    int place = zoom ? port_gpu_zoom_steps() + 1 - zoom : 0;
    return place > 0 ? place : 0;
}

static void change_setting(const Setting *s, int by) {
    int old = setting_value(s), now = old;
    if (s->kind == SWITCH || s->kind == GAME_SWITCH) now = !old;
    else if (s->value == &g_host_options.zoom) {
        int place = zoom_place(old) + by, steps = port_gpu_zoom_steps();
        if (place < 0 || place > steps) return;
        now = place ? steps + 1 - place : 0;
    } else if ((s->game == TITLE_LAYOUT || s->game == TITLE_SONG) && !s->value) {
        int n = s->game == TITLE_SONG ? port_title_songs() : s->max + 1;
        now = (old + by + n) % n;
    } else {
        now = old + by * s->step;
        if (now < 0) now = 0;
        if (now > s->max) now = s->max;
    }
    if (now == old) return;
    if (s->value == &g_host_options.fullscreen) port_window_toggle_fullscreen();
    else if (s->value) {
        *s->value = now;
        if (s->value == &g_host_options.vsync) port_gpu_set_vsync(now);
        if (s->value == &g_host_options.volume) port_spu_set_volume(now);
        host_options_changed();
    } else port_title_set(s->game, now);
    port_title_sound(0);
}

static void setting_text(const Setting *s, char *out, size_t size) {
    int v = setting_value(s);
    out[0] = 0;
    if (s->kind == HEADING || s->kind == BACK) return;
    if (s->kind == SWITCH || s->kind == GAME_SWITCH) snprintf(out, size, "%s", v ? "ON" : "OFF");
    else if (s->value == &g_host_options.zoom) snprintf(out, size, zoom_place(v) ? "%d" : "NORMAL", zoom_place(v));
    else if (!s->value && s->game == TITLE_SONG && v < SONG_FIRST) snprintf(out, size, v == SONG_SCENERY ? "SCENERY" : "TITLE");
    else if (!s->value && s->game == TITLE_SONG) snprintf(out, size, "SONG %d", v - SONG_FIRST + 1);
    else if (!s->value && s->game == TITLE_LAYOUT) snprintf(out, size, "%d", v + 1);
    else snprintf(out, size, "%d", v);
}

/* ---- the pages ------------------------------------------------------------ */

enum Page { MAIN, LOAD, LEVELS, SETTINGS_PAGE, PAGES };
enum MainRow { CONTINUE, NEW_GAME, LOAD_GAME, LEVEL_SELECT, OPTIONS, QUIT, MAIN_ROWS };
static const char *const k_main[MAIN_ROWS] = { "CONTINUE", "NEW GAME", "LOAD GAME", "LEVEL SELECT", "OPTIONS", "QUIT GAME" };

static int s_page, s_row[PAGES] = { -1 }, s_top[PAGES], s_part = 1, s_erase = -1;
static int s_held;                          /* steps that a direction has been held */
static int s_fade = 100, s_out;             /* 0 = clear, 100 = black; going out    */
static int s_ask, s_a, s_b;                 /* what to do once it is black          */
static int s_tour, s_browse, s_settle;      /* the scene; the chosen level instead  */
static TitleScene s_scene;

/* The saved games, the newest first. */
static int saves(int *slots) {
    int n = 0, i, j;
    for (i = 0; i < PORT_SAVE_SLOTS; i++) {
        const SavedGame *g = port_saves_get(i);
        if (!g) continue;
        for (j = n++; j > 0 && port_saves_get(slots[j - 1])->order < g->order; j--) slots[j] = slots[j - 1];
        slots[j] = i;
    }
    return n;
}

static int rows(int page) {
    int slots[PORT_SAVE_SLOTS];
    switch (page) {
    case MAIN: return MAIN_ROWS;
    case LOAD: return saves(slots) + 1;
    case LEVELS: return g_titleLevelCount + 2;      /* the password, and back */
    default: return SETTINGS;
    }
}
static int can_choose(int page, int row) {
    if (page == MAIN && (row == CONTINUE || row == LOAD_GAME)) return port_saves_newest() >= 0;
    return page != SETTINGS_PAGE || k_settings[row].kind != HEADING;
}
static int browsing_level(void) { return s_page == LEVELS && s_row[LEVELS] < g_titleLevelCount; }

static void row_text(int page, int row, char *left, char *right, size_t size) {
    int slots[PORT_SAVE_SLOTS], n;
    left[0] = right[0] = 0;
    switch (page) {
    case MAIN:
        snprintf(left, size, "%s", k_main[row]);
        break;
    case LOAD:
        n = saves(slots);
        if (row < n) {
            const SavedGame *g = port_saves_get(slots[row]);
            snprintf(left, size, "%s", g_titleLevels[level_index(g->level)].name);
            snprintf(right, size, "LIVES %d", g->lives);
        } else snprintf(left, size, "BACK");
        break;
    case LEVELS:
        if (row < g_titleLevelCount) {
            const TitleLevel *l = &g_titleLevels[row];
            snprintf(left, size, "%s", l->name);
            if (row != s_row[LEVELS] || l->parts < 2) break;
            if (l->bonus && s_part == l->parts) snprintf(right, size, "BONUS");
            else snprintf(right, size, "PART %d", s_part);
        } else snprintf(left, size, row == g_titleLevelCount ? "ENTER PASSWORD" : "BACK");
        break;
    default:
        snprintf(left, size, "%s", k_settings[row].label);
        setting_text(&k_settings[row], right, size);
        break;
    }
}

static void help_text(char *out, size_t size) {
    int slots[PORT_SAVE_SLOTS], n = saves(slots), row = s_row[s_page];
    out[0] = 0;
    if (s_page == MAIN && row == CONTINUE && n) {
        const SavedGame *g = port_saves_get(slots[0]);
        snprintf(out, size, "%s. LIVES %d", g_titleLevels[level_index(g->level)].name, g->lives);
    } else if (s_page == LOAD && row < n) {
        char load[32] = "ENTER", erases[32] = "DELETE";
        if (port_pad_has_controller()) {
            port_pad_button_name(CROSS, load, sizeof(load));
            port_pad_button_name(SQUARE, erases, sizeof(erases));
        }
        if (s_erase == row) snprintf(out, size, "%s AGAIN TO ERASE THIS GAME", erases);
        else snprintf(out, size, "%s LOADS, %s ERASES", load, erases);
    } else if (browsing_level() && g_titleLevels[row].parts > 1) {
        snprintf(out, size, "LEFT AND RIGHT CHOOSE THE PART");
    } else if (s_page == SETTINGS_PAGE) {
        const Setting *s = &k_settings[row];
        if (s->kind == GAME_NUMBER && s->game == TITLE_LAYOUT) {
            const unsigned char *l = k_layouts[port_title_get(TITLE_LAYOUT) % 5];
            char run[32], jump[32], shoot[32];
            port_pad_button_name(l[0], run, sizeof(run));
            port_pad_button_name(l[1], jump, sizeof(jump));
            port_pad_button_name(l[2], shoot, sizeof(shoot));
            snprintf(out, size, "%s JUMPS, %s SHOOTS, %s RUNS", jump, shoot, run);
        } else if (s->kind == GAME_NUMBER && s->game == TITLE_SONG) {
            int v = port_title_get(TITLE_SONG), level, stage;
            const TitleLevel *l;
            port_title_song_from(v, &level, &stage);
            l = &g_titleLevels[level_index(level)];
            if (v == SONG_SCENERY) snprintf(out, size, "WHATEVER BELONGS TO THE LEVEL IN THE VIEW");
            else if (!level) snprintf(out, size, "THE TITLE SONG");
            else if (stage > l->parts) snprintf(out, size, "FROM THE INTRODUCTION");
            else if (l->bonus && stage == l->parts) snprintf(out, size, "FROM THE BONUS ROOMS");
            else if (l->parts > 1) snprintf(out, size, "FROM %s, PART %d", l->name, stage);
            else snprintf(out, size, "FROM %s", l->name);
        } else if (s->key && !port_pad_has_controller()) snprintf(out, size, "%s. KEY %s", s->help, s->key);
        else snprintf(out, size, "%s", s->help);
    }
}

/* ---- for the game's side -------------------------------------------------- */

int port_title_wanted(void) {
    static int forced = -2;
    if (forced == -2) {
        const char *env = getenv("PORT_MENU");
        forced = env ? atoi(env) != 0 : host_options_scripted() ? 0 : -1;
    }
    return forced >= 0 ? forced : g_host_options.menu;
}

const TitleScene *port_title_scene(void) {
    const char *env = getenv("PORT_TITLE_SCENE");       /* level,stage,x,y,dx,dy: for tests */
    if (s_browse) {
        int i;
        memset(&s_scene, 0, sizeof(s_scene));
        s_scene.level = (unsigned char)(s_browse >> 8);
        s_scene.stage = (unsigned char)s_browse;
        s_scene.x = s_scene.y = -1;
        for (i = 0; i < TOUR; i++) {
            if (k_tour[i].level == s_scene.level && k_tour[i].stage == s_scene.stage) s_scene = k_tour[i];
        }
    } else {
        s_scene = k_tour[s_tour % TOUR];
        if (env) {
            int v[6] = { 1, 1, -1, -1, 1, 0 };
            sscanf(env, "%d,%d,%d,%d,%d,%d", v, v + 1, v + 2, v + 3, v + 4, v + 5);
            s_scene = (TitleScene){ (unsigned char)v[0], (unsigned char)v[1], (short)v[2], (short)v[3], (signed char)v[4], (signed char)v[5] };
        }
    }
    return &s_scene;
}
int port_title_own_song(void) { return s_browse != 0; }

void port_title_shown(void) {
    s_fade = 100;
    s_out = 0;
    s_ask = TITLE_NOTHING;
    port_pad_take_menu_keys();
    if (s_row[MAIN] < 0) s_row[MAIN] = port_saves_newest() >= 0 ? CONTINUE : NEW_GAME;
}

/* ---- input ---------------------------------------------------------------- */

enum { FADE = 5, SETTLE = 18, REPEAT_AFTER = 18, REPEAT_EVERY = 4 };

static void ask(int what, int a, int b) {
    s_ask = what;
    s_a = a;
    s_b = b;
    s_out = 1;
}
static void go(int page) {
    s_page = page;
    s_erase = -1;
    if (page == LEVELS) s_part = 1;
    if (page != MAIN) {
        s_row[page] = page == SETTINGS_PAGE ? FULLSCREEN_ROW : 0;
        s_top[page] = 0;
    }
    s_settle = 0;
}
static void move_row(int by) {
    int n = rows(s_page), row = s_row[s_page];
    do row = (row + by + n) % n; while (!can_choose(s_page, row));
    s_row[s_page] = row;
    s_erase = -1;
    s_part = 1;
    s_settle = 0;
    port_title_sound(0);
}
static void sideways(int by) {
    if (s_page == SETTINGS_PAGE) change_setting(&k_settings[s_row[s_page]], by);
    if (browsing_level()) {
        int parts = g_titleLevels[s_row[LEVELS]].parts;
        if (parts < 2) return;
        s_part = (s_part - 1 + by + parts) % parts + 1;
        s_settle = 0;
        port_title_sound(0);
    }
}
static void choose(void) {
    int slots[PORT_SAVE_SLOTS], n = saves(slots), row = s_row[s_page];
    port_title_sound(1);
    switch (s_page) {
    case MAIN:
        switch (row) {
        case CONTINUE: if (n) ask(TITLE_LOAD, slots[0], 0); break;
        case NEW_GAME: ask(TITLE_NEW_GAME, 0, 0); break;
        case LOAD_GAME: go(LOAD); break;
        case LEVEL_SELECT: go(LEVELS); break;
        case OPTIONS: go(SETTINGS_PAGE); break;
        case QUIT: ask(TITLE_QUIT, 0, 0); break;
        }
        break;
    case LOAD:
        if (row < n) ask(TITLE_LOAD, slots[row], 0);
        else go(MAIN);
        break;
    case LEVELS:
        if (row < g_titleLevelCount) ask(TITLE_LEVEL, g_titleLevels[row].number, s_part);
        else if (row == g_titleLevelCount) ask(TITLE_PASSWORD, 0, 0);
        else go(MAIN);
        break;
    default:
        if (k_settings[row].kind == BACK) go(MAIN);
        else if (k_settings[row].kind == SWITCH || k_settings[row].kind == GAME_SWITCH) change_setting(&k_settings[row], 1);
        break;
    }
}
static void erase(void) {
    int slots[PORT_SAVE_SLOTS], n = saves(slots), row = s_row[LOAD];
    if (row >= n) return;
    if (s_erase != row) {
        s_erase = row;
        port_title_sound(0);
        return;
    }
    s_erase = -1;
    port_title_sound(port_saves_erase(slots[row]) ? 1 : 2);
    if (port_saves_newest() < 0) {
        go(MAIN);
        s_row[MAIN] = NEW_GAME;
    }
}

int port_title_step(unsigned pressed, unsigned held, int ended, int *a, int *b) {
    enum { WAYS = UP | DOWN | LEFT | RIGHT };
    int keys = port_pad_take_menu_keys(), browse;

    if (s_out) {
        /* The menu goes on working while only the scene changes; not in the step in which
         * something is pressed, or that would be lost. */
        s_fade = s_fade + FADE < 100 ? s_fade + FADE : 100;
        if (s_fade == 100 && (s_ask != TITLE_SCENE || !pressed)) {
            if (s_ask == TITLE_NEW_GAME || s_ask == TITLE_LOAD || s_ask == TITLE_LEVEL) {
                s_browse = 0;                       /* for the next time */
                go(MAIN);
                s_row[MAIN] = -1;
            }
            *a = s_a;
            *b = s_b;
            return s_ask;
        }
    } else if (s_fade > 0) s_fade -= FADE;
    if (s_out && s_ask != TITLE_SCENE) return TITLE_NOTHING;

    s_held = held & WAYS ? s_held + 1 : 0;
    if (s_held > REPEAT_AFTER && (s_held - REPEAT_AFTER) % REPEAT_EVERY == 0) pressed |= held & WAYS;
    if (keys & MENU_KEY_BACK) pressed = (pressed & ~START) | TRIANGLE;      /* Escape is also Start in the game */
    if (keys & MENU_KEY_DELETE) pressed |= SQUARE;

    if (pressed & UP) move_row(-1);
    else if (pressed & DOWN) move_row(1);
    else if (pressed & LEFT) sideways(-1);
    else if (pressed & RIGHT) sideways(1);
    else if (pressed & (CROSS | START)) choose();
    else if (pressed & SQUARE && s_page == LOAD) erase();
    else if (pressed & (TRIANGLE | CIRCLE) && s_page != MAIN) {
        port_title_sound(1);
        go(MAIN);
    }

    /* The level that is chosen is shown once the choice has settled. */
    browse = browsing_level() ? g_titleLevels[s_row[LEVELS]].number << 8 | s_part : s_page == LEVELS ? s_browse : 0;
    if (!s_out || s_ask == TITLE_SCENE) {
        if (browse != s_browse) {
            if (++s_settle >= SETTLE) {
                s_browse = browse;
                ask(TITLE_SCENE, 0, 0);
            }
        } else if (ended && !s_out) {
            if (!s_browse) s_tour++;
            ask(TITLE_SCENE, 0, 0);
        }
    }
    return TITLE_NOTHING;
}

/* ---- drawing -------------------------------------------------------------- */

#if TITLE_USE_GL
static struct { GLuint tex; int w; } s_glyphs[128], s_plain[128];
static GLuint s_logo;
static int s_logo_w, s_logo_h;
static int U;                               /* pixels of the window to one of a letter */

/* The two looks. All in pixels of a letter; line: from the top of a letter to where it stands. */
typedef struct Look {
    int height;                             /* of the picture, at least            */
    int letter, line, space;
    int x, row, foot, split, helpRow, column, most, cursor;
} Look;
static const Look k_looks[2] = {
    { 360, TITLE_LETTER_H, TITLE_LINE, 6, 26, 17, 12, 6, 15, 300, 11, 0 },
    { 240, 8, 7, 8, 8, 10, 8, 5, 10, 240, 14, 16 },    /* "> " before the chosen one */
};
static const Look *L = &k_looks[0];
static int plain(void) { return L == &k_looks[1]; }

static GLuint new_texture(int w, int h, const void *rgba) {
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    return tex;
}

static void make_glyphs(void) {
    static unsigned char dot[TITLE_LETTER_H * 2], comma[TITLE_LETTER_H * 2];
    int c, i, w, h;
    unsigned char *logo;
    /* A full stop and a comma: the lettering has none. */
    for (i = TITLE_LINE - 2; i < TITLE_LINE; i++) dot[i * 2] = dot[i * 2 + 1] = 230;
    memcpy(comma, dot, sizeof(dot));
    comma[TITLE_LINE * 2 + 1] = 230;
    comma[TITLE_LINE * 2 + 2] = 160;
    for (c = 0; c < 128; c++) {
        const unsigned char *ink = c == '.' ? (w = 2, dot) : c == ',' ? (w = 2, comma) : port_art_letter(c, &w);
        unsigned char *px;
        if (!ink) continue;
        px = malloc((size_t)w * TITLE_LETTER_H * 4);
        if (!px) continue;
        for (i = 0; i < w * TITLE_LETTER_H; i++) {
            memset(px + i * 4, 255, 3);
            px[i * 4 + 3] = ink[i];
        }
        s_glyphs[c].tex = new_texture(w, TITLE_LETTER_H, px);
        s_glyphs[c].w = w;
        free(px);
    }
    for (c = 0; c < 96; c++) {
        const unsigned char *ink = port_art_debug_letter(c);
        unsigned char px[64 * 4];
        if (!ink) continue;
        for (i = 0; i < 64; i++) {
            memset(px + i * 4, 255, 3);
            px[i * 4 + 3] = ink[i];
        }
        s_plain[c].tex = new_texture(8, 8, px);
        s_plain[c].w = 8;
    }
    logo = port_art_logo(&s_logo_w, &s_logo_h);
    if (logo) s_logo = new_texture(s_logo_w, s_logo_h, logo);
    free(logo);
}

static int step_of(int c) {
    return plain() ? 8 : s_glyphs[c].tex ? s_glyphs[c].w + 1 : L->space;
}
static int text_width(const char *t) {
    int w = 0;
    for (; *t; t++) w += step_of(*t & 127);
    return w;
}
static void picture(GLuint tex, double x, double y, double w, double h) {
    glBindTexture(GL_TEXTURE_2D, tex);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2d(x * U, y * U);
    glTexCoord2f(1, 0); glVertex2d((x + w) * U, y * U);
    glTexCoord2f(1, 1); glVertex2d((x + w) * U, (y + h) * U);
    glTexCoord2f(0, 1); glVertex2d(x * U, (y + h) * U);
    glEnd();
}
/* line: where the letters stand. */
static void text(int x, int line, const char *t, float light) {
    int pass;
    glEnable(GL_TEXTURE_2D);
    for (pass = 0; pass < 2; pass++) {
        const char *p;
        int at = x + !pass, y = line - L->line + !pass;
        if (pass) glColor4f(1, 1, 1, light);
        else glColor4f(0, 0, 0, 0.8f * light);
        for (p = t; *p; p++) {
            int c = (unsigned char)*p & 127;
            GLuint tex = plain() ? s_plain[c].tex : s_glyphs[c].tex;
            if (tex) picture(tex, at, y, plain() ? 8 : s_glyphs[c].w, L->letter);
            at += step_of(c);
        }
    }
}
/* Darker towards the bottom. */
static void shade(double top, double bottom, double right, float from, float to) {
    glDisable(GL_TEXTURE_2D);
    glBegin(GL_QUADS);
    glColor4f(0, 0, 0, from); glVertex2d(0, top); glVertex2d(right, top);
    glColor4f(0, 0, 0, to); glVertex2d(right, bottom); glVertex2d(0, bottom);
    glEnd();
}

enum { HELP_LINES = 2 };

/* In as many lines as it takes, cut between words. */
static void draw_help(const char *t, int line, int width) {
    char part[128];
    while (*t) {
        int n = 0, i;
        for (i = 0; t[i] && i < (int)sizeof(part) - 1; i++) {
            if (t[i + 1] == ' ' || !t[i + 1]) {
                memcpy(part, t, (size_t)i + 1);
                part[i + 1] = 0;
                if (n && text_width(part) > width) break;
                n = i + 1;
            }
        }
        if (!n) return;
        memcpy(part, t, (size_t)n);
        part[n] = 0;
        text(L->x + L->cursor, line, part, 0.75f);
        line += L->helpRow;
        t += n;
        while (*t == ' ') t++;
    }
}

static void draw_menu(int w, int h) {
    int X, vw, vh, n = rows(s_page), row = s_row[s_page], show, first, i, line, column, count = 0;
    char left[64], right[64], help[160];

    L = &k_looks[g_host_options.menu_font != 0];
    U = (h + L->height - 1) / L->height;
    X = L->x + L->cursor;
    vw = w / U;
    vh = h / U;
    column = vw - X - L->x < L->column ? vw - X - L->x : L->column;
    if (s_page == MAIN) shade(h * 0.35, h, w, 0, 0.75f);
    else shade(0, h, w, 0.35f, 0.85f);

    /* On the main page what cannot be chosen is left out. */
    for (i = 0; i < n; i++) count += s_page != MAIN || can_choose(MAIN, i);
    show = (vh - L->foot - HELP_LINES * L->helpRow - L->split - 24) / L->row;
    if (show > L->most) show = L->most;
    if (show > count) show = count;
    first = s_top[s_page];
    if (row < first) first = row;
    if (row > 0 && row == first && !can_choose(s_page, row - 1)) first = row - 1;   /* with its heading */
    if (row >= first + show) first = row - show + 1;
    if (first > n - show) first = n - show;
    if (first < 0 || s_page == MAIN) first = 0;
    s_top[s_page] = first;

    line = vh - L->foot - HELP_LINES * L->helpRow - (show - 1) * L->row - L->split;
    if (s_page == MAIN && s_logo) {
        glEnable(GL_TEXTURE_2D);
        glColor4f(1, 1, 1, 1);
        {
            /* The logo keeps its size, so its place is worked out in pixels of the window. */
            int left = (plain() ? X : X - 6) * U, bottom = (line - L->line - 12) * U, unit = (h + 359) / 360, was = U;
            U = 1;
            picture(s_logo, left, bottom - s_logo_h * unit, s_logo_w * unit, s_logo_h * unit);
            U = was;
        }
    }
    for (i = first; i < n && show > 0; i++) {
        float light = i == row ? 1.0f : plain() ? 0.65f : 0.5f;
        if (s_page == MAIN && !can_choose(MAIN, i)) continue;
        show--;
        row_text(s_page, i, left, right, sizeof(left));
        if (s_page == SETTINGS_PAGE && k_settings[i].kind == HEADING) light = plain() ? 0.4f : 0.28f;
        /* A long name in a narrow window loses its last words. */
        while (right[0] && text_width(left) + text_width(right) + 2 * L->space > column && strrchr(left, ' ')) *strrchr(left, ' ') = 0;
        if (L->cursor && i == row) text(L->x, line, ">", light);
        text(X, line, left, light);
        if (right[0]) text(X + column - text_width(right), line, right, light);
        line += L->row;
    }
    help_text(help, sizeof(help));
    draw_help(help, vh - L->foot - (HELP_LINES - 1) * L->helpRow, vw - X - L->x);
}
#endif

void port_title_draw(void) {
#if TITLE_USE_GL
    int w, h;
    static int made;
    if (!g_titleTouring || !port_gpu_direct_begin(&w, &h)) return;
    if (!made) {
        made = 1;
        make_glyphs();
    }
    if (getenv("PORT_TITLE_BARE")) { port_gpu_direct_end(); return; }    /* for tests: no menu */
    if (s_fade > 0) shade(0, h, w, s_fade / 100.0f, s_fade / 100.0f);
    if (!(s_out && s_ask != TITLE_SCENE && s_fade >= 100)) draw_menu(w, h);
    port_gpu_direct_end();
#endif
}
