#include "common.h"

u32 D_800A59E0[2] asm("D_800A59E0") = {0x32444E45, 0x00000000};

INCLUDE_ASM("build/cxx", InitParticleEntity); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", EntityTimerTickAndNotify); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", DecorHandleCallback); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", InitBlbOverlayEntity); /* src/cxx/effects_made.cc */

/* RenderRotatedTexturedQuad @ 0x800310AC — builds a rotated textured POLY_FT4
 * (corner box -> RotMatrixZ -> RotTrans) and AddPrim's it. Logic-complete C
 * draft matches 200/200 instructions and opcode set; ~80 lines of scheduling /
 * stack-layout / coloring remain (needs permuter). Draft + analysis kept in
 * docs/analysis/decomp-drafts/RenderRotatedTexturedQuad.c. */
INCLUDE_ASM("build/cxx", RenderRotatedTexturedQuad); /* src/cxx/effects_turned.cc */

INCLUDE_ASM("build/cxx", InitMenuSpriteEntity); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", DestroyEntityWithData); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", RandomizedEntityBehaviorTick); /* src/cxx/effects_drift.cc */

INCLUDE_ASM("build/cxx", InitVRAMSlotEntity); /* src/cxx/effects_made.cc */

/* Destroy callback for a VRAM-slot entity: pins the render vtable at +0x0C,
 * releases the reserved VRAM rect back to the coalescing free-list (only if a
 * slot was actually allocated, byte at +0x10), then frees the entity when
 * (flags & 1). The slot rect is passed to FreeVRAMSlot as two packed u32s:
 * (x@0x16 | y@0x18<<16) and (0x1A | height@0x1C<<16). */
INCLUDE_ASM("build/cxx", DestroyVRAMSlotEntity); /* src/cxx/effects_overlay.cc */

INCLUDE_ASM("build/cxx", RenderVRAMSlotOverlay); /* src/cxx/effects_probe.cc */

INCLUDE_ASM("build/cxx", CheckVRAMSlotPixelColor); /* src/cxx/effects.cc */

INCLUDE_ASM("build/cxx", InitPasswordEntity); /* src/cxx/password_sign.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_WithVRAMSlotFree); /* src/cxx/effects.cc */

INCLUDE_ASM("build/cxx", MultiPartEntityTick); /* src/cxx/five_part.cc */

/* Wraps UpdateEntityRender with a second pass that projects the entity's
 * worldX/worldY into screen-space and writes them into the s16 pair at
 * (e->renderScreenPos + 0/+2). (The leading nop that previously looked
 * like part of this function was MultiPartEntityTick's `jr $ra` delay
 * slot — splat had the boundary 4 bytes too early; fixed in
 * symbol_addrs.txt.) */

INCLUDE_ASM("build/cxx", EntityRenderCallbackUpdateScreenPos); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", MultiPartEntityRenderTick); /* src/cxx/effects.cc */

INCLUDE_ASM("build/cxx", InitPasswordSymbolEntity); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", EntityTick_ParallaxScrollPosition); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", MultiPartEntityMessageHandler); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", InitHUDIconEntity); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", Render_RotatingStarEffect); /* src/cxx/effects_star.cc */

INCLUDE_ASM("build/cxx", InitPathFollowEntity); /* src/cxx/effects_path.cc */

INCLUDE_ASM("build/cxx", DestroyPathFollowEntity); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", RenderPathEntitySegments); /* src/cxx/effects_strips.cc */

INCLUDE_ASM("build/cxx", InitPathFollowEntityAlt); /* src/cxx/effects_path.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_WithTextureAndMemory); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", RenderRopeSegments); /* src/cxx/effects_strips.cc */

INCLUDE_ASM("build/cxx", InitEntityWithCallbackVtable); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", FlushDepthBucketsGlobal); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", InitAlternateEntity); /* src/cxx/effects_made.cc */

/* Compound-entity destructor: an alternate-entity wrapper that owns a
 * detached child render-list slot at +0x104 (allocated by
 * InitAlternateEntity). Always swaps the vtable to the intermediate
 * D_80010AB8 (unconditionally, via beqz delay-slot store); if a child
 * is present, removes it from the render list and frees its allocation;
 * then calls DestroyEntityAndFreeMemory for the rest of the teardown,
 * and finally frees the wrapper if flags & 1.
 *
 * Match recipe: vtable store on the line BEFORE the if-check so cc1
 * folds it into the beqz delay slot (where it runs unconditionally).
 * Two separate e->child reads bracket the RemoveFromRenderList call
 * exactly as TARGET does. */
