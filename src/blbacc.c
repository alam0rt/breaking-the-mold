#include "common.h"
#include "Game/level_data_context.h"
#include "Game/blb.h"
#include "Game/blbacc_records.h"
#include "functions.h"
#include "globals.h"
#ifdef TARGET_PC
#include <stdio.h>
#include <stdlib.h>
#endif

void ClearSpriteContext(SpriteContext *ctx);
s32 InitSpriteContext(SpriteContext *ctx, u32 spriteId);
extern void *memcpy(void *dst, const void *src, u32 size);
extern u8 DecodeRLESpriteCore(void *unused, void *state, u16 maxRows);

/* Tentative defs unlock gp_rel via maspsx --use-comm-section. */
u8 *SPRITE_TOC_TABLE asm("D_800A6060");
u8 *SPRITE_DATA_TABLE asm("D_800A6064");

/* Overlay views onto the BLB header for the mode-4/5 and mode-2 sector
 * tables, which live in header pad regions not modelled as named members
 * in BlbHeader. Indexed by the mode's sequence target slot. */
typedef struct {
    u8 _pad000[0xCC0];
    /* 0xCC0 */ BlbSectorEntry entries[1];
} SectorView45;

typedef struct {
    /* 0x00 */ u16 sector_offset;
    /* 0x02 */ u16 sector_count;
    /* 0x04 */ u8  _pad04[8];
} Mode2SectorEntry;

typedef struct {
    u8 _pad000[0xF18];
    /* 0xF18 */ Mode2SectorEntry entries[1];
} Mode2View;

u8 GetLevelCount(LevelDataContext *ctx) {
    return ((BlbHeader *)ctx->blb_header)->level_count;
}

u8 GetLevelAssetIndex(LevelDataContext *ctx, u8 index) {
    return ((BlbHeader *)ctx->blb_header)->levels[index].level_index;
}

u8 *GetLevelIdByIndex(LevelDataContext *ctx, u8 index) {
    return (u8 *)((BlbHeader *)ctx->blb_header)->levels[index].level_id;
}

char *getLevelName(LevelDataContext *ctx, u8 index) {
    return ((BlbHeader *)ctx->blb_header)->levels[index].name;
}

u8 GetLevelFlagByIndex(LevelDataContext *ctx, u8 index) {
    return ((BlbHeader *)ctx->blb_header)->levels[index].password_selectable;
}

u8 GetCurrentLevelAssetIndex(LevelDataContext *ctx) {
    BlbHeader *header = (BlbHeader *)ctx->blb_header;
    u8 idx = ctx->current_sequence_index;
    if (header->sequence_modes[idx] == 3) {
        u8 slot = header->sequence_targets[idx];
        return header->levels[slot].level_index;
    }
    return 0;
}

char *GetCurrentLevelDisplayName(LevelDataContext *ctx) {
    BlbHeader *header = (BlbHeader *)ctx->blb_header;
    u8 idx = ctx->current_sequence_index;
    if (header->sequence_modes[idx] != 3) {
        return NULL;
    }
    {
        u8 slot = header->sequence_targets[idx];
        return header->levels[slot].level_id;
    }
}

char *GetCurrentSequenceLevelName(LevelDataContext *ctx) {
    BlbHeader *header = (BlbHeader *)ctx->blb_header;
    u8 idx = ctx->current_sequence_index;
    u8 kind = header->sequence_modes[idx];
    u8 slot;
    if (kind < 3) {
        return NULL;
    }
    if (kind == 3) {
        slot = header->sequence_targets[idx];
    } else if (kind == 6) {
        /* Off-by-one alias into the sequence tables: mode-6 entries read
         * one byte earlier than mode-3, landing on the trailing byte of
         * sequence_modes (idx == 0) or on sequence_targets[idx - 1]
         * (idx > 0). Expressed as a u8 array view over the whole header
         * so the read crosses the field boundary cleanly. */
        slot = ((u8 *)header)[0xF91 + idx];
    } else {
        return NULL;
    }
    return header->levels[slot].name;
}

