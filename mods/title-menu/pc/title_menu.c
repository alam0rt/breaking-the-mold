/* =============================================================================
 * title_menu.c  --  the menu: what is on it, input and drawing
 * =============================================================================
 * White lettering at the bottom left, over a level that the camera goes through,
 * or the one that is being played.
 * See include/title.h.
 * ========================================================================== */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "evil.h"
#include "port_hal.h"
#include "port_runtime.h"
#include "host_options.h"
#include "port_saves.h"
#include "title.h"
#include "view.h"

#if defined(PORT_HAVE_SDL2)
#  include <SDL2/SDL.h>
#  include <SDL2/SDL_opengl.h>
#  define TITLE_USE_GL 1
#else
#  define TITLE_USE_GL 0
#endif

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
/* Those are no higher than the original's picture. From further back, levels that are. */
static const TitleScene k_farTour[TOUR] = {
    { 7, 2, -1, -1, 2, 0 },
    { 2, 1, 2400, -1, 2, 0 },
    { 1, 1, -1, -1, 2, 0 },
};
static int is_far(void) { return g_viewFar && g_viewFar() > 0; }

/* ---- settings ------------------------------------------------------------- */

/* The rows of the page: every setting that has a label, in groups, and back. */
typedef struct SettingRow { const char *heading; const PortSetting *setting; } SettingRow;
enum { MOST_SETTINGS = 64, FIRST_SETTING = 1 };
static SettingRow s_settings[MOST_SETTINGS];
static int s_settingRows;

static void make_settings(void) {
    static const char *const k_groups[SETTING_GROUPS] = { 0, "PICTURE", "GAME", "SOUND", "CONTROLS" };
    int group, i, any;
    const PortSetting *s;
    s_settingRows = 0;
    for (group = SETTING_PICTURE; group < SETTING_GROUPS; group++) {
        any = 0;
        for (i = 0; (s = host_setting(i)); i++) {
            if (s->group != group || !s->label || s_settingRows > MOST_SETTINGS - 4) continue;
            if (!any && s_settingRows) s_settings[s_settingRows++] = (SettingRow){ "", 0 };
            if (!any) s_settings[s_settingRows++] = (SettingRow){ k_groups[group], 0 };
            any = 1;
            s_settings[s_settingRows++] = (SettingRow){ 0, s };
        }
    }
    s_settings[s_settingRows++] = (SettingRow){ 0, 0 };     /* back */
}

/* The original's five layouts, as in menu.cc: what runs, jumps and shoots. */
enum { UP = 0x1000, RIGHT = 0x2000, DOWN = 0x4000, LEFT = 0x8000, START = 0x800,
       TRIANGLE = 0x10, CIRCLE = 0x20, CROSS = 0x40, SQUARE = 0x80 };
static const unsigned char k_layouts[5][3] = {
    { SQUARE, CROSS, CIRCLE }, { TRIANGLE, CIRCLE, SQUARE }, { CROSS, SQUARE, CIRCLE },
    { CIRCLE, TRIANGLE, SQUARE }, { CIRCLE, CROSS, SQUARE },
};

static int s_menu = 1, s_font = 0;          /* 0 = the original's page; 0 = the pen */
int g_titleSettings[TITLE_SETTINGS] = { 4, 4, 1, 0, 0 };

static void set_music(void) { port_title_apply(TITLE_MUSIC); }
static void set_effects(void) { port_title_apply(TITLE_EFFECTS); }
static void set_stereo(void) { port_title_apply(TITLE_STEREO); }
static void set_layout(void) { port_title_apply(TITLE_LAYOUT); }
static void set_song(void) { port_title_apply(TITLE_SONG); }

static int go_round(int *value, int by, int n) { *value = (*value + by + n) % n; return 1; }
static int move_layout(int by) { return go_round(&g_titleSettings[TITLE_LAYOUT], by, 5); }
static int move_song(int by) { return go_round(&g_titleSettings[TITLE_SONG], by, port_title_songs()); }

