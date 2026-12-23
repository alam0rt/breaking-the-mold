/*
 * Reading the first part of a level from the disc.
 */
#include "level_data.hh"
struct Asset { u32 type, size, offset; };
struct AssetList { u16 count, p02; Asset assets[1]; };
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
