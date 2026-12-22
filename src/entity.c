#include "common.h"

/* Entity constructor. Zeroes the 0x80 base header, installs the Destroyed +
 * PartialDestroy vtables, primes the four 16.16 scale fields at 0x50..0x64
 * to 1.0, and stores allocSize at +0x10. All Init* helpers chain here. */
INCLUDE_ASM("build/cxx", InitEntityStruct); /* src/cxx/entity_core.cc */

/* Entity destructor (base form). Flips vtable to PartialDestroy so broadcast
 * loops drop us, runs the sprite context's destroy callback with mode=3
 * (release the reserved PSX texture-VRAM slot), then the Destroyed vtable.
 * flags&1 returns the entity itself to the BLB heap. */
INCLUDE_ASM("build/cxx", FreeWithCallback); /* src/cxx/entity_basics.cc */

/* 16.16 fixed-point scaler installed by SetupEntityScaleCallbacks as the
 * entity's moveCallbackX FSM slot. Identity short-circuit at 1.0. */
INCLUDE_ASM("build/cxx", ScaleXByEntityScale); /* src/cxx/entity_basics.cc */

/* Y axis counterpart of ScaleXByEntityScale. */
INCLUDE_ASM("build/cxx", ScaleYByEntityScale); /* src/cxx/entity_basics.cc */

/* Translate an entity-local pixel to camera-space by adding the camera
 * offset. No scaling. Body is byte-identical to WorldToScreenX below. */
INCLUDE_ASM("build/cxx", GetWorldPositionX); /* src/cxx/entity_basics.cc */

/* Y axis counterpart of GetWorldPositionX. */
INCLUDE_ASM("build/cxx", GetWorldPositionY); /* src/cxx/entity_basics.cc */

/* NB: "Parallax" is a misnomer. These two scale the input value by the
 * entity's per-axis render scale at +0x58 (NOT the layer parallax scale at
 * +0x60), then add camera_x. Real background-layer parallax lives in
 * UpdateParallaxLayerPosition, which scales the camera by +0x60. */
INCLUDE_ASM("build/cxx", CalculateParallaxXOffset); /* src/cxx/entity_basics.cc */

/* Y-axis sibling of CalculateParallaxXOffsetAlt. Scales by +0x5C (entity
 * render scale, not parallax) then adds camera_y. */
INCLUDE_ASM("build/cxx", WorldToScreenYWithParallax); /* src/cxx/entity_basics.cc */

/* Allocate a 0x3C-byte sprite-render context on the BLB heap and reserve a
 * PSX texture-VRAM rectangle. Height is rounded up to a multiple of 4
 * because PSX GPU rectangle uploads must be 4 px aligned in Y. depth
 * selects TIM bit-depth (4/8/15bpp); flags carry CLUT info. */
INCLUDE_ASM("build/cxx", CreateEntityRenderContext); /* src/cxx/entity_basics.cc */

/* Lazy recompute via CalculateEntityScreenBounds then memcpy the four s16
 * bounds (X1,Y1,X2,Y2 = 8 bytes) into the caller's buffer. */
INCLUDE_ASM("build/cxx", GetEntityScreenBounds); /* src/cxx/entity_basics.cc */

/* Derives screenX1/Y1/X2/Y2 from worldXY + hitbox offsets/size. Each of
 * the four edges runs through the moveCallbackX/Y FSM (which is how a
 * moving platform transports its riders without touching their stored
 * positions). Sets boundsValid so per-frame repeats are cheap. */
INCLUDE_ASM("build/cxx", CalculateEntityScreenBounds); /* src/cxx/entity_anim.cc */

/* Render-AABB variant. Uses renderOffset/renderWidth/renderHeight and only
 * the facing/flipY flags - no moveCallback dispatch, no scale; the renderer
 * doesn't need to know about platform riding to draw. Output is
 * {x1,y1,x2,y2} (4 s16's), mirroring facing==1/flipY==1 about worldX/worldY
 * instead of adding the offset. */
INCLUDE_ASM("build/cxx", CalculateEntityRenderBounds); /* src/cxx/entity_basics.cc */

