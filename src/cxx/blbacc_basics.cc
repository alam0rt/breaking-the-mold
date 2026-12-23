/*
 * What GAME.BLB says: the levels, movies and loading screens in its header,
 * and the assets of the stage being played. Below that, the sprites: finding
 * one by its number, and unpacking its frames.
 *
 * @symbol __9SpriteRef   ClearSpriteContextWrapper
 * @symbol __9SpriteRefUi InitSpriteContextWrapper
 * @switch GetCurrentModeReservedData jtbl_800120EC
 */
#include "game.hh"

/* Most assets hold several things, and start with a list of them. */
struct Contents {
    u32 count;
    struct Item { u32 number, size, offset; } items[1];
    u8 *Get(u32 n) { return (u8 *)this + items[n].offset; }
};
/* A sprite file has a list of its animations, then their frames. */
struct Animation { u32 id; u16 frames, firstFrame, flags, p0A; };
struct SpriteFile { u16 count, frames; u32 pixels, palette; Animation list[1]; };
/* Unpacking: runs of clear and solid pixels, then the solid ones. */
struct Unpacker {
    u32 runs; s32 stride; u8 *to; u16 *run; u8 *pixels; u16 flipX;
    void *operator new(u32 size);
};
extern "C" void *memcpy(void *to, const void *from, u32 size);
extern "C" u8 DecodeRLESpriteCore(void *unused, Unpacker *u, u16 rows);
extern "C" void ClearSpriteContext(SpriteRef *s);
extern "C" void GetFrameMetadata(SpriteRef *s, Unpacker *u, u16 frame, u8 *to, s32 stride, u8 flipX, u8 flipY);
extern "C" u8 DecodeRLESpriteChecked(SpriteRef *s, Unpacker *u, u16 rows);
extern "C" void *LookupSpriteById(u32 id);
extern "C" u8 *commonSprites asm("D_800A6060") = 0;
extern "C" LevelData *levelSprites asm("D_800A6064") = 0;

