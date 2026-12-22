/*
 * Sprites drawn as a strip of quads that follows a path.
 *
 * @symbol __10PathSpritesssUc PrepareSpriteVRAMSlotForContext
 * @symbol _vt.4Rope           D_80010B00
 * @symbol __4RopeUcUsUssssUc  InitPathFollowEntity
 * @symbol _vt.6Ribbon         D_80010AE8
 * @symbol __6RibbonUcUsUssssUc InitPathFollowEntityAlt
 */
#include "game.hh"

extern "C" void GetEntitySpawnData(GameState *gs, u16 id, void *data, void *count);
struct PathSprite : Drawable { u8 p10[0x2C]; PathSprite(s16 w, s16 h, s16 z, u8 f); virtual ~PathSprite(); };
struct Rope : PathSprite {
    void *quads0, *quads1; s32 p44; void *lens; s32 p4C, p50; void *points; s16 count; u8 step, kind, p5C, p5D;
    Rope(u8 k, u16 a, u16 b, s16 w, s16 h, s16 z, u8 f);
};
Rope::Rope(u8 k, u16 a, u16 b, s16 w, s16 h, s16 z, u8 f) : PathSprite(w + 1, h, z, f) {
    kind = k;
    GetEntitySpawnData(g_pGameState, a, &points, &count);
    GetEntitySpawnData(g_pGameState, b, &p4C, &p50);
    step = h / (count - 1);
    quads0 = AllocateFromHeap(g_pBlbHeapBase, 0x34, count - 1, 0);
    quads1 = AllocateFromHeap(g_pBlbHeapBase, 0x34, count - 1, 0);
    lens = AllocateFromHeap(g_pBlbHeapBase, 2, count - 1, 0);
    p5C = 1;
    p5D = 0;
}
struct Ribbon : PathSprite {
    void *quads0, *quads1; s32 p44, p48, p4C; void *points; s16 count; u8 step, kind, p58;
    Ribbon(u8 k, u16 a, u16 b, s16 w, s16 h, s16 z, u8 f);
};
Ribbon::Ribbon(u8 k, u16 a, u16 b, s16 w, s16 h, s16 z, u8 f) : PathSprite(w + 2, h, z, f) {
    kind = k;
    GetEntitySpawnData(g_pGameState, a, &points, &count);
    GetEntitySpawnData(g_pGameState, b, &p48, &p4C);
    step = h / (count - 1);
    quads0 = AllocateFromHeap(g_pBlbHeapBase, 0x34, count - 1, 0);
    quads1 = AllocateFromHeap(g_pBlbHeapBase, 0x34, count - 1, 0);
    p58 = 0;
}
