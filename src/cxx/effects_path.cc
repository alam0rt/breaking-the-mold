/*
 * Sprites drawn as a strip of quads that follows a path.
 *
 * @symbol __10PathSpritesssUc PrepareSpriteVRAMSlotForContext
 * @symbol _vt.4Rope           D_80010B00
 * @symbol __4RopeUciisssUc  InitPathFollowEntity
 * @symbol _vt.6Ribbon         D_80010AE8
 * @symbol __6RibbonUciisssUc InitPathFollowEntityAlt
 * @symbol __8Drawables    InitBasicEntityWithVtable
 * @symbol _vt.8RopeBack      D_80010AD8
 */
#include "game.hh"

extern "C" void GetEntitySpawnData(GameState *gs, u16 id, void *data, void *count);
struct PathSprite : Drawable { u8 p10[0x2C]; PathSprite(s16 w, s16 h, s16 z, u8 f); virtual ~PathSprite(); };
struct Rope : PathSprite {
    void *quads0, *quads1; s32 p44; void *lens; s32 p4C, p50; void *points; s16 count; u8 step, kind, p5C, p5D;
    HEAP_DELETE
    Rope(u8 k, s32 a, s32 b, s16 w, s16 h, s16 z, u8 f);
};
Rope::Rope(u8 k, s32 a, s32 b, s16 w, s16 h, s16 z, u8 f) : PathSprite(w + 1, h, z, f) {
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
    HEAP_DELETE
    Ribbon(u8 k, s32 a, s32 b, s16 w, s16 h, s16 z, u8 f);
};
Ribbon::Ribbon(u8 k, s32 a, s32 b, s16 w, s16 h, s16 z, u8 f) : PathSprite(w + 2, h, z, f) {
    kind = k;
    GetEntitySpawnData(g_pGameState, a, &points, &count);
    GetEntitySpawnData(g_pGameState, b, &p48, &p4C);
    step = h / (count - 1);
    quads0 = AllocateFromHeap(g_pBlbHeapBase, 0x34, count - 1, 0);
    quads1 = AllocateFromHeap(g_pBlbHeapBase, 0x34, count - 1, 0);
    p58 = 0;
}

struct SpriteLookup { u32 *header; u8 p04[8]; Point size; u8 p10[8]; Point Size() { return size; } };
extern "C" { extern u32 D_8009B144[]; void InitSpriteContextWrapper(SpriteLookup *s, u32 id); s32 AddToXPositionList(GameState *gs, void *d); }
struct PathDef { s32 look; s32 path; u8 p08[0x14]; u16 z; u8 p1E[2]; s32 table; u8 p24[0x14]; u32 behind; };
struct PlainObject : Drawable { PlainObject(s16 z) asm("InitBasicEntityWithVtable"); };
struct RopeBack : PlainObject { HEAP_DELETE RopeBack(s16 z) : PlainObject(z) { } virtual void Draw(); };
struct PathEntity : Entity {
    PathDef *def;                           /* 100 */
    RopeBack *back;                       /* 104 */
    u8 hasBack;                            /* 108 */
    PathSprite *&strip() { return *(PathSprite **)&ctx; } /* in place of the usual sprite */
};
/* Sprites 0x180104 and 0x1498810C hang as ropes, the rest are ribbons. */
extern "C" void SetupAlternateEntitySpriteContext(PathEntity *e) {
    SpriteLookup s;
    InitSpriteContextWrapper(&s, D_8009B144[e->def->look]);
    s16 w = (u16)(s.Size().x + 3) & 0xFFFC;
    u32 *header = s.header;
    if (*s.header == 0x180104 || *s.header == 0x1498810C) {
        Rope *r = new Rope(e->def->behind < e->def->z, e->def->path, e->def->table, e->def->z, w, s.Size().y, 1);
        e->strip() = r;
        r->p5D = *header == 0x1498810C;
        e->back = new RopeBack(e->def->z - 1);
        AddToXPositionList(g_pGameState, e->back);
        e->hasBack = 1;
    } else {
        Ribbon *r = new Ribbon(e->def->behind < e->def->z, e->def->path, e->def->table, e->def->z, w, s.Size().y, 1);
        e->strip() = r;
        r->p58 = *header == 0x8148080;
        e->hasBack = 0;
        e->back = 0;
    }
    e->pixelBytes = w * s.Size().y;
    e->pixels = AllocateFromHeap(g_pBlbHeapBase, 1, e->pixelBytes, 0);
}