INCLUDE_ASM("build/cxx", DestroyCompoundEntity); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", SetupAlternateEntitySpriteContext); /* src/cxx/effects_path.cc */

INCLUDE_ASM("build/cxx", EntityTickWithSpawnBoundsCheck); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", CalculateChildEntityRenderPos); /* src/cxx/effects_drift.cc */

INCLUDE_ASM("build/cxx", IsEntityOutsideSpawnBounds); /* src/cxx/effects_made.cc */

/* Per-frame tick: refresh the entity's VRAM texture if dirty, then if the
 * ready flag at +0x109 is set, notify the GameState event FSM
 * (EVT_GAME_NOTIFY, arg 0, srcEntity=e). S-reg dispatch family: the
 * pre-call pushes the slot pair into callee-saved $s0/$s1 (fn $t0,
 * self $s2). */
INCLUDE_ASM("build/cxx", EntityTick_UploadTextureWithCallback); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", InitColoredOverlayEntity); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", RenderFullScreenTileOverlay); /* src/cxx/effects_made.cc */

/* 8-byte FSM callback slot: { markerLo, markerHi, fn }. { 0, -1, fn } means
 * "direct call fn(entity, ...)". Assigned by value into the entity's slot. */

/* Padded wrapper: the leading/trailing s32 pad pins the original's 0x30 stack
 * frame (the bare 8-byte slot yields a 0x28 frame). Only .s is used. */

/* The scroll context takes a packed pair of s16s by value in one register. */

INCLUDE_ASM("build/cxx", InitScrollingLayerEntity); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", OverlayEntityCallback); /* src/cxx/effects_basics.cc */

/* If entity flag +0x34 is set, dispatch g_pGameState's event FSM callback
 * (marker +0x8/0xA, fn +0xC) with eventId 3, forwarding entity+0x20 as the arg
 * and the entity itself as srcEntity. Same FSM-slot forwarder shape as
 * InvokeEntityRenderCallback (fn/then-fn pinned to $t2/$t1); the gs-as-u8* and
 * slotArg-via-int copies reproduce cc1's register staging. */

INCLUDE_ASM("build/cxx", DispatchGsEventOnFlag34); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", InitEntity_168254b5); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", EntityTick_FrictionAndParallaxScale); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", InitDebrisParticleEntity); /* src/cxx/debris.cc */

/* Debris particle tick: standard entity update, then once the particle
 * exits the screen vertically, notify the GameState event FSM
 * (EVT_GAME_NOTIFY, arg 0, srcEntity=e) so the emitter can recycle it. */
INCLUDE_ASM("build/cxx", DebrisParticleTickCallback); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", DebrisParticlePhysicsTick); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", InitGridDistortionEffect); /* src/cxx/warped_grid.cc */

INCLUDE_ASM("build/cxx", DestroyGridDistortionEffect); /* src/cxx/warped_grid.cc */

INCLUDE_ASM("build/cxx", RenderGridDistortionEffect); /* src/cxx/warped_grid.cc */

INCLUDE_ASM("build/cxx", InitGridLineEntity); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", CheckChildEntityOffscreenDespawn); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", InitGridSpriteContext); /* src/cxx/warped_grid.cc */

/* If the entity's flag at +0x7C is set, dispatch g_pGameState's event FSM
 * slot (marker +0x8/0xA, fn +0xC) with EVT_GAME_NOTIFY (3), arg 1, and the
 * entity as srcEntity. First of four byte-identical game-progression
 * notifiers differing in the guard-flag offset and arg (this one passes 0) (see
 * ExpiredEntityDespawnEvent / BeamEffectDespawnEvent /
 * FadeExpireEntityDespawnEvent). Same FSM forwarder recipe as
 * DispatchGsEventOnFlag34; the constant 3/1 args free $a1/$a2, so the marker
 * survivor pins to $a2 instead of $t3. Formerly split as
 * "NotifyGameStateZero" (phantom symbol, merged 2026-07-02). */
INCLUDE_ASM("build/cxx", EntityDespawnIfFlagSet); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", CreatePlayerParticleEntity); /* src/cxx/effects_made.cc */