u8 GetLoadingScreenMinDisplayTime(LevelDataContext *ctx) {
    BlbHeader *header = (BlbHeader *)ctx->blb_header;
    u8 idx = ctx->current_sequence_index;
    u8 mode = header->sequence_modes[idx];
    if ((u32)(mode - 4) < 2) {
        u8 slot = header->sequence_targets[idx];
        return header->sectors[slot].flags;
    }
    return 0;
}

u8 GetLoadingScreenMaxDisplayTime(LevelDataContext *ctx) {
    BlbHeader *header = (BlbHeader *)ctx->blb_header;
    u8 idx = ctx->current_sequence_index;
    u8 mode = header->sequence_modes[idx];
    if ((u32)(mode - 4) < 2) {
        u8 slot = header->sequence_targets[idx];
        return header->sectors[slot].display_timeout;
    }
    return 0;
}

u16 GetCurrentSectorOffset(LevelDataContext *ctx) {
    BlbHeader *header = (BlbHeader *)ctx->blb_header;
    u8 idx = ctx->current_sequence_index;
    u8 mode = header->sequence_modes[idx];
    u8 slot;
    switch (mode) {
    case 4:
    case 5:
        slot = header->sequence_targets[idx];
        return ((SectorView45 *)header)->entries[slot].sector_offset;
    case 2:
        slot = header->sequence_targets[idx];
        return ((Mode2View *)header)->entries[slot].sector_offset;
    }
    return 0;
}

u16 GetCurrentSectorCount(LevelDataContext *ctx) {
    BlbHeader *header = (BlbHeader *)ctx->blb_header;
    u8 idx = ctx->current_sequence_index;
    u8 mode = header->sequence_modes[idx];
    u8 slot;
    switch (mode) {
    case 4:
    case 5:
        slot = header->sequence_targets[idx];
        return ((SectorView45 *)header)->entries[slot].sector_count;
    case 2:
        slot = header->sequence_targets[idx];
        return ((Mode2View *)header)->entries[slot].sector_count;
    }
    return 0;
}

u8 GetAssetCount(LevelDataContext *ctx) {
    return ((BlbHeader *)ctx->blb_header)->movie_count;
}

u8 *GetMovieEntryByIndex(LevelDataContext *ctx, u8 index) {
    return (u8 *)((BlbHeader *)ctx->blb_header)->movies[index].movie_id;
}

u8 *GetMovieShortNameByIndex(LevelDataContext *ctx, u8 index) {
    return (u8 *)((BlbHeader *)ctx->blb_header)->movies[index].short_name;
}

char *GetCurrentMovieReserved(LevelDataContext *ctx) {
    BlbHeader *header = (BlbHeader *)ctx->blb_header;
    u8 idx = ctx->current_sequence_index;
    if (header->sequence_modes[idx] != 1) {
        return NULL;
    }
    {
        u8 slot = header->sequence_targets[idx];
        return header->movies[slot].movie_id;
    }
}

u8 *GetMovieDataForLevel(LevelDataContext *ctx) {
    BlbHeader *header = (BlbHeader *)ctx->blb_header;
    u8 idx = ctx->current_sequence_index;
    if (header->sequence_modes[idx] != 1) {
        return NULL;
    }
    {
        u8 slot = header->sequence_targets[idx];
        return (u8 *)header->movies[slot].short_name;
    }
}

char *GetCurrentMovieFilename(LevelDataContext *ctx) {
    BlbHeader *header = (BlbHeader *)ctx->blb_header;
    u8 idx = ctx->current_sequence_index;
    if (header->sequence_modes[idx] != 1) {
        return NULL;
    }
    {
        u8 slot = header->sequence_targets[idx];
        return header->movies[slot].iso_path;
    }
}

u16 GetMovieFrameField00(LevelDataContext *ctx) {
    BlbHeader *header = (BlbHeader *)ctx->blb_header;
    u8 idx = ctx->current_sequence_index;
    if (header->sequence_modes[idx] == 1) {
        u8 slot = header->sequence_targets[idx];
        return header->movies[slot]._reserved;
    }
    return 0;
}

