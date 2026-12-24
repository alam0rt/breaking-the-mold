/* =============================================================================
 * game_files.c  --  finding the player's copy of the game, or asking for it
 * =============================================================================
 * Nothing of the game comes with the port and nothing is unpacked: it reads the
 * player's disc image, or GAME.BLB, where it is. Which one that is, is the line
 * "game" in the settings. Without one the window asks, and takes a file that is
 * dropped on it or put into the port's own folder.
 * ========================================================================== */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#include "disc.h"
#include "game_files.h"
#include "host_options.h"
#include "port_hal.h"
#include "port_runtime.h"

#if defined(PORT_HAVE_SDL2)
#  include <SDL2/SDL.h>
#endif

enum { PATH_SIZE = 1024 };

/* All versions name the third level at the same place; the Japanese ones list fewer. */
GameCheck game_files_check_header(const unsigned char *start) {
    enum { THIRD_LEVEL = 0x136, LEVELS = 0xF31 };
    if (memcmp(start + THIRD_LEVEL, "SCIE", 5) != 0) return GAME_OTHER;
    return start[LEVELS] == 26 ? GAME_GOOD : GAME_JAPANESE;
}

const char *game_files_folder(void) {
    static char dir[PATH_SIZE + 8];
    if (!dir[0] && host_options_dir()[0]) snprintf(dir, sizeof(dir), "%sgame/", host_options_dir());
    return dir;
}

/* ---- one file or folder --------------------------------------------------- */

static int ends_in(const char *path, const char *end) {
    size_t n = strlen(path), m = strlen(end);
    return n >= m && strcasecmp(path + n - m, end) == 0;
}

static int is_packed(const char *path) {
    static const char *const k[] = { ".zip", ".7z", ".rar", ".chd", ".pbp", ".ecm", ".gz", ".cso" };
    size_t i;
    for (i = 0; i < sizeof(k) / sizeof(k[0]); i++) if (ends_in(path, k[i])) return 1;
    return 0;
}

static int is_image(const char *path) {
    return ends_in(path, ".bin") || ends_in(path, ".img") || ends_in(path, ".iso");
}

/* The first file that a .cue names, which is in the same folder. */
static GameCheck use_cue(const char *path) {
    char line[PATH_SIZE], file[PATH_SIZE * 2];
    const char *slash = strrchr(path, '/');
    FILE *f = fopen(path, "r");
    GameCheck found = GAME_OTHER;
    if (!f) return GAME_MISSING;
    while (fgets(line, sizeof(line), f)) {
        char *name = line + strspn(line, " \t\xEF\xBB\xBF"), *end;
        if (strncasecmp(name, "FILE", 4) != 0) continue;
        name += 4;
        name += strspn(name, " \t");
        if (*name == '"') end = strchr(++name, '"');
        else end = name + strcspn(name, " \t\r\n");
        if (!end) break;
        *end = 0;
        if (*name == '/' || strchr(name, ':')) name = strrchr(name, '\\') ? strrchr(name, '\\') + 1 : strrchr(name, '/') ? strrchr(name, '/') + 1 : name;
        snprintf(file, sizeof(file), "%.*s%s", slash ? (int)(slash + 1 - path) : 0, path, name);
        found = disc_use(file);
        break;
    }
    fclose(f);
    return found;
}

static GameCheck use_file(const char *path) {
    if (is_packed(path)) return GAME_PACKED;
    if (ends_in(path, ".cue")) return use_cue(path);
    if (ends_in(path, ".blb")) return port_cd_use(path);
    return disc_use(path);
}

/* The best that a folder has: a disc image before GAME.BLB, which lacks music and films. */
static GameCheck use_folder(const char *path) {
    GameCheck worst = GAME_MISSING, now;
    int turn;
    for (turn = 0; turn < 3; turn++) {
        DIR *d = opendir(path);
        struct dirent *e;
        if (!d) return GAME_MISSING;
        while ((e = readdir(d)) != NULL) {
            char file[PATH_SIZE * 2];
            const char *n = e->d_name;
            if (turn == 0 ? !ends_in(n, ".cue") : turn == 1 ? !is_image(n) : !(strcasecmp(n, "GAME.BLB") == 0 || is_packed(n))) continue;
            snprintf(file, sizeof(file), "%s/%s", path, n);
            now = use_file(file);
            if (now == GAME_GOOD) {
                closedir(d);
                return now;
            }
            if (worst == GAME_MISSING || worst == GAME_OTHER) worst = now;
        }
        closedir(d);
    }
    return worst;
}

GameCheck game_files_use(const char *path) {
    struct stat s;
    if (!path || !*path || stat(path, &s) != 0) return GAME_MISSING;
    return S_ISDIR(s.st_mode) ? use_folder(path) : use_file(path);
}

/* ---- the page that asks ---------------------------------------------------- */

#if defined(PORT_HAVE_SDL2)

enum { W = 640, H = 480 };
static unsigned char s_page[H][W][4];

