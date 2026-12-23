/*
 * The password carved into the end of a world: five symbols and the piece of
 * screen they are cut out of.
 *
 * @symbol __15MultiPartEntityP8SpawnDef InitPasswordEntity
 * @symbol _vt.15MultiPartEntity D_80010B48
 * @symbol __7SignTopUiUissUc InitPasswordSymbolEntity
 * @symbol __5Layers InitBasicEntityWithVtable
 * @symbol _vt.10ScreenHole D_80010B68
 * @symbol __6EntityUisssUc InitEntitySprite
 */
#include "game.hh"
#include "asset_names.hh"
extern "C" {
extern u32 D_8009B3A0[], D_8009B3B4[];
u8 AllocateVRAMSlot(void *heap, VramRect *r, u8 depth, s16 w, s16 h);
void AddToXPositionList(GameState *gs, void *d);
}
struct SignTop : Entity { u8 p100[0xC]; SignTop(u32 near, u32 far, s16 px, s16 py, u8 first); };
struct Layer { s16 drawX, drawY, width, height, z; u8 visible, p0B; Layer(s16 depthKey); HEAP_DELETE virtual void Draw(); };
struct ScreenHole : Layer {
    u8 allocated, p11; u16 tpage; u8 u, v;  /* 10, 12, 14 */
    VramRect vram; u8 p1E[0xB2];            /* 16 */
    s32 VramX() { return vram.x; }
    s32 VramY() { return vram.y; }
    ScreenHole() : Layer(0x7CF) {
        allocated = AllocateVRAMSlot(g_pBlbHeapBase, &vram, 2, 8, 16);
        if (allocated) {
            tpage = GetTPage(2, 0, VramX() & ~0x3F, VramY() & ~0xFF);
            u = vram.x & 0x3F;
            v = vram.y;
        }
    }
    void Draw();
};
struct MultiPartEntity : Entity {
    SpawnDef *spawn; Entity *parts[5]; ScreenHole *extra; u8 near, hidden; /* 100, 104, 118, 11C */
    void Tick() asm("MultiPartEntityTick");
    MultiPartEntity(SpawnDef *s);
    ~MultiPartEntity();
};
MultiPartEntity::MultiPartEntity(SpawnDef *s) : Entity(SPR_FLARE_DISC_6, 0x2BC, s->x, s->y - 1, 0) {
    ctx->SetColour(0x40, 0x40, 0x40);
    allocSize = 0x834;
    spawn = s;
    SetTick((TickFn)&MultiPartEntity::Tick);
    ctx->SetBlend(1);
    near = 0;
    for (u8 i = 0; i < 5; i++) {
        parts[i] = new SignTop(D_8009B3B4[i], D_8009B3A0[i], x, y, i == 0);
        AddEntityToSortedRenderList(g_pGameState, parts[i]);
    }
    extra = new ScreenHole;
    AddToXPositionList(g_pGameState, extra);
    hidden = 0;
}
