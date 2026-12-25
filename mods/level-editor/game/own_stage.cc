/* Maps that are not on the disc, see include/own_stage.h. */
#include "game.hh"
#include "own_stage.h"

enum { MOST = 4 };
static const OwnStage *stages[MOST];
static s32 count;
static const OwnStage *here;

extern "C" void own_remember(const OwnStage *s) { if (count < MOST) stages[count++] = s; }
extern "C" int own_stage_here() { return here ? here->number : 0; }
static const OwnStage *Playing(LevelData *level) { return here && level->Level() == here->number ? here : 0; }

extern "C" void own_seek(u8 *level, u8 *oneBack, u8 *withMovie) {
    here = 0;
    for (s32 i = 0; i < count; i++) {
        if (stages[i]->number != *level) continue;
        if (stages[i]->data()) here = stages[i];
        *level = stages[i]->host;           /* without its film and loading picture */
        *oneBack = *withMovie = 0;
        return;
    }
}
extern "C" int own_level(int level) { return here && level == here->host ? here->number : level; }
extern "C" char *own_id(int level, char *id) { return here && level == here->host ? (char *)here->id : id; }
extern "C" void own_song(u8 *level, int *stage) {
    for (s32 i = 0; i < count; i++) if (stages[i]->number == *level) {
        *level = stages[i]->songLevel;
        *stage = stages[i]->songStage;
        return;
    }
}

extern "C" void own_loaded(void *data) {
    LevelData *level = (LevelData *)data;
    const OwnStage *s = Playing(level);
    const OwnData *a = s ? s->data() : 0;
    if (!a || !level->stage) return;
    level->tileHeader = (TileHeader *)a->header;
    level->tilemaps = (Contents *)a->tilemaps;
    level->layers = (LayerDef *)a->layers;
    level->tileKinds = (TileAttributes *)a->kinds;
    level->objects = (SpawnDef *)a->objects;
    level->zones = (Zone *)a->zones;
    level->tilePixels = (u8 *)a->pixels;
    level->tilePalettes = (u8 *)a->tilePalettes;
    level->tileFlags = (u8 *)a->tileFlags;
    level->palettes = (Contents *)a->palettes;
    level->paletteAnims = (PaletteMotion *)a->paletteMotion;
    level->stageSprites = (u8 *)a->sprites;
    level->movingTiles = 0;
    level->paths = 0;
    level->switchMaps = 0;
}
extern "C" void own_begun() {
    const OwnStage *s = Playing(&g_pGameState->level);
    if (s && s->begun) s->begun();
}