/* Down-counts the u8 timer at +0x80 each tick; when it reaches zero, fires
 * the GameState event FSM with EVT_GAME_NOTIFY (3, arg 0, srcEntity=e).
 * Same a3-family template as EntityDespawnIfFlagSet. */
INCLUDE_ASM("build/cxx", EntityTimerDespawnCallback); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", UpdateAndUploadSpriteToVRAM); /* src/cxx/effects_made.cc */

/* Fading sprite fragment spawned on player death: semi-transparent (blend mode
 * 1) + a fade-out tick = the dissolving death debris. */
INCLUDE_ASM("build/cxx", InitPlayerDeathParticle); /* src/cxx/effects_spark.cc */

INCLUDE_ASM("build/cxx", EntityFadeOutTickCallback); /* src/cxx/effects_spark.cc */

INCLUDE_ASM("build/cxx", InitPlayerSparkParticle); /* src/cxx/effects_spark.cc */

INCLUDE_ASM("build/cxx", ParticleMovementAndFadeTick); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", InitRippleExpandEffect); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", RenderRippleExpandEffect); /* src/cxx/effects_ripple.cc */

INCLUDE_ASM("build/cxx", InitScaledMenuEntityWithChild); /* src/cxx/effects_made.cc */

/* Sister of DestroyOscillatingScaleEntity for the scaled-menu / ripple
 * expand effect entity (initialized by InitScaledMenuEntityWithChild).
 * Same two-stage destructor shape, but the child sub-entity sits at
 * +0x20 (renderCallback slot, repurposed as a pointer) instead of +0x1C,
 * and the intermediate vtable is SCALED_MENU_VTABLE (D_80010980). */
INCLUDE_ASM("build/cxx", DestroyRippleExpandEffect); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", CountdownTimerTickCallback); /* src/cxx/effects_basics.cc */

/* Per-frame render callback for ripple-expand effects: projects the
 * entity's local world position (+0x24/+0x26) into the child primitive's
 * screen-space coords (-camera), then bumps the child's phase byte at
 * +0x3A7 to 1 so the next tick of the ripple shader sees fresh input. */
INCLUDE_ASM("build/cxx", RippleEffectRenderCallback); /* src/cxx/effects_basics.cc */

/* Countdown-timer variant of the game-progression notifier quartet: fires
 * EVT_GAME_NOTIFY (3, arg 1, srcEntity=e) at g_pGameState's event FSM slot
 * once the timer tick has set expiredFlag (+0x29). Same recipe as
 * EntityDespawnIfFlagSet. Formerly split as "NotifyGameStateOne" +
 * "NullStubFunction" (phantom symbols, merged 2026-07-02). */
INCLUDE_ASM("build/cxx", ExpiredEntityDespawnEvent); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", InitMenuItemEntity); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", RenderSpotlightBeamEffect); /* src/cxx/effects_turned.cc */

INCLUDE_ASM("build/cxx", InitMenuEntityWithChildAndParams); /* src/cxx/effects_made.cc */

/* Sister of DestroyOscillatingScaleEntity for the menu/spotlight-beam
 * entity (initialized by InitMenuEntityWithChildAndParams). Same
 * two-stage destructor shape with child at +0x20 (renderCallback slot)
 * and intermediate vtable MENU_ENTITY_CHILD_PARAMS_VTABLE (D_80010950). */
INCLUDE_ASM("build/cxx", DestroySpotlightBeamEffect); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", BeamEffectTickWithRotation); /* src/cxx/effects_basics.cc */

/* Per-frame render callback for spotlight-beam effects: copies the
 * entity's local world position (+0x24/+0x26) into the linked render
 * primitive's screen-space coords (-camera) and copies a third u16
 * field (+0x28, the beam's tip-height parameter) to the primitive's
 * +0x90 slot for the shader stage to pick up. Pure projection helper -
 * the actual draw call is handled elsewhere by the primitive renderer. */
INCLUDE_ASM("build/cxx", BeamEffectRenderCallback); /* src/cxx/effects_basics.cc */

/* Beam-effect variant of the notifier quartet: guard is
 * BeamEffectEntity.expiredFlag (+0x1E, set by BeamEffectTickWithRotation
 * when the beam timer runs out). Formerly split as "NotifyGameStateOneAlt"
 * (phantom symbol, merged 2026-07-02). */
INCLUDE_ASM("build/cxx", BeamEffectDespawnEvent); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", InitScalableTimerEntity); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", OscillateScaleAndRotationTick); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", InitFadeMenuEntityWithChild); /* src/cxx/effects_made.cc */

