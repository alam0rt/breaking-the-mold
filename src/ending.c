#include "common.h"

/* PlaySoundEffect actually returns the SPU channel index used (stored to
 * +0x150 in EndingCreditsDelayTick). functions.h declares it void; alias
 * here to capture v0. */

INCLUDE_ASM("build/cxx", EndingTickCallback); /* src/cxx/ending.cc */

INCLUDE_ASM("build/cxx", TriggerEndingSequence); /* src/cxx/ending.cc */

INCLUDE_ASM("build/cxx", EndingCreditsRevealTick); /* src/cxx/ending.cc */

/* Per-tick delay handler installed at the start of the ending-credits
 * sequence. Decrements the delay counter at +0x148 and, when it reaches
 * zero, replaces the entity's tick slot with EndingCreditsScrollTick
 * (marker 0xFFFF0000 via the stack-staged 8-byte block-copy idiom) and
 * kicks the scroll SFX. Always falls through to EndingTickCallback. */
INCLUDE_ASM("build/cxx", EndingCreditsDelayTick); /* src/cxx/ending_basics.cc */

/* Per-tick scroll handler installed once the delay elapses. Every 4 frames
 * (frame_counter % 4 == 0), advances scrollY by 1 until scrollCounter1
 * runs out, then swaps in EndingCreditsScrollTick2 for the second phase.
 * Always falls through to EndingTickCallback for the usual housekeeping. */
INCLUDE_ASM("build/cxx", EndingCreditsScrollTick); /* src/cxx/ending_basics.cc */

/* Phase 2 of the credits scroll (installed by EndingCreditsScrollTick once
 * its scrollCounter1 hits zero). Same shape as ScrollTick: every 4th frame
 * advance scrollY by 1 until scrollCounter2 runs out, then swap in
 * EndingCreditsCompleteTick. */
INCLUDE_ASM("build/cxx", EndingCreditsScrollTick2); /* src/cxx/ending_basics.cc */

/* Phase 3 / "complete" tick: every 4th frame, advances scrollY until
 * scrollCounter3 runs out, then stops the scroll-SFX voice, plays the
 * completion SFX (0x40023E30), sets flag149=1, and installs either
 * EndingTickCallback (if flag14C is set) or EndingCreditsFadeOutTick +
 * the fade-SFX (0x02990901) for the final fade-out phase. */
INCLUDE_ASM("build/cxx", EndingCreditsCompleteTick); /* src/cxx/ending_basics.cc */

/* Final fade-out tick: each frame, advances entity->worldX by a step
 * looked up from ENDING_FADE_STEP_TABLE indexed by fadeCounter, then
 * increments the counter. After 32 ticks (counter reaches 0x20), sets
 * flag149=1 and installs EndingTickCallback as the resting tick. */
INCLUDE_ASM("build/cxx", EndingCreditsFadeOutTick); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingEntityDestroyCallback_1E54); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingEntityDestroyCallback_1E74); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", GetEndingEntityStateValue_80079d74); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", SetEndingEntityStateValue_80079d80); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingEntityDestroyCallback); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingNoopCallback_80079dec); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingEntityDestroyCallback_2034); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingEntityDestroyCallback_2034_V2); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingEntityDestroyCallback_2034_V3); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingEntityDestroyCallback_2034_V4); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", GetEndingEntityStateValue_80079f84); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingNoopCallback_80079f90); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingNoopCallback_80079f98); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingNoopCallback_80079fa0); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingNoopCallback_80079fa8); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingEntityDestroyCallback_2034_V5); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingEntityDestroyCallback_208C); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingEntityDestroyCallback_20AC); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingNoopCallback_8007a0dc); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingNoopCallback_8007a0e4); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", EndingEntityDestroyCallback_20CC); /* src/cxx/ending_basics.cc */

INCLUDE_ASM("build/cxx", FreeEntityNoTeardown_8007a120); /* src/cxx/ending_basics.cc */

/* .data island 0x8009CBBC..0x8009CBDC (32B, ending fade-step ramp) migrated from asm. */
/* Symmetric per-frame fade-step ramp (byte-indexed), read as ENDING_FADE_STEP_TABLE. */
u8 ENDING_FADE_STEP_TABLE[32] asm("D_8009CBBC") = {
    0x01, 0x01, 0x01, 0x02, 0x04, 0x05, 0x05, 0x05,
    0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05,
    0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05,
    0x05, 0x05, 0x05, 0x04, 0x02, 0x01, 0x01, 0x01,
};
