/*
 * Sprites drawn as a strip of quads that follows a path.
 *
 * @symbol __13SpriteContextsssUc PrepareSpriteVRAMSlotForContext
 * @symbol _vt.4Rope           D_80010B00
 * @symbol __4RopeUciisssUc  InitPathFollowEntity
 * @symbol _vt.6Ribbon         D_80010AE8
 * @symbol __6RibbonUciisssUc InitPathFollowEntityAlt
 * @symbol __8Drawables    InitBasicEntityWithVtable
 * @symbol _vt.8RopeBack      D_80010AD8
 */
#include "game.hh"
#include "effects.hh"

Rope::Rope(u8 far, s32 frontPath, s32 backPath, s16 depthKey, s16 w, s16 h, u8 bits) : SpriteContext(depthKey + 1, w, h, bits) {
    backFar = far;
    GetEntitySpawnData(g_pGameState, frontPath, &front, &count);
    GetEntitySpawnData(g_pGameState, backPath, &back, &backCount);
    step = w / (count - 1);
    quads[0] = (PolyGT4 *)AllocateFromHeap(g_pBlbHeapBase, sizeof(PolyGT4), count - 1, 0);
    quads[1] = (PolyGT4 *)AllocateFromHeap(g_pBlbHeapBase, sizeof(PolyGT4), count - 1, 0);
    lengths = (u16 *)AllocateFromHeap(g_pBlbHeapBase, sizeof(u16), count - 1, 0);
    measure = 1;
    lit = 0;
}
Ribbon::Ribbon(u8 far, s32 frontPath, s32 backPath, s16 depthKey, s16 w, s16 h, u8 bits) : SpriteContext(depthKey + 2, w, h, bits) {
    backFar = far;
    GetEntitySpawnData(g_pGameState, frontPath, &front, &count);
    GetEntitySpawnData(g_pGameState, backPath, &back, &backCount);
    step = w / (count - 1);
    quads[0] = (PolyGT4 *)AllocateFromHeap(g_pBlbHeapBase, sizeof(PolyGT4), count - 1, 0);
    quads[1] = (PolyGT4 *)AllocateFromHeap(g_pBlbHeapBase, sizeof(PolyGT4), count - 1, 0);
    lit = 0;
}
inline RopeBack::RopeBack(s16 z) : PlainObject(z) { }

struct SpriteLookup { u32 *header; u8 p04[8]; Point size; u8 p10[8]; Point Size() { return size; } };
extern "C" { extern u32 D_8009B144[]; void InitSpriteContextWrapper(SpriteLookup *s, u32 id); }
/* Sprites 0x180104 and 0x1498810C hang as ropes, the rest are ribbons. */
void PathEntity::MakeStrip() {
    SpriteLookup s;
    InitSpriteContextWrapper(&s, D_8009B144[def->look]);
    s16 w = (u16)(s.Size().x + 3) & 0xFFFC;
    u32 *header = s.header;
    if (*s.header == 0x180104 || *s.header == 0x1498810C) {
        Rope *r = new Rope(def->backZ < def->z, def->path, def->backPath, def->z, w, s.Size().y, 1);
        ctx = r;
        r->lit = *header == 0x1498810C;
        back = new RopeBack(def->z - 1);
        AddToXPositionList(g_pGameState, back);
        isRope = 1;
    } else {
        Ribbon *r = new Ribbon(def->backZ < def->z, def->path, def->backPath, def->z, w, s.Size().y, 1);
        ctx = r;
        r->lit = *header == 0x8148080;
        isRope = 0;
        back = 0;
    }
    pixelBytes = w * s.Size().y;
    pixels = AllocateFromHeap(g_pBlbHeapBase, 1, pixelBytes, 0);
}
