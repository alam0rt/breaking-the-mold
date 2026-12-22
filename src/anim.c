#include "common.h"

/* Pending-frame setter: queues `value` as the next animation frame index
 * and raises ANIM_CHG_FRAME (0x008) on animChangeFlags. The latched value
 * is committed into +0xDA currentFrame on the next entity tick by
 * ApplyPendingSpriteState. Bit 0x200 is cleared so the value is taken
 * as a literal index (not a callback-resolved key). */
INCLUDE_ASM("build/cxx", SetAnimationFrameIndex); /* src/cxx/anim_basics.cc */

/* Pending-frame setter, callback variant: same as SetAnimationFrameIndex
 * but also sets bit 0x200, telling ApplyPendingSpriteState to resolve
 * the stored value via FindFrameIndexByValue rather than using it as a
 * literal index. Lets gameplay code reference frames by symbolic tag. */
INCLUDE_ASM("build/cxx", SetAnimationFrameCallback); /* src/cxx/anim_basics.cc */

/* Writes pendingLoopFrame (+0xC4, flag ANIM_CHG_LOOP_FRAME 0x010). Queues
 * the frame the animation loops back to. If a sprite change is also queued
 * (bit 0x004), the value is mirrored into pendingFrame so the new sprite
 * starts at this loop point. Literal-index variant of SetAnimationLoopFrame. */
INCLUDE_ASM("build/cxx", SetAnimationLoopFrameIndex); /* src/cxx/anim_basics.cc */

/* Pending-loop-frame setter, callback variant: writes pendingLoopFrame
 * (+0xC4) and sets bits 0x410 (LOOP_FRAME | callback-lookup), so
 * ApplyPendingSpriteState resolves the value via callback. Mirrors the
 * sprite-change-primes-pendingFrame branch from SetAnimationLoopFrameIndex. */
INCLUDE_ASM("build/cxx", SetAnimationLoopFrame); /* src/cxx/anim_basics.cc */

/* Writes pendingTargetFrame (+0xC8, flag ANIM_CHG_TARGET_FRAME 0x020). Queues
 * the end/stop (target) frame for the current animation as a literal index
 * (-1 = last frame). Literal-index variant of SetAnimationSpriteCallback; NOT a
 * sprite-id setter (that is SetEntitySpriteId @0x8001D080, +0xBC/flag 0x004). */
INCLUDE_ASM("build/cxx", SetAnimationTargetFrameIndex); /* src/cxx/anim_basics.cc */

/* NB: name MISLEADING -- same pendingTargetFrame slot as SetAnimationTargetFrameIndex,
 * but with ANIM_CHG_TARGET_BY_VALUE (0x800) set so the stored value is
 * treated as a lookup key resolved via callback rather than a literal
 * frame index. Likely should be SetAnimationTargetFrameByValue. */
INCLUDE_ASM("build/cxx", SetAnimationSpriteCallback); /* src/cxx/anim_basics.cc */

/* Pending-anim-active setter: queues an on/off toggle for the animation
 * state machine (+0xF5 pendingAnimActive, flag ANIM_CHG_ANIM_ACTIVE 0x100).
 * When committed to +0xF2 animActive, TickEntityAnimation gates the
 * frame-advance loop on it. */
INCLUDE_ASM("build/cxx", SetAnimationActive); /* src/cxx/anim_basics.cc */

/* NB: name MISLEADING -- writes to pendingLoopFlag (+0xF4, flag
 * ANIM_CHG_LOOP_FLAG 0x080), the "loop animation on completion" toggle,
 * not any render flags. Likely should be SetAnimationLoopFlag. */
INCLUDE_ASM("build/cxx", EntitySetRenderFlags); /* src/cxx/anim_basics.cc */

/* Pending-direction setter (+0xF3 pendingDirection, flag
 * ANIM_CHG_DIRECTION 0x040). 0 = forward playback, 1 = reverse. */
INCLUDE_ASM("build/cxx", SetAnimationDirection); /* src/cxx/anim_basics.cc */

/* Per-entity animation tick. Gated by animActive (+0xF2); decrements
 * frameCountdown (+0xEE) and, on zero, fires the "anim complete" callback
 * (message 2) if currentFrame has reached targetFrame, otherwise calls
 * AdvanceAnimationFrame to step the frame and reloads metadata. First
 * stage of every sprite-entity's per-tick update, before
 * ApplyPendingSpriteState / UpdateSpriteFrameData. */
