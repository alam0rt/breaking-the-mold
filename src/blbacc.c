#include "common.h"

/* Tentative defs unlock gp_rel via maspsx --use-comm-section. */

/* Overlay views onto the BLB header for the mode-4/5 and mode-2 sector
 * tables, which live in header pad regions not modelled as named members
 * in BlbHeader. Indexed by the mode's sequence target slot. */

INCLUDE_ASM("build/cxx", GetLevelCount); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetLevelAssetIndex); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetLevelIdByIndex); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", getLevelName); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetLevelFlagByIndex); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetCurrentLevelAssetIndex); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetCurrentLevelDisplayName); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetCurrentSequenceLevelName); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetLoadingScreenMinDisplayTime); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetLoadingScreenMaxDisplayTime); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetCurrentSectorOffset); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetCurrentSectorCount); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", LevelData_MovieCount); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", LevelData_MovieId); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetMovieShortNameByIndex); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetCurrentMovieReserved); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetMovieDataForLevel); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetCurrentMovieFilename); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetMovieFrameField00); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetMovieSectorCount); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetCurrentModeReservedData); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetCurrentLevelExtraFlag); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetCurrentTertiaryDataSize); /* src/cxx/blbacc_basics.cc */

typedef struct {
    u32 count;
    struct {
        u32 type;
        u32 size;
        u32 offset;
    } entries[1];
} AssetContainer;

INCLUDE_ASM("build/cxx", LoadAssetContainer); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetCurrentStageIndex); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetAsset101Entry); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetLevelDimensions); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetSpawnPosition); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetLevelFlags); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetTileHeaderWorldIndex); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetTileHeaderField1A); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetTileHeaderPtr); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetSecondaryColorPtr); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetPaletteGroupCount); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetPaletteDataPtr); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetPaletteAnimData); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetTotalTileCount); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetBaseTileCount); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetTileCountC); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", CopyTilePixelData); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetAnimatedTileData); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetPaletteIndices); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetTileSizeFlags); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetLayerCount); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetTilemapDataPtr); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetLayerEntry); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetLayerEntryField2C); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", HasTileAttributes); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetTileAttributeUnknown); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetTileAttributeDimensions); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetTileAttributeData); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetEntityCount); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetEntityDataPtr); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetAsset100Field1C); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetLevelDataContextField3C); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetAnimTilemapLayerCount); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetTilemapLayerWidth); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetTilemapLayerDataPtr); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", CopyTilemapLayerIndex); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetTileHeaderField16); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetVehicleDataPtr); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetTotalSpriteCount); /* src/cxx/blbacc_basics.cc */

/* Each TOC starts with a count followed by (id, size, offset) triples. */

INCLUDE_ASM("build/cxx", FindSpriteInTOC); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetAsset601Size); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetAsset601Ptr); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetAsset602Ptr); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetDemoDataPtr); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetAssetHeaderPtr); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", SetSpriteTables); /* src/cxx/blbacc_basics.cc */

/* The fallback bank stores IDs separately from its five-word records. */

INCLUDE_ASM("build/cxx", LookupSpriteById); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", ClearSpriteContextWrapper); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", InitSpriteContextWrapper); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", ClearSpriteContext); /* src/cxx/blbacc_basics.cc */

/* Frame fields used by the RLE decoder (0x24 bytes per frame). */

INCLUDE_ASM("build/cxx", InitSpriteContext); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", RenderSprite); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", GetFrameMetadata); /* src/cxx/blbacc_basics.cc */

INCLUDE_ASM("build/cxx", DecodeRLESpriteChecked); /* src/cxx/blbacc_basics.cc */
