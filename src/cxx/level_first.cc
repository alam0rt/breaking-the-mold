/*
 * Reading the first part of a level from the disc.
 */
#include "level_data.hh"
struct Asset { u32 type, size, offset; };
struct AssetList { u16 count, p02; Asset assets[1]; };
extern "C" {
void LoadAssetContainer(LevelData *l, s32 stage, s32 first);
u8 LevelDataParser(LevelData *l, void *to) {
    Header *h = l->header;
    s32 step = l->step;
    l->primary = 0; l->secondary = 0; l->sprites = 0; l->sounds = 0; l->soundsSize = 0; l->palette = 0;
    l->stage = 0; l->tileHeader = 0; l->vramSlots = 0; l->palettes = 0; l->paletteAnims = 0; l->tilemaps = 0; l->layers = 0; l->tileAttributes = 0;
    l->tilePixels = 0; l->tilePalettes = 0; l->tileFlags = 0; l->animatedTiles = 0; l->spawns = 0; l->zones = 0; l->vehicle = 0; l->animOffsets = 0;
    l->stageSprites = 0; l->stageSpritesSize = 0; l->stageSounds = 0; l->stageSoundsSize = 0; l->stagePalette = 0; l->demo = 0; l->demoSize = 0;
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
        if (!l->read(sector, sectors, to)) return 0;
        l->primary = (AssetList *)to;
        if (l->header->stepKind[l->step] == STEP_LEVEL) l->secondary = (u8 *)to + l->header->levels[slot].secondOffset;
        else l->secondary = 0;
        AssetList *list = l->primary;
        for (u16 i = 0; i < list->count; i++) {
            u8 *data = (u8 *)l->primary + list->assets[i].offset;
            u32 size = list->assets[i].size;
            switch (list->assets[i].type) {
            case 600: l->sprites = data; break;
            case 601: l->sounds = data; l->soundsSize = size; break;
            case 602: l->palette = data; break;
            }
        }
        if (l->header->stepKind[l->step] != STEP_LEVEL) LoadAssetContainer(l, 1, 1);
        return 1;
    }
    return 0;
}
}
