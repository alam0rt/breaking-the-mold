/* =============================================================================
 * audit_gap_tables.c  --  pointer tables tools/gen_port_data.py missed
 * =============================================================================
 * Found by cross-referencing every `.word <Symbol>`-bearing dlabel block in
 * asm/data/ against the symbols that only have weak-zero backing in
 * _autoglobals.c. A weak-zero pointer table is not inert: the first dispatch
 * through it jumps to address 0. That is exactly how the item-reveal sequence
 * tables (now in anim_sequence_tables.c) crashed the level-18 boot.
 *
 * Same conventions as hud.rodata.c: word-for-word transcription, targets
 * declared opaque so address-of never conflicts with a real prototype.
 *
 * Deliberately NOT backed here: D_8009F440 -> D_8009F420, the PSX BIOS
 * interrupt-callback table (setIntr / startIntr / stopIntr / restartIntr).
 * The port's HAL replaces interrupt handling outright, so pointing that table
 * at the BIOS stubs would be less correct than leaving it zero.
 * ========================================================================== */

/* --- entity vtables: {0, 0, 0, destroy, 0, render, 0, texture} ----------- */
extern char FinnEntityDestroyWithSoundCleanup[];
extern char EntityDestructor_Simple13[];
extern char FinnNoopCallback_8007050C[];
extern char FinnNoopCallback_80070504[];
extern char EntityDestructor_WithSPUVoiceStopAt10c[];
extern char SpecialEntityDestroyCallback_2120[];
extern char MainNoopCallback_80082844[];
extern char MainNoopCallback_8008283C[];
extern char BLBEntityDestroyCallback_2758[];
extern char func_80082EE8[];
extern char func_80082EE0[];
extern char UpdateEntityRender[];
extern char UploadEntityTextureIfDirty[];

/* glide (SOAR) player vtable -- installed by CreateGlidePlayerEntity */
void *D_80011CF4[8] = {
    0,
    0,
    0,
    (void *)FinnEntityDestroyWithSoundCleanup,
    0,
    (void *)UpdateEntityRender,
    0,
    (void *)UploadEntityTextureIfDirty
};

void *D_80011D14[8] = {
    0,
    0,
    0,
    (void *)EntityDestructor_Simple13,
    0,
    (void *)FinnNoopCallback_8007050C,
    0,
    (void *)FinnNoopCallback_80070504
};

void *D_80011D34[8] = {
    0,
    0,
    0,
    (void *)EntityDestructor_WithSPUVoiceStopAt10c,
    0,
    (void *)UpdateEntityRender,
    0,
    (void *)UploadEntityTextureIfDirty
};

void *D_80012120[8] = {
    0,
    0,
    0,
    (void *)SpecialEntityDestroyCallback_2120,
    0,
    (void *)MainNoopCallback_80082844,
    0,
    (void *)MainNoopCallback_8008283C
};

void *D_80012758[8] = {
    0,
    0,
    0,
    (void *)BLBEntityDestroyCallback_2758,
    0,
    (void *)func_80082EE8,
    0,
    (void *)func_80082EE0
};

/* --- menu idle-animation FSM callback (sdata) ---------------------------- */
extern char SetupMenuIdleAnimation[];
void *D_800A6054 = (void *)SetupMenuIdleAnimation;

/* --- debug menu sub-level labels ----------------------------------------- */
char g_DebugMenuSubLevelStrs[10][8] = {
    "sub 01", "sub 02", "sub 03", "sub 04", "sub 05",
    "sub 06", "sub 07", "sub 08", "sub 09", "sub 10"
};

char *g_DebugMenuItemNames[10] = {
    g_DebugMenuSubLevelStrs[0], g_DebugMenuSubLevelStrs[1],
    g_DebugMenuSubLevelStrs[2], g_DebugMenuSubLevelStrs[3],
    g_DebugMenuSubLevelStrs[4], g_DebugMenuSubLevelStrs[5],
    g_DebugMenuSubLevelStrs[6], g_DebugMenuSubLevelStrs[7],
    g_DebugMenuSubLevelStrs[8], g_DebugMenuSubLevelStrs[9]
};