INCLUDE_ASM("build/cxx", TickEntityAnimation); /* src/cxx/entity_anim.cc */

/* Steps currentFrame (+0xDA) toward targetFrame (+0xDE) respecting
 * animDirection (+0xF0) and the animLoopFlag (+0xF1): when the target
 * is reached it returns to loopFrame (+0xDC) if looping is enabled,
 * otherwise stops. Wraps at the total frameCount boundary. The actual
 * frame-index integrator driving every sprite animation. */
INCLUDE_ASM("build/cxx", AdvanceAnimationFrame); /* src/cxx/anim_basics.cc */

/* Commit half of the request-now/apply-later animation pipeline. Walks
 * the bits set in animChangeFlags by the SetAnimation* setters and copies
 * each pending* field into its live counterpart (sprite id, frame, loop
 * frame, target frame, direction, loop flag, active). Resolves the
 * callback-lookup variants via FindFrameIndexByValue when bits
 * 0x200/0x400/0x800 are set, then clears animChangeFlags. */
INCLUDE_ASM("build/cxx", ApplyPendingSpriteState); /* src/cxx/entity_anim.cc */

/* Loads metadata for the now-current frame from the entity's frame
 * table at +0x78 (0x24 bytes/frame): per-frame width/height/duration,
 * render-bbox/hitbox deltas, frame timer reset, and the 16.16 per-frame
 * motion vectors frameMotionX/Y at +0xB4/+0xB8. Runs after
 * ApplyPendingSpriteState whenever the active frame changes. */
INCLUDE_ASM("build/cxx", UpdateSpriteFrameData); /* src/cxx/entity_anim.cc */

/* Main per-entity render+update routine (~3 KiB, the biggest function
 * in the unit). Drives the full sprite pipeline per tick:
 * TickEntityAnimation -> ApplyPendingSpriteState -> UpdateSpriteFrameData,
 * evaluates the world->screen transform with parallax and powerup/scale
 * factors, triggers RLE sprite decode when needed, and submits the
 * sprite primitive. Installed as the tick slot of every sprite entity's
 * vtable -- the heart of the per-frame render loop. */
INCLUDE_ASM("build/cxx", UpdateEntityRender); /* src/cxx/entity_anim.cc */

/* Flushes the entity's dirty CLUT (+0xF8, palette @ +0x7C) and dirty
 * texture (+0x76, pixel buffer @ +0xB0) to VRAM through the sprite render
 * context, skipping off-screen entities (unless force-rendered @ +0xFD)
 * and static sprites (+0xF7, which live in the shared sheet cache).
 * Called once per frame from each entity's render path. */
INCLUDE_ASM("build/cxx", UploadEntityTextureIfDirty); /* src/cxx/anim_basics.cc */

/* Searches the entity's frame-metadata table for the first frame whose
 * tag/key (word at +0x00 of each entry) equals `value`, returning its
 * index, or -1 if not found. When staticSpriteFlag (+0xF7) is set it
 * walks via GetSpriteFrameDataByIndex instead of indexing pFrameTable
 * directly. Used by ApplyPendingSpriteState to resolve the callback-
 * lookup variants of the pending-frame setters. */
INCLUDE_ASM("build/cxx", FindFrameIndexByValue); /* src/cxx/anim_basics.cc */

/* Begins playback of a scripted animation callback sequence. Zeroes
 * sequenceStep (+0xE2), records sequenceLength (+0xE4) and the table
 * pointer (+0x94), then dispatches the first entry via
 * StepAnimationSequence. Used for death/transformation/cutscene scripts
 * where a single state plays a series of [marker, fn] entries in turn. */
INCLUDE_ASM("build/cxx", StartAnimationSequence); /* src/cxx/anim_basics.cc */

/* Advances the active animation sequence: drains any pending exit/
 * finalizer hook (+0xA8), copies the current sequence-table entry into
 * the active-state slot (+0xA0/+0xA4), invokes it, then bumps
 * sequenceStep. When the sequence completes the table pointer at +0x94
 * is cleared. */
INCLUDE_ASM("build/cxx", StepAnimationSequence); /* src/cxx/entity_core.cc */

/* Per-tick dispatcher for an entity's state-machine callback queue.
 * Promotes the queued slot at +0x98 into the active slot at +0xA0,
 * steps an active sequence via StepAnimationSequence, runs the current
 * activeStateCallback, and dispatches the exit/finalizer hook at +0xA8
 * around state changes. The actual driver for every sprite-entity FSM. */
