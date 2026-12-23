/*
 * A checkpoint: remembers where it is when the player walks into it.
 *
 * @const CheckpointFlagState_CheckAgain D_800A59B8
 * @const CheckpointFlagState_CheckFirst D_800A59C0
 */
#include "game.hh"
#include "events.hh"
struct Checkpoint : Entity {
    u8 p100[0x20], used, armed;             /* 120, 121 */
    void Tick() asm("CheckpointSwampTickCallback");
    void BaseTick() asm("DecorEntityTickWithOffscreenCheck");
    void Again() asm("CheckpointFlagState_CheckAgain");
    void First() asm("CheckpointFlagState_CheckFirst");
};
static inline void Remember(GameState *gs, Point at) { gs->spawnPoint = at; }
void Checkpoint::Tick() {
    if (CheckEntityBoxCollision(this, 2)) {
        if (armed && CollisionCheckWrapper(this, 2, EV_CHECKPOINT, 0)) {
            if (used) EntitySetState(this, (TickFn)&Checkpoint::Again);
            else EntitySetState(this, (TickFn)&Checkpoint::First);
            Point at;
            at.x = WorldX();
            at.y = WorldY();
            Remember(g_pGameState, at);
            g_pGameState->resumed = 1;
            used = 1;
            armed = 0;
        }
    } else armed = 1;
    BaseTick();
}
