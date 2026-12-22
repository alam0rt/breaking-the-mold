/* =============================================================================
 * sprite_def_lists.c  --  PC-port strong backing for entity sprite-def lists
 * =============================================================================
 * Null-terminated sprite-hash lists passed to InitEntityWithSprite by the
 * entity-type inits (transcribed word-for-word from asm/data/8B944.data.s /
 * 8BCDC.data.s / 8BE34.data.s). The values are opaque 32-bit asset hashes,
 * NOT pointers, so these blobs cannot go through gen_port_data.py's
 * pointer-table heuristic. Weak-zero fallbacks would give every one of these
 * entity types a null sprite.
 * ========================================================================== */

typedef unsigned int u32_;

u32_ D_8009B214[5] asm("D_8009B214") = {   /* type-009 platform decor */
    0x91106183, 0x980861A3, 0x880161A7, 0x09406D8A, 0
};
u32_ D_8009B228[3] asm("D_8009B228") = {   /* InitHamsterCollectible */
    0xA9228088, 0x093080C8, 0
};
u32_ D_8009B234[3] asm("D_8009B234") = {   /* InitInteractiveDecorEntity */
    0xFA700CE7, 0xBB781481, 0
};
u32_ D_8009B4DC[4] asm("D_8009B4DC") = {   /* type-024 special ammo */
    0x60B8BC9C, 0x60B98CBD, 0x64BB1CBE, 0
};
u32_ D_8009B4EC[7] asm("D_8009B4EC") = {   /* type-041 jumping skullmonkey */
    0x60B9BCBD, 0x60A91C9C, 0x60AA1C9C, 0x60B93CBD, 0x61A91C9C,
    0x62AA1C9C, 0
};
u32_ D_8009B54C[4] asm("D_8009B54C") = {   /* types 106/107/108 falling platform */
    0x60181A0C, 0x611C5804, 0x400C9A1D, 0
};
u32_ D_8009B6A4[3] asm("D_8009B6A4") = {   /* types 085/104/105 trigger zone */
    0x9B0AB1C6, 0x9389B8C4, 0
};
u32_ D_8009B6B0[3] asm("D_8009B6B0") = {   /* camera entity (CreateCameraEntity) */
    0x9B0AB1C6, 0x1A2AB594, 0
};
u32_ D_8009B6BC[4] asm("D_8009B6BC") = {   /* type-045 bounce clay */
    0xF175320E, 0x657C322C, 0xE7443A6F, 0
};
u32_ D_8009B6CC[3] asm("D_8009B6CC") = {   /* trigger-zone child sprite (0x68) */
    0x80E85EA0, 0x0BBB70AC, 0
};
u32_ D_8009B6D8[3] asm("D_8009B6D8") = {   /* trigger-zone child sprite (0x69) */
    0xA9387D8C, 0xC9387D8C, 0
};
u32_ D_8009B844[4] asm("D_8009B844") = {   /* types 039/052 floating platform */
    0xB4011101, 0xE6830101, 0xE4834384, 0
};
/* Per-entity-type sprite-id lookup, indexed by the def record's type word
 * (SetupAlternateEntitySpriteContext does D_8009B144[rec[0]], and level 5 uses
 * index 117). splat labels only the first two words because later entries are
 * separately referenced as sprite LISTS (D_8009B214 and friends) -- on PSX
 * those alias the same bytes, which is why this blob duplicates them.
 * Transcribed from bin/SLES_010.90 @ ROM 0x8B944. */