u16 GetMovieSectorCount(LevelDataContext *ctx) {
    BlbHeader *header = (BlbHeader *)ctx->blb_header;
    u8 idx = ctx->current_sequence_index;
    if (header->sequence_modes[idx] != 1) {
        return 0;
    }
    {
        u8 slot = header->sequence_targets[idx];
        return header->movies[slot].sector_count;
    }
}

u8 *GetCurrentModeReservedData(LevelDataContext *ctx) {
    u8 slot;
    switch (((BlbHeader *)ctx->blb_header)
                ->sequence_modes[ctx->current_sequence_index]) {
    case 3:
        slot = ((BlbHeader *)ctx->blb_header)
                   ->sequence_targets[ctx->current_sequence_index];
        return (u8 *)((BlbHeader *)ctx->blb_header)->levels[slot].level_id;
    case 1:
        slot = ((BlbHeader *)ctx->blb_header)
                   ->sequence_targets[ctx->current_sequence_index];
        return (u8 *)((BlbHeader *)ctx->blb_header)->movies[slot].movie_id;
    case 4:
    case 5:
        slot = ((BlbHeader *)ctx->blb_header)
                   ->sequence_targets[ctx->current_sequence_index];
        return (u8 *)((BlbHeader *)ctx->blb_header)->sectors[slot].code;
    case 2:
        slot = ((BlbHeader *)ctx->blb_header)
                   ->sequence_targets[ctx->current_sequence_index];
        return (u8 *)((Mode2View *)ctx->blb_header)->entries[slot]._pad04;
    }
    return NULL;
}

u8 GetCurrentLevelExtraFlag(LevelDataContext *ctx) {
    BlbHeader *header = (BlbHeader *)ctx->blb_header;
    u8 idx = ctx->current_sequence_index;
    u8 flag = header->sequence_modes[idx];
    if (flag == 6) return 1;
    if (flag != 3) return 0;
    {
        u8 slot = header->sequence_targets[idx];
        LevelListEntry *p = (LevelListEntry *)&header->levels[slot];
        return p->extraFlag;
    }
}

u32 GetCurrentTertiaryDataSize(LevelDataContext *ctx) {
    BlbHeader *header = (BlbHeader *)ctx->blb_header;
    u8 idx = ctx->current_sequence_index;
    u8 mode = header->sequence_modes[idx];
    if (mode == 6) {
        return 0x7D000;
    }
    if (mode == 3) {
        u32 sub = ctx->current_sub_block;
        if (sub != 0) {
            u8 slot = header->sequence_targets[idx];
            return (u32)header->levels[slot].tert_data_off[sub - 1] << 5;
        }
    }
    return 0;
}

typedef struct {
    u32 count;
    struct {
        u32 type;
        u32 size;
        u32 offset;
    } entries[1];
} AssetContainer;

typedef s32 (*ReadSectors)(u32 offset, u32 count, u8 *dst);

