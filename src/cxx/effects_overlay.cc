/*
 * The out-of-line copy of VRAMOverlay's destructor. effects.cc needs it inline,
 * and gcc then emits no separate copy, so it gets its own file.
 *
 * @symbol _vt.11VRAMOverlay D_80010B68
 * @symbol _._11VRAMOverlay  DestroyVRAMSlotEntity
 */
#include "game.hh"
#include "vram_overlay.hh"
VRAMOverlay::~VRAMOverlay() VRAM_OVERLAY_DTOR_BODY