static void layout_text(char *out, unsigned size) { snprintf(out, size, "%d", g_titleSettings[TITLE_LAYOUT] + 1); }
static void describe_layout(char *out, unsigned size) {
    const unsigned char *l = k_layouts[g_titleSettings[TITLE_LAYOUT] % 5];
    char run[32], jump[32], shoot[32];
    port_pad_button_name(l[0], run, sizeof(run));
    port_pad_button_name(l[1], jump, sizeof(jump));
    port_pad_button_name(l[2], shoot, sizeof(shoot));
    snprintf(out, size, "%s JUMPS, %s SHOOTS, %s RUNS", jump, shoot, run);
}
static void song_text(char *out, unsigned size) {
    int v = g_titleSettings[TITLE_SONG];
    if (v < SONG_FIRST) snprintf(out, size, v == SONG_SCENERY ? "SCENERY" : "TITLE");
    else snprintf(out, size, "SONG %d", v - SONG_FIRST + 1);
}
static void describe_song(char *out, unsigned size) {
    int v = g_titleSettings[TITLE_SONG], level, stage;
    const TitleLevel *l;
    port_title_song_from(v, &level, &stage);
    l = &g_titleLevels[level_index(level)];
    if (v == SONG_SCENERY) snprintf(out, size, "WHATEVER BELONGS TO THE LEVEL IN THE VIEW");
    else if (!level) snprintf(out, size, "THE TITLE SONG");
    else if (stage > l->parts) snprintf(out, size, "FROM THE INTRODUCTION");
    else if (l->bonus && stage == l->parts) snprintf(out, size, "FROM THE BONUS ROOMS");
    else if (l->parts > 1) snprintf(out, size, "FROM %s, PART %d", l->name, stage);
    else snprintf(out, size, "FROM %s", l->name);
}

static const PortSetting k_own[] = {
    { "menu", &s_menu, 0, 1, "title menu: 1 = over a tour of the levels, 0 = the original's" },
    { "menu_font", &s_font, 0, 1, "lettering of the title menu: 0 = the pen of the game's pages, 1 = the plain one of its debug menu",
      SETTING_PICTURE, "PLAIN LETTERS", "THIS MENU IN THE LETTERS OF THE GAMES OWN DEBUG MENU" },
    { "music", &g_titleSettings[TITLE_MUSIC], 0, 4, "how loud the music is",
      SETTING_SOUND, "MUSIC", "", .changed = set_music },
    { "menu_song", &g_titleSettings[TITLE_SONG], 0, 99, "music of the title menu: 0 = the title song, 1 = the shown level's own, from 2 the game's other songs",
      SETTING_SOUND, "MENU MUSIC", "", .move = move_song, .changed = set_song, .text = song_text, .describe = describe_song },
    { "effects", &g_titleSettings[TITLE_EFFECTS], 0, 4, "how loud everything else is",
      SETTING_SOUND, "EFFECTS", "", .changed = set_effects },
    { "stereo", &g_titleSettings[TITLE_STEREO], 0, 1, "0 = mono",
      SETTING_SOUND, "STEREO", "", .changed = set_stereo },
    { "layout", &g_titleSettings[TITLE_LAYOUT], 0, 4, "which button does what: the original's five layouts",
      SETTING_CONTROLS, "LAYOUT", "", .move = move_layout, .changed = set_layout, .text = layout_text, .describe = describe_layout },
};
static int first_song(int level, int stage) { port_title_song(level, stage); return 1; }
const EvilMod evil_title_menu = {
    .name = "title-menu", .settings = k_own, .settingCount = sizeof(k_own) / sizeof(k_own[0]),
    .draw_over = port_title_draw, .song = first_song,
};

/* ---- the pages ------------------------------------------------------------ */

enum Page { MAIN, LOAD, LEVELS, SETTINGS_PAGE, PAGES };
enum MainRow { RESUME, CONTINUE, NEW_GAME, LOAD_GAME, LEVEL_SELECT, OPTIONS, MAIN_MENU, QUIT, MAIN_ROWS };
static const char *const k_main[MAIN_ROWS] = { "RESUME", "CONTINUE", "NEW GAME", "LOAD GAME", "LEVEL SELECT", "OPTIONS", "MAIN MENU", "QUIT GAME" };

