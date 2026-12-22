/*
 * Setting up the layers of a level.
 *
 * @symbol __8BigLayerPvsT1T1G4RectssbT8Uc InitLayerRenderContext_Standard
 * @symbol __8MidLayerPvsT1T1G4RectsssbT9Uc InitLayerRenderContext_Medium
 * @symbol __10SmallLayerPvsT1T1G4RectsssbT9Uc InitLayerRenderContext_Small
 */
#include "game.hh"

#define LAYER_FIELDS \
    s32 scrollX, scrollY;                   /* 20: share of the camera's movement */ \
    s32 driftX, driftY;                     /* 28: in eighths of a pixel */ \
    s16 speedX, speedY, w, h;               /* 30, 34: size in tiles */ \
    u8 wrapX, wrapY, fromRight, fromBottom; /* 38, 3A */

struct Layer : EntityBase { void *grid; LAYER_FIELDS };
struct BigLayer : Layer { BigLayer(void *map, s16 z, void *tiles, void *pal, Rect r, s16 w, s16 h, bool wx, bool wy, u8 f); };
struct MidLayer : Layer { MidLayer(void *map, s16 z, void *tiles, void *pal, Rect r, s16 w, s16 h, s16 n, bool wx, bool wy, u8 f); };
struct SmallLayer : Layer { SmallLayer(void *map, s16 z, void *tiles, void *pal, Rect r, s16 w, s16 h, s16 n, bool wx, bool wy, u8 f); };

/* One layer in the level file. */
struct LayerDef {
    Rect area; s16 w, h, z; u16 tiles;      /* 00, 08 */
    s32 scrollX, scrollY; s16 speedX, speedY; u8 fromRight, fromBottom; /* 10, 18, 1C */
    u8 limitTop, limitBottom, limitLeft, limitRight, repeatX, stretchX; u16 repeatY, kind, skip, p2A; /* 1E, 24 */
    u8 tint[4];                             /* 2C: then the palette */
};
struct ScreenSize { s16 w, h; };
#define SCREEN ((ScreenSize *)g_pBlbHeapBase)
/* The most 16-pixel tiles that can be on screen at once. */
#define ON_SCREEN (((SCREEN->h >> 4) + 1) * 21)

extern "C" {
void GetLevelDimensions(Point *size, u8 *level);
u16 GetAsset100Field1C(u8 *level);
void *GetLevelDataContextField3C(u8 *level);
u16 GetLayerCount(u8 *level);
LayerDef *GetLayerEntry(u8 *level, u16 i);
void *GetTilemapDataPtr(u8 *level, u16 i);
void AddLayerToRenderList_Small(GameState *gs, SmallLayer *l);
void AddLayerToRenderList_Medium(GameState *gs, MidLayer *l);
void AddLayerToRenderList_Standard(GameState *gs, BigLayer *l);
}

extern "C" void InitLayersAndTileState(GameState *gs) {
    u8 rowsOnScreen = SCREEN->h >> 4;
    Point size;
    GetLevelDimensions(&size, gs->level);
    gs->levelRight = size.x << 4;
    gs->levelBottom = size.y << 4;
    gs->f78 = GetAsset100Field1C(gs->level);
    gs->f74 = GetLevelDataContextField3C(gs->level);
    for (u16 i = 0; i < GetLayerCount(gs->level); i++) {
        LayerDef *def = GetLayerEntry(gs->level, i);
        if (i == 0) {
            gs->tint[0] = def->tint[0];
            gs->tint[1] = def->tint[1];
            gs->tint[2] = def->tint[2];
        }
        if (def->skip || def->kind == 3) continue;
        if (def->limitTop) gs->limitTop = 1;
        if (def->limitRight) gs->limitRight = 1;
        if (def->limitLeft) gs->limitLeft = 1;
        if (def->limitBottom) gs->limitBottom = 1;
        Rect area;
        area.l = def->area.l;
        area.t = def->area.t;
        area.r = def->area.r;
        area.b = def->area.b;
        s16 w = def->w;
        s16 h = def->h;
        u8 small = 0;
        s8 wrapX = def->repeatY != 0;
        s8 wrapY = def->repeatX || def->stretchX;
        if ((wrapX && !wrapY) || (!wrapX && wrapY)) {
            if (def->tiles <= ON_SCREEN) small = 1;
        }
        if (w >= 0x40 || h >= 0x40 || (wrapX && w < 21) || (wrapY && h <= rowsOnScreen)) small = 0;
        u8 middling = 0;
        if (!small && w <= 0x80 && h <= 0x80) middling = def->tiles <= ON_SCREEN;
        if (((wrapX && w != 0x40) || (wrapY && h != 0x40)) && w != 0x80) middling = 0;
        Layer *layer;
        if (small) {
            SmallLayer *l = new SmallLayer(def->tint, def->z, gs->tiles, GetTilemapDataPtr(gs->level, i), area, w, h, def->tiles, wrapX, wrapY, def->kind);
            AddLayerToRenderList_Small(gs, l);
            layer = l;
        } else if (middling) {
            MidLayer *l = new MidLayer(def->tint, def->z, gs->tiles, GetTilemapDataPtr(gs->level, i), area, w, h, def->tiles, wrapX, wrapY, def->kind);
            AddLayerToRenderList_Medium(gs, l);
            layer = l;
        } else {
            BigLayer *l = new BigLayer(def->tint, def->z, gs->tiles, GetTilemapDataPtr(gs->level, i), area, w, h, wrapX, wrapY, def->kind);
            AddLayerToRenderList_Standard(gs, l);
            layer = l;
        }
        layer->scrollX = def->scrollX;
        layer->scrollY = def->scrollY;
        layer->speedX = def->speedX;
        layer->speedY = def->speedY;
        layer->fromRight = def->fromRight;
        layer->fromBottom = def->fromBottom;
    }
}