u8 LevelData::LevelCount() { return header->levelCount; }
u8 LevelData::LevelNumber(u8 n) { return header->levels[n].index; }
char *LevelData::LevelId(u8 n) { return header->levels[n].id; }
char *LevelData::LevelName(u8 n) { return header->levels[n].name; }
u8 LevelData::LevelHasPassword(u8 n) { return header->levels[n].hasPassword; }
u8 LevelData::Level() {
    if (header->stepKind[step] == STEP_LEVEL) return header->levels[header->stepArg[step]].index;
    return 0;
}
char *LevelData::Id() {
    if (header->stepKind[step] != STEP_LEVEL) return 0;
    return header->levels[header->stepArg[step]].id;
}
char *LevelData::Name() {
    Header *h = header;
    u8 step = this->step;
    u8 kind = h->stepKind[step];
    u8 level;
    if (kind < STEP_LEVEL) return 0;
    if (kind == STEP_LEVEL) level = h->stepArg[step];
    else if (kind == STEP_AGAIN) level = h->stepArg[step - 1];
    else return 0;
    return h->levels[level].name;
}
u8 LevelData::MinSeconds() {
    u8 kind = header->stepKind[step];
    if (kind >= STEP_SCREEN && kind <= STEP_SCREEN2) return header->sectors[header->stepArg[step]].minSeconds;
    return 0;
}
u8 LevelData::MaxSeconds() {
    u8 kind = header->stepKind[step];
    if (kind >= STEP_SCREEN && kind <= STEP_SCREEN2) return header->sectors[header->stepArg[step]].maxSeconds;
    return 0;
}
u16 LevelData::Sector() {
    switch (header->stepKind[step]) {
    case STEP_SCREEN: case STEP_SCREEN2: return header->sectors[header->stepArg[step]].sector;
    case STEP_CREDITS: return header->credits[header->stepArg[step]].sector;
    }
    return 0;
}
u16 LevelData::Sectors() {
    switch (header->stepKind[step]) {
    case STEP_SCREEN: case STEP_SCREEN2: return header->sectors[header->stepArg[step]].sectors;
    case STEP_CREDITS: return header->credits[header->stepArg[step]].sectors;
    }
    return 0;
}
u8 LevelData::MovieCount() { return header->movieCount; }
char *LevelData::MovieId(u8 n) { return header->movies[n].id; }
char *LevelData::MovieShortName(u8 n) { return header->movies[n].shortName; }
char *LevelData::Movie() {
    if (header->stepKind[step] != STEP_MOVIE) return 0;
    return header->movies[header->stepArg[step]].id;
}
char *LevelData::MovieShort() {
    if (header->stepKind[step] != STEP_MOVIE) return 0;
    return header->movies[header->stepArg[step]].shortName;
}
char *LevelData::MoviePath() {
    if (header->stepKind[step] != STEP_MOVIE) return 0;
    return header->movies[header->stepArg[step]].path;
}
s32 LevelData::MovieReserved() {
    if (header->stepKind[step] == STEP_MOVIE) return header->movies[header->stepArg[step]].reserved;
    return 0;
}
s32 LevelData::MovieSectors() {
    if (header->stepKind[step] == STEP_MOVIE) return header->movies[header->stepArg[step]].sectors;
    return 0;
}
/* The four-letter name of whatever this step is. */
char *LevelData::StepId() {
    switch (header->stepKind[step]) {
    case STEP_LEVEL: return header->levels[header->stepArg[step]].id;
    case STEP_MOVIE: return header->movies[header->stepArg[step]].id;
    case STEP_SCREEN: case STEP_SCREEN2: return header->sectors[header->stepArg[step]].code;
    case STEP_CREDITS: return header->credits[header->stepArg[step]].name;
    }
    return 0;
}
u8 LevelData::IsExtra() {
    u8 kind = header->stepKind[step];
    if (kind == STEP_AGAIN) return 1;
    if (kind != STEP_LEVEL) return 0;
    return header->levels[header->stepArg[step]].p0E;
}
u32 LevelData::StageSize() {
    u8 kind = header->stepKind[step];
    if (kind == STEP_AGAIN) return 500 * 1024;
    if (kind == STEP_LEVEL) if (stage) return header->levels[header->stepArg[step]].stageSize[stage - 1] << 5;
    return 0;
}
/* Finds the assets of a stage. A stage that cannot be read is replaced by the
 * first one. */
