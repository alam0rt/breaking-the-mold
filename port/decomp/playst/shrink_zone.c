/* =============================================================================
 * shrink_zone.c  --  PC-port shrink-powerup enter/exit
 * =============================================================================
 * PlayerEnterShrinkZone / PlayerExitShrinkZone are mirror images: resolve the
 * entity's current world position through its move-callback FSM slots (so a
 * player riding a platform keeps the platform's frame of reference), set the
 * powerup scale, then re-express the position in the NEW scale's units --
 * (pos << 16) / scale -- and record the mode in PlayerState.
 *
 * Enter uses scale 0x8000 (half size, so the stored position doubles); exit
 * restores 0x10000 (1.0, position unchanged). Both must be implemented
 * together or the player never comes back out of a shrink zone.
 *
 * The FSM-slot dispatch the ROM inlines here is exactly GetEntityXPosition /
 * GetEntityYPosition (src/anim.c), so those are reused.
 *
 * Transcribed from asm/nonmatchings/playst/PlayerEnterShrinkZone.s (0x8006CCB4)
 * and PlayerExitShrinkZone.s (0x8006CE80). Level 18 segfaulted with these
 * stubbed.
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include "Game/entity.h"
#include "Game/player_state.h"

extern s16 GetEntityXPosition(Entity *e);   /* real C, src/anim.c */
extern s16 GetEntityYPosition(Entity *e);   /* real C, src/anim.c */

extern PlayerState *PLAYER_STATE_DATA asm("D_800A597C");

static void rescale_to(Entity *e, s32 scale) {
    e->worldX = GetEntityXPosition(e);
    e->worldY = GetEntityYPosition(e);

    e->scalePowerupX = scale;
    e->worldX = (s16)(((s32)e->worldX << 16) / e->scalePowerupX);
    e->scalePowerupY = scale;
    e->worldY = (s16)(((s32)e->worldY << 16) / e->scalePowerupY);
}

void PlayerEnterShrinkZone(Entity *e) {
    rescale_to(e, 0x8000);
    PLAYER_STATE_DATA->shrink_mode = 1;
}

void PlayerExitShrinkZone(Entity *e) {
    rescale_to(e, 0x10000);
    PLAYER_STATE_DATA->shrink_mode = 0;
}
