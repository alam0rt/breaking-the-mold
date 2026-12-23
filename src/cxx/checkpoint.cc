/*
 * A checkpoint: remembers where it is when the player walks into it.
 *
 * @const CheckpointFlagState_CheckAgain D_800A59B8
 * @const CheckpointFlagState_CheckFirst D_800A59C0
 */
#include "game.hh"
#include "events.hh"
#include "pickup.hh"
static inline void Remember(GameState *gs, Point at) { gs->spawnPoint = at; }
void CheckpointFlag::Tick() {
    if (CheckEntityBoxCollision(this, 2)) {
        if (armed && CollisionCheckWrapper(this, 2, EV_CHECKPOINT, 0)) {
            if (reached) EntitySetState(this, (TickFn)&CheckpointFlag::CheckAgain);
            else EntitySetState(this, (TickFn)&CheckpointFlag::CheckFirst);
            Point at;
            at.x = WorldX();
            at.y = WorldY();
            Remember(g_pGameState, at);
            g_pGameState->resumed = 1;
            reached = 1;
            armed = 0;
        }
    } else armed = 1;
    Pickup::Tick();
}