static int s_playing, s_level, s_stage;     /* paused in a level: which             */
static int s_sure;                          /* leaving it was chosen once           */

static int s_page, s_row[PAGES] = { -1 }, s_top[PAGES], s_part = 1, s_erase = -1;
static int s_held;                          /* steps that a direction has been held */
static int s_fade = 100, s_out;             /* 0 = clear, 100 = black; going out    */
static int s_ask, s_a, s_b;                 /* what to do once it is black          */
static int s_tour, s_browse, s_settle;      /* the scene; the chosen level instead  */
static TitleScene s_scene;
static int s_farShown;                      /* the scene is one of k_farTour       */
static TitleArt s_art;
static int s_idle = 240;

static const TitleFrame *current_frame(const TitleClip *clip) {
    return clip->count ? &clip->frames[clip->frame] : NULL;
}

/* One game step, not one draw: the port can draw between steps. */
static void animate_menu(void) {
    TitleClip *dance = &s_art.dance, *screech = &s_art.screech;
    if (dance->count && ++dance->elapsed >= current_frame(dance)->ticks) {
        dance->elapsed = 0;
        dance->frame = (dance->frame + 1) % dance->count;
    }
    if (!screech->count || !s_art.logo.tex || s_playing || s_page != MAIN || (s_out && s_ask != TITLE_SCENE)) return;
    if (s_idle) {
        --s_idle;
    } else if (++screech->elapsed >= current_frame(screech)->ticks) {
        screech->elapsed = 0;
        if (++screech->frame == screech->count) {
            screech->frame = 0;
            /* OptionMonkey::Idle, without consuming the game's random numbers. */
            s_idle = 240 + (port_bios_vblank_count() & 127);
        } else if (current_frame(screech)->scream && s_art.sample && g_titleSettings[TITLE_EFFECTS]) {
            port_spu_play_ui(s_art.sample, s_art.bytes, s_art.pitch, s_art.volume * g_titleSettings[TITLE_EFFECTS] / 4);
        }
    }
}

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
    case LEVELS: return g_titleLevelCount + port_passwords() + 1;       /* the password, and back */
    default: return s_settingRows;
    }
}
static int can_choose(int page, int row) {
    if (page == MAIN && (row == RESUME || row == MAIN_MENU) && !s_playing) return 0;
    if (page == MAIN && (row == CONTINUE || row == NEW_GAME) && s_playing) return 0;
    if (page == MAIN && (row == CONTINUE || row == LOAD_GAME)) return port_saves_newest() >= 0;
    return page != SETTINGS_PAGE || !s_settings[row].heading;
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
        } else snprintf(left, size, port_passwords() && row == g_titleLevelCount ? "ENTER PASSWORD" : "BACK");
        break;
    default:
        if (s_settings[row].setting) {
            snprintf(left, size, "%s", s_settings[row].setting->label);
            host_setting_text(s_settings[row].setting, right, (unsigned)size);
        } else snprintf(left, size, "%s", s_settings[row].heading ? s_settings[row].heading : "BACK");
        break;
    }
}

void (*g_titleNote)(int level, int part, char *out, unsigned size);
int (*g_titleMark)(int level, int part);

