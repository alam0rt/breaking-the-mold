/* =============================================================================
 * replay.h  --  a run through a stage, kept as the buttons that were pressed
 * =============================================================================
 * The game does the same again from the same start with the same buttons. So a replay is what the
 * player had when the stage was loaded, the seed of rand, the settings, and the buttons of each step.
 *
 * - Only steps in which the level moves count. A pause is not in it.
 * - How much of the level is shown decides when things begin, so that is in it too, as are
 *   settings that are changed on the way.
 * - Every REPLAY_CHECK steps there are three sums over the state. Playing it compares them, and says
 *   from where on it is another game: another version of the port, say.
 *
 *   game/replay_game.cc   takes the start and the steps, and gives them back
 *   pc/replays_pc.c       keeps them, the files, and what to do when
 * ========================================================================== */
#ifndef MOD_REPLAY_H
#define MOD_REPLAY_H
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

/* For ../patches.py. */
void replay_load(void);
void replay_tick(void);
void replay_stepped(void);
void replay_pause(int on);

#ifdef __cplusplus
}
#endif
#endif