/* Set sprite horizontal flip. dir==2 toggles current value. Marks the
 * entity textureDirty because flipping is done at upload time by
 * mirroring the UVs. */
INCLUDE_ASM("build/cxx", SetEntityFacingDirection); /* src/cxx/entity_basics.cc */

/* Vertical flip counterpart to SetEntityFacingDirection (touches flipY at
 * +0x75). dir==2 toggles. Likely real name: SetEntityFlipY. */
INCLUDE_ASM("build/cxx", func_8001AAE4); /* src/cxx/entity_basics.cc */

/* True background-layer parallax: positions a layer entity by scaling
 * camera_x/y by the entity's parallax scale at +0x60/+0x64 - this is the
 * "background scrolls slower than the camera" effect. */
INCLUDE_ASM("build/cxx", UpdateParallaxLayerPosition); /* src/cxx/entity_anim.cc */

/* Texture-callback stub: clears textureDirty if set. Almost certainly an
 * entity-vtable texture-upload slot for objects that need to participate
 * in the texture pass without actually uploading anything (invisible
 * logic entities, mute emitters, etc.). */
INCLUDE_ASM("build/cxx", func_8001B344); /* src/cxx/entity_basics.cc */

/* AABB-vs-point hit test on the entity's current on-screen bounds.
 * Used by pickup gating, trigger zones, projectile-vs-target tests. */
INCLUDE_ASM("build/cxx", CheckPointInBox); /* src/cxx/entity_basics.cc */

/* AABB-vs-AABB overlap on the entity's screen bounds. m2c packed the two
 * corners into a struct because GCC 2.7.2 passes them in $a1/$a2 word
 * pairs; real callers pass four loose s16's. */
INCLUDE_ASM("build/cxx", CheckBoxOverlap); /* src/cxx/entity_basics.cc */

/* --- Broadcast collision family. Each walks a candidate list (player vs
 *     world, vs enemies, vs pickups...) and dispatches the per-entity
 *     collision FSM with a query box/point. --- */
INCLUDE_ASM("build/cxx", CollisionCheckWrapper); /* src/cxx/entity_basics.cc */

INCLUDE_ASM("build/cxx", EntityBroadcastBoxCollision); /* src/cxx/entity_basics.cc */

INCLUDE_ASM("build/cxx", CheckEntityPointCollisionWithOffsets); /* src/cxx/entity_core.cc */

INCLUDE_ASM("build/cxx", EntityBroadcastPointCollision); /* src/cxx/entity_core.cc */

/* Leaf primitive: pack (X1,Y1,X2,Y2) into two $a1/$a2 word pairs and call
 * the shared CheckBoxCollision AABB tester. */
INCLUDE_ASM("build/cxx", CheckEntityBoxCollision); /* src/cxx/entity_basics.cc */

/* --- Off-screen culling family. Variants:
 *     *OffScreen            : full XY test, moveCallback FSM + parallax scale
 *     *OffscreenLeft/Right/Y: single-axis test
 *     *Simple               : skip moveCallback (entity uses identity transform)
 *     IsPosition*           : raw coords, no entity (spawn-eligibility)
 *     ~16 px margin so just-off entities don't flicker visibility. --- */
/* IsEntityOffScreen: unit spans 0x8001B92C..0x8001BEC0 — absorbs former split symbols IsEntityOffscreenLeft, IsEntityOffscreenLeftSimple (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", IsEntityOffScreen); /* src/cxx/entity_anim.cc */

/* IsEntityOffScreenLeft: unit spans 0x8001BEC0..0x8001C09C — absorbs former split symbols IsEntityOffscreenRight, IsEntityOffscreenRightSimple (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", IsEntityOffScreenLeft); /* src/cxx/entity_core.cc */

INCLUDE_ASM("build/cxx", IsEntityOffScreenRight); /* src/cxx/entity_core.cc */