/* Two-stage destructor for the fade-menu/oscillating-scale entity
 * (initialized by InitFadeMenuEntityWithChild). Stage 1: swap vtable to
 * OSCILLATING_SCALE_VTABLE (D_80010910 = the entity's own active vtable,
 * a no-op-looking but actually a destruction-safe normalization), then
 * tear down the child sub-entity at +0x1C by removing it from the render
 * list and freeing its allocation. Stage 2: swap to the final destroyed
 * vtable (TIMED_FADE_ENTITY_VTABLE = D_80010BC8) and conditionally free
 * the wrapper entity itself (flags & 1).
 *
 * Match recipe: write the intermediate vtable assignment on the line
 * BEFORE the RemoveFromRenderList call so cc1 folds the sw into jal's
 * delay slot. Access e->renderMarker twice (not via a cached local) so
 * cc1 emits two separate loads bracketing the function call as TARGET
 * does. */
INCLUDE_ASM("build/cxx", DestroyOscillatingScaleEntity); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", FadeAndExpireEntityTick); /* src/cxx/effects_basics.cc */

/* Fade-and-expire variant of the notifier quartet: guard byte at +0x24
 * (set by FadeAndExpireEntityTick when the fade completes). Formerly split
 * as "NotifyGameStateOneAlt2" (phantom symbol, merged 2026-07-02). */
INCLUDE_ASM("build/cxx", FadeExpireEntityDespawnEvent); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", HandleCollisionEvent0x1018); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", InitUniverseEnemaShockEntity); /* src/cxx/enema_shock.cc */

INCLUDE_ASM("build/cxx", ZOrderChangeAndTimerTick); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", HandleEventAndChangeZOrder); /* src/cxx/effects_made.cc */

INCLUDE_ASM("build/cxx", CreateFadeOverlayEntity); /* src/cxx/effects_made.cc */

/* Sister of DestroyOscillatingScaleEntity for the timed-fade overlay
 * entity (e.g. created by CreateFadeOverlayEntity). Same two-stage
 * destructor shape: tear down the child at +0x1C and free it, swap the
 * vtable to TIMED_FADE_ENTITY_VTABLE, then conditionally free the
 * wrapper. Only difference is the intermediate vtable: D_800108D0
 * (FADE_OVERLAY_VTABLE) instead of D_80010910. */
INCLUDE_ASM("build/cxx", DestroyTimedFadeEntity); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", EntityFadeInTickCallback); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010BA8); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010BA8_80038510); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", SetEffectWord90); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", SetRippleExpandPhase); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestroyWithFreeCallback1); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestroyWithFreeCallback2); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestroyWithFreeCallback3); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestroyWithFreeCallback4); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010A48); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010A68); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestroyResourceType4); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", SetColoredOverlayRGB); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", SetEffectByte58Value58); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", SetEntityHitboxHeight); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", SetEntityHitboxWidth); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", SetEffectByte58Value5D); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", SetEntityHitboxHeight_80038870); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", SetEntityHitboxWidth_80038878); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", SetLargeEffectValue1E7); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", ArmLargeEffectValue1E0); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010B28); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", GetEntityRenderMarker_800388F8); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010BA8_80038904); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", NopStub_80038968); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", NopStub_80038970); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010BC8); /* src/cxx/effects_basics.cc */

INCLUDE_ASM("build/cxx", FreeEntityNoTeardown_800389ac); /* src/cxx/effects_basics.cc */

/* .data migration (Phase 4): pooled-blob island carved to this TU's .o(.data). */
u8 D_8009B3A0[20] asm("D_8009B3A0") = {
    0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0xFF, 0xFF,
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00,
    0x00, 0x40, 0xFF, 0xFF,
};
u8 D_8009B3B4[20] asm("D_8009B3B4") = {
    0x10, 0x06, 0xCE, 0x09, 0x10, 0x06, 0xCE, 0x0A,
    0x10, 0x06, 0xCE, 0x0C, 0x10, 0x06, 0xCE, 0x00,
    0x10, 0x06, 0xCE, 0x18,
};
u8 D_8009B3C8[16] asm("D_8009B3C8") = {
    0x00, 0x04, 0x0A, 0x0E, 0x10, 0x0C, 0x06, 0x02,
    0x00, 0x04, 0x0A, 0x0E, 0x10, 0x0C, 0x06, 0x02,
};