void LoadAssetContainer(LevelDataContext *ctx, s32 stage, s32 flags) {
    u8 secondary = flags;
    BlbHeader *header;
    u8 mode = ((BlbHeader *)ctx->blb_header)->sequence_modes[ctx->current_sequence_index];
    u8 *base;
    AssetContainer *toc;
    u32 i;

    if (mode < 3) return;
    if (mode != 3 && !secondary) return;

    /* Inlined ClearLevelDataContext: preserve navigation and backing buffers. */
    ctx->current_sub_block = 0;
    ctx->tile_header = 0;
    ctx->vram_slot_config = 0;
    ctx->palette_container = 0;
    ctx->palette_anim = 0;
    ctx->tilemap_container = 0;
    ctx->layer_entries = 0;
    ctx->tile_attributes = 0;
    ctx->tile_pixels = 0;
    ctx->palette_indices = 0;
    ctx->tile_flags = 0;
    ctx->animated_tiles = 0;
    ctx->entities = 0;
    ctx->vram_rects = 0;
    ctx->vehicle_data = 0;
    ctx->anim_offsets = 0;
    ctx->sprites = 0;
    ctx->sprites_size = 0;
    ctx->audio = 0;
    ctx->audio_size = 0;
    ctx->palette = 0;
    ctx->spu_samples = 0;
    ctx->spu_samples_size = 0;

    header = (BlbHeader *)ctx->blb_header;
    if (header->sequence_modes[ctx->current_sequence_index] == 3) {
        u8 slot = header->sequence_targets[ctx->current_sequence_index];
        u16 offset, count;
        if (secondary) {
            offset = header->levels[slot].sec_sector_off[stage - 1];
            count = header->levels[slot].sec_sector_cnt[stage - 1];
        } else {
            offset = header->levels[slot].tert_sector_off[stage - 1];
            count = header->levels[slot].tert_sector_cnt[stage - 1];
        }
        if (!(u8)((ReadSectors)ctx->sector_read_callback)(offset, count, (u8 *)ctx->secondary_data)) {
            if (stage != 1) LoadAssetContainer(ctx, 1, secondary);
            return;
        }
        base = (u8 *)ctx->secondary_data;
        ctx->current_sub_block = stage;
        toc = (AssetContainer *)base;
    } else {
        base = (u8 *)ctx->primary_data;
        ctx->current_sub_block = 1;
        toc = (AssetContainer *)base;
    }

    for (i = 0; ; i++) {
        u32 data, size;
        if (i >= toc->count) return;
        data = (u32)base + toc->entries[i].offset;
        size = toc->entries[i].size;
        switch (toc->entries[i].type) {
        case 101: ctx->vram_slot_config = data; break;
        case 100: ctx->tile_header = data; break;
        case 400: ctx->palette_container = data; break;
        case 401: ctx->palette_anim = data; break;
        case 500: ctx->tile_attributes = data; break;
        case 200: ctx->tilemap_container = data; break;
        case 201: ctx->layer_entries = data; break;
        case 503: ctx->anim_offsets = data; break;
        case 301: ctx->palette_indices = data; break;
        case 302: ctx->tile_flags = data; break;
        case 303: ctx->animated_tiles = data; break;
        case 300: ctx->tile_pixels = data; break;
        case 502: ctx->vram_rects = data; break;
        case 501: ctx->entities = data; break;
        case 504: ctx->vehicle_data = data; break;
        case 600:
            ctx->sprites = data;
            ctx->sprites_size = size;
            break;
        case 601:
            ctx->audio = data;
            ctx->audio_size = size;
            break;
        case 602: ctx->palette = data; break;
        case 700:
            ctx->spu_samples = data;
            ctx->spu_samples_size = size;
            break;
        }
    }
}

u8 GetCurrentStageIndex(LevelDataContext *ctx) {
    return *(u8 *)ctx;
}

u8 *GetAsset101Entry(LevelDataContext *ctx, u16 idx) {
    u8 **table = (u8 **)ctx->vram_slot_config;
    if (table != NULL) {
        if (idx < 2) {
            return table[idx];
        }
    }
    return NULL;
}

u8 *GetLevelDimensions(u8 *dst, LevelDataContext *ctx) {
    LevelShapeHeader *src = (LevelShapeHeader *)ctx->tile_header;
    __builtin_memcpy(dst, &src->levelWidth, 4);
    return dst;
}

u8 *GetSpawnPosition(u8 *dst, LevelDataContext *ctx) {
    LevelShapeHeader *src = (LevelShapeHeader *)ctx->tile_header;
    __builtin_memcpy(dst, &src->spawnX, 4);
    return dst;
}

u16 GetLevelFlags(LevelDataContext *ctx) {
    return ((LevelShapeHeader *)ctx->tile_header)->flags;
}

u16 GetTileHeaderWorldIndex(LevelDataContext *ctx) {
    return ((LevelShapeHeader *)ctx->tile_header)->world_index;
}

