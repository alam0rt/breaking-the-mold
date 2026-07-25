/* =============================================================================
 * anim_sequence_tables.c  --  PC-port strong backing for animation sequences
 * =============================================================================
 * Scripted {marker 0xFFFF0000, fn} sequence tables consumed by
 * StartAnimationSequence / StepAnimationSequence: the entity plays one entry
 * per step, and the final entry restarts the sequence, so these loop forever.
 * Both drive the "item reveal" flicker (SetEntitySpecialState_1/2/3 alternating
 * with InitItemRevealState).
 *
 * Transcribed word-for-word from asm/data/8BE34.data.s. Without strong
 * definitions the weak-zero fallbacks in _autoglobals.c make the first
 * dispatch a jump through a NULL pointer -- that was the level-18 boot
 * segfault (InitFloatingPlatformEntity -> StartAnimSequence13Frames).
 *
 * Same shape and rationale as entity_callback_table.c: markers stay scalar
 * bit patterns, fn symbols bind to converted-or-weak-stub bodies.
 * ========================================================================== */
extern char SetEntitySpecialState_1[];
extern char SetEntitySpecialState_2[];
extern char SetEntitySpecialState_3[];
extern char InitItemRevealState[];
extern char StartAnimSequence7Frames[];
extern char StartAnimSequence13Frames[];

void *D_8009B7A4[14] = {   /* 7-step item reveal */
    (void *)0xFFFF0000, (void *)SetEntitySpecialState_1,
    (void *)0xFFFF0000, (void *)InitItemRevealState,
    (void *)0xFFFF0000, (void *)SetEntitySpecialState_2,
    (void *)0xFFFF0000, (void *)InitItemRevealState,
    (void *)0xFFFF0000, (void *)SetEntitySpecialState_3,
    (void *)0xFFFF0000, (void *)InitItemRevealState,
    (void *)0xFFFF0000, (void *)StartAnimSequence7Frames,
};

void *D_8009B7DC[26] = {   /* 13-step item reveal */
    (void *)0xFFFF0000, (void *)SetEntitySpecialState_1,
    (void *)0xFFFF0000, (void *)InitItemRevealState,
    (void *)0xFFFF0000, (void *)SetEntitySpecialState_2,
    (void *)0xFFFF0000, (void *)InitItemRevealState,
    (void *)0xFFFF0000, (void *)SetEntitySpecialState_1,
    (void *)0xFFFF0000, (void *)InitItemRevealState,
    (void *)0xFFFF0000, (void *)SetEntitySpecialState_1,
    (void *)0xFFFF0000, (void *)InitItemRevealState,
    (void *)0xFFFF0000, (void *)SetEntitySpecialState_2,
    (void *)0xFFFF0000, (void *)InitItemRevealState,
    (void *)0xFFFF0000, (void *)SetEntitySpecialState_1,
    (void *)0xFFFF0000, (void *)InitItemRevealState,
    (void *)0xFFFF0000, (void *)StartAnimSequence13Frames,
};