INCLUDE_ASM("build/cxx", EntityProcessCallbackQueue); /* src/cxx/entity_core.cc */

/* Replaces the entity's current state with a new [marker, fn] pair.
 * Dispatches and clears the existing exit/finalizer hook (+0xA8) first;
 * if that hook didn't itself install another state, clears the sequence
 * and queued slots, installs the new pair at +0xA0/+0xA4, and immediately
 * dispatches the new state-enter handler. The primary state-transition
 * primitive used by player FSM, enemy AI, bosses, menus, and pickups
 * (heavily called -- 189 refs from 146 callers). */
INCLUDE_ASM("build/cxx", EntitySetState); /* src/cxx/anim.cc */

/* Run the old exit hook before overwriting either word. Volatile parameters
 * keep the replacement pair in the incoming argument slots across the call. */
INCLUDE_ASM("build/cxx", EntitySetCallback); /* src/cxx/anim_basics.cc */

/* Constructor for a "standard" (large, >128x128) parallax background
 * layer entity. Initializes the entity header, allocates a tilemap
 * rendering context via InitTilemapLayerRendering, installs
 * UpdateParallaxScrollWithWrap_Standard as the per-frame tick, and wires
 * up the EntityVtable_ResourceType1 destructor slot. */
INCLUDE_ASM("build/cxx", InitLayerRenderContext_Standard); /* src/cxx/anim_layers.cc */

/* Destructor for entities backed by a multi-allocation resource bundle
 * (sprite/anim/CLUT pack at +0x1C). Calls FreeMultiAllocResource, walks
 * the destruction-chain vtables (ResourceType1 -> Destroyed), and
 * optionally frees the entity body from the BLB heap when flag bit 0 is
 * set. Installed in the destroy slot of the standard layer vtable. */
INCLUDE_ASM("build/cxx", EntityDestructor_FreeMultiAlloc); /* src/cxx/anim_layers.cc */

/* Per-frame tick for "standard" parallax background layers. Reads camera
 * X from g_pGameState, multiplies by the layer's scroll factor, advances
 * a scroll accumulator with horizontal wrap-around, and re-blits the
 * visible tiles for the new scroll position. */
INCLUDE_ASM("build/cxx", UpdateParallaxScrollWithWrap_Standard); /* src/cxx/anim_layers.cc */

/* Constructor for a "medium" (<=128x128) parallax background layer.
 * Same overall shape as InitLayerRenderContext_Standard but allocates
 * the medium sprite-context size and installs
 * UpdateParallaxScrollWithWrap_Medium as the tick callback. */
INCLUDE_ASM("build/cxx", InitLayerRenderContext_Medium); /* src/cxx/anim_layers.cc */

/* Destructor for ResourceType2-backed entities. Mirrors
 * EntityDestructor_FreeMultiAlloc but calls FreeResourceType2 on the
 * resource pointer at +0x1C. Installed in the destroy slot of the medium
 * layer vtable. */
INCLUDE_ASM("build/cxx", EntityDestructor_FreeResourceType2); /* src/cxx/anim_layers.cc */

/* Medium-layer counterpart to UpdateParallaxScrollWithWrap_Standard. */
INCLUDE_ASM("build/cxx", UpdateParallaxScrollWithWrap_Medium); /* src/cxx/anim_layers.cc */

/* Constructor for a "small" (<=64x64) parallax background layer.
 * Installs UpdateParallaxScrollWithWrap_Small as the tick callback. */
INCLUDE_ASM("build/cxx", InitLayerRenderContext_Small); /* src/cxx/anim_layers.cc */

/* Destructor for ResourceType3-backed entities. Calls FreeResourceType3
 * on the resource pointer at +0x1C; installed in the destroy slot of
 * the small layer vtable. */
INCLUDE_ASM("build/cxx", EntityDestructor_FreeResourceType3); /* src/cxx/anim_layers.cc */

/* Small-layer counterpart to UpdateParallaxScrollWithWrap_Standard. */
INCLUDE_ASM("build/cxx", UpdateParallaxScrollWithWrap_Small); /* src/cxx/anim_layers.cc */

