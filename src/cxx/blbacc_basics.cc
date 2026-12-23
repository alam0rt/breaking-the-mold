/*
 * What GAME.BLB says: the levels, movies and loading screens in its header,
 * and the assets of the stage being played. Below that, the sprites: finding
 * one by its number, and unpacking its frames.
 *
 * @symbol __9SpriteRef     ClearSpriteContextWrapper
 * @symbol __9SpriteRefUi   InitSpriteContextWrapper
 * @switch GetCurrentModeReservedData jtbl_800120EC
 */
#include "level_data.hh"

struct Cell { u16 x, y; };
/* Asset 100. */
struct TileHeader {
    u8 back[4], second[4]; Cell size, start; /* 00 .. 0C */
    u16 bigTiles, smallTiles, movingTiles, p16, flags, p1A, p1C, objects, world; /* 10 .. 20 */
};
/* Most assets hold several things, and start with a list of them. */
struct Contents {
    u32 count;
    struct Item { u32 number, size, offset; } items[1];
    u8 *Get(u32 n) { return (u8 *)this + items[n].offset; }
};
struct Layer { u8 p00[0x2C], colours[0x30]; };  /* 92 bytes */
struct TileAttributes { Cell p00, size; u8 kinds[1]; };
struct SwitchMap { Cell at; u16 width; u8 tiles[1]; };

