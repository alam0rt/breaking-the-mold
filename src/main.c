#include "common.h"
#include "functions.h"
#include "Game/game_state.h"
#include "globals.h"

/* PSX boot + main frame loop entry point (@ 0x800828B0).
 * Boot sequence: main_8008E6E0 (early init) -> SsUtReverbOn -> ResetCallback ->
 * LoadGameAssetLocations -> InitGraphicsSystem -> PadInit -> InitGeom ->
 * SetDispMask(1) -> FntLoad/FntOpen/SetDumpFnt (debug overlay) ->
 * initPlayerState -> InitGameState -> level/asset/movie name table build.
 * Frame loop: TickCDStreamBuffer -> PadRead+UpdateInputState (pads 1 & 2) ->
 * GameMode FSM dispatch (event_marker/event_callback @ +0x00..+0x04) ->
 * World_PlaceEntities -> WaitForVBlankIfNeeded -> RenderEntities -> DrawSync(0) ->
 * postRenderCallbackContext dispatch ((**(ctx+0x1C))(ctx,0)) -> DrawSync(0) ->
 * optional VSync stall when g_GameFlags & 6 -> ProcessDebugMenuInput ->
 * FlushDebugFontAndEndFrame (which performs the OT flush + buffer swap).
 *
 * SHELVED C draft (see docs/analysis/decomp-drafts/main.c). Annotator-assisted
 * decompilation got within ~7 instructions (frame size 0x30 vs 0x40, missing
 * s2/s3 register usage), but the mode-dispatch register allocation (s4=argOff,
 * s5=cb) is hard to coerce from cc1 without specific register pinning. */
/* Spans 0x800828B0..0x80082C10 (0x360). main() is an infinite loop, so its
 * (unreachable) register-restore epilogue at 0x80082BE8 was carved off by
 * splat as a bogus func_80082BE8 — re-absorbed by extending main's size. */
INCLUDE_ASM("build/cxx", main); /* src/cxx/main.cc */

/* Debug menu / level-select overlay -- runs once per frame at end-of-tick when
 * the global debug flag bit (g_GameFlags & 0x80) is set. Renders the level-name
 * list (g_DebugMenuItemNames[i] -> "sub 01".."sub 10") via FntPrint with a
 * selector arrow ("> " / "  "), handles up/down nav via the pad flags read
 * out of g_pCurrentInputState, and on Start (button bit 0x40) commits the
 * selection by stuffing the chosen level index into GameState.direct_level_load
 * (+0x148) via SetSequenceIndexByMode.
 *
 * See docs/analysis/prototype-debug-prints.md §5 for the global/struct naming
 * basis (this is the only intact debug HUD in retail). */
INCLUDE_ASM("build/cxx", ProcessDebugMenuInput); /* src/cxx/main.cc */

/* .data island 0x8009DAE0..0x8009DC40 (352B, cheat code table) migrated from asm. */
/* 22 cheat codes, each an 8-entry sequence of PSX pad button masks, matched
 * against the 8-button input buffer at GameState+0x17C. */
u16 CHEAT_CODE_TABLE[22][8] asm("D_8009DAE0") = {
    {0x4000, 0x0020, 0x0002, 0x0008, 0x0080, 0x0001, 0x0010, 0x8000},
    {0x0004, 0x0010, 0x4000, 0x0008, 0x0020, 0x2000, 0x1000, 0x0100},
    {0x0002, 0x0020, 0x0020, 0x4000, 0x0008, 0x0020, 0x2000, 0x1000},
    {0x4000, 0x0020, 0x1000, 0x0002, 0x8000, 0x0010, 0x0100, 0x0100},
    {0x0002, 0x0020, 0x0020, 0x4000, 0x8000, 0x0020, 0x2000, 0x4000},
    {0x0004, 0x0010, 0x4000, 0x8000, 0x0020, 0x0100, 0x0080, 0x2000},
    {0x8000, 0x0010, 0x2000, 0x4000, 0x0010, 0x0100, 0x0100, 0x0100},
    {0x0080, 0x0010, 0x0002, 0x8000, 0x0100, 0x0020, 0x0010, 0x2000},
    {0x0008, 0x8000, 0x0080, 0x0010, 0x0004, 0x0010, 0x0002, 0x0100},
    {0x0008, 0x8000, 0x1000, 0x0004, 0x0004, 0x0080, 0x2000, 0x0100},
    {0x0008, 0x2000, 0x0020, 0x0002, 0x0002, 0x0080, 0x2000, 0x0100},
    {0x0100, 0x0020, 0x1000, 0x8000, 0x4000, 0x1000, 0x4000, 0x0080},
    {0x0010, 0x0004, 0x0004, 0x0080, 0x2000, 0x0020, 0x0010, 0x4000},
    {0x1000, 0x0008, 0x0020, 0x2000, 0x2000, 0x0080, 0x0010, 0x8000},
    {0x0100, 0x8000, 0x0020, 0x0004, 0x0004, 0x0020, 0x0100, 0x0100},
    {0x0001, 0x8000, 0x0020, 0x0002, 0x4000, 0x0080, 0x0010, 0x4000},
    {0x0001, 0x0020, 0x0020, 0x8000, 0x0100, 0x0001, 0x1000, 0x4000},
    {0x4000, 0x2000, 0x0010, 0x0001, 0x1000, 0x8000, 0x0010, 0x0100},
    {0x0004, 0x0010, 0x8000, 0x4000, 0x0002, 0x0010, 0x8000, 0x0100},
    {0x8000, 0x0080, 0x0002, 0x0020, 0x0008, 0x4000, 0x0020, 0x0002},
    {0x0008, 0x8000, 0x0080, 0x0010, 0x0008, 0x8000, 0x0080, 0x0010},
    {0x4000, 0x0080, 0x0010, 0x4000, 0x4000, 0x0080, 0x0080, 0x2000},
};