/* Constructor for an animated foreground sprite-layer entity (the
 * scrolling sprite strips: clouds, boats, banners, etc.). Allocates a
 * ResourceType4-backed entity, installs EntityTick_AnimationFrameAdvance
 * as the tick callback, then bootstraps the first frame by copying frame
 * metadata into +0x24..+0x2F. */
INCLUDE_ASM("build/cxx", InitLayerScrollContext); /* src/cxx/anim_layers.cc */

/* Destructor for ResourceType4 (animated sprite-layer) entities. Frees
 * the sprite-render allocation at +0x20 directly through the BLB heap
 * (no per-resource cleanup hook), then vtable-swaps to Destroyed and
 * optionally frees the entity body. */
INCLUDE_ASM("build/cxx", FreeResourceType4); /* src/cxx/anim_layers.cc */

/* Per-frame tick for animated sprite layers (resources using the +0x1C
 * frame table). Decrements the per-frame timer at +0x31; on rollover,
 * advances the +0x30 frame index, fires the "anim complete" callback
 * (message 2) when the new slot is empty, then reloads +0x24..+0x2B
 * from the selected frame. The callback can replace the frame table. */
INCLUDE_ASM("build/cxx", EntityTick_AnimationFrameAdvance); /* src/cxx/anim_basics.cc */

/* Per-frame screen-position update for sprite-layer entities. If the
 * +0x20 render context exists and the +0x32 "fixed" flag is set,
 * the position is relative to the screen; otherwise it is relative to the
 * camera. */
INCLUDE_ASM("build/cxx", UpdateEntityScreenPosition); /* src/cxx/anim_layers.cc */

/* Constructor for the platformer PlayerEntity (the 0x3E8/0x44C alloc).
 * Runs the base Entity init, clears the sprite sub-struct,
 * InitEntityAnimationState's it, allocates the sprite/render context
 * with the well-known player sprite ID 0x21842018 (cf. physics-constants),
 * installs EntityUpdateCallback as the per-frame tick, and wires the
 * moveCallbackX/Y FSM slots to GetWorldPositionX/Y. */
INCLUDE_ASM("build/cxx", InitPlayerEntity); /* src/cxx/entity_core.cc */

/* Runs the entity's moveCallbackX (+0x24/+0x28) and moveCallbackY
 * (+0x2C/+0x30) FSM slots in turn to transform (x, y) into world
 * coordinates, then samples the tile attribute at the transformed point
 * via GetTileAttributeAtPosition. The "what tile am I standing on / about
 * to hit" query used by player physics, bounce detection, and enemy
 * ground checks. */
INCLUDE_ASM("build/cxx", EntityApplyMovementCallbacks); /* src/cxx/anim.cc */

/* Composite destructor for entities that own both a sprite/pixel
 * buffer (+0xB0) and a child entity reference (+0x34). Frees the pixel
 * buffer, frees the +0x90 frame-table allocation, then dispatches the
 * child's own destructor through its vtable before vtable-swapping self
 * to Destroyed and optionally freeing the entity body. Used by the
 * player entity and other sprite-with-shadow / sprite-with-halo setups. */
INCLUDE_ASM("build/cxx", EntityDestructor_FreeWithChildRef); /* src/cxx/anim_basics.cc */

/* The setters of the three tile-layer classes (standard, medium, small), all
 * alike. They are inlined in InitLayersAndTileState, which copies the values
 * from the level's LayerEntry (+0x10..+0x1D); these copies are never called.
 * Which set belongs to which class is not known. */

/* Comes just before the three sets; its own class is not known. */
INCLUDE_ASM("build/cxx", GetObjectField20); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerReverseScrollY); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerReverseScrollX); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerAutoScrollSpeedY); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerAutoScrollSpeedX); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerScrollFactorY); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerScrollFactorX); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", GetLayerField1C); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerReverseScrollY_80020124); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerReverseScrollX_8002012c); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerAutoScrollSpeedY_80020134); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerAutoScrollSpeedX_8002013c); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerScrollFactorY_80020144); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerScrollFactorX_8002014c); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", GetLayerField1C_80020154); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerReverseScrollY_80020160); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerReverseScrollX_80020168); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerAutoScrollSpeedY_80020170); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerAutoScrollSpeedX_80020178); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerScrollFactorY_80020180); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", SetLayerScrollFactorX_80020188); /* src/cxx/anim_basics.cc */

INCLUDE_ASM("build/cxx", GetLayerField1C_80020190); /* src/cxx/anim_basics.cc */