u32_ D_8009B144[128] asm("D_8009B144") = {
    0x00090000, 0x00090000, 0x00000000, 0x00000000,   /*   0 */
    0x00000000, 0x00000000, 0x00000000, 0x00000000,   /*   4 */
    0x00000000, 0x00000000, 0x00000000, 0x00000000,   /*   8 */
    0x0AD0F813, 0x69C8F473, 0x00000000, 0x69C04050,   /*  12 */
    0x2AD0F011, 0x00000000, 0x68C0F413, 0x29C0E211,   /*  16 */
    0x00000000, 0x01010001, 0x03010201, 0x00070000,   /*  20 */
    0x01070100, 0x00060401, 0x02070200, 0x00030002,   /*  24 */
    0x00050004, 0x03070501, 0x01020300, 0x01040103,   /*  28 */
    0x01060105, 0x06010407, 0x05070400, 0x02030202,   /*  32 */
    0x02050204, 0x00000000, 0x00000000, 0x00000000,   /*  36 */
    0x00000000, 0x00000000, 0x00000000, 0x00000000,   /*  40 */
    0x00000000, 0x4A020707, 0x16070707, 0x3D4B090B,   /*  44 */
    0x17074819, 0x07070707, 0x45070707, 0x00005146,   /*  48 */
    0x91106183, 0x980861A3, 0x880161A7, 0x09406D8A,   /*  52 */
    0x00000000, 0xA9228088, 0x093080C8, 0x00000000,   /*  56 */
    0xFA700CE7, 0xBB781481, 0x00000000, 0x00000000,   /*  60 */
    0xFFFF0002, 0xFFFF0006, 0x0000000A, 0x0002000F,   /*  64 */
    0x00060015, 0x000D0019, 0x0018001B, 0x00240017,   /*  68 */
    0x002D000F, 0x00320003, 0x0033FFF6, 0x0030FFE8,   /*  72 */
    0x002BFFDB, 0x0024FFD0, 0x001BFFC3, 0x0011FFBA,   /*  76 */
    0x0005FFB0, 0xFFFAFFA7, 0xFFEAFF9D, 0xFFDCFF96,   /*  80 */
    0xFFCBFF8F, 0xFFBBFF89, 0xFFABFF85, 0xFF9BFF82,   /*  84 */
    0xFF94FF81, 0xFF8DFF81, 0xFF89FF80, 0xFF86FF80,   /*  88 */
    0xFF84FF80, 0xFF82FF80, 0xFF81FF80, 0xFF80FF80,   /*  92 */
    0xFFFEFFFA, 0x00060002, 0xFFFA0007, 0xFFFD0017,   /*  96 */
    0x00070019, 0x081D8300, 0x081D8300, 0x08188300,   /* 100 */
    0x081E8300, 0x081E8300, 0x081C8302, 0x081C8302,   /* 104 */
    0x081C8302, 0x08148300, 0x081C8302, 0x081D8300,   /* 108 */
    0x081C8302, 0x08188300, 0x081C8302, 0x081D8300,   /* 112 */
    0x081D8300, 0x08148300, 0x081C8302, 0x081C8302,   /* 116 */
    0x081C8302, 0x08188300, 0x081C8302, 0x081D8300,   /* 120 */
    0x081C8302, 0x08188300, 0x081C8302, 0x081D8300,   /* 124 */
};
u32_ D_8009BA88[9] asm("D_8009BA88") = {   /* Shriney Guard boss roster */
    0x4C106054, 0x40106054, 0x09993072, 0x09382152, 0x08192250,
    0x085860D4, 0x2C182010, 0x0A1820D4, 0
};
u32_ D_8009BAAC[8] asm("D_8009BAAC") = {   /* Joe-Head-Joe boss roster */
    0x0B290BA2, 0x0B081DBB, 0x0B0811BB, 0x2B3889B2, 0x1A3109B2,
    0x8A3809F2, 0x0E3889BE, 0
};
u32_ D_8009BBFC[3] asm("D_8009BBFC") = {   /* jumping skullmonkey projectile (InitProjectileWithTimer) */
    0x987140D0, 0x9C6584D2, 0
};
u32_ D_8009C3C4[4] asm("D_8009C3C4") = {   /* CreateYellowBirdEntity */
    0xC87CA082, 0x8A7CE022, 0x8B7CE0B2, 0
};