static void write_line(const char *text, int y, int size, unsigned colour) {
    int x = (W - (int)strlen(text) * 6 * size) / 2, i, j;
    for (; *text; text++, x += 6 * size) {
        const unsigned char *rows = port_plain_letter((unsigned char)*text);
        for (j = 0; j < 8 * size; j++) for (i = 0; i < 6 * size; i++) {
            int px = x + i, py = y + j;
            if (!(rows[j / size] >> (6 - i / size) & 1) || px < 0 || px >= W || py < 0 || py >= H) continue;
            s_page[py][px][0] = (unsigned char)(colour >> 16);
            s_page[py][px][1] = (unsigned char)(colour >> 8);
            s_page[py][px][2] = (unsigned char)colour;
        }
    }
}

/* A path can be longer than the page is wide: its end says most. */
static void write_path(const char *path, int y, unsigned colour) {
    enum { MOST = 50 };
    char text[MOST + 4];
    size_t n = strlen(path);
    snprintf(text, sizeof(text), "%s%s", n > MOST ? "..." : "", n > MOST ? path + n - (MOST - 3) : path);
    write_line(text, y, 2, colour);
}

static void draw_page(const char *trouble, const char *more, const char *about, int over) {
    enum { WHITE = 0xF0E8D8, DIM = 0xA09888, RED = 0xFF8860, EDGE = 0x786858 };
    int x, y;
    for (y = 0; y < H; y++) for (x = 0; x < W; x++) {
        int frame = x >= 40 && x < W - 40 && y >= 120 && y < 270 && (x < 43 || x >= W - 43 || y < 123 || y >= 267)
                    && (x + y) / 8 % 2;
        unsigned c = frame ? (over ? WHITE : EDGE) : 0x181410;
        s_page[y][x][0] = (unsigned char)(c >> 16);
        s_page[y][x][1] = (unsigned char)(c >> 8);
        s_page[y][x][2] = (unsigned char)c;
        s_page[y][x][3] = 255;
    }
    write_line("SKULLMONKEYS", 40, 5, WHITE);
    write_line("DROP YOUR DISC IMAGE HERE", 162, 3, WHITE);
    write_line("A .BIN, .CUE, .ISO OR .IMG FILE, OR GAME.BLB", 210, 2, DIM);
    if (trouble) {
        write_line(trouble, 292, 2, RED);
        if (more) write_line(more, 316, 2, RED);
        if (about) write_path(about, 340, DIM);
    }
    if (game_files_folder()[0]) {
        write_line("OR PUT IT INTO THE PORT'S OWN FOLDER:", 384, 2, DIM);
        write_path(game_files_folder(), 406, WHITE);
        write_line("ENTER: OPEN THE FOLDER     ESC: QUIT", 444, 2, DIM);
    } else {
        write_line("ESC: QUIT", 444, 2, DIM);
    }
}

static void explain(GameCheck what, const char **trouble, const char **more) {
    *more = NULL;
    switch (what) {
    case GAME_MISSING:
        *trouble = "THIS FILE CANNOT BE READ.";
        break;
    case GAME_CUT_SHORT:
        *trouble = "THE END OF THIS FILE IS MISSING.";
        *more = "PLEASE COPY IT AGAIN.";
        break;
    case GAME_JAPANESE:
        *trouble = "THE JAPANESE VERSION DOES NOT WORK YET.";
        *more = "THE EUROPEAN VERSIONS DO.";
        break;
    case GAME_PACKED:
        *trouble = "THIS FILE IS COMPRESSED.";
        *more = "PLEASE UNPACK IT, AND DROP THE .BIN OR .ISO HERE.";
        break;
    default:
        *trouble = "THIS IS NOT THE SKULLMONKEYS DISC.";
        break;
    }
}

/* What is in the folder, to look again only after a change. A file that is still being copied
 * changes all the time, and is left alone until it has stopped. */
static unsigned long folder_state(void) {
    unsigned long state = 5381;
    DIR *d = opendir(game_files_folder());
    struct dirent *e;
    if (!d) return 0;
    while ((e = readdir(d)) != NULL) {
        char file[PATH_SIZE * 2];
        struct stat s;
        const char *n;
        unsigned long one = 7;
        if (e->d_name[0] == '.') continue;
        snprintf(file, sizeof(file), "%s%s", game_files_folder(), e->d_name);
        if (stat(file, &s) != 0) continue;
        for (n = e->d_name; *n; n++) one = one * 33 + (unsigned char)*n;
        state += one * 31 + (unsigned long)s.st_size;       /* in any order */
    }
    closedir(d);
    return state;
}

static void open_folder(void) {
    char url[PATH_SIZE * 3 + 8] = "file://";
    size_t n = strlen(url);
    const char *p;
    for (p = game_files_folder(); *p && n + 4 < sizeof(url); p++) {
        unsigned char c = (unsigned char)*p;
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || strchr("/-_.~", c)) url[n++] = (char)c;
        else n += (size_t)snprintf(url + n, sizeof(url) - n, "%%%02X", c);
    }
    url[n] = 0;
    if (SDL_OpenURL(url) != 0) port_log("game: cannot open the folder: %s", SDL_GetError());
}

