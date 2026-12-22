/*
 * Loading a level's tiles and palettes into VRAM.
 *
 * @symbol __15AnimatedPaletteUc InitMenuSpriteRenderContext
 */
#include "game.hh"
struct PaletteMotion { u8 flags, from, to, speed; };
struct AnimatedPalette : EntityBase {
    u8 p1C[0x10]; u16 clut, p2E; u8 p30[0xC]; /* 2C */
    AnimatedPalette(u8 on);
};
struct TileInfo { u16 tpage, clut; u8 u, v, semi, p07; };
struct Corner { s16 x, y; s32 X() { return x; } s32 Y() { return y; } };
struct TileState { u8 p00[0x84], level[0x80]; u16 tileCount; TileInfo *tiles; u32 frame; AnimatedPalette **palettes; u8 paletteCount; }; /* 104 .. 114 */
extern "C" {
u16 GetTotalTileCount(u8 *data);
u8 GetPaletteGroupCount(u8 *data);
PaletteMotion *GetPaletteAnimData(u8 *data);
void *GetPaletteDataPtr(u8 *data, u8 i);
u8 *GetPaletteIndices(u8 *data);
u8 *GetTileSizeFlags(u8 *data);
void UploadTextureOrClut(AnimatedPalette *p, void *colours);
void CopyTextureData(AnimatedPalette *p, void *colours);
void SetTexturePageParams(AnimatedPalette *p, u8 speed, u8 from, u8 to, s32 fade);
void CopyTilePixelData(u8 *data, s16 i, void *to, s32 size);
void CalculateVRAMCoordinates(void *heap, Corner *at, u8 deep);
void LoadImage(VramRect *r, void *p);
void DrawSync(s32 mode);

void LoadTileDataToVRAM(TileState *gs) {
    gs->tileCount = GetTotalTileCount(gs->level) + 1;
    gs->tiles = (TileInfo *)AllocateFromHeap(g_pBlbHeapBase, 8, gs->tileCount, 0);
    gs->paletteCount = GetPaletteGroupCount(gs->level);
    gs->palettes = (AnimatedPalette **)AllocateFromHeap(g_pBlbHeapBase, 4, gs->paletteCount, 0);
    PaletteMotion *motion = GetPaletteAnimData(gs->level);
    for (s16 i = 0; i < gs->paletteCount; i++) {
        gs->palettes[i] = new AnimatedPalette(1);
        UploadTextureOrClut(gs->palettes[i], GetPaletteDataPtr(gs->level, i));
        if (motion) {
            PaletteMotion *m = motion + i;
            if (m->flags & 1) {
                CopyTextureData(gs->palettes[i], GetPaletteDataPtr(gs->level, i));
                SetTexturePageParams(gs->palettes[i], m->speed, m->from, m->to, m->flags & 2);
            }
        }
    }
    u8 *paletteOf = GetPaletteIndices(gs->level);
    u8 *flags = GetTileSizeFlags(gs->level);
    void *pixels = AllocateFromHeap(g_pBlbHeapBase, 1, 0x100, 0);
    for (s16 i = 1; i < gs->tileCount; i++) {
        if (flags[i - 1] & 4) continue;
        u8 two = flags[i - 1] & 2;
        u8 deep = two == 0;
        u16 clut = gs->palettes[paletteOf[i - 1]]->clut;
        s32 size = 16;
        if (deep == 0) size = 8;
        CopyTilePixelData(gs->level, i, pixels, size);
        Corner at;
        CalculateVRAMCoordinates(g_pBlbHeapBase, &at, deep);
        VramRect r;
        r.x = at.x;
        r.y = at.y;
        r.w = deep == 1 ? 8 : 4;
        r.h = 16;
        LoadImage(&r, pixels);
        DrawSync(0);
        gs->tiles[i].tpage = GetTPage(deep, 0, at.X() & ~0x3F, at.Y() & ~0xFF);
        gs->tiles[i].clut = clut;
        if (deep == 0) gs->tiles[i].u = (at.x & 0x3F) << 2;
        else if (deep == 1) gs->tiles[i].u = (at.x & 0x3F) << 1;
        gs->tiles[i].v = at.y;
        gs->tiles[i].semi = flags[i - 1] & 1;
    }
    FreeFromHeap(g_pBlbHeapBase, pixels, 0, 0);
}
}
