/* =============================================================================
 * stage.h  --  one stage of a level, as the editor and the port change it
 * =============================================================================
 * A stage is read from the player's GAME.BLB. A stage file (stages/PHRO-1.txt)
 * says only what is different: see stage_save. The port applies the files when
 * it loads a stage, and the editor hands it a stage that is not saved yet.
 * The records are those of src/cxx/level_data.hh and world.hh.
 * ========================================================================== */
#ifndef PORT_STAGE_H
#define PORT_STAGE_H
#ifdef __cplusplus
extern "C" {
#endif

typedef struct StageHeader {                /* asset 100 */
    unsigned char back[4], second[4];
    short width, height, startX, startY;    /* tiles */
    unsigned short bigTiles, smallTiles, movingTiles, paths, flags, bonusTarget, zones, objects, secrets, unused;
} StageHeader;

typedef struct StageLayer {                 /* asset 201 */
    short l, t, r, b, w, h, z; unsigned short tiles;    /* r, b: how many tiles there are */
    int scrollX, scrollY; short speedX, speedY; unsigned char fromRight, fromBottom;
    unsigned char limitTop, limitBottom, limitLeft, limitRight, repeatX, stretchX;
    unsigned short repeatY, kind, skip, unused;
    unsigned char colours[16][3];
} StageLayer;

typedef struct StageObject {                /* asset 501 */
    short l, t, r, b, x, y; int group; unsigned short once, type;
    unsigned char layer, channel, flags, pad;
} StageObject;

typedef struct StageZone { short l, t, r, b; unsigned kind; int arg; } StageZone;     /* asset 502 */

enum { STAGE_LAYERS = 32, STAGE_OBJECTS = 2000, STAGE_ZONES = 500 };

typedef struct Stage {
    char id[5], name[21];
    int  level, stage;                      /* the level's place in the header; stage from 1 */
    unsigned char *tileFile, *mapFile, *levelFile;      /* as on the disc */
    StageHeader header;
    int layerCount;
    StageLayer layers[STAGE_LAYERS];
    unsigned short *cells[STAGE_LAYERS];
    int kindsX, kindsY, kindsW, kindsH;     /* what the tiles are to walk on */
    unsigned char *kinds;                   /* NULL = the stage has none */
    int objectCount;
    StageObject objects[STAGE_OBJECTS];
    short from[STAGE_OBJECTS];              /* its number on the disc; -1 = a new one */
    int zoneCount;
    StageZone zones[STAGE_ZONES];
    short zoneFrom[STAGE_ZONES];
} Stage;

typedef struct StageLevel { char id[5], name[21]; int number, stages; } StageLevel;
int  stage_levels(StageLevel *to, int most);
/* One that is not on the disc, from another mod; `open` gives what stage_open would. */
typedef struct Stage *(*StageOpen)(void);
void stage_add(const StageLevel *level, StageOpen open);

Stage *stage_open(int level, int stage);    /* as on the disc; NULL if it cannot be read */
Stage *stage_copy(const Stage *s);          /* shares the files, so close the original last */
void   stage_free_copy(Stage *s);
void   stage_close(Stage *s);
int    stage_kind_at(const Stage *s, int x, int y);
void   stage_set_kind(Stage *s, int x, int y, int kind);
const unsigned char *stage_asset(const unsigned char *file, unsigned number, unsigned *size);
const unsigned char *stage_sprite(const Stage *s, unsigned id);

const char *stage_path(const char *id, int stage);      /* where its file is or would be */
int    stage_load(Stage *s, const char *path);          /* applies a file; the number of lines not understood, -1 = no file */
int    stage_save(const Stage *s, const Stage *disc, const char *path);

/* What the game gets instead of its own. It stays until the next one is made. */
typedef struct StageView { void *header, *tilemaps, *layers, *kinds, *objects, *zones; } StageView;
void   stage_view(const Stage *s, StageView *view);
/* For a stage that the game loads: 1 = use the view. */
int    stage_for_game(const char *id, int stage, StageView *view);
int  stage_is_changed(void);                /* the one that the game loaded last */
/* The editor's stage goes before any file. NULL = none. start: tiles, or -1. */
void   stage_set_live(const Stage *s, int startX, int startY);

#ifdef __cplusplus
}
#endif
#endif