/* Getter: returns the entity's decoded pixel buffer pointer (+0xB0
 * pPixelBuffer). Used by render code to access the RLE-decoded bitmap. */
INCLUDE_ASM("build/cxx", GetEntityPixelBuffer); /* src/cxx/anim_basics.cc */

/* Setter: u8 -> entity+0xF6 (visibility byte, 0 = visible).
 * The render-time "hide this entity this frame" toggle. */
INCLUDE_ASM("build/cxx", SetEntityHidden); /* src/cxx/anim_basics.cc */

/* Installs an 8-byte [marker, fn] pair into the queued-state slot at
 * SpriteEntity+0x98 (queuedStateMarker/queuedStateCallback). Promoted
 * into the active slot by EntityProcessCallbackQueue on the next tick. */
INCLUDE_ASM("build/cxx", QueueEntityStateCallback); /* src/cxx/anim_basics.cc */

/* Getter: returns currentFrame at +0xDA (the active animation frame
 * index). The "what frame am I on" query for gameplay logic. */
INCLUDE_ASM("build/cxx", GetEntityCurrentFrame); /* src/cxx/anim_basics.cc */

/* Getter: returns currentSpriteId at +0xCC (the active sprite-bank hash). */
INCLUDE_ASM("build/cxx", GetEntityCurrentSpriteId); /* src/cxx/anim_basics.cc */

/* Getter: returns targetX at +0x70. */
INCLUDE_ASM("build/cxx", GetEntityTargetX); /* src/cxx/anim_basics.cc */

/* Getter: returns targetY at +0x72. */
INCLUDE_ASM("build/cxx", GetEntityTargetY); /* src/cxx/anim_basics.cc */

/* Setter: u16 -> entity+0x72 (targetY). */
INCLUDE_ASM("build/cxx", SetEntityTargetY); /* src/cxx/anim_basics.cc */

/* Getter: returns scalePowerupY at +0x5C (16.16 fixed-point shrink/grow
 * Y scale). */
INCLUDE_ASM("build/cxx", GetEntityScalePowerupY); /* src/cxx/anim_basics.cc */

/* Getter: returns scalePowerupX at +0x58 (16.16 fixed-point shrink/grow
 * X scale). */
INCLUDE_ASM("build/cxx", GetEntityScalePowerupX); /* src/cxx/anim_basics.cc */

/* Setter: s32 -> entity+0x5C (scalePowerupY). */
INCLUDE_ASM("build/cxx", SetEntityScalePowerupY); /* src/cxx/anim_basics.cc */

/* Setter: s32 -> entity+0x58 (scalePowerupX). */
INCLUDE_ASM("build/cxx", SetEntityScalePowerupX); /* src/cxx/anim_basics.cc */

/* Setter: writes the same scalar to both scalePowerupX (+0x58) and
 * scalePowerupY (+0x5C) -- uniform powerup scale. */
INCLUDE_ASM("build/cxx", SetEntityScalePowerupUniform); /* src/cxx/anim_basics.cc */

/* Getter: returns scaleRender2 at +0x54 (secondary render scale). */
INCLUDE_ASM("build/cxx", GetEntityScaleRender2); /* src/cxx/anim_basics.cc */

/* Getter: returns scaleRender at +0x50 (primary render scale). */
INCLUDE_ASM("build/cxx", GetEntityScaleRender); /* src/cxx/anim_basics.cc */

/* Setter: s32 -> entity+0x54 (scaleRender2). */
INCLUDE_ASM("build/cxx", SetEntityScaleRender2); /* src/cxx/anim_basics.cc */

/* Setter: s32 -> entity+0x50 (scaleRender). */
INCLUDE_ASM("build/cxx", SetEntityScaleRender); /* src/cxx/anim_basics.cc */

/* Setter: writes the same scalar to both scaleRender (+0x50) and
 * scaleRender2 (+0x54) -- uniform render scale. */
INCLUDE_ASM("build/cxx", SetEntityScaleRenderUniform); /* src/cxx/anim_basics.cc */

/* Getter: returns flipY at +0x75. */
INCLUDE_ASM("build/cxx", GetEntityFlipY); /* src/cxx/anim_basics.cc */

/* Getter: returns facing at +0x74 (0 = right, 1 = left). */
INCLUDE_ASM("build/cxx", GetEntityFacing); /* src/cxx/anim_basics.cc */

