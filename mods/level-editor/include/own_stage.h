/* =============================================================================
 * own_stage.h  --  maps that are not on the disc
 * =============================================================================
 * A mod makes one in memory out of the player's own disc (stage_make.h) and adds it here.
 * It has the form of a stage on the disc, so the game, the level editor and stage files
 * (stages/ARNA-1.txt) treat it like any other. Its number is one that the disc does not
 * have, from 26 to 31. The game itself is told that it plays the first part of the `host`,
 * for its sounds and sprites, and is given these data instead.
 *
 * For its row in the menu: title_add_level (title-menu, title.h).
 * ========================================================================== */
#ifndef OWN_STAGE_H
#define OWN_STAGE_H
#ifdef __cplusplus
extern "C" {
#endif

struct Stage;
/* What a stage on the disc consists of, for LevelData. */
typedef struct OwnData {
    void *header, *tilemaps, *layers, *kinds, *objects, *zones;
    void *pixels, *tilePalettes, *tileFlags, *palettes, *paletteMotion, *sprites;
} OwnData;

typedef struct OwnStage {
    int  number, host;
    char id[5], name[21];
    unsigned char songLevel, songStage;     /* whose music it has */
    const OwnData *(*data)(void);           /* made when it is first needed; 0 = could not be */
    struct Stage *(*open)(void);            /* the same for the editor, see stage_open */
    void (*begun)(void);                    /* its layers are made: also after a death. For things of its own */
} OwnStage;
void own_stage_add(const OwnStage *s);      /* in a constructor; s has to stay */
int  own_stage_here(void);                  /* the number of the one that is loaded, or 0 */

/* ---- game/own_stage.cc, for patches.py ------------------------------------- */
void own_seek(unsigned char *level, unsigned char *oneBack, unsigned char *withMovie);
int  own_level(int level);
char *own_id(int level, char *id);
void own_loaded(void *levelData);
void own_begun(void);
void own_song(unsigned char *level, int *stage);

#ifdef __cplusplus
}
#endif
#endif