/* Y-axis full off-screen test: same X-and-Y render-bounds calc as
 * CalculateEntityRenderBounds (inlined, only the Y1 edge is used), routed
 * through the moveCallbackY FSM slot like TransformYCoord (inlined too),
 * minus camera_y scaled by scaleParallaxY (like PlayEntityPositionSound's
 * camX), compared against a BLB-heap-header field + 0x10 px margin.
 * Data-flow verified via m2c; closest draft kept in
 * nonmatchings/IsEntityOffScreenY/ (gitignored local scratch, --no-prune
 * import). Residual is a family of small diffs (phi-shape for the X-bounds
 * calc, FSM-slot register-pin interference with the unrelated earlier
 * bounds/camera code inflating live ranges) that individually mirror
 * techniques that worked elsewhere in this file (Quirk 6l, FSM_REG) but
 * don't compose cleanly here - best hand attempt hit ~50 residual
 * instructions out of 123. Permuter attempt pending. */
INCLUDE_ASM("build/cxx", IsEntityOffScreenY); /* src/cxx/entity_core.cc */

/* Reads g_pGameState->camera_scroll_speed (+0x11C). If 1.0 wipes the
 * moveCallback FSM (entity stays in identity space). Otherwise installs
 * ScaleX/YByEntityScale into moveCallbackX/Y, copies scroll_speed into
 * all four scale fields (0x50/0x54/0x58/0x5C), and pre-divides worldXY
 * by the scale so subsequent transforms round-trip. This is how the
 * zoom-camera boss levels keep entities positionally consistent. */
INCLUDE_ASM("build/cxx", SetupEntityScaleCallbacks); /* src/cxx/entity.cc */

/* Compute SPU stereo pan from the entity's screen X (relative to camera)
 * and fire a one-shot PlaySoundEffect. Heavily used by pickups/enemies
 * for "this object made a noise where it is". Pan = worldX routed through
 * the moveCallbackX FSM slot (same dispatch shape as TransformXCoord,
 * inlined here rather than called) minus the camera X scaled by
 * scaleParallaxX (true background-layer parallax, see
 * UpdateParallaxLayerPosition). */
INCLUDE_ASM("build/cxx", PlayEntityPositionSound); /* src/cxx/entity_basics.cc */

/* Caller-side prototype only (real definition in sound.c takes s16
 * panPos) - declaring it s32 here is what gets cc1 to truncate the pan
 * value and camX to s16 individually before subtracting (matching target);
 * an s16 prototype instead lets it defer to a single truncate-after-subtract,
 * which is mathematically identical mod 2^16 but 2 instructions short.
 * Bit pattern in the arg register is identical either way - MIPS o32 passes
 * both in a full word and SetVoicePanning only reads the low 16 bits. */

/* Same pan calc as PlayEntityPositionSound but updates SetVoicePanning on
 * an already-keyed SPU voice (voice handle in $a1; <0 skips). Used by
 * moving emitters that need live stereo follow - Shriney Guards, FINN
 * engine loop, etc. */
INCLUDE_ASM("build/cxx", UpdateEntitySoundPanning); /* src/cxx/entity_basics.cc */

/* Construct a sprite-entity skeleton: base entity + animation FSM hooked
 * up, but no sprite asset or VRAM slot claimed. Used by paths that drive
 * sprite state manually rather than via SetEntitySpriteId. */
INCLUDE_ASM("build/cxx", InitFullEntityWithAnimation); /* src/cxx/entity_basics.cc */

/* Main sprite-entity constructor. Chains InitEntityStruct, hooks
 * EntityUpdateCallback as the tick, then either AllocSpriteRenderContext
 * (animated) or AllocateSpriteContext (staticSpriteFlag set), and latches
 * the initial sprite via SetEntitySpriteId. Also applies the GameState
 * layer0 RGB tint to the sprite render context. */
INCLUDE_ASM("build/cxx", InitEntitySprite); /* src/cxx/entity_core.cc */

/* Sprite-entity constructor variant using CreateMultiFrameRenderContext
 * for sprites whose per-frame pixel size varies. Otherwise identical to
 * InitEntitySprite. */
INCLUDE_ASM("build/cxx", InitEntityWithSprite); /* src/cxx/entity_core.cc */