u16 GetTileHeaderField1A(LevelDataContext *ctx) {
    return ((LevelShapeHeader *)ctx->tile_header)->field1A;
}

u8 *GetTileHeaderPtr(LevelDataContext *ctx) {
    return (u8 *)ctx->tile_header;
}

u8 *GetSecondaryColorPtr(LevelDataContext *ctx) {
    return (u8 *)(ctx->tile_header + 4);
}

u8 GetPaletteGroupCount(LevelDataContext *ctx) {
    u8 *p = (u8 *)ctx->palette_container;
    if (p == NULL) return 0;
    return *p;
}

u8 *GetPaletteDataPtr(LevelDataContext *ctx, u8 idx) {
    u8 *base = (u8 *)ctx->palette_container;
    BlbToc12Entry *entry;
    if (base == NULL) return NULL;
    entry = (BlbToc12Entry *)(base + idx * 12);
    return base + entry->data_offset;
}

u8 *GetPaletteAnimData(LevelDataContext *ctx) {
    return (u8 *)ctx->palette_anim;
}

u32 GetTotalTileCount(LevelDataContext *ctx) {
    LevelShapeHeader *th = (LevelShapeHeader *)ctx->tile_header;
    return th->tile_count_a + th->tile_count_b + th->tile_count_c;
}

u32 GetBaseTileCount(LevelDataContext *ctx) {
    LevelShapeHeader *th = (LevelShapeHeader *)ctx->tile_header;
    return th->tile_count_a + th->tile_count_b;
}

u16 GetTileCountC(LevelDataContext *ctx) {
    return ((LevelShapeHeader *)ctx->tile_header)->tile_count_c;
}

s32 CopyTilePixelData(LevelDataContext *ctx, u32 index, u8 *dst, u16 stride) {
    u8 *src, *out;
    u16 row;
    u32 bytes, count;

    if (!index) return 0;
    index--;
    out = dst;
    count = ((LevelShapeHeader *)ctx->tile_header)->tile_count_a;
    src = (u8 *)ctx->tile_pixels;

    /* Full-width rows precede the packed half-width rows. */
    bytes = 16;
    if (index < count) {
        src += index * 256;
    } else {
        src += count * 256;
        src += (index - count) * 128;
        bytes = 8;
    }
    for (row = 0; row < 16; row++) {
        memcpy(out, src, bytes);
        out += stride;
        src += bytes;
    }
    return 1;
}

u8 *GetAnimatedTileData(LevelDataContext *ctx, u32 idx) {
    LevelShapeHeader *header = (LevelShapeHeader *)ctx->tile_header;
    u16 sum = (u16)(header->tile_count_a + header->tile_count_b);
    u8 **arr;
    idx--;
    if (idx < sum) return NULL;
    arr = (u8 **)ctx->animated_tiles;
    if (arr == NULL) return NULL;
    return arr[idx - sum];
}

u8 *GetPaletteIndices(LevelDataContext *ctx) {
    return (u8 *)ctx->palette_indices;
}

u32 GetTileSizeFlags(LevelDataContext *ctx) {
    return ctx->tile_flags;
}

u16 GetLayerCount(LevelDataContext *ctx) {
    return *(u16 *)(ctx->tilemap_container);
}

u8 *GetTilemapDataPtr(LevelDataContext *ctx, u16 index) {
    u8 *base = (u8 *)ctx->tilemap_container;
    BlbToc12Entry *entry = (BlbToc12Entry *)(base + index * 12);
    return base + entry->data_offset;
}

u8 *GetLayerEntry(LevelDataContext *ctx, u16 index) {
    return (u8 *)(ctx->layer_entries + index * 92);
}

u8 *GetLayerEntryField2C(LevelDataContext *ctx, u16 idx) {
    return (u8 *)(ctx->layer_entries + idx * 92 + 0x2C);
}

s32 HasTileAttributes(LevelDataContext *ctx) {
    return ctx->tile_attributes != 0;
}

