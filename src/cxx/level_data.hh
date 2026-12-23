/*
 * GAME.BLB as the game sees it: the header (its first 4096 bytes), and the
 * reader that walks the playing order in it and finds a level's parts.
 * docs/blb.hexpat describes the file itself.
 */
#ifndef LEVEL_DATA_HH
#define LEVEL_DATA_HH
typedef unsigned char u8; typedef signed char s8; typedef short s16; typedef unsigned short u16; typedef int s32; typedef unsigned int u32;

struct LevelEntry {                         /* 70 bytes, hex */
    u16 sector, sectors;                    /* 00 */
    u32 bufferSize;                         /* 04 */
    u8 p08[4], index, hasPassword, p0E, p0F; /* 0C */
    /* One of each for every stage. */
    u16 stageSize[6], p1C;                  /* 10: in units of 32 bytes */
    u16 secondSector[6], p2A, secondSectors[6], p38; /* 1E, 2C */
    u16 stageSector[6], p46, stageSectors[6], p54; /* 3A, 48 */
    char id[5], name[21];                   /* 56, 5B */
};
struct MovieEntry { u16 reserved, sectors; char id[5], shortName[3], path[16]; };
struct SectorEntry { u16 sector, sectors; u8 level, minSeconds, maxSeconds; char code[5], shortName[4]; };
struct CreditsEntry { u16 sector, sectors; char name[8]; };
/* What a step of the playing order is. */
enum { STEP_END, STEP_MOVIE, STEP_CREDITS, STEP_LEVEL, STEP_SCREEN, STEP_SCREEN2, STEP_AGAIN };
struct Header {
    LevelEntry levels[26];
    MovieEntry movies[13];                  /* B60 */
    SectorEntry sectors[32];                /* CCC: loading screens and the like */
    u8 pECC[0x4C]; CreditsEntry credits[2]; /* F18 */
    u8 stepCount, levelCount, movieCount, sectorCount, pF34[2]; /* F30 */
    u8 stepKind[0x5C], stepArg[0x6E];       /* F36, F92 */
};
typedef u8 (*ReadFn)(u16 sector, u16 count, void *to);
struct Reader {
    /* The current stage's assets, by asset number. */
    s32 stage;                              /* 1.. ; 0 = none */
    struct TileHeader *tileHeader;          /* 04: 100 */
    void *vramSlots;                        /* 08: 101 */
    void *tilemaps; void *layers;           /* 0C: 200, 201 */
    void *tilePixels, *tilePalettes, *tileFlags; /* 14: 300, 301, 302 */
    void *palettes, *paletteAnims;          /* 20: 400, 401 */
    void *animatedTiles;                    /* 28: 303 */
    void *tileAttributes, *animOffsets, *vehicle; /* 2C: 500, 503, 504 */
    void *spawns, *zones;                   /* 38: 501, 502 */
    void *stageSprites; u32 stageSpritesSize; /* 40: 600 */
    void *stageSounds; u32 stageSoundsSize; /* 48: 601 */
    void *stagePalette;                     /* 50: 602 */
    void *demo; u32 demoSize;               /* 54: 700 */
    Header *header;                         /* 5C */
    u8 step, p61[3];                        /* 60 */
    ReadFn read;                            /* 64 */
    void *primary, *secondary;              /* 68 */
    void *sprites, *sounds; u32 soundsSize; void *palette; /* 70 */
    Reader();
    Reader(Header *h, void *fn);
    ~Reader();
};
#endif