static int ask(GameCheck why, const char *about_first) {
    const char *trouble = NULL, *more = NULL;
    char about[PATH_SIZE] = "";
    unsigned long seen = 0, last = 0;
    Uint32 next_look = 0;
    int over = 0, draw = 1;
    GameCheck now;

    if (about_first && *about_first) {
        snprintf(about, sizeof(about), "%s", about_first);
        explain(why, &trouble, &more);
        if (why == GAME_MISSING) trouble = "THE FILE THAT WAS USED LAST IS NOT THERE:";
    }
    if (game_files_folder()[0]) {
#if defined(_WIN32)
        mkdir(game_files_folder());
#else
        mkdir(game_files_folder(), 0755);
#endif
    }
    seen = folder_state();          /* it was looked at just now */
    SDL_EventState(SDL_DROPFILE, SDL_ENABLE);
    for (;;) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            switch (ev.type) {
            case SDL_QUIT:
                return 0;
            case SDL_KEYDOWN:
                if (ev.key.repeat) break;
                if (ev.key.keysym.sym == SDLK_ESCAPE || (ev.key.keysym.sym == SDLK_q && (ev.key.keysym.mod & KMOD_CTRL))) return 0;
                if (ev.key.keysym.sym == SDLK_F11 || (ev.key.keysym.sym == SDLK_RETURN && (ev.key.keysym.mod & KMOD_ALT))) {
                    port_window_toggle_fullscreen();
                } else if (ev.key.keysym.sym == SDLK_RETURN && game_files_folder()[0]) {
                    open_folder();
                }
                break;
            case SDL_DROPBEGIN:
                over = draw = 1;
                break;
            case SDL_DROPCOMPLETE:
                over = 0;
                draw = 1;
                break;
            case SDL_DROPFILE:
                now = game_files_use(ev.drop.file);
                snprintf(about, sizeof(about), "%s", ev.drop.file);
                SDL_free(ev.drop.file);
                if (now == GAME_GOOD) return 1;
                explain(now, &trouble, &more);
                draw = 1;
                break;
            case SDL_WINDOWEVENT:
                draw = 1;
                break;
            }
        }
        if (SDL_TICKS_PASSED(SDL_GetTicks(), next_look)) {
            unsigned long state = folder_state();
            next_look = SDL_GetTicks() + 1000;
            if (state && state != seen && state == last) {
                seen = state;
                now = game_files_use(game_files_folder());
                if (now == GAME_GOOD) return 1;
                if (now != GAME_MISSING) {
                    snprintf(about, sizeof(about), "%s", game_files_folder());
                    explain(now, &trouble, &more);
                    draw = 1;
                }
            }
            last = state;
        }
        if (draw) {
            draw_page(trouble, more, about[0] ? about : NULL, over);
            port_gpu_show_picture(&s_page[0][0][0], W, H);
            draw = 0;
        }
        SDL_Delay(20);
    }
}
#endif

/* ---- at the start ----------------------------------------------------------- */

/* The usual places: where the port was started, the repository's folders, beside the program, its own. */
static int find_it(void) {
    char base[PATH_SIZE] = "";
    const char *places[] = { ".", base, game_files_folder() };
    size_t i;
    if (port_cd_find()) return 1;           /* as in the repository */
#if defined(PORT_HAVE_SDL2)
    {
        char *dir = SDL_GetBasePath();
        if (dir) snprintf(base, sizeof(base), "%s", dir);
        SDL_free(dir);
    }
#endif
    for (i = 0; i < sizeof(places) / sizeof(places[0]); i++) {
        if (places[i][0] && game_files_use(places[i]) == GAME_GOOD) return 1;
    }
    return 0;
}

static int remember(void) {
    const char *path = disc_path()[0] ? disc_path() : port_cd_path();
#if !defined(_WIN32)
    static char whole[4096];
    if (realpath(path, whole)) path = whole;
#endif
    if (strlen(path) >= sizeof(g_host_options.game) || strcmp(path, g_host_options.game) == 0) return 1;
    strcpy(g_host_options.game, path);
    host_options_changed();
    host_options_save();
    return 1;
}

int game_files_ready(const char *named) {
    GameCheck why = GAME_MISSING;
    const char *about = NULL;
    const char *disc = getenv("SKULLMONKEYS_DISC"), *blb = getenv("SKULLMONKEYS_BLB");

    if (named) {
        if ((why = game_files_use(named)) == GAME_GOOD) return remember();
        about = named;
    } else if ((disc && *disc) || (blb && *blb)) {      /* for this time only */
        about = blb && *blb ? blb : disc;
        if (blb && *blb ? (why = port_cd_use(blb)) == GAME_GOOD : (why = disc_use(disc)) == GAME_GOOD) return 1;
    } else {
        if (g_host_options.game[0]) {
            if ((why = game_files_use(g_host_options.game)) == GAME_GOOD) return 1;
            about = g_host_options.game;
        }
        if (find_it()) return 1;
    }
    port_log("game: %s%s", about ? "cannot play from " : "there is no copy of the game", about ? about : "");
#if defined(PORT_HAVE_SDL2)
    if (!host_options_scripted() && ask(why, about)) return remember();
#endif
    return 0;
}