/* Resets the animation FSM (current/loop/target frame, divisor, direction,
 * sequence step). Called by every sprite-entity constructor. Data-flow,
 * field ordering (matches SpriteEntity exactly), and frame size (0x30,
 * PaddedSlotPair-sized scratch for the queued/active/exit CallbackSlot
 * clears) all match by hand. Residual is a pure instruction-scheduling
 * swap: the a1/a2 (allocSize/align) constant loads for the AllocateFromHeap
 * call land on the wrong side of the lui/lw g_pBlbHeapBase pair no matter
 * where a do{}while(0) fence goes or whether the args are named temps or
 * inline. decomp-permuter (nonmatchings/InitEntityAnimationState/, gitignored
 * local scratch — rebuild via `python3 tools/decomp-permuter/import.py
 * src/entity.c asm/nonmatchings/entity/InitEntityAnimationState.s`) plateaus
 * at score 120 (down from 240) on the same swap after ~3k random iterations. */
INCLUDE_ASM("build/cxx", InitEntityAnimationState); /* src/cxx/entity_core.cc */

/* SpriteEntity destructor. Adds main-RAM pixel decode buffer + sprite
 * asset (mode 4 = sprite-asset class on the heap) frees on top of the
 * VRAM-slot release + heap free that FreeWithCallback performs. */
INCLUDE_ASM("build/cxx", DestroyEntityAndFreeMemory); /* src/cxx/entity_basics.cc */

/* Allocate the main-RAM scratch buffer for sprite decode. Size pulled from
 * the sprite context's width*height (ctx[2]*ctx[3], the rounded VRAM
 * dimensions). Lets us decode one frame at a time instead of keeping every
 * frame resident in VRAM. */
INCLUDE_ASM("build/cxx", AllocateEntityPixelBuffer); /* src/cxx/entity_basics.cc */

/* Per-frame sprite-entity tick. Calls TickEntityAnimation, dispatches the
 * renderCallback FSM at +0x1C/+0x20, then if animChangeFlags has the
 * apply-now bits set, commits the pending sprite state via
 * ApplyPendingSpriteState (+ optionally UpdateSpriteFrameData). The
 * "request now, commit at one deterministic point" pattern keeps the
 * renderer from seeing half-updated state. */
INCLUDE_ASM("build/cxx", EntityUpdateCallback); /* src/cxx/entity.cc */

/* Apply the current frame's pivot delta to worldXY then reset the delta.
 * Direction respects facing/flipY so mirroring the art doesn't translate
 * the entity the wrong way. Keeps the entity rooted while its art slides
 * under it (classic "anchor point" frame metadata). */
INCLUDE_ASM("build/cxx", ApplyAnimationPositionOffsets); /* src/cxx/entity_basics.cc */

/* Reserve a VRAM slot and allocate the main-RAM pixel buffer sized to the
 * rounded VRAM dimensions (width * round_up_4(height)). */
INCLUDE_ASM("build/cxx", InitEntitySpriteAndPixelBuffer); /* src/cxx/entity_basics.cc */

/* Same VRAM-slot + main-RAM pixel buffer pattern as
 * InitEntitySpriteAndPixelBuffer but the sprite-render context is the one
 * embedded in the entity at +0x78 (InitSpriteContext fills it). */
INCLUDE_ASM("build/cxx", AllocSpriteRenderContext); /* src/cxx/entity_core.cc */

/* Multi-frame variant: VRAM context big enough to hold every frame of the
 * sprite at once. Used for sprites whose per-frame pixel size varies,
 * where allocating per-frame would thrash VRAM. */
INCLUDE_ASM("build/cxx", CreateMultiFrameRenderContext); /* src/cxx/entity_core.cc */

/* Bare sprite context with default state - no pixel buffer because static
 * sprites blit straight from the loaded asset. Used when InitEntitySprite
 * is called with staticSpriteFlag set. */
INCLUDE_ASM("build/cxx", AllocateSpriteContext); /* src/cxx/entity_basics.cc */
