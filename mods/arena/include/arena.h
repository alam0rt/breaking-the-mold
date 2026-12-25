/* =============================================================================
 * arena.h  --  the Space Arena: a map that is not on the disc
 * =============================================================================
 * pc/arena_stage.c makes it when it is first needed, out of the player's own disc:
 * stones and statues of Skullmonkey Gate, the lava lamp of the 1970's, and a sky that is
 * worked out here. It has the form of a stage on the disc, so the game, the level editor
 * and stage files (stages/ARNA-1.txt) treat it like any other.
 *
 * It is level 31, which the disc does not have. The game itself is told that it plays
 * the first part of the Gate, for its sounds and sprites, and is given these data instead.
 * ========================================================================== */
#ifndef ARENA_H
#define ARENA_H
#ifdef __cplusplus
extern "C" {
#endif

enum { ARENA_LEVEL = 31, ARENA_HOST = 1, ARENA_LAMPS = 3 };

/* What a stage on the disc consists of, for LevelData. */
typedef struct ArenaData {
    void *header, *tilemaps, *layers, *kinds, *objects, *zones;
    void *pixels, *tilePalettes, *tileFlags, *palettes, *paletteMotion, *sprites;
} ArenaData;
const ArenaData *arena_data(void);          /* 0 = could not be made */

/* A lamp: where its glass begins, in pixels at its own depth, and how the wax shines. */
typedef struct ArenaLamp {
    int x, y, scroll, z;                    /* scroll: 16.16, share of the camera */
    unsigned char r, g, b;
} ArenaLamp;
extern ArenaLamp g_arenaLamps[ARENA_LAMPS];
/* The wax: the tiles to draw it into, 16x16 with 4 bits a pixel. */
int  arena_wax_count(int lamp);
const unsigned char *arena_wax(int lamp, int i, int *tile);     /* as it is now */
void arena_wax_step(int lamp);              /* moves it on, and draws it */

/* ---- game/arena.cc, for patches.py ---------------------------------------- */
extern int g_arenaOn;                       /* the level that is loaded is the arena */
void arena_seek(unsigned char *level, unsigned char *oneBack, unsigned char *withMovie);
int  arena_level(int level);
char *arena_id(int level, char *id);
void arena_loaded(void *levelData);
void arena_layers(void *world);
int  arena_fall(int speed);                 /* how fast he falls, once gravity had its say */

/* ---- pc/arena_pc.c --------------------------------------------------------- */
void arena_sound(int on);

#ifdef __cplusplus
}
#endif
#endif
