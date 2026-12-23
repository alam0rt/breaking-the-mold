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
struct Corner { s16 x, y; s32 X() { return x; } s32 Y() { return y; } };
extern "C" {
u16 GetTotalTileCount(LevelData *data);
u8 GetPaletteGroupCount(LevelData *data);
PaletteMotion *GetPaletteAnimData(LevelData *data);
void *GetPaletteDataPtr(LevelData *data, u8 i);
u8 *GetPaletteIndices(LevelData *data);
u8 *GetTileSizeFlags(LevelData *data);
void UploadTextureOrClut(AnimatedPalette *p, void *colours);
void CopyTextureData(AnimatedPalette *p, void *colours);
void SetTexturePageParams(AnimatedPalette *p, u8 speed, u8 from, u8 to, s32 fade);
void CopyTilePixelData(LevelData *data, s16 i, void *to, s32 size);
void CalculateVRAMCoordinates(void *heap, Corner *at, u8 deep);
void LoadImage(VramRect *r, void *p);

void LoadTileDataToVRAM(GameState *gs) {
    gs->tileCount = GetTotalTileCount(&gs->level) + 1;
    gs->tiles = (TileInfo *)AllocateFromHeap(g_pBlbHeapBase, 8, gs->tileCount, 0);
    gs->paletteCount = GetPaletteGroupCount(&gs->level);
    gs->palettes = (AnimatedPalette **)AllocateFromHeap(g_pBlbHeapBase, 4, gs->paletteCount, 0);
    PaletteMotion *motion = GetPaletteAnimData(&gs->level);
    for (s16 i = 0; i < gs->paletteCount; i++) {
        gs->palettes[i] = new AnimatedPalette(1);
        UploadTextureOrClut(gs->palettes[i], GetPaletteDataPtr(&gs->level, i));
        if (motion) {
            PaletteMotion *m = motion + i;
            if (m->flags & 1) {
                CopyTextureData(gs->palettes[i], GetPaletteDataPtr(&gs->level, i));
                SetTexturePageParams(gs->palettes[i], m->speed, m->from, m->to, m->flags & 2);
            }
        }
    }
    u8 *paletteOf = GetPaletteIndices(&gs->level);
    u8 *flags = GetTileSizeFlags(&gs->level);
    void *pixels = AllocateFromHeap(g_pBlbHeapBase, 1, 0x100, 0);
    for (s16 i = 1; i < gs->tileCount; i++) {
        if (flags[i - 1] & 4) continue;
        u8 two = flags[i - 1] & 2;
        u8 deep = two == 0;
        u16 clut = gs->palettes[paletteOf[i - 1]]->clut;
        s32 size = 16;
        if (deep == 0) size = 8;
        CopyTilePixelData(&gs->level, i, pixels, size);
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
