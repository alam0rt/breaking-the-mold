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
}
LevelData::LevelData() { }
LevelData::LevelData(Header *h, void *fn) {
    header = h;
    read = (ReadFn)fn;
    step = 0xFF;
    Clear();
}
LevelData::~LevelData() { }
void LevelData::Init(Header *h, ReadFn fn) {
    header = h;
    read = fn;
    step = 0xFF;
    Clear();
}
void LevelData::Clear() {
    ClearLevel();
    ClearStage();
}
void LevelData::ClearLevel() {
    primary = 0;
    secondary = 0;
    sprites = 0;
    sounds = 0;
    soundsSize = 0;
    palette = 0;
}
void LevelData::ClearStage() {
    stage = 0;
    tileHeader = 0;
    texturePages = 0;
    palettes = 0;
    paletteAnims = 0;
    tilemaps = 0;
    layers = 0;
    tileKinds = 0;
    tilePixels = 0;
    tilePalettes = 0;
    tileFlags = 0;
    movingTiles = 0;
    objects = 0;
    zones = 0;
    paths = 0;
    switchMaps = 0;
    stageSprites = 0;
    stageSpritesSize = 0;
    stageSounds = 0;
    stageSoundsSize = 0;
    stagePalette = 0;
    demo = 0;
    demoSize = 0;
}
/* Moves to the next step and says what it is. The last credits stay on. */
u8 LevelData::Advance() {
    if (header->stepKind[step] == STEP_CREDITS) {
        if (strcmp(header->credits[header->stepArg[step]].name, lastCredits) == 0) return STEP_END;
    }
    step++;
    u8 kind;
    if (step < header->stepCount) kind = header->stepKind[step];
    else kind = STEP_END;
    return kind;
}
/* The step before the skip-th one of a kind. */
void LevelData::SeekKind(u8 kind, u8 skip) {
    for (u8 i = 1; i < header->stepCount; i++) {
        if (header->stepKind[i] == kind) {
            if (!skip) {
                step = i - 1;
                return;
            }
            skip--;
        }
    }
}
/* The step before a level, or before the movie that introduces it. */
void LevelData::SeekLevel(u8 level, u8 oneBack, u8 withMovie) {
    for (s16 i = 0; i < header->stepCount; i++) {
        if (header->stepKind[i] == STEP_LEVEL && header->levels[header->stepArg[i]].index == level) {
            step = i - 1;
            if (withMovie) {
                for (i--; i >= 0; i--) {
                    if (header->stepKind[i] == STEP_MOVIE) {
                        step = i - 1;
                        return;
                    }
                    if (header->stepKind[i] == STEP_LEVEL) break;
                }
            }
            if (oneBack) step--;
            return;
        }
    }
}
/* The step before a movie. */
void LevelData::SeekMovie(const char *id) {
    for (u8 i = 0; i < header->stepCount; i++) {
        if (header->stepKind[i] == STEP_MOVIE && strcmp(header->movies[header->stepArg[i]].id, id) == 0) {
            step = i - 1;
            return;
        }
    }
}
void LevelData::SeekLast() { step = header->stepCount - 2; }
u8 LevelData::NextKind() {
    if (step >= header->stepCount - 1) return STEP_END;
    return header->stepKind[step + 1];
}
u32 LevelData::LevelSize() {
    if (header->stepKind[step] < STEP_LEVEL) return 0;
    if (header->stepKind[step] != STEP_LEVEL) return 500 * 1024;
    return header->levels[header->stepArg[step]].bufferSize;
}
u8 LevelData::LoadByIndex(void *to, u8 level) {
    for (u8 i = 0; i < header->stepCount; i++) {
        if (header->stepKind[i] >= STEP_LEVEL && header->stepArg[i] == level) {
            step = i;
            break;
        }
    }
    return LoadLevel(to);
}
u8 LevelData::LoadByNumber(void *to, u8 level) {
    for (u8 i = 0; i < header->stepCount; i++) {
        if (header->stepKind[i] >= STEP_LEVEL && header->levels[header->stepArg[i]].index == level) {
            step = i;
            break;
        }
    }
    return LoadLevel(to);
}