/* No-op callback that returns 0. Installed in unused FSM slots (event
 * handler, state callbacks) so dispatch sites can call unconditionally
 * without a null check. Default eventCallback for freshly initialised
 * entities. */
INCLUDE_ASM("build/cxx", StubReturnZero); /* src/cxx/anim_basics.cc */

/* Atomic position setter: writes worldX (+0x68) and worldY (+0x6A) in
 * one call. */
INCLUDE_ASM("build/cxx", SetEntityWorldPosition); /* src/cxx/anim_basics.cc */

/* Setter: s16 -> entity+0x6A (worldY). */
INCLUDE_ASM("build/cxx", SetEntityWorldY); /* src/cxx/anim_basics.cc */

/* Setter: s16 -> entity+0x68 (worldX). */
INCLUDE_ASM("build/cxx", SetEntityWorldX); /* src/cxx/anim_basics.cc */

/* In-place scales a screen-space Vec4s16 (x,y,w,h) by the entity's
 * powerup-scale fractions: x/w divided by scalePowerupX (+0x58),
 * y/h divided by scalePowerupY (+0x5C). The (val << 16) / scale pattern
 * is the inverse of a 16.16 multiply. Used to project a sprite
 * rectangle into a shrunken/grown bounding box. */
INCLUDE_ASM("build/cxx", ScaleRectByEntityPowerup); /* src/cxx/anim_basics.cc */

/* Inverse-scale a single Y coordinate by scalePowerupY (+0x5C). */
INCLUDE_ASM("build/cxx", InverseScaleYByEntityPowerup); /* src/cxx/anim_basics.cc */

/* Inverse-scale a single X coordinate by scalePowerupX (+0x58). */
INCLUDE_ASM("build/cxx", InverseScaleXByEntityPowerup); /* src/cxx/anim_basics.cc */

/* Copies 8 bytes from src+0x38 into dst -- the render-bounds block
 * (renderOffsetX/Y + renderWidth/Height). Returns dst. "Snapshot the
 * sprite's render bbox" helper. */
INCLUDE_ASM("build/cxx", CopyEntityRenderBounds); /* src/cxx/anim_basics.cc */

/* The public "where is this entity Y" query. Dispatches through the
 * moveCallbackY FSM slot (+0x2C/+0x30) so the answer respects any
 * platform-rider / transform callbacks installed on the entity; falls
 * back to the raw worldY (+0x6A) if no callback is installed. Adds the
 * marker low s16 as an offset before calling. Same FSM-slot dispatch +
 * register-pin match as TransformYCoord, but val is the loaded worldY. */

INCLUDE_ASM("build/cxx", GetEntityYPosition); /* src/cxx/anim_basics.cc */

/* The public "where is this entity X" query. Mirror of GetEntityYPosition
 * over the moveCallbackX FSM slot (+0x24/+0x28); returns the raw worldX
 * (+0x68) when no callback is installed. */
INCLUDE_ASM("build/cxx", GetEntityXPosition); /* src/cxx/anim_basics.cc */

/* Getter: returns worldY at +0x6A (raw, no callback dispatch). */
INCLUDE_ASM("build/cxx", GetEntityWorldYRaw); /* src/cxx/anim_basics.cc */

/* Getter: returns worldX at +0x68 (raw, no callback dispatch). */
INCLUDE_ASM("build/cxx", GetEntityWorldXRaw); /* src/cxx/anim_basics.cc */

/* Getter: returns spriteContext at +0x34 (entity's BasicEntity render
 * context, i.e. the +0x10-byte sprite buffer used by the renderer). */
INCLUDE_ASM("build/cxx", GetEntitySpriteContext); /* src/cxx/anim_basics.cc */

/* Installs an 8-byte [marker, fn] pair into the moveCallbackY FSM slot
 * at entity+0x2C/+0x30. Subsequent GetEntityYPosition / TransformYCoord
 * calls will route through this callback. */
INCLUDE_ASM("build/cxx", SetEntityMoveCallbackY); /* src/cxx/anim_basics.cc */