/* A sprite file has a list of its animations, then their frames. */
struct Animation { u32 id; u16 frames, firstFrame, flags, p0A; };
struct SpriteFile { u16 count, frames; u32 pixels, palette; Animation list[1]; };
struct SpriteFrame { u8 p00[6]; VramRect box; u8 p0E[0x12]; u32 pixels; }; /* 20 */
struct SpriteRef {
    SpriteFrame *frames; void *palette; u8 *pixels; /* 00 .. 08 */
    s16 w, h; u16 count; u8 flags, found;   /* 0C .. 13 */
    void Clear() {
        frames = 0;
        palette = 0;
        pixels = 0;
        w = 0;
        h = 0;
        count = 0;
        flags = 0;
        found = 0;
    }
    SpriteRef();
    SpriteRef(u32 id);
    s32 Load(u32 id) asm("InitSpriteContext");
};
/* Unpacking: runs of clear and solid pixels, then the solid ones. */
struct Unpacker {
    u32 runs; s32 stride; u8 *to; u16 *run; u8 *pixels; u16 flipX;
    void *operator new(u32 size);
};
extern "C" {
extern void *g_pBlbHeapBase;
void *AllocateFromHeap(void *heap, s32 size, s32 count, s32 mode);
void FreeFromHeap(void *heap, void *p, s32 size, s32 flags);
void *memcpy(void *to, const void *from, u32 size);
u8 DecodeRLESpriteCore(void *unused, Unpacker *u, u16 rows);
void ClearSpriteContext(SpriteRef *s);
void GetFrameMetadata(SpriteRef *s, Unpacker *u, u16 frame, u8 *to, s32 stride, u8 flipX, u8 flipY);
u8 DecodeRLESpriteChecked(SpriteRef *s, Unpacker *u, u16 rows);
void *FindSpriteInTOC(LevelData *r, u32 id);
void *LookupSpriteById(u32 id);
u8 *commonSprites asm("D_800A6060") = 0;
LevelData *levelSprites asm("D_800A6064") = 0;

u8 GetLevelCount(LevelData *r) { return r->header->levelCount; }
u8 GetLevelAssetIndex(LevelData *r, u8 n) { return r->header->levels[n].index; }
char *GetLevelIdByIndex(LevelData *r, u8 n) { return r->header->levels[n].id; }
char *getLevelName(LevelData *r, u8 n) { return r->header->levels[n].name; }
u8 GetLevelFlagByIndex(LevelData *r, u8 n) { return r->header->levels[n].hasPassword; }
u8 GetCurrentLevelAssetIndex(LevelData *r) {
    if (r->header->stepKind[r->step] == STEP_LEVEL) return r->header->levels[r->header->stepArg[r->step]].index;
    return 0;
}
char *GetCurrentLevelDisplayName(LevelData *r) {
    if (r->header->stepKind[r->step] != STEP_LEVEL) return 0;
    return r->header->levels[r->header->stepArg[r->step]].id;
}
char *GetCurrentSequenceLevelName(LevelData *r) {
    Header *h = r->header;
    u8 step = r->step;
    u8 kind = h->stepKind[step];
    u8 level;
    if (kind < STEP_LEVEL) return 0;
    if (kind == STEP_LEVEL) level = h->stepArg[step];
    else if (kind == STEP_AGAIN) level = h->stepArg[step - 1];
    else return 0;
    return h->levels[level].name;
}
u8 GetLoadingScreenMinDisplayTime(LevelData *r) {
    u8 kind = r->header->stepKind[r->step];
    if (kind >= STEP_SCREEN && kind <= STEP_SCREEN2) return r->header->sectors[r->header->stepArg[r->step]].minSeconds;
    return 0;
}
u8 GetLoadingScreenMaxDisplayTime(LevelData *r) {
    u8 kind = r->header->stepKind[r->step];
    if (kind >= STEP_SCREEN && kind <= STEP_SCREEN2) return r->header->sectors[r->header->stepArg[r->step]].maxSeconds;
    return 0;
}
u16 GetCurrentSectorOffset(LevelData *r) {
    switch (r->header->stepKind[r->step]) {
    case STEP_SCREEN: case STEP_SCREEN2: return r->header->sectors[r->header->stepArg[r->step]].sector;
    case STEP_CREDITS: return r->header->credits[r->header->stepArg[r->step]].sector;
    }
    return 0;
}
u16 GetCurrentSectorCount(LevelData *r) {
    switch (r->header->stepKind[r->step]) {
    case STEP_SCREEN: case STEP_SCREEN2: return r->header->sectors[r->header->stepArg[r->step]].sectors;
    case STEP_CREDITS: return r->header->credits[r->header->stepArg[r->step]].sectors;
    }
    return 0;
}
u8 GetAssetCount(LevelData *r) { return r->header->movieCount; }
char *GetMovieEntryByIndex(LevelData *r, u8 n) { return r->header->movies[n].id; }
char *GetMovieShortNameByIndex(LevelData *r, u8 n) { return r->header->movies[n].shortName; }
char *GetCurrentMovieReserved(LevelData *r) {
    if (r->header->stepKind[r->step] != STEP_MOVIE) return 0;
    return r->header->movies[r->header->stepArg[r->step]].id;
}
char *GetMovieDataForLevel(LevelData *r) {
    if (r->header->stepKind[r->step] != STEP_MOVIE) return 0;
    return r->header->movies[r->header->stepArg[r->step]].shortName;
}
char *GetCurrentMovieFilename(LevelData *r) {
    if (r->header->stepKind[r->step] != STEP_MOVIE) return 0;
    return r->header->movies[r->header->stepArg[r->step]].path;
}
u16 GetMovieFrameField00(LevelData *r) {
    if (r->header->stepKind[r->step] == STEP_MOVIE) return r->header->movies[r->header->stepArg[r->step]].reserved;
    return 0;
}
u16 GetMovieSectorCount(LevelData *r) {
    if (r->header->stepKind[r->step] == STEP_MOVIE) return r->header->movies[r->header->stepArg[r->step]].sectors;
    return 0;
}
/* The four-letter name of whatever this step is. */
char *GetCurrentModeReservedData(LevelData *r) {
    switch (r->header->stepKind[r->step]) {
    case STEP_LEVEL: return r->header->levels[r->header->stepArg[r->step]].id;
    case STEP_MOVIE: return r->header->movies[r->header->stepArg[r->step]].id;
    case STEP_SCREEN: case STEP_SCREEN2: return r->header->sectors[r->header->stepArg[r->step]].code;
    case STEP_CREDITS: return r->header->credits[r->header->stepArg[r->step]].name;
    }
    return 0;
}
u8 GetCurrentLevelExtraFlag(LevelData *r) {
    u8 kind = r->header->stepKind[r->step];
    if (kind == STEP_AGAIN) return 1;
    if (kind != STEP_LEVEL) return 0;
    return r->header->levels[r->header->stepArg[r->step]].p0E;
}
u32 GetCurrentTertiaryDataSize(LevelData *r) {
    u8 kind = r->header->stepKind[r->step];
    if (kind == STEP_AGAIN) return 500 * 1024;
    if (kind == STEP_LEVEL) if (r->stage) return r->header->levels[r->header->stepArg[r->step]].stageSize[r->stage - 1] << 5;
    return 0;
}
/* Finds the assets of a stage. A stage that cannot be read is replaced by the
 * first one. */
void LoadAssetContainer(LevelData *r, s32 stage, u8 second) {
    if (r->header->stepKind[r->step] < STEP_LEVEL) return;
    if (r->header->stepKind[r->step] != STEP_LEVEL && !second) return;
    r->stage = 0;
    r->tileHeader = 0;
    r->vramSlots = 0;
    r->palettes = 0;
    r->paletteAnims = 0;
    r->tilemaps = 0;
    r->layers = 0;
    r->tileAttributes = 0;
    r->tilePixels = 0;
    r->tilePalettes = 0;
    r->tileFlags = 0;
    r->animatedTiles = 0;
    r->spawns = 0;
    r->zones = 0;
    r->vehicle = 0;
    r->animOffsets = 0;
    r->stageSprites = 0;
    r->stageSpritesSize = 0;
    r->stageSounds = 0;
    r->stageSoundsSize = 0;
    r->stagePalette = 0;
    r->demo = 0;
    r->demoSize = 0;
    u8 *start;
    Contents *c;
    if (r->header->stepKind[r->step] == STEP_LEVEL) {
        u8 level = r->header->stepArg[r->step];
        u16 sector, count;
        if (second) {
            sector = r->header->levels[level].secondSector[stage - 1];
            count = r->header->levels[level].secondSectors[stage - 1];
        } else {
            sector = r->header->levels[level].stageSector[stage - 1];
            count = r->header->levels[level].stageSectors[stage - 1];
        }
        if (!r->read(sector, count, r->secondary)) {
            if (stage != 1) LoadAssetContainer(r, 1, second);
            return;
        }
        start = (u8 *)r->secondary;
        r->stage = stage;
        c = (Contents *)start;
    } else {
        start = (u8 *)r->primary;
        r->stage = 1;
        c = (Contents *)start;
    }
    for (u32 i = 0; i < c->count; i++) {
        u8 *data = start + c->items[i].offset;
        u32 size = c->items[i].size;
        switch (c->items[i].number) {
        case 101: r->vramSlots = data; break;
        case 100: r->tileHeader = (TileHeader *)data; break;
        case 400: r->palettes = data; break;
        case 401: r->paletteAnims = data; break;
        case 500: r->tileAttributes = data; break;
        case 200: r->tilemaps = data; break;
        case 201: r->layers = data; break;
        case 503: r->animOffsets = data; break;
        case 301: r->tilePalettes = data; break;
        case 302: r->tileFlags = data; break;
        case 303: r->animatedTiles = data; break;
        case 300: r->tilePixels = data; break;
        case 502: r->zones = data; break;
        case 501: r->spawns = data; break;
        case 504: r->vehicle = data; break;
        case 600: r->stageSprites = data; r->stageSpritesSize = size; break;
        case 601: r->stageSounds = data; r->stageSoundsSize = size; break;
        case 602: r->stagePalette = data; break;
        case 700: r->demo = data; r->demoSize = size; break;
        }
    }
}
u8 GetCurrentStageIndex(LevelData *r) { return r->stage & 0xFF; }
void *GetAsset101Entry(LevelData *r, u16 n) {
    if (r->vramSlots) if (n < 2) return ((void **)r->vramSlots)[n];
    return 0;
}
Cell GetLevelDimensions(LevelData *r) { return r->tileHeader->size; }
Cell GetSpawnPosition(LevelData *r) { return r->tileHeader->start; }
u16 GetLevelFlags(LevelData *r) { return r->tileHeader->flags; }
u16 GetTileHeaderWorldIndex(LevelData *r) { return r->tileHeader->world; }
u16 GetTileHeaderField1A(LevelData *r) { return r->tileHeader->p1A; }
u8 *GetTileHeaderPtr(LevelData *r) { return r->tileHeader->back; }
u8 *GetSecondaryColorPtr(LevelData *r) { return r->tileHeader->second; }
u8 GetPaletteGroupCount(LevelData *r) { return r->palettes ? *(u8 *)r->palettes : 0; }
u8 *GetPaletteDataPtr(LevelData *r, u8 n) {
    if (!r->palettes) return 0;
    return ((Contents *)r->palettes)->Get(n);
}
void *GetPaletteAnimData(LevelData *r) { return r->paletteAnims; }
s32 GetTotalTileCount(LevelData *r) { return r->tileHeader->bigTiles + r->tileHeader->smallTiles + r->tileHeader->movingTiles; }
s32 GetBaseTileCount(LevelData *r) { return r->tileHeader->bigTiles + r->tileHeader->smallTiles; }
u16 GetTileCountC(LevelData *r) { return r->tileHeader->movingTiles; }
/* Big tiles are 16 pixels wide and small ones 8; all are 16 high. */
s32 CopyTilePixelData(LevelData *r, u32 tile, u8 *to, u16 stride) {
    if (!tile) return 0;
    tile--;
    u8 *out = to;
    u32 big = r->tileHeader->bigTiles;
    u8 *from = (u8 *)r->tilePixels;
    u32 width = 16;
    if (tile < big) {
        from += tile * 256;
    } else {
        from += big * 256;
        from += (tile - big) * 128;
        width = 8;
    }
    for (u16 row = 0; row < 16; row++) {
        memcpy(out, from, width);
        out += stride;
        from += width;
    }
    return 1;
}
void *GetAnimatedTileData(LevelData *r, u32 tile) {
    u16 still = r->tileHeader->bigTiles + r->tileHeader->smallTiles;
    tile--;
    if (tile >= still) if (r->animatedTiles) return ((void **)r->animatedTiles)[tile - still];
    return 0;
}
void *GetPaletteIndices(LevelData *r) { return r->tilePalettes; }
void *GetTileSizeFlags(LevelData *r) { return r->tileFlags; }
u16 GetLayerCount(LevelData *r) { return *(u16 *)r->tilemaps; }
u8 *GetTilemapDataPtr(LevelData *r, u16 n) { return ((Contents *)r->tilemaps)->Get(n); }
Layer *GetLayerEntry(LevelData *r, u16 n) { return &((Layer *)r->layers)[n]; }
u8 *GetLayerEntryField2C(LevelData *r, u16 n) { return ((Layer *)r->layers)[n].colours; }
s32 HasTileAttributes(LevelData *r) { return r->tileAttributes != 0; }
Cell GetTileAttributeUnknown(LevelData *r) { return ((TileAttributes *)r->tileAttributes)->p00; }
Cell GetTileAttributeDimensions(LevelData *r) { return ((TileAttributes *)r->tileAttributes)->size; }
u8 *GetTileAttributeData(LevelData *r) { return ((TileAttributes *)r->tileAttributes)->kinds; }
u16 GetEntityCount(LevelData *r) { return r->tileHeader->objects; }
void *GetEntityDataPtr(LevelData *r) { return r->spawns; }
u16 GetAsset100Field1C(LevelData *r) { return r->tileHeader->p1C; }
void *GetLevelDataContextField3C(LevelData *r) { return r->zones; }
/* The parts of the map that a switch turns on; numbered from 1. */
u16 GetAnimTilemapLayerCount(LevelData *r) {
    if (r->animOffsets) return *(u16 *)r->animOffsets;
    return 0;
}
u16 GetTilemapLayerWidth(LevelData *r, u16 n) {
    n--;
    if (r->animOffsets) return ((SwitchMap *)((Contents *)r->animOffsets)->Get(n))->width;
    return 0;
}
u8 *GetTilemapLayerDataPtr(LevelData *r, u16 n) {
    n--;
    if (r->animOffsets) return ((SwitchMap *)((Contents *)r->animOffsets)->Get(n))->tiles;
    return 0;
}
Cell CopyTilemapLayerIndex(LevelData *r, u16 n) {
    if (r->animOffsets) {
        n--;
        return ((SwitchMap *)((Contents *)r->animOffsets)->Get(n))->at;
    } else {
        Cell none;
        none.x = 0;
        none.y = 0;
        return none;
    }
}
u16 GetTileHeaderField16(LevelData *r) { return r->tileHeader->p16; }
void *GetVehicleDataPtr(LevelData *r) { return r->vehicle; }
u16 GetTotalSpriteCount(LevelData *r) {
    s32 n = 0;
    if (r->sprites) n = *(u16 *)r->sprites;
    if (r->stageSprites) n += ((Contents *)r->stageSprites)->count;
    return (u16)n;
}
u32 GetAsset601Size(LevelData *r) {
    if (r->tileHeader) return r->stageSoundsSize;
    return r->soundsSize;
}
void *GetAsset601Ptr(LevelData *r) {
    if (r->tileHeader) return r->stageSounds;
    return r->sounds;
}
void *GetAsset602Ptr(LevelData *r) {
    if (r->tileHeader) return r->stagePalette;
    return r->palette;
}
/* A demo recording starts after 16 bytes. */
u8 *GetDemoDataPtr(LevelData *r) {
    if (r->demo) return (u8 *)r->demo + 16;
    return 0;
}
u32 GetAssetHeaderPtr(LevelData *r) {
    if (r->demoSize) return r->demoSize - 16;
    return 0;
}
void SetSpriteTables(u8 *common, LevelData *level) {
    commonSprites = common;
    levelSprites = level;
}
}
SpriteRef::SpriteRef() { ClearSpriteContext(this); }
SpriteRef::SpriteRef(u32 id) { Load(id); }
extern "C" void ClearSpriteContext(SpriteRef *s) { s->Clear(); }
s32 SpriteRef::Load(u32 id) {
    Clear();
    u8 *file = (u8 *)LookupSpriteById(id);
    SpriteFile *f;
    Animation *list, *a;
    u32 i, n;
    if (!file) goto missing;
    f = (SpriteFile *)file;
    list = (Animation *)(file + 12);
    for (i = 0; i < f->count; i++) if (list[i].id == id) break;
    if (i >= f->count) goto missing;
    a = (Animation *)(i * sizeof(Animation) + (u32)list);
    count = a->frames;
    frames = (SpriteFrame *)(file + f->frames + a->firstFrame);
    pixels = file + f->pixels;
    flags = a->flags;
    if (f->palette) palette = file + f->palette;
    /* As big as its biggest frame. */
    for (n = 0; ; n++) {
        VramRect box;
        if (n >= count) goto measured;
        box = frames[n].box;
        if (w < box.w) w = box.w;
        if (h < box.h) h = box.h;
    }
measured:
    found = 1;
    return 1;
missing:
    return 0;
}
extern "C" {
void RenderSprite(SpriteRef *s, u16 frame, u8 *to, s32 stride, u8 flipX, u8 flipY) {
    if (s->found) {
        Unpacker *u = (Unpacker *)AllocateFromHeap(g_pBlbHeapBase, sizeof(Unpacker), 1, 0);
        GetFrameMetadata(s, u, frame, to, stride, flipX, flipY);
        DecodeRLESpriteChecked(s, u, 0xFFFF);
        FreeFromHeap(g_pBlbHeapBase, u, 0, 0);
    }
}
void GetFrameMetadata(SpriteRef *s, Unpacker *u, u16 frame, u8 *to, s32 stride, u8 flipX, u8 flipY) {
    if (s->found) {
        u16 width = s->frames[frame].box.w;
        u16 height = s->frames[frame].box.h;
        u->run = (u16 *)(s->pixels + s->frames[frame].pixels);
        u->runs = *u->run;
        u->run++;
        u->pixels = (u8 *)(u->run + u->runs);
        u->stride = (u16)stride;
        u->to = to;
        u->flipX = flipX;
        if (flipY) {
            u->stride = -u->stride;
            u->to += stride * (height - 1);
        }
        if (flipX) u->to += width - 1;
    }
}
u8 DecodeRLESpriteChecked(SpriteRef *s, Unpacker *u, u16 rows) {
    if (!s->found) return 1;
    return DecodeRLESpriteCore(0, u, rows);
}
}
/* These two come before their callers in the original, which did not copy them
 * into those; this compiler would. */