u8 *GetTileAttributeUnknown(u8 *dst, LevelDataContext *ctx) {
    TileAttributeHeader *src = (TileAttributeHeader *)ctx->tile_attributes;
    __builtin_memcpy(dst, src, 4);
    return dst;
}

u8 *GetTileAttributeDimensions(u8 *dst, LevelDataContext *ctx) {
    TileAttributeHeader *src = (TileAttributeHeader *)ctx->tile_attributes;
    __builtin_memcpy(dst, &src->width, 4);
    return dst;
}

u8 *GetTileAttributeData(LevelDataContext *ctx) {
    return (u8 *)(ctx->tile_attributes + 8);
}

u16 GetEntityCount(LevelDataContext *ctx) {
    return ((LevelShapeHeader *)ctx->tile_header)->entity_count;
}

u8 *GetEntityDataPtr(LevelDataContext *ctx) {
    return (u8 *)ctx->entities;
}

u16 GetAsset100Field1C(LevelDataContext *ctx) {
    return ((LevelShapeHeader *)ctx->tile_header)->field1C;
}

u32 GetLevelDataContextField3C(LevelDataContext *ctx) {
    return ctx->vram_rects;
}

u16 GetAnimTilemapLayerCount(LevelDataContext *ctx) {
    u16 *p = (u16 *)ctx->anim_offsets;
    if (p != NULL) {
        return *p;
    }
    return 0;
}

u16 GetTilemapLayerWidth(LevelDataContext *ctx, u16 layer_idx) {
    u8 *layers = (u8 *)ctx->anim_offsets;
    if (layers != NULL) {
        u16 idx = (layer_idx - 1) & 0xFFFF;
        BlbToc12Entry *entry = (BlbToc12Entry *)(layers + idx * 12);
        u32 offset = entry->data_offset;
        return ((TilemapLayerPayload *)(layers + offset))->width;
    }
    return 0;
}

u8 *GetTilemapLayerDataPtr(LevelDataContext *ctx, u16 layer_idx) {
    u8 *layers = (u8 *)ctx->anim_offsets;
    if (layers != NULL) {
        u16 idx = (layer_idx - 1) & 0xFFFF;
        BlbToc12Entry *entry = (BlbToc12Entry *)(layers + idx * 12);
        u32 offset = entry->data_offset;
        return ((TilemapLayerPayload *)(layers + offset))->data;
    }
    return NULL;
}

u8 *CopyTilemapLayerIndex(u8 *dst, LevelDataContext *ctx, u16 layer_idx) {
    u8 *layers = (u8 *)ctx->anim_offsets;
    if (layers != NULL) {
        u16 idx = (layer_idx - 1) & 0xFFFF;
        BlbToc12Entry *entry = (BlbToc12Entry *)(layers + idx * 12);
        u32 offset = entry->data_offset;
        __builtin_memcpy(dst, layers + offset, 4);
    } else {
        u16 zero[2];
        zero[0] = 0;
        zero[1] = 0;
        __builtin_memcpy(dst, zero, 4);
    }
    return dst;
}

u16 GetTileHeaderField16(LevelDataContext *ctx) {
    return ((LevelShapeHeader *)ctx->tile_header)->field16;
}

u8 *GetVehicleDataPtr(LevelDataContext *ctx) {
    return (u8 *)ctx->vehicle_data;
}

u16 GetTotalSpriteCount(LevelDataContext *ctx) {
    s32 v1 = 0;
    if (ctx->container_600) v1 = *(u16 *)ctx->container_600;
    if (ctx->sprites) v1 += *(s32 *)ctx->sprites;
    return (u16)v1;
}

/* Each TOC starts with a count followed by (id, size, offset) triples. */
#define SEARCH_SPRITE_TOC(base)                                  \
    if (base) {                                                  \
        u32 *toc = (u32 *)(base);                                \
        u16 i = 0;                                               \
        if (*toc) {                                              \
            u32 count = *toc;                                    \
            do {                                                 \
                u32 *entry = toc + i * 3;                        \
                if (entry[1] == spriteId) {                      \
                    return (u8 *)(base) + entry[3];              \
                }                                                \
                i++;                                             \
            } while (i < count);                                 \
        }                                                        \
    }

