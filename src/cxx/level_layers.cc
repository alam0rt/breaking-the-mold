/*
 * Setting up the layers of a level.
 *
 * @symbol __8BigLayerP5ColorsP8TileInfoPUsG4RectssUcUcUc InitLayerRenderContext_Standard
 * @symbol __8MidLayerP5ColorsP8TileInfoPUsG4RectsssUcUcUc InitLayerRenderContext_Medium
 * @symbol __10SmallLayerP5ColorsP8TileInfoPUsG4RectsssUcUcUc InitLayerRenderContext_Small
 */
#include "layers.hh"


/* The most 16-pixel tiles that can be on screen at once. */
#define ON_SCREEN (((SCREEN->h >> 4) + 1) * 21)

extern "C" void InitLayersAndTileState(GameState *gs) {
    u8 rowsOnScreen = SCREEN->h >> 4;
    Point size = gs->level.MapSize();
    gs->levelRight = size.x << 4;
    gs->levelBottom = size.y << 4;
    gs->zoneCount = gs->level.ZoneCount();
    gs->zones = gs->level.Zones();
    for (u16 i = 0; i < gs->level.LayerCount(); i++) {
        LayerDef *def = gs->level.Layer(i);
        if (i == 0) {
            gs->tint[0] = def->tint.r;
            gs->tint[1] = def->tint.g;
            gs->tint[2] = def->tint.b;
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
            SmallLayer *l = new SmallLayer(&def->tint, def->z, gs->tiles, gs->level.Tilemap(i), area, w, h, def->tiles, wrapX, wrapY, def->kind);
            gs->AddLayer(l);
            layer = l;
        } else if (middling) {
            MidLayer *l = new MidLayer(&def->tint, def->z, gs->tiles, gs->level.Tilemap(i), area, w, h, def->tiles, wrapX, wrapY, def->kind);
            gs->AddLayer(l);
            layer = l;
        } else {
            BigLayer *l = new BigLayer(&def->tint, def->z, gs->tiles, gs->level.Tilemap(i), area, w, h, wrapX, wrapY, def->kind);
            gs->AddLayer(l);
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