extern "C" {
static inline void *FindCommon(u8 *b, u32 id) {
    u32 *ids = (u32 *)(b + 16);
    u32 *items = (u32 *)(b + (*(u32 *)(b + 12) * 4 + 16)); /* five words each */
    u32 i;
    for (i = 0; ; i++) {
        if (i >= *(u32 *)(b + 12)) goto none;
        if (ids[i] == id) return b + items[i * 5 + 2];
    }
none:
    return 0;
}
void *LookupSpriteById(u32 id) {
    if (levelSprites) {
        void *found = FindSpriteInTOC(levelSprites, id);
        if (found) return found;
    }
    if (!commonSprites) return 0;
    return FindCommon(commonSprites, id);
}
/* The level's own sprites, then the stage's. A list with the number of things
 * in it is searched by both. */
struct Row { u32 before, number, size, offset; };
#define SEARCH(list) \
    if (list) { \
        Contents *c = (Contents *)(list); \
        u16 i = 0; \
        if (c->count) { \
            u32 count = c->count; \
            do { \
                Row *item = (Row *)((u32 *)c + i * 3); \
                if (item->number == id) return (u8 *)(list) + item->offset; \
                i++; \
            } while (i < count); \
        } \
    }
void *FindSpriteInTOC(LevelData *r, u32 id) {
    SEARCH(r->sprites)
    SEARCH(r->stageSprites)
    return 0;
}
}
