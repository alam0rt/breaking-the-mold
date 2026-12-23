/*
 * What GAME.BLB says. Its header has the playing order (levels, films and
 * loading screens), and each level has a list of assets for each stage.
 */
#include "level_data.hh"

extern "C" s32 strcmp(const char *a, const char *b);
char lastCredits[] = "CRD2";
#ifdef TARGET_PC
#define lastCreditsCell lastCredits
#else
extern char lastCreditsCell[];                /* lastCredits, by its full address */
#endif

/* Most assets hold several things, and start with a list of them. */
struct Contents {
    u32 count;
    struct Item { u32 number, size, offset; } items[1];
    u8 *Get(u32 n) { return (u8 *)this + items[n].offset; }
};
extern "C" void *memcpy(void *to, const void *from, u32 size);
struct Asset { u32 type, size, offset; };
struct AssetList { u16 count, p02; Asset assets[1]; };

LevelData::LevelData() { }
LevelData::LevelData(Header *h, void *fn) {
    header = h;
    read = (ReadFn)fn;
    step = 0xFF;
    Clear();
}
LevelData::~LevelData() { }
void LevelData::Init(Header *h, ReadFn fn) {
    header = h;
    read = fn;
    step = 0xFF;
    Clear();
}
void LevelData::Clear() {
    ClearLevel();
    ClearStage();
}
void LevelData::ClearLevel() {
    primary = 0;
    secondary = 0;
    sprites = 0;
    sounds = 0;
    soundsSize = 0;
    palette = 0;
}
void LevelData::ClearStage() {
    stage = 0;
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
}
/* Moves to the next step and says what it is. The last credits stay on. */
u8 LevelData::Advance() {
    if (header->stepKind[step] == STEP_CREDITS) {
        if (strcmp(header->credits[header->stepArg[step]].name, lastCreditsCell) == 0) return STEP_END;
    }
    step++;
    u8 kind;
    if (step < header->stepCount) kind = header->stepKind[step];
    else kind = STEP_END;
    return kind;
}
/* The step before the skip-th one of a kind. */
void LevelData::SeekKind(u8 kind, u8 skip) {
    for (u8 i = 1; i < header->stepCount; i++) {
        if (header->stepKind[i] == kind) {
            if (!skip) {
                step = i - 1;
                return;
            }
            skip--;
        }
    }
}
/* The step before a level, or before the movie that introduces it. */
void LevelData::SeekLevel(u8 level, u8 oneBack, u8 withMovie) {
    for (s16 i = 0; i < header->stepCount; i++) {
        if (header->stepKind[i] == STEP_LEVEL && header->levels[header->stepArg[i]].index == level) {
            step = i - 1;
            if (withMovie) {
                for (i--; i >= 0; i--) {
                    if (header->stepKind[i] == STEP_MOVIE) {
                        step = i - 1;
                        return;
                    }
                    if (header->stepKind[i] == STEP_LEVEL) break;
                }
            }
            if (oneBack) step--;
            return;
        }
    }
}
/* The step before a movie. */
void LevelData::SeekMovie(const char *id) {
    for (u8 i = 0; i < header->stepCount; i++) {
        if (header->stepKind[i] == STEP_MOVIE && strcmp(header->movies[header->stepArg[i]].id, id) == 0) {
            step = i - 1;
            return;
        }
    }
}
void LevelData::SeekLast() { step = header->stepCount - 2; }
u8 LevelData::NextKind() {
    if (step >= header->stepCount - 1) return STEP_END;
    return header->stepKind[step + 1];
}
u32 LevelData::LevelSize() {
    if (header->stepKind[step] < STEP_LEVEL) return 0;
    if (header->stepKind[step] != STEP_LEVEL) return 500 * 1024;
    return header->levels[header->stepArg[step]].bufferSize;
}
u8 LevelData::LoadLevel(void *to) {
    Header *h = header;
    s32 step = this->step;
    primary = 0; secondary = 0; sprites = 0; sounds = 0; soundsSize = 0; palette = 0;
    stage = 0; tileHeader = 0; texturePages = 0; palettes = 0; paletteAnims = 0; tilemaps = 0; layers = 0; tileKinds = 0;
    tilePixels = 0; tilePalettes = 0; tileFlags = 0; movingTiles = 0; objects = 0; zones = 0; paths = 0; switchMaps = 0;
    stageSprites = 0; stageSpritesSize = 0; stageSounds = 0; stageSoundsSize = 0; stagePalette = 0; demo = 0; demoSize = 0;
    u8 kind = h->stepKind[step];
    if (kind > STEP_CREDITS) {
        u16 sector = 0, sectors = 0;
        u8 slot = h->stepArg[step];
        switch (kind) {
        case STEP_LEVEL:
            sector = h->levels[slot].sector;
            sectors = h->levels[slot].sectors;
            break;
        case STEP_AGAIN:
            sector = h->bonus[slot].sector;
            sectors = h->bonus[slot].sectors;
            break;
        }
        if (!read(sector, sectors, to)) return 0;
        primary = (AssetList *)to;
        if (header->stepKind[this->step] == STEP_LEVEL) secondary = (u8 *)to + header->levels[slot].secondOffset;
        else secondary = 0;
        AssetList *list = primary;
        for (u16 i = 0; i < list->count; i++) {
            u8 *data = (u8 *)primary + list->assets[i].offset;
            u32 size = list->assets[i].size;
            switch (list->assets[i].type) {
            case 600: sprites = data; break;
            case 601: sounds = data; soundsSize = size; break;
            case 602: palette = data; break;
            }
        }
        if (header->stepKind[this->step] != STEP_LEVEL) LoadStage(1, 1);
        return 1;
    }
    return 0;
}
u8 LevelData::LoadByIndex(void *to, u8 level) {
    for (u8 i = 0; i < header->stepCount; i++) {
        if (header->stepKind[i] >= STEP_LEVEL && header->stepArg[i] == level) {
            step = i;
            break;
        }
    }
    return LoadLevel(to);
}
u8 LevelData::LoadByNumber(void *to, u8 level) {
    for (u8 i = 0; i < header->stepCount; i++) {
        if (header->stepKind[i] >= STEP_LEVEL && header->levels[header->stepArg[i]].index == level) {
            step = i;
            break;
        }
    }
    return LoadLevel(to);
}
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
void *LevelData::FindSprite(u32 id) {
    if (sprites) {
        Contents *c = (Contents *)sprites;
        for (u16 i = 0; i < c->count; i++) {
            if (c->items[i].number == id) return (u8 *)sprites + c->items[i].offset;
        }
    }
    if (stageSprites) {
        Contents *c = (Contents *)stageSprites;
        for (u16 i = 0; i < c->count; i++) {
            if (c->items[i].number == id) return (u8 *)stageSprites + c->items[i].offset;
        }
    }
    return 0;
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
