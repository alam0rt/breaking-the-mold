/*
 * Finding a sprite by its number: first among the level's own, then among those
 * that every level uses.
 */
#include "level_data.hh"

extern "C" {
u8 *commonSprites asm("D_800A6060") = 0;
LevelData *levelSprites asm("D_800A6064") = 0;
u32 unused6068 asm("D_800A6068") = 0, unused606C asm("D_800A606C") = 0, unused6070 asm("D_800A6070") = 0;
}

extern "C" void SetSpriteTables(u8 *common, LevelData *level) {
    commonSprites = common;
    levelSprites = level;
}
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
