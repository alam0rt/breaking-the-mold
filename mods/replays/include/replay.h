/* =============================================================================
 * replay.h  --  a run through a stage, kept as the buttons that were pressed
 * =============================================================================
 * The game does the same again from the same start with the same buttons. So a replay is what the
 * player had when the stage was loaded, the seed of rand, the settings, and the buttons of each step.
 *
 * - Only steps in which the level moves count. A pause is not in it.
 * - How much of the level is shown decides when things begin, so that is in it too, as are
 *   settings that are changed on the way.
 * - How Klaymen looked in each step is kept beside it. The ghost is drawn from that, over the picture
 *   and without anything in the game, so it cannot change it.
 * - Every REPLAY_CHECK steps there are three sums over the state. Playing it compares them, and says
 *   from where on it is another game: another version of the port, say.
 *
 *   game/replay_game.cc   takes the start and the steps, and gives them back
 *   pc/replays_pc.c       keeps them, the files, and what to do when
 * ========================================================================== */
#ifndef MOD_REPLAY_H
#define MOD_REPLAY_H
#include "host_options.h"
#ifdef __cplusplus
extern "C" {
#endif

enum { REPLAY_CHECK = 50, REPLAY_PLAYER = 64 };

typedef struct ReplayStart {                /* before the stage is loaded */
    unsigned seed;
    unsigned char player[REPLAY_PLAYER];    /* the PlayerState */
    unsigned short buttons[3];              /* which one jumps, shoots, runs */
    int view[3];                            /* g_playMargin, g_playMarginY, g_playEdge */
} ReplayStart;
/* How Klaymen looked after a step, for the ghost. */
typedef struct ReplayLook {
    short x, y;                             /* in the level */
    unsigned sprite;                        /* 0 = not to be seen */
    int frame, flip, scale;                 /* flip: 1 = to the left, 2 = upside down; scale: 0x10000 = as it is */
} ReplayLook;
typedef struct ReplayKeys { unsigned short held, pressed; } ReplayKeys;
/* Klaymen and the camera; all other things; chance, and what he has. */
typedef struct ReplaySums { unsigned who, things, luck; } ReplaySums;

/* ---- replays_pc.c, for the game's side ---- */
/* 1 = start from *s instead: it has been filled with what is to be played. */
int  replay_begins(ReplayStart *s);
/* Before a step. 1 = with *k instead, -1 = it is over. */
int  replay_next(ReplayKeys *k);
void replay_done(const ReplaySums *(*sums)(void));      /* after it */

/* ---- replay_game.cc ---- */
void replay_go(int level, int stage);       /* load that one at the next step; 0 = the menu */

void replay_first(void);                    /* the stage is loaded, in the midst of a step: the rest of it is the first one */

void replay_look(ReplayLook *to);
void replay_camera(int *x, int *y);
const unsigned char *replay_sprite(unsigned id);        /* its file, in the present level; or 0 */

/* Plays a run that is not in a file, with the settings from check_keeps, and tells `over` from which
 * step on it is another game: -1 = it is the same, CHECK_STOPPED = the player has pressed something. */
enum { CHECK_STOPPED = -2 };
int  replay_check(const char *text, void (*over)(int step));

/* ---- check.c ---- */
extern const char *const g_checkRuns[];     /* check_runs.c, made by tools/make_check_runs.py; 0 after the last */
int  check_keeps(const PortSetting *s);
int  check_begin(void);                     /* 0 = it cannot now */
void check_draw(void);
struct TitleCheck;
int  check_row(int i, struct TitleCheck *row);

/* ---- ghost.c ---- */
void ghost_draw(const ReplayLook *look);

/* For ../patches.py. */
void replay_load(void);
void replay_tick(void);
void replay_stepped(void);
void replay_pause(int on);

#ifdef __cplusplus
}
#endif
#endif
