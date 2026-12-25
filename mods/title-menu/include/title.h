/* =============================================================================
 * title.h  --  the menu: over a tour of the levels, or over the level being played
 * =============================================================================
 * Instead of the original's title page, a level is loaded without a player and
 * without enemies, and the camera moves through it. The menu is drawn over the
 * finished picture, so it does not change with the zoom, the fades or a load.
 * Pausing in a level gives the same menu, with other rows on its first page.
 *
 *   game/title_tour.cc   the level, the camera, starting a game
 *   pc/title_menu.c      the menu: what is on it, input, drawing
 *   pc/title_art.c       the letters and the logo, cut from the disc
 *   patches.py           where the game asks for all this
 *
 * `menu = 0` in the settings brings the original's title page back. Test runs
 * have that one too, unless PORT_MENU=1.
 * ========================================================================== */
#ifndef PORT_TITLE_H
#define PORT_TITLE_H

#ifdef __cplusplus
extern "C" {
#endif

/* ---- the levels ---------------------------------------------------------- */
typedef struct TitleLevel {
    unsigned char number, parts, bonus;     /* bonus: the last part is a bonus room */
    const char   *name;
} TitleLevel;
extern TitleLevel g_titleLevels[];          /* in the order they are played        */
extern int g_titleLevelCount;
void title_add_level(const TitleLevel *level);  /* one that is not on the disc     */

/* Where the camera goes: the middle of the picture, in pixels of the level, and
 * how far it moves every step. Whole numbers, so that it glides evenly. */
typedef struct TitleScene {
    unsigned char level, stage;
    short x, y;                             /* -1: from where the player starts    */
    signed char dx, dy;
} TitleScene;

/* ---- title_menu.c, for the game's side ----------------------------------- */
enum TitleAsk {
    TITLE_NOTHING, TITLE_SCENE, TITLE_NEW_GAME, TITLE_LOAD, TITLE_LEVEL, TITLE_PASSWORD, TITLE_QUIT, TITLE_REPLAY,
    TITLE_RESUME, TITLE_MAIN_MENU           /* only when paused                    */
};
int  port_title_wanted(void);               /* the setting                         */
const TitleScene *port_title_scene(void);   /* what to show now                    */
int  port_title_own_song(void);             /* the scene's own song, not the menu's */
void port_title_shown(void);                /* the scene is there: fade it in      */
void port_title_opened(int level, int stage);   /* paused there               */
int  port_title_on_first_page(void);
/* One step. pressed and held are the pad's; ended: the camera can go no further. */
int  port_title_step(unsigned pressed, unsigned held, int ended, int *a, int *b);

/* ---- title_tour.cc ------------------------------------------------------- */
extern int g_titleTouring;                  /* a scene is being shown              */
extern int g_titlePaused;                   /* a level is paused, with this menu   */
void port_title_sound(int which);           /* 0 = move, 1 = choose, 2 = no        */
/* The settings (title_menu.c), and what makes the game use one of them. */
enum { TITLE_MUSIC, TITLE_EFFECTS, TITLE_STEREO, TITLE_LAYOUT, TITLE_SONG, TITLE_SETTINGS };
extern int g_titleSettings[TITLE_SETTINGS];
void port_title_apply(int what);
/* TITLE_SONG: the title song, the shown level's own, or one of the game's others. */
enum { SONG_TITLE, SONG_SCENERY, SONG_FIRST };
int  port_title_songs(void);                /* how many choices there are          */
/* Where the game plays that one (SONG_FIRST and on). */
void port_title_song_from(int choice, int *level, int *stage);

/* For patches.py. */
int   port_title_start(int stage);
int   port_title_find(int stage);
void  port_title_stop_song(void);
void  port_title_song(int level, int stage);
int   port_title_leaves_out(int kind);
void *port_title_make_player(void *state);
int   port_title_hush(int force);
void  port_title_pause(void);
int   port_title_paused(void);              /* 1 = the menu has dealt with this step */

/* ---- drawing ------------------------------------------------------------- */
void port_title_draw(void);                 /* over the picture, before the swap   */
/* A page of another mod in the menu's letters: begin, text, end, in draw_over. All in pixels
 * of a letter; line: where the letters stand; light: 0 to 1. begin makes the picture darker. */
typedef struct TitlePage { int w, h, x, row; } TitlePage;      /* x: the margin */
int  port_title_page_begin(TitlePage *page);        /* 0 = nothing can be drawn */
int  port_title_over_begin(TitlePage *page);        /* the same, but the picture stays as it is */
void port_title_page_text(int x, int line, const char *t, float light);
void port_title_page_note(int x, int line, const char *t, int width);   /* in as many lines as it takes */
int  port_title_page_width(const char *t);
/* One line anywhere, between begin and end: x, y (where the letters stand) and unit (of a letter's
 * pixels) in pixels of the window. No shadow. rgb: 0xRRGGBB. */
void port_title_page_ink(double x, double y, double unit, const char *t, unsigned rgb, float alpha);
void port_title_page_end(void);
/* What another mod has to say about a part of a level, in Level Select; level 0: about a
 * whole game, at New Game. */
extern void (*g_titleNote)(int level, int part, char *out, unsigned size);
/* 1 = that part has a mark. A level with all of them has a clayball beside its name, with
 * some a pale one. */
extern int (*g_titleMark)(int level, int part);
/* One row of the Hall of Records; i from 0, returns 0 after the last. kind: an EvilPlay. */
typedef struct TitleHall {
    char name[64], part[16], time[16], detail[200];
    unsigned deaths;
    int  kind;
    int  level, stage;                      /* 0 = a whole game */
    char rules[96];                         /* what it is kept under */
} TitleHall;
/* The run of that row can be shown: 1 = there is one; play: and starts it. */
extern int (*g_titleReplay)(const TitleHall *row, int play);
/* A page of another mod in the menu of a paused level, with a row on its first page. */
typedef struct TitleExtra {
    const char *name, *help;                /* of that row */
    int  (*can)(void);                      /* 0 = the row is not there now */
    void (*opened)(void);
    int  (*rows)(void);
    int  (*can_choose)(int row);
    void (*text)(int row, char *left, char *right, unsigned size);
    void (*note)(int row, char *out, unsigned size);
    int  (*move)(int row, int by);          /* left and right; 1 = something changed */
    /* Each step, before the menu: 1 = something is being written, and the menu does nothing. */
    int  (*writing)(unsigned pressed);
    void (*draw)(void);                     /* over the menu, while the page is open */
    const char *(*choose)(int row);         /* 0 = stay; else back to the first page, and say this there */
} TitleExtra;
extern const TitleExtra *g_titleExtra;
/* The page of Check Mods. i from 0: what was found, returns 0 after the last; i = -1: begins it. */
typedef struct TitleCheck { char name[64], result[24], detail[160]; } TitleCheck;
extern int (*g_titleCheck)(int i, TitleCheck *row);
extern int (*g_titleHall)(int i, TitleHall *row);
/* At the end of a custom game: what was done, above the menu's own choices. */
extern void (*g_titleResults)(const TitlePage *p);
int  port_title_ends(void);                 /* 1 = the menu asks what comes after this stage */
/* What was chosen there: the part to play, 0 = back to the page with the maps. */
void port_title_after(int level, int part, int fresh);

/* A letter in the pen of the game's own pages: how dark each point is, or 0. All
 * have the same height, with the line they stand on at TITLE_LINE. */
enum { TITLE_LETTER_H = 20, TITLE_LINE = 17 };
const unsigned char *port_art_letter(int c, int *w);
/* Letter c of the debug menu, 8x8 in the same form; or 0. */
const unsigned char *port_art_debug_letter(int c);

/* One picture of a sprite file, w by h of RGBA to be freed, and where its corner is from the sprite's
 * own place; or 0. */
unsigned char *port_art_picture(const unsigned char *file, int number, int *w, int *h, int *left, int *top);

/* The logo and the original menu sequences. Repeated frames share a texture. */
typedef unsigned (*TitleTexture)(int w, int h, const void *rgba);
typedef struct TitleFrame {
    unsigned tex;
    int x, y, w, h, ticks, scream;
} TitleFrame;
typedef struct TitleClip {
    TitleFrame *frames;
    int count, frame, elapsed;
} TitleClip;
typedef struct TitleArt {
    TitleFrame logo;
    TitleClip idle, screech, rest, dance, ball, buttons;
    unsigned char *sample;
    unsigned bytes;
    int pitch, volume;
} TitleArt;
void port_art_menu(TitleArt *art, TitleTexture upload);

#ifdef __cplusplus
}
#endif

#endif /* PORT_TITLE_H */