void *FindSpriteInTOC(LevelDataContext *ctx, u32 spriteId) {
    SEARCH_SPRITE_TOC(ctx->container_600)
    SEARCH_SPRITE_TOC(ctx->sprites)
    return NULL;
}
#undef SEARCH_SPRITE_TOC

u32 GetAsset601Size(LevelDataContext *ctx) {
    if (ctx->tile_header != 0) {
        return ctx->audio_size;
    }
    return ctx->container_601_size;
}

u8 *GetAsset601Ptr(LevelDataContext *ctx) {
    if (ctx->tile_header != 0) {
        return (u8 *)ctx->audio;
    }
    return (u8 *)ctx->container_601;
}

u8 *GetAsset602Ptr(LevelDataContext *ctx) {
    if (ctx->tile_header != 0) {
        return (u8 *)ctx->palette;
    }
    return (u8 *)ctx->container_602;
}

u8 *GetDemoDataPtr(LevelDataContext *ctx) {
    if (ctx->spu_samples != 0) {
        return (u8 *)(ctx->spu_samples + 0x10);
    }
    return 0;
}

u8 *GetAssetHeaderPtr(AssetPayloadRef *ctx) {
    SpriteAssetPayload *p = ctx->payload;
    if (p) return (u8 *)p - 0x10;
    return NULL;
}

void SetSpriteTables(u8 *a, u8 *b) {
    SPRITE_TOC_TABLE = a;
    SPRITE_DATA_TABLE = b;
}

/* The fallback bank stores IDs separately from its five-word records. */
static inline void *FindSpriteInBank(u8 *bank, u32 spriteId) {
    u32 *ids = (u32 *)(bank + 0x10);
    u32 *records = (u32 *)(bank + (*(u32 *)(bank + 0xC) * 4 + 0x10));
    u32 i;

    for (i = 0; ; i++) {
        if (i >= *(u32 *)(bank + 0xC)) goto miss;
        if (ids[i] == spriteId) {
            return bank + records[i * 5 + 2];
        }
    }
miss:
    return NULL;
}

void *LookupSpriteById(u32 spriteId) {
    if (SPRITE_DATA_TABLE) {
        void *sprite = FindSpriteInTOC((LevelDataContext *)SPRITE_DATA_TABLE, spriteId);
        if (sprite) return sprite;
    }

    if (!SPRITE_TOC_TABLE) return NULL;
    return FindSpriteInBank(SPRITE_TOC_TABLE, spriteId);
}

SpriteContext *ClearSpriteContextWrapper(SpriteContext *ctx) {
    ClearSpriteContext(ctx);
    return ctx;
}

SpriteContext *InitSpriteContextWrapper(SpriteContext *ctx, u32 spriteId) {
    InitSpriteContext(ctx, spriteId);
    return ctx;
}

static inline void ResetSpriteFields(SpriteContext *ctx) {
    ctx->frameData = 0;
    ctx->pixelBuffer = 0;
    ctx->frameMetadata = 0;
    ctx->width = 0;
    ctx->height = 0;
    ctx->frameCount = 0;
    ctx->flags = 0;
    ctx->decodeEnabled = 0;
}

void ClearSpriteContext(SpriteContext *ctx) {
    ResetSpriteFields(ctx);
}

typedef struct {
    u32 id;
    u16 frameCount;
    u16 frameOffset;
    u16 flags;
    u16 pad;
} SpriteIndex;

typedef struct {
    u16 count;
    u16 headerSize;
    u32 rleOffset;
    u32 paletteOffset;
} SpriteBank;

/* Frame fields used by the RLE decoder (0x24 bytes per frame). */
typedef struct {
    u8 pad00[0xA];
    u16 width;
    u16 height;
    u8 pad0E[0x12];
    u32 rleOffset;
} DecodeFrame;

