/*
 * GAME.BLB as the game sees it: the header (its first 4096 bytes), and the
 * reader that walks the playing order in it and finds a level's parts.
 * docs/blb.hexpat describes the file itself.
 */
#ifndef LEVEL_DATA_HH
#define LEVEL_DATA_HH
#include "types.hh"

struct PaletteMotion; struct PathDef; struct SpawnDef; struct Zone;
struct LevelEntry {                         /* 70 bytes, hex */
    u16 sector, sectors;                    /* 00 */
    u32 bufferSize;                         /* 04 */
    u32 secondOffset; u8 index, hasPassword, stages; /* 0C */
    /* One of each for every stage. No level has more than six. */
    u16 stageSize[7];                       /* 10: in units of 32 bytes */
    u16 secondSector[7], secondSectors[7]; /* 1E, 2C */
    u16 stageSector[7], stageSectors[7]; /* 3A, 48 */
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
    struct { u16 sector, sectors; } bonus[19]; CreditsEntry credits[2]; /* F18 */
    u8 stepCount, levelCount, movieCount, sectorCount, unused[2]; /* F30 */
    u8 stepKind[0x5C], stepArg[0x6E];       /* F36, F92 */
};
/* Asset 100. */
struct TileHeader {
    u8 back[4], second[4]; Point size, start; /* 00 .. 0C */
    u16 bigTiles, smallTiles, movingTiles, paths, flags, bonusTarget, zones, objects, secrets; /* 10 .. 20 */
};
/* One layer in the level file. */
struct LayerDef {
    Rect area; s16 w, h, z; u16 tiles;      /* 00, 08 */
    s32 scrollX, scrollY; s16 speedX, speedY; u8 fromRight, fromBottom; /* 10, 18, 1C */
    u8 limitTop, limitBottom, limitLeft, limitRight, repeatX, stretchX; u16 repeatY, kind, skip, unused; /* 1E, 24 */
    Color tint; s32 unused2[11];                /* 2C, 30 */
};
struct TileAttributes { Point at, size; u8 kinds[1]; };
struct SwitchMap { Point at; u16 width; u8 tiles[1]; };
typedef u8 (*ReadFn)(u16 sector, u16 count, void *to);
/* TileHeader::flags. Most say which game this is: who the player is then. */
enum {
    LEVEL_FRAME_DRIFT = 1, LEVEL_BONUS = 2, LEVEL_GLIDE = 4, LEVEL_SMALL = 8,
    LEVEL_SOAR = 0x10, LEVEL_POLYGONS = 0x20, LEVEL_TINY = 0x80, LEVEL_RUNN = 0x100,
    LEVEL_MENU = 0x200, LEVEL_FINN = 0x400, LEVEL_FULL_SIZE_OBJECTS = 0x800,
    LEVEL_NO_TELEPORTER = 0x1000, LEVEL_RESULTS = 0x2000, LEVEL_DUST = 0x4000, LEVEL_SPLASHES = 0x8000
};
struct LevelData {
    /* The current stage's assets, by asset number. */
    s32 stage;                              /* 1.. ; 0 = none */
    TileHeader *tileHeader;                 /* 04: 100 */
    s32 *texturePages;                      /* 08: 101 */
    struct Contents *tilemaps; LayerDef *layers; /* 0C: 200, 201 */
    u8 *tilePixels, *tilePalettes, *tileFlags; /* 14: 300, 301, 302 */
    struct Contents *palettes; PaletteMotion *paletteAnims; /* 20: 400, 401 */
    void **movingTiles;                     /* 28: 303 */
    TileAttributes *tileKinds; struct Contents *switchMaps; PathDef *paths; /* 2C: 500, 503, 504 */
    SpawnDef *objects; Zone *zones;         /* 38: 501, 502 */
    void *stageSprites; u32 stageSpritesSize; /* 40: 600 */
    void *stageSounds; u32 stageSoundsSize; /* 48: 601 */
    void *stagePalette;                     /* 50: 602 */
    void *demo; u32 demoSize;               /* 54: 700 */
    Header *header;                         /* 5C */
    u8 step;                                /* 60 */
    ReadFn read;                            /* 64 */
    void *primary, *secondary;              /* 68 */
    void *sprites, *sounds; u32 soundsSize; void *palette; /* 70 */
    LevelData();
    LevelData(Header *h, void *fn);
    ~LevelData();
    /* The header: levels, movies, and what this step of the order shows. */
    u8 LevelCount();
    u8 LevelNumber(u8 n);
    char *LevelId(u8 n);
    char *LevelName(u8 n);
    u8 LevelHasPassword(u8 n);
    u8 Level();
    char *Id();
    char *Name();
    u8 MinSeconds();
    u8 MaxSeconds();
    u16 Sector();
    u16 Sectors();
    u8 MovieCount();
    char *MovieId(u8 n);
    char *MovieShortName(u8 n);
    char *Movie();
    char *MovieShort();
    char *MoviePath();
    s32 MovieReserved();
    s32 MovieSectors();
    char *StepId();
    u8 StageCount();
    u32 StageSize();
    /* The stage. */
    void LoadStage(s32 stage, u8 second);
    u8 Stage();
    s32 TexturePages(u16 n);
    Point MapSize();
    Point Start();
    u16 Flags();
    u8 FullSizeObjects() { return (Flags() & LEVEL_FULL_SIZE_OBJECTS) != 0; }
    u8 Dust() { return (Flags() & LEVEL_DUST) != 0; }
    u8 Splashes() { return (Flags() & LEVEL_SPLASHES) != 0; }
    u16 Secrets();
    u16 BonusTarget();
    u8 *BackColour();
    u8 *SecondColour();
    u8 PaletteCount();
    u16 *Palette(u8 n);
    PaletteMotion *PaletteAnims();
    s32 TileCount();
    s32 StillTileCount();
    u16 MovingTileCount();
    s32 CopyTile(u32 tile, u8 *to, u16 stride);
    void *MovingTile(u32 tile);
    u8 *TilePalettes();
    u8 *TileFlags();
    u16 LayerCount();
    u16 *Tilemap(u16 n);
    LayerDef *Layer(u16 n);
    u8 *LayerColours(u16 n);
    u8 HasTileKinds();
    Point TileKindsAt();
    Point TileKindsSize();
    u8 *TileKinds();
    u16 ObjectCount();
    SpawnDef *Objects();
    u16 ZoneCount();
    Zone *Zones();
    u16 SwitchMapCount();
    u16 SwitchMapWidth(u16 n);
    u8 *SwitchMapTiles(u16 n);
    Point SwitchMapAt(u16 n);
    u16 PathCount();
    PathDef *Paths();
    u16 SpriteCount();
    u32 SoundsSize();
    void *Sounds();
    void *SoundPalette();
    u8 *Demo();
    u32 DemoSize();
    /* Sprites and sounds of the stage hide those of the level. */
    void *FindSprite(u32 id);
    /* Going through the playing order. */
    void Init(Header *h, ReadFn fn);
    void Clear();
    void ClearLevel();
    void ClearStage();
    u8 Advance();
    void SeekKind(u8 kind, u8 skip);
    void SeekLevel(u8 level, u8 oneBack, u8 withMovie);
    void SeekMovie(const char *id);
    void SeekLast();
    u8 NextKind();
    u32 LevelSize();
    u8 LoadByIndex(void *to, u8 level);
    u8 LoadByNumber(void *to, u8 level);
    u8 LoadLevel(void *to);
};
/* sprite_lookup.cc: the sprites every level uses, and the level's own. */
extern "C" void SetSpriteTables(u8 *common, LevelData *level);

#endif
