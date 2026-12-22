/*
 * Reading the first part of a level from the disc.
 */
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32; typedef unsigned int u32;
struct Asset { u32 type, size, offset; };
struct AssetList { u16 count, p02; Asset assets[1]; };
struct LevelEntry { u16 sector, sectors; u8 p04[4]; u32 second; u8 p0C[0x64]; };
struct Extra { u16 sector, sectors; };
struct DiscHeader {
    LevelEntry levels[26]; u8 pB60[0xECC - 0xB60]; Extra extras[26]; u8 pF34[2];
    u8 kinds[0x5C], slots[0x5C];            /* F36, F92 */
};
struct Level {
    void *f00, *f04, *f08, *f0C, *f10, *f14, *f18, *f1C, *f20, *f24, *f28, *f2C, *f30, *f34, *f38, *f3C, *f40, *f44, *f48, *f4C, *f50, *f54, *f58;
    DiscHeader *header; u8 place, p61[3];   /* 5C, 60 */
    u8 (*read)(u16 sector, u16 sectors, void *to); /* 64 */
    AssetList *first; u8 *second;           /* 68, 6C */
    void *sprites, *sounds; u32 soundSize; void *soundSettings; /* 70, 74, 78, 7C */
};
extern "C" {
void LoadAssetContainer(Level *l, s32 a, s32 b);
u8 LevelDataParser(Level *l, void *to) {
    DiscHeader *h = l->header;
    s32 place = l->place;
    l->first = 0; l->second = 0; l->sprites = 0; l->sounds = 0; l->soundSize = 0; l->soundSettings = 0;
    l->f00 = 0; l->f04 = 0; l->f08 = 0; l->f20 = 0; l->f24 = 0; l->f0C = 0; l->f10 = 0; l->f2C = 0;
    l->f14 = 0; l->f18 = 0; l->f1C = 0; l->f28 = 0; l->f38 = 0; l->f3C = 0; l->f34 = 0; l->f30 = 0;
    l->f40 = 0; l->f44 = 0; l->f48 = 0; l->f4C = 0; l->f50 = 0; l->f54 = 0; l->f58 = 0;
    u8 kind = ((u8 *)h + place)[0xF36];
    if (kind > 2) {
        u16 sector = 0, sectors = 0;
        u8 slot = ((u8 *)h + place)[0xF92];
        switch (kind) {
        case 3:
            sector = h->levels[slot].sector;
            sectors = h->levels[slot].sectors;
            break;
        case 6:
            sector = h->extras[slot].sector;
            sectors = h->extras[slot].sectors;
            break;
        }
        if (!l->read(sector, sectors, to)) return 0;
        l->first = (AssetList *)to;
        if (l->header->kinds[l->place] == 3) l->second = (u8 *)to + l->header->levels[slot].second;
        else l->second = 0;
        AssetList *list = l->first;
        for (u16 i = 0; i < list->count; i++) {
            u8 *data = (u8 *)l->first + list->assets[i].offset;
            u32 size = list->assets[i].size;
            switch (list->assets[i].type) {
            case 600: l->sprites = data; break;
            case 601: l->sounds = data; l->soundSize = size; break;
            case 602: l->soundSettings = data; break;
            }
        }
        if (l->header->kinds[l->place] != 3) LoadAssetContainer(l, 1, 1);
        return 1;
    }
    return 0;
}
}