static void help_text(char *out, size_t size) {
    int slots[PORT_SAVE_SLOTS], n = saves(slots), row = s_row[s_page];
    out[0] = 0;
    if (s_page == MAIN && s_sure) {
        char yes[32] = "ENTER";
        if (port_pad_has_controller()) port_pad_button_name(CROSS, yes, sizeof(yes));
        snprintf(out, size, "NOT SAVED. %s AGAIN TO LEAVE", yes);
    } else if (s_page == MAIN && row == RESUME) {
        const TitleLevel *l = &g_titleLevels[level_index(s_level)];
        if (l->number != s_level) return;
        if (l->bonus && s_stage == l->parts) snprintf(out, size, "%s, BONUS", l->name);
        else if (l->parts > 1) snprintf(out, size, "%s, PART %d", l->name, s_stage);
        else snprintf(out, size, "%s", l->name);
    } else if (s_page == MAIN && row == CONTINUE && n) {
        const SavedGame *g = port_saves_get(slots[0]);
        snprintf(out, size, "%s. LIVES %d", g_titleLevels[level_index(g->level)].name, g->lives);
    } else if (s_page == MAIN && row == NEW_GAME) {
        if (g_titleNote) g_titleNote(0, 0, out, (unsigned)size);
    } else if (s_page == LOAD && row < n) {
        char load[32] = "ENTER", erases[32] = "DEL";
        if (port_pad_has_controller()) {
            port_pad_button_name(CROSS, load, sizeof(load));
            port_pad_button_name(SQUARE, erases, sizeof(erases));
        }
        if (s_erase == row) snprintf(out, size, "%s AGAIN TO ERASE THIS GAME", erases);
        else {
            const SavedGame *g = port_saves_get(slots[row]);
            snprintf(out, size, "WORLDS %d, SCORE %d\n%s LOAD, %s ERASE", g->levelsDone - 1, g->total, load, erases);    /* it counts from 1 */
        }
    } else if (browsing_level()) {
        if (g_titleNote) g_titleNote(g_titleLevels[row].number, s_part, out, (unsigned)size);
        if (!out[0] && g_titleLevels[row].parts > 1) snprintf(out, size, "LEFT AND RIGHT CHOOSE THE PART");
    } else if (s_page == SETTINGS_PAGE) {
        const PortSetting *s = s_settings[row].setting;
        if (!s) return;
        if (s->locked && s->locked()) snprintf(out, size, "OFF IN CLASSIC MODE");
        else if (s->describe) s->describe(out, (unsigned)size);
        else if (s->key && !port_pad_has_controller()) snprintf(out, size, "%s. KEY %s", s->hint, s->key);
        else snprintf(out, size, "%s", s->hint);
    }
}

/* ---- for the game's side -------------------------------------------------- */

int port_title_wanted(void) {
    static int forced = -2;
    if (forced == -2) {
        const char *env = getenv("PORT_MENU");
        forced = env ? atoi(env) != 0 : host_options_scripted() ? 0 : -1;
    }
    return forced >= 0 ? forced : s_menu;
}

const TitleScene *port_title_scene(void) {
    const char *env = getenv("PORT_TITLE_SCENE");       /* level,stage,x,y,dx,dy: for tests */
    s_farShown = is_far();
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
        s_scene = (s_farShown ? k_farTour : k_tour)[s_tour % TOUR];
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
    if (s_playing) s_row[MAIN] = -1;
    s_playing = s_sure = 0;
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
    s_art.dance.frame = s_art.dance.elapsed = 0;
    s_art.screech.frame = s_art.screech.elapsed = 0;
    s_idle = 240;
    s_erase = -1;
    s_sure = 0;
    if (page == LEVELS) s_part = 1;
    if (page == SETTINGS_PAGE) make_settings();
    if (page != MAIN) {
        s_row[page] = page == SETTINGS_PAGE ? FIRST_SETTING : 0;
        s_top[page] = 0;
    }
    s_settle = 0;
}
static void move_row(int by) {
    int n = rows(s_page), row = s_row[s_page];
    do row = (row + by + n) % n; while (!can_choose(s_page, row));
    s_row[s_page] = row;
    s_art.dance.frame = s_art.dance.elapsed = 0;
    s_erase = -1;
    s_sure = 0;
    s_part = 1;
    s_settle = 0;
    port_title_sound(0);
}
static void sideways(int by) {
    if (s_page == SETTINGS_PAGE && s_settings[s_row[s_page]].setting && host_setting_move(s_settings[s_row[s_page]].setting, by)) port_title_sound(0);
    if (browsing_level()) {
        int parts = g_titleLevels[s_row[LEVELS]].parts;
        if (parts < 2) return;
        s_part = (s_part - 1 + by + parts) % parts + 1;
        s_settle = 0;
        port_title_sound(0);
    }
}
/* Out of a level only when it was chosen twice. */
static void leave(int what) {
    if (s_playing && !s_sure) s_sure = 1;
    else ask(what, 0, 0);
}
static void choose(void) {
    int slots[PORT_SAVE_SLOTS], n = saves(slots), row = s_row[s_page];
    port_title_sound(1);
    switch (s_page) {
    case MAIN:
        switch (row) {
        case RESUME: s_ask = TITLE_RESUME; break;
        case CONTINUE: if (n) ask(TITLE_LOAD, slots[0], 0); break;
        case NEW_GAME: ask(TITLE_NEW_GAME, 0, 0); break;
        case LOAD_GAME: go(LOAD); break;
        case LEVEL_SELECT: go(LEVELS); break;
        case OPTIONS: go(SETTINGS_PAGE); break;
        case MAIN_MENU: leave(TITLE_MAIN_MENU); break;
        case QUIT: leave(TITLE_QUIT); break;
        }
        break;
    case LOAD:
        if (row < n) ask(TITLE_LOAD, slots[row], 0);
        else go(MAIN);
        break;
    case LEVELS:
        if (row < g_titleLevelCount) ask(TITLE_LEVEL, g_titleLevels[row].number, s_part);
        else if (port_passwords() && row == g_titleLevelCount) ask(TITLE_PASSWORD, 0, 0);
        else go(MAIN);
        break;
    default:
        if (!s_settings[row].setting) go(MAIN);
        else if (s_settings[row].setting->max == 1 && host_setting_move(s_settings[row].setting, 1)) port_title_sound(0);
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
        s_row[MAIN] = s_playing ? RESUME : NEW_GAME;
    }
}