s32 InitSpriteContext(SpriteContext *ctx, u32 spriteId) {
    u8 *base;
    SpriteBank *header;
    SpriteIndex *entries, *entry;
    u32 i, frame;

    ResetSpriteFields(ctx);
    base = LookupSpriteById(spriteId);
    if (!base) {
#ifdef TARGET_PC
        if (getenv("PORT_SPRITE_DEBUG")) {
            fprintf(stderr, "[port] sprite: InitSpriteContext MISS id=%08X\n", spriteId);
        }
#endif
        goto miss;
    }

    header = (SpriteBank *)base;
    entries = (SpriteIndex *)(base + sizeof(SpriteBank));
    for (i = 0; i < header->count; i++) {
        if (entries[i].id == spriteId) break;
    }
    if (i >= header->count) goto miss;

    entry = (SpriteIndex *)(i * sizeof(*entry) + (u32)entries);
    ctx->frameCount = entry->frameCount;
    ctx->frameData = (u32)base + header->headerSize + entry->frameOffset;
    ctx->frameMetadata = (u32)base + header->rleOffset;
    ctx->flags = entry->flags;
    if (header->paletteOffset) ctx->pixelBuffer = (u32)base + header->paletteOffset;

    for (frame = 0; ; frame++) {
        s16 bounds[4];
        if (frame >= ctx->frameCount) goto ready;
        /* The packed origin and dimensions begin six bytes into each frame. */
        __builtin_memcpy(bounds, (void *)(frame * sizeof(DecodeFrame) + ctx->frameData + 6),
                         sizeof(bounds));
        if ((s16)ctx->width < bounds[2]) ctx->width = bounds[2];
        if ((s16)ctx->height < bounds[3]) ctx->height = bounds[3];
    }
ready:
    ctx->decodeEnabled = 1;
    return 1;
miss:
    return 0;
}

typedef struct {
    u32 tokenCount;
    s32 stride;
    u8 *output;
    u16 *tokens;
    u8 *pixels;
    u16 flipX;
} SpriteDecodeState;

void GetFrameMetadata(void *context, void *state, u16 index, u8 *output,
                      s32 stride, u8 flipX, u8 flipY);
u8 DecodeRLESpriteChecked(void *context, void *state, u16 maxRows);

void RenderSprite(void *context, u16 index, u8 *output, s32 stride, u8 flipX, u8 flipY) {
    SpriteContext *ctx = context;
    if (ctx->decodeEnabled) {
        u8 *state = AllocateFromHeap(g_pBlbHeapBase, sizeof(SpriteDecodeState), 1, 0);
        GetFrameMetadata(ctx, state, index, output, stride, flipX, flipY);
        DecodeRLESpriteChecked(ctx, state, 0xFFFF);
        FreeFromHeap(g_pBlbHeapBase, state, 0, 0);
    }
}

void GetFrameMetadata(void *context, void *state, u16 index, u8 *output,
                      s32 stride, u8 flipX, u8 flipY) {
    SpriteContext *ctx = context;
    SpriteDecodeState *dst = state;
    if (ctx->decodeEnabled) {
        DecodeFrame *frame = (DecodeFrame *)(index * sizeof(DecodeFrame) + ctx->frameData);
        u16 width = frame->width;
        u16 height = frame->height;

        /* The token count and token stream precede the literal pixels. */
        dst->tokens = (u16 *)(ctx->frameMetadata + frame->rleOffset);
        dst->tokenCount = *dst->tokens;
        dst->tokens++;
        dst->pixels = (u8 *)(dst->tokens + dst->tokenCount);
        dst->stride = (u16)stride;
        dst->output = output;
        dst->flipX = flipX;
        if (flipY) {
            dst->stride = -dst->stride;
            dst->output += stride * (height - 1);
        }
        if (flipX) dst->output += width - 1;
    }
}

u8 DecodeRLESpriteChecked(void *context, void *state, u16 maxRows) {
    SpriteContext *ctx = context;
    if (ctx->decodeEnabled == 0) return 1;
    return DecodeRLESpriteCore(NULL, state, maxRows);
}