void LevelData::LoadStage(s32 stage, u8 second) {
    if (header->stepKind[step] < STEP_LEVEL) return;
    if (header->stepKind[step] != STEP_LEVEL && !second) return;
    this->stage = 0;
    tileHeader = 0;
    texturePages = 0;
    palettes = 0;
    paletteAnims = 0;
    tilemaps = 0;
    layers = 0;
    tileKinds = 0;
    tilePixels = 0;
    tilePalettes = 0;
    tileFlags = 0;
    movingTiles = 0;
    objects = 0;
    zones = 0;
    paths = 0;
    switchMaps = 0;
    stageSprites = 0;
    stageSpritesSize = 0;
    stageSounds = 0;
    stageSoundsSize = 0;
    stagePalette = 0;
    demo = 0;
    demoSize = 0;
    u8 *start;
    Contents *c;
    if (header->stepKind[step] == STEP_LEVEL) {
        u8 level = header->stepArg[step];
        u16 sector, count;
        if (second) {
            sector = header->levels[level].secondSector[stage - 1];
            count = header->levels[level].secondSectors[stage - 1];
        } else {
            sector = header->levels[level].stageSector[stage - 1];
            count = header->levels[level].stageSectors[stage - 1];
        }
        if (!read(sector, count, secondary)) {
            if (stage != 1) LoadStage(1, second);
            return;
        }
        start = (u8 *)secondary;
        this->stage = stage;
        c = (Contents *)start;
    } else {
        start = (u8 *)primary;
        this->stage = 1;
        c = (Contents *)start;
    }
    for (u32 i = 0; i < c->count; i++) {
        u8 *data = start + c->items[i].offset;
        u32 size = c->items[i].size;
        switch (c->items[i].number) {
        case 101: texturePages = (s32 *)data; break;
        case 100: tileHeader = (TileHeader *)data; break;
        case 400: palettes = (Contents *)data; break;
        case 401: paletteAnims = (PaletteMotion *)data; break;
        case 500: tileKinds = (TileAttributes *)data; break;
        case 200: tilemaps = (Contents *)data; break;
        case 201: layers = (LayerDef *)data; break;
        case 503: switchMaps = (Contents *)data; break;
        case 301: tilePalettes = data; break;
        case 302: tileFlags = data; break;
        case 303: movingTiles = (void **)data; break;
        case 300: tilePixels = data; break;
        case 502: zones = (Zone *)data; break;
        case 501: objects = (SpawnDef *)data; break;
        case 504: paths = (PathDef *)data; break;
        case 600: stageSprites = data; stageSpritesSize = size; break;
        case 601: stageSounds = data; stageSoundsSize = size; break;
        case 602: stagePalette = data; break;
        case 700: demo = data; demoSize = size; break;
        }
    }
}
u8 LevelData::Stage() { return stage & 0xFF; }
s32 LevelData::TexturePages(u16 n) {
    if (texturePages) if (n < 2) return texturePages[n];
    return 0;
}
Point LevelData::MapSize() { return tileHeader->size; }
Point LevelData::Start() { return tileHeader->start; }
u16 LevelData::Flags() { return tileHeader->flags; }
u16 LevelData::Secrets() { return tileHeader->secrets; }
u16 LevelData::BonusTarget() { return tileHeader->bonusTarget; }
u8 *LevelData::BackColour() { return tileHeader->back; }
u8 *LevelData::SecondColour() { return tileHeader->second; }
u8 LevelData::PaletteCount() { return palettes ? *(u8 *)palettes : 0; }
u16 *LevelData::Palette(u8 n) {
    if (!palettes) return 0;
    return (u16 *)palettes->Get(n);
}
PaletteMotion *LevelData::PaletteAnims() { return paletteAnims; }
s32 LevelData::TileCount() { return tileHeader->bigTiles + tileHeader->smallTiles + tileHeader->movingTiles; }
s32 LevelData::StillTileCount() { return tileHeader->bigTiles + tileHeader->smallTiles; }
u16 LevelData::MovingTileCount() { return tileHeader->movingTiles; }
/* Big tiles are 16 pixels wide and small ones 8; all are 16 high. */
s32 LevelData::CopyTile(u32 tile, u8 *to, u16 stride) {
    if (!tile) return 0;
    tile--;
    u8 *out = to;
    u32 big = tileHeader->bigTiles;
    u8 *from = tilePixels;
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
void *LevelData::MovingTile(u32 tile) {
    u16 still = tileHeader->bigTiles + tileHeader->smallTiles;
    tile--;
    if (tile >= still) if (movingTiles) return movingTiles[tile - still];
    return 0;
}
u8 *LevelData::TilePalettes() { return tilePalettes; }
u8 *LevelData::TileFlags() { return tileFlags; }
u16 LevelData::LayerCount() { return *(u16 *)tilemaps; }
u16 *LevelData::Tilemap(u16 n) { return (u16 *)tilemaps->Get(n); }
LayerDef *LevelData::Layer(u16 n) { return &layers[n]; }
u8 *LevelData::LayerColours(u16 n) { return (u8 *)&layers[n].tint; }
u8 LevelData::HasTileKinds() { return tileKinds != 0; }
Point LevelData::TileKindsAt() { return tileKinds->p00; }
Point LevelData::TileKindsSize() { return tileKinds->size; }
u8 *LevelData::TileKinds() { return tileKinds->kinds; }
u16 LevelData::ObjectCount() { return tileHeader->objects; }
SpawnDef *LevelData::Objects() { return objects; }
u16 LevelData::ZoneCount() { return tileHeader->zones; }
Zone *LevelData::Zones() { return zones; }
/* The parts of the map that a switch turns on; numbered from 1. */
u16 LevelData::SwitchMapCount() {
    if (switchMaps) return *(u16 *)switchMaps;
    return 0;
}
u16 LevelData::SwitchMapWidth(u16 n) {
    n--;
    if (switchMaps) return ((SwitchMap *)switchMaps->Get(n))->width;
    return 0;
}
u8 *LevelData::SwitchMapTiles(u16 n) {
    n--;
    if (switchMaps) return ((SwitchMap *)switchMaps->Get(n))->tiles;
    return 0;
}
Point LevelData::SwitchMapAt(u16 n) {
    if (switchMaps) {
        n--;
        return ((SwitchMap *)switchMaps->Get(n))->at;
    } else {
        Point none;
        none.x = 0;
        none.y = 0;
        return none;
    }
}
u16 LevelData::PathCount() { return tileHeader->paths; }
PathDef *LevelData::Paths() { return paths; }
u16 LevelData::SpriteCount() {
    s32 n = 0;
    if (sprites) n = *(u16 *)sprites;
    if (stageSprites) n += ((Contents *)stageSprites)->count;
    return (u16)n;
}
u32 LevelData::SoundsSize() {
    if (tileHeader) return stageSoundsSize;
    return soundsSize;
}
void *LevelData::Sounds() {
    if (tileHeader) return stageSounds;
    return sounds;
}
void *LevelData::SoundPalette() {
    if (tileHeader) return stagePalette;
    return palette;
}
/* A demo recording starts after 16 bytes. */
u8 *LevelData::Demo() {
    if (demo) return (u8 *)demo + 16;
    return 0;
}
u32 LevelData::DemoSize() {
    if (demoSize) return demoSize - 16;
    return 0;
}
extern "C" void SetSpriteTables(u8 *common, LevelData *level) {
    commonSprites = common;
    levelSprites = level;
}
SpriteRef::SpriteRef() { ClearSpriteContext(this); }
SpriteRef::SpriteRef(u32 id) { Load(id); }
static inline void Clear(SpriteRef *s) {
    s->frames = 0;
    s->palette = 0;
    s->pixels = 0;
    s->size.x = 0;
    s->size.y = 0;
    s->count = 0;
    s->blend = 0;
    s->found = 0;
}
extern "C" void ClearSpriteContext(SpriteRef *s) { Clear(s); }
s32 SpriteRef::Load(u32 id) {
    Clear(this);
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
    frames = (Frame *)(file + f->frames + a->firstFrame);
    pixels = file + f->pixels;
    blend = a->flags;
    if (f->palette) palette = file + f->palette;
    /* As big as its biggest frame. */
    for (n = 0; ; n++) {
        Rect box;
        if (n >= count) goto measured;
        box = frames[n].box;
        if (size.x < box.r) size.x = box.r;
        if (size.y < box.b) size.y = box.b;
    }
measured:
    found = 1;
    return 1;
missing:
    return 0;
}
void SpriteRef::Draw(u16 frame, u8 *to, s32 stride, u8 flipX, u8 flipY) {
    if (found) {
        Unpacker *u = (Unpacker *)AllocateFromHeap(g_pBlbHeapBase, sizeof(Unpacker), 1, 0);
        GetFrameMetadata(this, u, frame, to, stride, flipX, flipY);
        DecodeRLESpriteChecked(this, u, 0xFFFF);
        FreeFromHeap(g_pBlbHeapBase, u, 0, 0);
    }
}
extern "C" void GetFrameMetadata(SpriteRef *s, Unpacker *u, u16 frame, u8 *to, s32 stride, u8 flipX, u8 flipY) {
    if (s->found) {
        u16 width = s->frames[frame].box.r;
        u16 height = s->frames[frame].box.b;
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
extern "C" u8 DecodeRLESpriteChecked(SpriteRef *s, Unpacker *u, u16 rows) {
    if (!s->found) return 1;
    return DecodeRLESpriteCore(0, u, rows);
}
/* These two come before their callers in the original, which did not copy them
 * into those; this compiler would. */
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
extern "C" void *LookupSpriteById(u32 id) {
    if (levelSprites) {
        void *found = levelSprites->FindSprite(id);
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
void *LevelData::FindSprite(u32 id) {
    SEARCH(sprites)
    SEARCH(stageSprites)
    return 0;
}