void port_title_opened(int level, int stage) {
    s_playing = 1;
    s_level = level;
    s_stage = stage;
    s_fade = s_out = s_browse = 0;
    s_ask = TITLE_NOTHING;
    go(MAIN);
    s_row[MAIN] = RESUME;
    port_pad_take_menu_keys();              /* the key that paused */
}
int port_title_on_first_page(void) { return s_page == MAIN && !s_out; }

int port_title_step(unsigned pressed, unsigned held, int ended, int *a, int *b) {
    enum { WAYS = UP | DOWN | LEFT | RIGHT };
    int keys = port_pad_take_menu_keys(), browse;

    animate_menu();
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
    else if (keys & MENU_KEY_BACK && s_page == MAIN && s_playing) s_ask = TITLE_RESUME;
    else if (pressed & (TRIANGLE | CIRCLE) && s_page != MAIN) {
        port_title_sound(1);
        go(MAIN);
    }

    if (s_playing) return s_ask == TITLE_RESUME ? TITLE_RESUME : TITLE_NOTHING;

    /* The level that is chosen is shown once the choice has settled. */
    browse = browsing_level() ? g_titleLevels[s_row[LEVELS]].number << 8 | s_part : s_page == LEVELS ? s_browse : 0;
    if (!s_out || s_ask == TITLE_SCENE) {
        if (browse != s_browse || (!browse && s_farShown != is_far())) {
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
static int U;                               /* pixels of the window to one of a letter */

/* The two looks. All in pixels of a letter; line: from the top of a letter to where it stands. */
typedef struct Look {
    int height;                             /* of the picture, at least            */
    int letter, line, space;
    int x, row, foot, split, helpRow, column, most, cursor;
    int beside;                             /* the counters of a paused level       */
} Look;
static const Look k_looks[2] = {
    { 360, TITLE_LETTER_H, TITLE_LINE, 6, 26, 17, 12, 6, 15, 300, 11, 0, 84 },
    { 240, 8, 7, 8, 8, 10, 8, 5, 10, 240, 14, 16, 56 },    /* "> " before the chosen one */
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
    static int made;
    static unsigned char dot[TITLE_LETTER_H * 2], comma[TITLE_LETTER_H * 2], colon[TITLE_LETTER_H * 2];
    int c, i, w;
    if (made) return;
    made = 1;
    /* A full stop, a comma and a colon: the lettering has none. */
    for (i = TITLE_LINE - 2; i < TITLE_LINE; i++) dot[i * 2] = dot[i * 2 + 1] = 230;
    memcpy(comma, dot, sizeof(dot));
    memcpy(colon, dot, sizeof(dot));
    memcpy(colon + (TITLE_LINE - 9) * 2, dot + (TITLE_LINE - 2) * 2, 4);
    comma[TITLE_LINE * 2 + 1] = 230;
    comma[TITLE_LINE * 2 + 2] = 160;
    for (c = 0; c < 128; c++) {
        const unsigned char *ink = c == '.' ? (w = 2, dot) : c == ',' ? (w = 2, comma) : c == ':' ? (w = 2, colon) : port_art_letter(c, &w);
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
}

/* Count the gap between letters only, never past the right edge of a label. */
static int step_of(int c, int next) {
    if (plain()) return 8;
    if (!s_glyphs[c].tex) return L->space;
    if (!s_glyphs[next].tex) return s_glyphs[c].w;
    return s_glyphs[c].w + 1 + (c == 'I' || next == 'I');
}
static int text_width(const char *t) {
    int w = 0;
    for (; *t; t++) w += step_of(*t & 127, t[1] & 127);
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
            at += step_of(c, p[1] & 127);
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

/* In as many lines as it takes, cut between words and where the text says so. */
static void draw_help(const char *t, int x, int line, int width) {
    char part[128];
    while (*t) {
        int n = 0, i;
        for (i = 0; t[i] && i < (int)sizeof(part) - 1; i++) {
            if (t[i + 1] == ' ' || t[i + 1] == '\n' || !t[i + 1]) {
                memcpy(part, t, (size_t)i + 1);
                part[i + 1] = 0;
                if (n && text_width(part) > width) break;
                n = i + 1;
                if (t[n] == '\n') break;
            }
        }
        if (!n) return;
        memcpy(part, t, (size_t)n);
        part[n] = 0;
        text(x, line, part, 0.75f);
        line += L->helpRow;
        t += n;
        while (*t == ' ' || *t == '\n') t++;
    }
}

static void prepare_text(int h) {
    make_glyphs();
    L = &k_looks[s_font != 0 || !s_glyphs['A'].tex];
    U = (h + L->height - 1) / L->height;
}

static void draw_icon(int x, int line, int selected) {
    const TitleFrame *p = current_frame(selected ? &s_art.dance : &s_art.rest);
    double scale = plain() ? 0.5 : 0.75;
    if (!p || !p->tex) {
        if (selected) text(x - 12, line, plain() ? ">" : ".", 1);
        return;
    }
    glEnable(GL_TEXTURE_2D);
    glColor4f(1, 1, 1, 1);
    picture(p->tex, x - (plain() ? 9 : 14) + p->x * scale, line - (plain() ? 4 : 6) + p->y * scale,
            p->w * scale, p->h * scale);
}

/* How many of its parts have a mark: 0 = none, 1 = some, 2 = all. */
static int marks(const TitleLevel *l) {
    int part, n = 0;
    for (part = 1; g_titleMark && part <= l->parts; part++) n += g_titleMark(l->number, part) != 0;
    return n == l->parts ? 2 : n > 0;
}
enum { BALL = 11 };                         /* as high as a letter and a little more */
static void draw_mark(int x, int line, float light) {
    const TitleFrame *p = s_art.ball.frames;
    double scale;
    if (!p || !p->tex) {
        text(x, line, ".", light);
        return;
    }
    scale = (plain() ? 8.0 : BALL) / p->h;
    glEnable(GL_TEXTURE_2D);
    glColor4f(1, 1, 1, light);
    picture(p->tex, x, line - p->h * scale + (plain() ? 1 : 0), p->w * scale, p->h * scale);
}

static void draw_menu(int w, int h) {
    int x, X, vw, vh, n = rows(s_page), row = s_row[s_page], show, first, i, line, column, count = 0, mark;
    char left[64], right[64], help[160];

    x = L->x + (s_playing ? L->beside : 0);
    X = x + L->cursor;
    vw = w / U;
    vh = h / U;
    column = vw - X - x < L->column ? vw - X - x : L->column;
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
    if (s_page == MAIN && s_art.logo.tex && !s_playing) {
        glEnable(GL_TEXTURE_2D);
        glColor4f(1, 1, 1, 1);
        {
            /* The logo keeps its size, so its place is worked out in pixels of the window. */
            int left = (plain() ? X : X - 6) * U, bottom = (line - L->line - 12) * U, unit = (h + 359) / 360, was = U;
            int top = bottom - s_art.logo.h * unit;
            const TitleFrame *skull = current_frame(s_idle ? &s_art.idle : &s_art.screech);
            U = 1;
            picture(s_art.logo.tex, left, top, s_art.logo.w * unit, s_art.logo.h * unit);
            /* The original puts the skull at (159,168), the lettering at (48,32). */
            if (skull && skull->tex) picture(skull->tex, left + (159 - 48 + skull->x) * unit,
                top + (168 - 32 + skull->y) * unit, skull->w * unit, skull->h * unit);
            U = was;
        }
    }
    for (i = first; i < n && show > 0; i++) {
        float light = i == row ? 1.0f : plain() ? 0.65f : 0.5f;
        if (s_page == MAIN && !can_choose(MAIN, i)) continue;
        show--;
        row_text(s_page, i, left, right, sizeof(left));
        if (s_page == SETTINGS_PAGE && s_settings[i].heading) light = plain() ? 0.4f : 0.28f;
        /* A long name in a narrow window loses its last words. */
        while (right[0] && text_width(left) + text_width(right) + 2 * L->space + (s_page == LEVELS ? 2 * BALL : 0) > column && strrchr(left, ' ')) *strrchr(left, ' ') = 0;
        if (can_choose(s_page, i)) draw_icon(X, line, i == row);
        text(X, line, left, light);
        if (s_page == LEVELS && i < g_titleLevelCount && (mark = marks(&g_titleLevels[i])))
            draw_mark(X + text_width(left) + L->space, line, mark == 2 ? 1 : 0.35f);
        if (right[0]) text(X + column - text_width(right), line, right, light);
        line += L->row;
    }
    help_text(help, sizeof(help));
    draw_help(help, X, vh - L->foot - (HELP_LINES - 1) * L->helpRow,
              vw - X - (s_playing ? L->beside * 3 / 5 : x));       /* the counters on the right are narrower */
}
#endif

void port_title_draw(void) {
#if TITLE_USE_GL
    static int loaded;
    int w, h;
    if (!(g_titleTouring || g_titlePaused) || !port_gpu_direct_begin(&w, &h)) return;
    prepare_text(h);
    if (getenv("PORT_TITLE_BARE")) { port_gpu_direct_end(); return; }    /* for tests: no menu */
    if (!loaded) {
        port_art_menu(&s_art, new_texture);
        loaded = 1;
    }
    if (s_fade > 0) shade(0, h, w, s_fade / 100.0f, s_fade / 100.0f);
    if (!(s_out && s_ask != TITLE_SCENE && s_fade >= 100)) draw_menu(w, h);
    port_gpu_direct_end();
#endif
}

/* ---- pages of other mods --------------------------------------------------- */
int port_title_page_begin(TitlePage *page) {
#if TITLE_USE_GL
    int w, h;
    if (!port_gpu_direct_begin(&w, &h)) return 0;
    prepare_text(h);
    shade(0, h, w, 0.45f, 0.75f);
    *page = (TitlePage){ w / U, h / U, L->x + L->cursor, L->row };
    return 1;
#else
    (void)page;
    return 0;
#endif
}
void port_title_page_text(int x, int line, const char *t, float light) {
#if TITLE_USE_GL
    text(x, line, t, light);
#endif
}
void port_title_page_note(int x, int line, const char *t, int width) {
#if TITLE_USE_GL
    draw_help(t, x, line, width);
#endif
}
int port_title_page_width(const char *t) {
#if TITLE_USE_GL
    return text_width(t);
#else
    return 0;
#endif
}
void port_title_page_end(void) {
#if TITLE_USE_GL
    port_gpu_direct_end();
#endif
}
