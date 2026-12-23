#include "common.h"

/*
 * Pending-sprite-state setters for SpriteEntity.
 *
 * These two tiny helpers latch a new sprite-id / set of animation
 * flags into the SpriteEntity "pending" fields (0xBC..0xCB / 0xE0,
 * 0xF3..0xF5). The real animation update happens later inside
 * UpdateEntityRender @ 0x8001D988, which consumes the pending fields
 * and clears the dirty bits in animChangeFlags.
 *
 * Bits 0x004..0x100 of animChangeFlags are the per-pending "dirty"
 * bits set by the various Set* helpers in this file.
 */

/*
 * SetEntitySpriteId @ 0x8001D080
 *
 * Latch a new sprite-id. ORs 0x1FC into animChangeFlags - that is all
 * the "needs update" bits (sprite + currentFrame + loopFrame +
 * targetFrame + direction + loopFlag + animActive). pendingTargetFrame
 * is set to the literal 0xFFFF marker (sentinel meaning "use sprite
 * default"), pendingFrame / pendingLoopFrame to 0, pendingDirection
 * to 0, and the loop/active flags to 1.
 */
INCLUDE_ASM("build/cxx", SetEntitySpriteId); /* src/cxx/sprset_basics.cc */

/*
 * SetAnimationSpriteFlags @ 0x8001D0B0
 *
 * Latch a new sprite-id only - ORs just the 0x004 "sprite changed"
 * bit into animChangeFlags. Caller is expected to keep the existing
 * frame / loop / direction state untouched.
 */
INCLUDE_ASM("build/cxx", SetAnimationSpriteFlags); /* src/cxx/sprset_basics.cc */
