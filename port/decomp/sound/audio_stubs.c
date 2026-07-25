/* =============================================================================
 * audio_stubs.c  --  PC-port audio no-op stubs (SPU mixing deferred, Phase 3)
 * =============================================================================
 * Sound-effect playback is a Phase-3 work item (spu_sdl.c has the voice-state
 * surface but no ADPCM decode/mix yet). These return the documented failure/
 * neutral values so game logic proceeds silently.
 * ========================================================================== */
#include "common.h"