/* Y-coordinate transformer. Dispatches an arbitrary Y value through the
 * moveCallbackY FSM slot (+0x2C/+0x30) and returns the transformed value;
 * if no callback is installed, returns the input unchanged. Used by
 * collision/render code to project an arbitrary Y into the entity's
 * local space (e.g. platform-rider offset).
 *
 * Same FSM-slot dispatch shape as InvokeEntityRenderCallback, matched with the
 * same register-pinning trick: `fn` pinned to $a2 (call's fn home), `ft` pinned
 * to $t1 (the then-branch slot fn that relays into $a2 via a delay-slot move),
 * a volatile barrier on `ft` to block the coalesce, and a separate `s16 s = m;`
 * to route the survivor through $v0. The 2-arg callback signature
 * (s16 (*)(u8*, s16)) and the s16 passthrough/return are the only differences. */
INCLUDE_ASM("build/cxx", TransformYCoord); /* src/cxx/anim_basics.cc */

/* Installs an 8-byte [marker, fn] pair into the moveCallbackX FSM slot
 * at entity+0x24/+0x28. Counterpart to SetEntityMoveCallbackY for the X axis. */
INCLUDE_ASM("build/cxx", SetEntityMoveCallbackX); /* src/cxx/anim_basics.cc */

/* X-coordinate transformer; mirror of TransformYCoord over the
 * moveCallbackX FSM slot (+0x24/+0x28). Same register-pinning match recipe. */
INCLUDE_ASM("build/cxx", TransformXCoord); /* src/cxx/anim_basics.cc */

/* Installs an 8-byte [marker, fn] pair into the renderCallback FSM slot
 * at entity+0x1C/+0x20. The function called by
 * InvokeEntityRenderCallback / the render-list walker each frame. */
INCLUDE_ASM("build/cxx", SetEntityRenderCallbackSlot); /* src/cxx/anim_basics.cc */

/* Dispatches the entity's render callback through the FSM slot at
 * +0x1C/+0x20: resolves the marker (direct call or slot-table entry),
 * adjusts the entity pointer by the encoded offset, and invokes the
 * stored fn. The per-frame "draw this entity" entry point. */
/* MATCHED. This is a 4-ARGUMENT FORWARDER (not the 1-arg `fn(entity)` Ghidra
 * shows): a2/a3 are live inputs forwarded to the resolved callback. The match
 * required forcing the register-coloring that cc1's allocator wouldn't pick on
 * its own:
 *   - `fn` pinned to $a1 (call's fn-pointer home), `ft` pinned to $a3 (the
 *     then-branch slot-table fn that relays into $a1).
 *   - the empty `volatile` asm barrier on `ft` keeps it live past its def so
 *     the coalescer can't merge it away — this forces the `move $a1,$a3` relay
 *     in the `j` delay slot instead of a direct load into $a1.
 *   - the separate `s16 s = m;` copy reproduces the survivor routed through
 *     $v0 first (`move $v0,$a1; move $t0,$v0`) rather than straight to $t0. */
INCLUDE_ASM("build/cxx", InvokeEntityRenderCallback); /* src/cxx/anim_basics.cc */

/* Getter: returns the low 16 bits of moveMarkerY at +0x2C as u16
 * (the FSM marker's offset half). */
INCLUDE_ASM("build/cxx", GetEntityMoveMarkerYOffset); /* src/cxx/anim_basics.cc */

/* Empty function (jr ra / nop). Acts as a no-op tick/event slot;
 * compiled body intentionally bare so dispatch sites that always call
 * the slot have a safe default. */
INCLUDE_ASM("build/cxx", NopStub_800207d4); /* src/cxx/anim_basics.cc */

/* Empty function (jr ra / nop). Second of two no-op default slots
 * adjacent in the rom; likely installed in a different vtable entry. */
INCLUDE_ASM("build/cxx", NopStub_800207dc); /* src/cxx/anim_basics.cc */

/* Minimal entity destructor: swap the vtable at +0x18 to Destroyed and,
 * if flag bit 0 is set, free the body via FreeEntityNoTeardown_80020818.
 * Used by entities that hold no owned resources beyond their own struct
 * (HUD helpers, particle slots, etc.). */
INCLUDE_ASM("build/cxx", EntityDestructor_Simple); /* src/cxx/anim_basics.cc */

/* Thin shim around FreeFromHeap(g_pBlbHeapBase, entity, 0, 0). The
 * `size` arg is ignored -- naming reflects that it doesn't run any
 * destructor chain, just releases the bytes. Tail end of
 * EntityDestructor_Simple and friends. */
INCLUDE_ASM("build/cxx", FreeEntityNoTeardown_80020818); /* src/cxx/anim_basics.cc */
