/*
 * Walking the playing order in GAME.BLB.
 *
 * @symbol __9LevelData                PassThroughFunction
 * @symbol __9LevelDataP6HeaderPv InitEndingSequence
 * @symbol _._9LevelData               ConditionalDelete
 * @symbol __builtin_delete         builtin_delete
 */
#include "level_data.hh"

extern "C" {
s32 strcmp(const char *a, const char *b);
extern char lastCredits[] asm("D_800A6058");
void ResetGameStateInputAndContext(LevelData *r);
void ClearContextOffsets68to7C(LevelData *r);
void ClearLevelDataContext(LevelData *r);
u8 LevelDataParser(LevelData *r, u32 stage);
}
LevelData::LevelData() { }
LevelData::LevelData(Header *h, void *fn) {
    header = h;
    read = (ReadFn)fn;
    step = 0xFF;
    ResetGameStateInputAndContext(this);
}
LevelData::~LevelData() { }
extern "C" {
void InitLevelDataContext(LevelData *r, Header *h, ReadFn fn) {
    r->header = h;
    r->read = fn;
    r->step = 0xFF;
    ResetGameStateInputAndContext(r);
}
void ResetGameStateInputAndContext(LevelData *r) {
    ClearContextOffsets68to7C(r);
    ClearLevelDataContext(r);
}
void ClearContextOffsets68to7C(LevelData *r) {
    r->primary = 0;
    r->secondary = 0;
    r->sprites = 0;
    r->sounds = 0;
    r->soundsSize = 0;
    r->palette = 0;
}
void ClearLevelDataContext(LevelData *r) {
    r->stage = 0;
    r->tileHeader = 0;
    r->vramSlots = 0;
    r->palettes = 0;
    r->paletteAnims = 0;
    r->tilemaps = 0;
    r->layers = 0;
    r->tileAttributes = 0;
    r->tilePixels = 0;
    r->tilePalettes = 0;
    r->tileFlags = 0;
    r->animatedTiles = 0;
    r->spawns = 0;
    r->zones = 0;
    r->vehicle = 0;
    r->animOffsets = 0;
    r->stageSprites = 0;
    r->stageSpritesSize = 0;
    r->stageSounds = 0;
    r->stageSoundsSize = 0;
    r->stagePalette = 0;
    r->demo = 0;
    r->demoSize = 0;
}
/* Moves to the next step and says what it is. The last credits stay on. */
u8 AdvancePlaybackSequence(LevelData *r) {
    if (r->header->stepKind[r->step] == STEP_CREDITS) {
        if (strcmp(r->header->credits[r->header->stepArg[r->step]].name, lastCredits) == 0) return STEP_END;
    }
    r->step++;
    u8 kind;
    if (r->step < r->header->stepCount) kind = r->header->stepKind[r->step];
    else kind = STEP_END;
    return kind;
}
/* The step before the skip-th one of a kind. */
void SetSequenceIndexByMode(LevelData *r, u8 kind, u8 skip) {
    for (u8 i = 1; i < r->header->stepCount; i++) {
        if (r->header->stepKind[i] == kind) {
            if (!skip) {
                r->step = i - 1;
                return;
            }
            skip--;
        }
    }
}
/* The step before a level, or before the movie that introduces it. */
void SeekToLevelInSequence(LevelData *r, u8 level, u8 oneBack, u8 withMovie) {
    for (s16 i = 0; i < r->header->stepCount; i++) {
        if (r->header->stepKind[i] == STEP_LEVEL && r->header->levels[r->header->stepArg[i]].index == level) {
            r->step = i - 1;
            if (withMovie) {
                for (i--; i >= 0; i--) {
                    if (r->header->stepKind[i] == STEP_MOVIE) {
                        r->step = i - 1;
                        return;
                    }
                    if (r->header->stepKind[i] == STEP_LEVEL) break;
                }
            }
            if (oneBack) r->step--;
            return;
        }
    }
}
/* The step before a movie. */
void FindSaveSlotByName(LevelData *r, const char *id) {
    for (u8 i = 0; i < r->header->stepCount; i++) {
        if (r->header->stepKind[i] == STEP_MOVIE && strcmp(r->header->movies[r->header->stepArg[i]].id, id) == 0) {
            r->step = i - 1;
            return;
        }
    }
}
void AdvanceLevelSequence(LevelData *r) { r->step = r->header->stepCount - 2; }
u8 PeekNextPlaybackMode(LevelData *r) {
    if (r->step >= r->header->stepCount - 1) return STEP_END;
    return r->header->stepKind[r->step + 1];
}
u32 GetPrimaryBufferSize(LevelData *r) {
    if (r->header->stepKind[r->step] < STEP_LEVEL) return 0;
    if (r->header->stepKind[r->step] != STEP_LEVEL) return 500 * 1024;
    return r->header->levels[r->header->stepArg[r->step]].bufferSize;
}
u8 LoadLevelByWorldIndex(LevelData *r, u32 stage, u8 level) {
    for (u8 i = 0; i < r->header->stepCount; i++) {
        if (r->header->stepKind[i] >= STEP_LEVEL && r->header->stepArg[i] == level) {
            r->step = i;
            break;
        }
    }
    return LevelDataParser(r, stage);
}
u8 LoadLevelByWorldId(LevelData *r, u32 stage, u8 level) {
    for (u8 i = 0; i < r->header->stepCount; i++) {
        if (r->header->stepKind[i] >= STEP_LEVEL && r->header->levels[r->header->stepArg[i]].index == level) {
            r->step = i;
            break;
        }
    }
    return LevelDataParser(r, stage);
}
}
