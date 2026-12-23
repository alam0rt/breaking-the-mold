#include "common.h"
#include "Game/entity.h"

extern void PlayerStateInit_HurtKnockbackDownRight();
extern void PlayerStateInit_HurtKnockbackDown();
extern void PlayerStateInit_HurtKnockbackDownLeft();
extern void PlayerStateInit_HitKnockbackRight();
extern void PlayerStateInit_HitKnockbackLeft();
extern void PlayerStateInit_HurtKnockbackUpRight();
extern void PlayerStateInit_HurtKnockbackUp();
extern void PlayerStateInit_HurtKnockbackUpLeft();
extern void PlayerStateInit_ReturnToPhartHeadBody();
extern void PlayerState_Death();
extern void PlayerStateInit_CrouchSlide();
extern void PlayerStateInit_DebugCamera();
extern void PlayerState_DeathStart();
extern void PlayerState_PlayRandomIdleAnimation();
extern void PlayerState_IdleLookAround();
extern void PlayerStateInit_Jump();
extern void PlayerState_LevelExitTeleporter();
extern void PlayerStateInit_EnterLevel();
extern void PlayerStateInit_ButtBounce();
extern void PlayerStateInit_RunStartFromTurn();
extern void PlayerStateInit_PhoenixHand();
extern void PlayerStateInit_PhartHead();
extern void UniverseEnemaActivate();
extern void PlayerStateInit_SuperWillie();
extern void PlayerStateInit_ShootStanding();
extern void PlayerStateInit_ContinueShootJumping();
extern void PlayerStateInit_ContinueShootRunning();
extern void PlayerStateInit_RunStart();
extern void PlayerStateInit_Turn();
extern void PlayerStateInit_PushWall();
extern void PlayerStateInit_ContinueShootDucking();
extern void PlayerStateInit_DuckDown();
extern void PlayerStateInit_ShootRunning();
extern void PlayerStateInit_ContinueShootStandingFromRun();
extern void PlayerStateInit_RunStop();
extern void PlayerStateInit_RunFast();
extern void PlayerStateInit_Run();
extern void PlayerStateInit_PushWallRelease();
extern void PlayerStateInit_ShootJumping();
extern void PlayerStateInit_ChuteOpen();
extern void PlayerStateInit_ChuteClose();
extern void PlayerStateInit_ChuteTurn();
extern void PlayerStateInit_ShootDucking();
extern void PlayerStateInit_DuckTurn();
extern void PlayerStateInit_ContinueShootStandingFromDuck();
extern void PlayerStateInit_DuckGetUp();
extern void PlayerStateInit_JumpOffPole();
extern void PlayerStateInit_ClimbPoleUp();
extern void PlayerStateInit_ClimbPoleDown();
extern void PlayerStateInit_ClimbPoleStop();
extern void PlayerStateInit_Elevator();
extern void PlayerStateInit_ClimbPoleLand();
extern void PlayerState_LandingFromRide();
extern void PlayerStateInit_ContinueShootStandingFromAir();
extern void PlayerStateInit_Land();
extern void PlayerStateInit_ClimbPoleFall();
extern void PlayerState_UpdateTPageAndHideHalo();
extern void PlayerState_ClearShooting();
extern void PlayerState_StopSoundAndClear();
extern void PlayerState_ClearBounceFlag();
extern void PlayerState_ClearBounceAndShooting();
extern void PlayerState_TransitionToLevelExit();
extern void PlayerState_LevelExitComplete();
extern void PlayerDestroyVoiceCallback();
extern void PlayerState_RemoveAttachedEntity();
extern void PlayerState_PhartHeadComplete();
extern void UniverseEnemaKillAllEnemies();
extern void PlayerState_SuperWillieComplete();
extern void PlayerCallback_RestoreNormalHitbox();
extern void FinnSubState_SetIdleSpriteAndPause();
extern void FinnSubState_AnimateAndQueueIdle();
extern void FinnSubState_FaceRightAndAnimate();

INCLUDE_ASM("build/cxx", PlayerProcessBounceCollision); /* src/cxx/player_states.cc */

INCLUDE_ASM("build/cxx", PlayerClearClimbPoleTackOn); /* src/cxx/playst_basics.cc */

/* On release of the entity the player is interacting with (interactEntity),
 * fires that entity's FSM event handler with event 0x1005 ("released").
 * Decodes the standard marker+callback pair (eventMarker/eventCallback at
 * +0x8/+0xC): hi==0 -> no handler; hi<0 -> call eventCallback directly at
 * (entity + lo); hi>0 -> index an 8-byte slot table at *(entity + (s16)fn) by
 * hi, calling slot.fn at (entity + lo + slot.arg). The reported velocity is
 * the player's Y velocity, halved when the shrink powerup (scale 0x8000) is
 * active. Clears interactEntity afterward.
 *
 * FSM-slot dispatch t-reg family (see Game/fsm_dispatch.h): held pinned $a0
 * (folds the final held+xOff into the callback's first arg), fn/$t2 home with
 * $t1 relay, separate s16 survivor copy (a1->v0->a3), and an in-place
 * `vel = (s16)vel` truncation statement (target schedules it before the
 * marker test, so it cannot be a cast at the call). */
INCLUDE_ASM("build/cxx", PlayerNotifyEntityRelease); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerProcessTileCollision); /* src/cxx/player_zones.cc */

/* Fires one player shot. Called on the SHOOT_PROJECTILE animation event. X is
 * offset +/-0x14 by facing, Y by shotOffsetY. The projectile sprite is
 * SQ_PROJECTILE_NORMAL_BALL, or SQ_KLAY_EXPLODE_HEAD with the "Fire Klaymen's
 * Heads" cheat. Consumes one green bullet (PlayerState+0x13). */
INCLUDE_ASM("build/cxx", PlayerFireProjectile); /* src/cxx/playst.cc */

/* Spawns the shot's muzzle flash (sprite SQ_FX_SHOOT_NORMAL) at the gun position.
 * The puff's X is offset +0x14 from the player, or -0x14 when facing left; its
 * Y is worldY biased by shotOffsetY. X and Y are stored into a stack struct
 * {u16 x; u16 y;} and packed as (x | y<<16) into InitParticleEntity's coord arg
 * (sprite 0x49289C14, scaleRender = scalePowerupX, args 0x3D4/0). The particle
 * is then linked into the sorted render list via g_pGameState. */
INCLUDE_ASM("build/cxx", PlayerSpawnMuzzleFlash); /* src/cxx/playst.cc */

/* Reaction dispatch when the player overlaps an enemy. No-op (returns 0) while
 * invincible (+0x128 flash timer). Otherwise picks the next player FSM state:
 *  - if the "hit-survives" powerup bit (g_pPlayerState->powerup_flags & 1) is
 *    set, the player recoils: QuickTurn when the enemy is to the right
 *    (player.worldX < enemy.worldX), else SetupBounceDown;
 *  - with the bit clear, ReturnToPhartHeadBody if phartHeadTimer is still
 *    running (+0x144), else Death.
 * All four outcomes share the (0xFFFF0000 marker, callback) slot layout in
 * small-data and a single EntitySetState tail; returns 1 when a hit was
 * processed. */

INCLUDE_ASM("build/cxx", PlayerProcessEnemyHit); /* src/cxx/playst_basics.cc */

/* Player/enemy overlap test that, on a hit, drives the player into the same
 * four damage outcomes as PlayerProcessEnemyHit. The enemy's screen AABB is
 * shrunk on its top edge by (hitboxExpand>>16) - 0xD (doubled while the
 * player is mid grow/shrink, scalePowerupX == 0x8000), then the player's
 * worldX must lie inside the enemy's horizontal span and the player's screen
 * bottom must reach below that adjusted top edge. Ignored while the player is
 * invincible (+0x128).
 *
 * Byte-match levers: `hitboxExpand *= 2;` as a statement reproduces the
 * in-place `sll s0,s0,1`; the adj if/else split (not assign-then-overwrite)
 * keeps adj's range clear of the scale/0x8000 compare so the else-arm sra
 * fills the bne delay; FSM_KEEP_LIVE(hitboxExpand) after the if adds the ref
 * that wins it s0 over the player in the saved-register priority tie
 * (target: hitboxExpand->s0, player->s1, enemy->s2) while keeping the
 * doubled def alive (before the if, the *=2 store gets elided into a temp);
 * adj pinned $v0. */
INCLUDE_ASM("build/cxx", CheckPlayerHitByEnemy); /* src/cxx/playst_basics.cc */

/* Bulk-installs four caller-supplied (marker, callback) FSM slots onto an
 * entity -- tick (+0x00), event (+0x08), +0x104, and render (+0x1C) -- each
 * marshalled through a shared local scratch, then swaps the sprite. Used to
 * wire up a player-helper entity's callbacks in one shot.
 *
 * Structural discovery: the target's double memory round-trip per pair
 * (shadow-arg -> scratch -> entity, not a single shadow -> entity copy) only
 * falls out of source if the four (marker,fn) pairs are BY-VALUE `SetupSlot`
 * struct PARAMETERS (not raw scalar marker/fn args) assigned into a reused
 * scratch local before the store to the entity -- gcc-2.7.2's o32 aggregate
 * ABI packs a byval SetupSlot across regs/stack exactly like two scalars
 * (tick in a1/a2, event.marker in a3, the rest spilling to the stack args
 * area), so the register/stack layout is identical either way; only the
 * codegen shape differs. spriteId (the last, stack-passed scalar arg) is
 * pinned $a1 and re-assigned right after entry so it re-spills to its own
 * shadow slot immediately, holding it live across the whole body the way the
 * target does (an unpinned local instead gets reloaded from the stack just
 * before the SetEntitySpriteId call). */

INCLUDE_ASM("build/cxx", PlayerSetupCallbacksAndSprite); /* src/cxx/playst_basics.cc */

/* Spawns an RGB-tinted particle attached to the player (stored in
 * attachedEntity/+0x1A0). Positions it at the player's X and Y+attachedYOff,
 * inits it via InitParticleEntity (sprite id = arg1, facing/scale inherited),
 * copies the player's currentRGB tint into the sprite context, sets the
 * semi-transparency flag from the active powerup timer, and sorts it into the
 * render list. */
INCLUDE_ASM("build/cxx", SpawnPlayerColoredParticle); /* src/cxx/playst.cc */

/* Spawns the dissolving death-debris particle when the player dies. Optionally
 * plays the death sound (arg gates it), then only spawns the sprite if level
 * flag bit 14 is set. Allocates a 0x108-byte particle from the BLB heap at the
 * player's position, inits it as sprite 0x422A0225 (facing/scale inherited),
 * computes its VRAM TPage from the render context, and sorts it into the
 * render list. */
INCLUDE_ASM("build/cxx", SpawnPlayerDeathEffect); /* src/cxx/playst.cc */

INCLUDE_ASM("build/cxx", ApplyRandomRGBEffect); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerTickCallback); /* src/cxx/player_tick.cc */

/* PlayerState_IdleRandom: unit spans 0x8005BAD0..0x8005BB80 — absorbs former split symbols PlayerState_SimpleTick (Ghidra labels with no external references; merged 2026-07-02).
 *
 * Idle fidget scheduler: two independent countdowns pick a random idle
 * animation. The long timer (+0x13A) fires first and hands off to
 * PlayerState_PlayRandomIdleAnimation (marker/fn @ D_800A5DA0, reroll
 * 0x200..0x2FF); otherwise the short timer (+0x139) decrements and, on expiry,
 * hands off to PlayerState_IdleLookAround (marker/fn @ D_800A5DA8, reroll
 * 0x30..0xAF). Both hand-offs share a single EntitySetState tail, then
 * PlayerTickCallback. */
INCLUDE_ASM("build/cxx", PlayerState_IdleRandom); /* src/cxx/playst.cc */

INCLUDE_ASM("build/cxx", PlayerState_FrameCountTick); /* src/cxx/playst_basics.cc */

/* Bounce-cooldown tick installed by the bounce-on-enemy collision path
 * (PlayerCallback_CollisionHandlerWithQueue @ 0x8005CEC8). Per-frame
 * decrement of the cooldown timer at +0x13C, then tail-call into
 * PlayerTickCallback for animation + state-transition. NOTE: this
 * function does NOT itself check timer13C == 0 — the state-exit
 * transition happens inside PlayerTickCallback (which the trace
 * confirms is running every frame regardless of the wrapper). The
 * struct_watch trace from 2026-06-21 captured this tick running for
 * 5319+ consecutive frames during the Shriney Guard fight while
 * pFrameTable pointed at 0x801388E0 (bounce-cooldown anim). */
INCLUDE_ASM("build/cxx", PlayerState_CooldownTick); /* src/cxx/playst_basics.cc */

/* Fall-with-rotation tick: gradually decays the player's vertical velocity
 * (entity+0x50/+0x54) by 0xC00 per frame while still nonzero, and rotates
 * the visual angle (entity+0x72) by +0x20 per frame, wrapping at 0x1000.
 * Tail-calls PlayerTickCallback for the standard sprite/animation tick. */
INCLUDE_ASM("build/cxx", PlayerState_FallWithRotation); /* src/cxx/playst_basics.cc */

/* Debug fly-camera tick (g_GameFlags bit 0, toggled by cheat 14). Once the flag
 * is cleared it leaves the mode: to the death state if the active sprite is
 * SQ_KLAY_DIE_FALL (0x1E28E0D4), to the jump state otherwise. Flags the
 * sprite context visible (+0xA) and marks the gamestate grounded (+0x170).
 * Then dispatches the current input-state callback (standard marker decode on
 * inputStateMarker/inputStateCallback), runs the standard entity update, and
 * decays the invincibility timer.
 *
 * Register pins (byte-match levers, see Game/fsm_dispatch.h):
 *  - `one`/$v0: cse invalidates hard regs (not pseudos) at calls, so pinning
 *    the stored 1 forces `li v0,1` to re-materialize on both sides of the
 *    EntitySetState call; unpinned, cc1 folds both 1s into one pseudo live
 *    across the call, promotes it to s0, and rotates every saved register.
 *  - `base`/$a0: assigned first in the else arm; cse deletes the fallthrough
 *    arm's copy (a0 still holds e from entry), leaving the target's
 *    else-arm-only `move a0,s0`, which also blocks the delay-filler from
 *    hoisting the per-arm `li v0,1` into the bne delay slot.
 *  - decode block: standard FSM-slot dispatch recipe — fn2/$a1 home with
 *    $s3 relay, slotArg/$s2, separate `s16 s` survivor copy (a0->v0->a2),
 *    xOff/$v0 so the cast chain doesn't compute in-place in s2. */

INCLUDE_ASM("build/cxx", PlayerState_DebugCameraTick); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerState_QueuedCallbackTimer); /* src/cxx/playst_basics.cc */

/* Per-tick sync of the player's attached rider entity: copies the player's
 * world X/Y (Y biased by attachedYOff) onto the attached entity, mirrors the
 * player's current RGB tint into the attached entity's sprite context
 * (+0x34..+0x36), and sets the context's glow flag (+0x38) from the player's
 * powerup timer. */
INCLUDE_ASM("build/cxx", PlayerState_UpdateAttachedEntity); /* src/cxx/playst_basics.cc */

/* Player event dispatcher for zone-trigger events (0x100C..0x1017), routed via
 * a 12-entry jump table (jtbl_80011AE4). Enters/exits the shrink zone, warps
 * the player to a companion entity's position (+0x20 Y) and hands off to a warp
 * FSM state, or (0x1010) transitions into a zone-enter FSM state -- but only
 * when neither scale effects are disabled nor a level-exit is pending. Event
 * 0x1017 is a pure query: returns 1 when scale is not disabled and no level-exit
 * is pending, else 0; all other handled events return 0.
 *
 * MATCHED via rodata migration (pilot, 2026-07-04). The switch jump table
 * jtbl_80011AE4 is emitted by gcc into build/src/playst.o(.rodata) and spliced
 * into the linker script at 0x80011AE4 by tools/migrate_rodata.py (registered in
 * tools/rodata_migrations.json, run post-splat by the Makefile). See
 * docs/plans/rodata-sdata-migration.md and the rodata-migrate skill.
 * Two codegen levers were needed on top of the migration: the 0x100F warp reads
 * src->worldY through an s32 temp to force `lh` (signed) feeding +0x20/sh; and the
 * 0x1017 query is written `result = 0; if (disableScale == 0) result = (...)` so
 * the result=0 fills the bnez delay slot. */
INCLUDE_ASM("build/cxx", PlayerEvent_ZoneTriggerHandler); /* src/cxx/playst_basics.cc */

/* PlayerEvent_ZoneTriggerHandlerAlt: unit spans 0x8005BF5C..0x8005C0A0 — absorbs former split symbols PlayerState_SetAndProcessQueue (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", PlayerEvent_ZoneTriggerHandlerAlt); /* src/cxx/playst_events.cc */

/* PlayerEvent_ZoneTriggerHandlerV2: unit spans 0x8005C0A0..0x8005C1C4 — absorbs former split symbols PlayerCallback_SetStateAndProcessQueue (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", PlayerEvent_ZoneTriggerHandlerV2); /* src/cxx/playst_events.cc */

INCLUDE_ASM("build/cxx", PlayerEntityEventHandler); /* src/cxx/playst_events.cc */

INCLUDE_ASM("build/cxx", PlayerEntityCollisionHandler); /* src/cxx/playst_events.cc */

INCLUDE_ASM("build/cxx", PlayerEntityEventHandlerAlt); /* src/cxx/playst_events.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_EventHandlerWithQueue); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_AnimFrameParticleHandler); /* src/cxx/player_dust.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_CollisionHandlerWithQueue); /* src/cxx/playst_basics.cc */

/* Bounce collision callback: forwards to PlayerEntityCollisionHandler (return
 * value passed through), drains the callback queue on event 2, and on event 1
 * with arg2 matching the bounce-source hash FE_OFF_THE_GROUND (0x1A800898) applies a hitstun
 * bounce: landingTimer=5, cushionVelY=-0x1200, velocityY -= 6.0 (16.16 fixed,
 * clamped to -9.0), zeroes bounceLockTimer/jumpHoldCounter/altSpeed, installs
 * PlayerCallback_FallingPhysicsMain as the render-slot FSM callback, and (if
 * an entity is attached via interactEntity) fires its move-Y FSM slot with
 * event 0x1005 ("released") forwarding the (possibly halved) velocity, same
 * as PlayerNotifyEntityRelease. */

INCLUDE_ASM("build/cxx", PlayerBounceCallback); /* src/cxx/playst_basics.cc */

/* Player event handler for the SQ_KLAY_SHOOT_{STANDING,RUNNING,DUCKING} states.
 * Forwards the event to PlayerEntityEventHandler (return value passed through),
 * drains the callback queue on event 2, and on event 1 dispatches the current
 * anim marker (arg2) to one of three actions:
 *   - FE_SHOOT_PROJECTILE: fire the shot
 *   - FE_RUN_FX_SHOOT_NORMAL: spawn the muzzle flash (X +0x14, or -0x14 when
 *                 facing left; Y = worldY + shotOffsetY; sprite 0x49289C14)
 *   - FE_GOTO_SHOOT_PROJECTILE: if a shot is queued, seek back to SHOOT_PROJECTILE
 *                 and clear the queued flag, else clear isShooting. */
INCLUDE_ASM("build/cxx", PlayerCallback_ShootEventHandler); /* src/cxx/playst.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_ShootJumpingEventHandler); /* src/cxx/player_states.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_DeathDebrisSpawner); /* src/cxx/playst_events.cc */

/* PlayerCallback_PhoenixHandEventHandler: unit spans 0x8005DAA4..0x8005DDE0 — absorbs former split symbols PlayerCallback_ThrowSetStateAndSpawn (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", PlayerCallback_PhoenixHandEventHandler); /* src/cxx/playst_events.cc */

/* PlayerCallback_PhartHeadEventHandler: unit spans 0x8005DDE0..0x8005E170 — absorbs former split symbols PlayerCallback_CheckpointSaveAndSpawnHUD (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", PlayerCallback_PhartHeadEventHandler); /* src/cxx/playst_events.cc */

/* PlayerCallback_SuperWillieEventHandler: unit spans 0x8005E170..0x8005E450 — absorbs former split symbols PlayerCallback_ProjectileSetStateAndSpawn (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", PlayerCallback_SuperWillieEventHandler); /* src/cxx/playst_events.cc */

/* PlayerCallback_SuperWillieRecoverEventHandler: unit spans 0x8005E450..0x8005E574 — absorbs former split symbols PlayerCallback_SetStateWithQueueProcess (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", PlayerCallback_SuperWillieRecoverEventHandler); /* src/cxx/playst_events.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_UniverseEnemaEventHandler); /* src/cxx/playst_events.cc */

INCLUDE_ASM("build/cxx", SpawnUniverseEnemaGlow); /* src/cxx/player_states.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_EventHandlerAltWithQueue); /* src/cxx/playst_basics.cc */

/* Player collision-damage event handler. Delegates to
 * PlayerEntityCollisionHandler, then post-processes two event types:
 *   event 1: on the specific collision id FE_UNK_50900004 (0x50900004), clears the camera-follow
 *            direction and removes the climb-pole overlay (SQ_KLAY_CLIMB_POLE_TACK_ON).
 *   event 2: installs PlayerEntityCollisionHandler as the entity's event slot
 *            (direct-call marker 0xFFFF0000) and switches to the hurt sprite /
 *            animation. */
INCLUDE_ASM("build/cxx", PlayerCallback_ClimbPoleFallEventHandler); /* src/cxx/playst_basics.cc */
/* FSMStateSlot for PlayerStateInit_RunStartFromTurn (marker 0xFFFF0000, fn PlayerStateInit_RunStartFromTurn)
 * lives in the small-data segment at 0x800A5DD0/0x800A5DD4. Declared as tentative
 * definitions (not extern) so gcc emits them as .comm small-common symbols, which
 * the assembler addresses GP-relative to match the original. */

/* Walk-tick event handler that, on the walk-anim "run threshold" frame event
 * (event 1, arg FE_UNK_1210CD03 (0x1210CD03)), promotes the player into the running state when
 * the D-pad is held into the current facing direction (facing left -> bit
 * 0x8000, facing right -> bit 0x2000 of the held-button mask). Event 2
 * flushes the queued FSM callback like the other wrappers. */
INCLUDE_ASM("build/cxx", PlayerCallback_RunStartEventHandler); /* src/cxx/playst_basics.cc */

/* Event handler for the parachute-closing state (SQ_KLAY_CHUTE_CLOSE): forwards to
 * PlayerEntityCollisionHandler, then on release (event 2) flushes the queued
 * FSM callback, and on event 1 with arg FE_BIRTH_CHILD (0x10022814) sets the glide entity's
 * state flag. */
INCLUDE_ASM("build/cxx", PlayerCallback_ChuteCloseEventHandler); /* src/cxx/playst_basics.cc */

/*
 * Reads the freshly-pressed pad buttons and, for whichever powerup button is
 * down (checked in bit order 4/1/8/2), activates the matching powerup if the
 * player owns it (per-powerup count in PLAYER_STATE_DATA): sets the player
 * FSM state and returns 1. If the button is pressed but the powerup is owned
 * with a zero count (or is held-item-blocked), plays the "denied" cue and
 * returns 0.
 */
INCLUDE_ASM("build/cxx", TryActivatePowerup); /* src/cxx/playst_basics.cc */

/* Plays the directional-walk SFX (asset 0x64221E61) if any of the four
 * cardinal D-pad bits are pressed in the player's current input snapshot
 * (e->input->u2 — bit 1 = left, 2 = down, 4 = right, 8 = up). The
 * compiler short-circuits the four bit tests in the rather odd
 * 4 → 1 → 8 → 2 order seen in the original — preserved here for byte-match. */
INCLUDE_ASM("build/cxx", PlayerPlaySoundOnDirectionInput); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_IdleInputHandler); /* src/cxx/playst_input.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_RunStartInputHandler); /* src/cxx/playst_input.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_RunInputHandler); /* src/cxx/playst_input.cc */

/* Per-tick input handler while walking-into-a-fall. Picks the directional turn
 * bit from facing (right -> 0x2000, left -> 0x8000). When the FSM allows special
 * input (PLAYER_STATE_DATA[0x13]) and the "look up" mask is pressed, it either
 * queues a shot (if isShooting is set) or starts one. Otherwise, on
 * the "drop through" mask it probes the tile above (worldY-0x40) and hands off
 * to duck/pickup unless blocked (tile 0x65). With no such input it tries a
 * powerup, then either a directional turn (unless the turn-block mask is held)
 * or a land/landAlt hand-off. All seven hand-offs share a single EntitySetState
 * tail. */
INCLUDE_ASM("build/cxx", PlayerCallback_RunFastInputHandler); /* src/cxx/playst_input.cc */

/* Per-tick input handler for the jump/wall-collision state. Picks forward/back
 * turn masks from facing (facing right -> fwd 0x8000/back 0x2000, facing left ->
 * swapped). When the FSM allows special input (PLAYER_STATE_DATA->green_bullets)
 * and the "look" mask is pressed, it either queues the special move (isShooting
 * set) or hands off to the special-look state. On the "drop" mask it probes the
 * tile above (worldY-0x40) and ducks/pickups unless blocked (tile 0x65). Otherwise
 * it tries a powerup, then on a forward-turn press wall-checks and (if blocked)
 * flips facing + hands off to the wall-turn state, or on a back press bails, else
 * lands. All seven hand-offs share a single EntitySetState tail. */
INCLUDE_ASM("build/cxx", PlayerCallback_PushWallInputHandler); /* src/cxx/playst_input.cc */

/* PlayerCallback_JumpInputAndCounters: unit spans 0x800602E0..0x800605D8 — absorbs former split symbols PlayerCallback_JumpDirectionAndCounters (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", PlayerCallback_JumpInputAndCounters); /* src/cxx/playst_input.cc */

/* PlayerCallback_JumpTickHandler: unit spans 0x800605D8..0x80060890 — absorbs former split symbols PlayerCallback_SetStateAndUpdateCounters, PlayerCallback_JumpCounterUpdate (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", PlayerCallback_JumpTickHandler); /* src/cxx/playst_input.cc */

/* Per-tick input handler while the player is falling. Reads controller
 * buttons_pressed and hands the FSM off to the appropriate state: a special-move
 * mask (queued when isShooting is set, else the special state), a "look up"
 * mask that probes the tile above (worldY-0x40) and branches to duck/pickup, a
 * left/right turn (SQUARE/CIRCLE toggle facing) — or, with no directional input,
 * a powerup activation attempt followed by a land/landAlt hand-off. All seven
 * hand-off branches share a single EntitySetState tail. */
INCLUDE_ASM("build/cxx", PlayerCallback_DuckInputHandler); /* src/cxx/playst_input.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_ClimbPoleInputHandler); /* src/cxx/playst_input.cc */

/* PlayerCallback_ClimbPoleMoveInputHandler: unit spans 0x80060C9C..0x80060E24 — absorbs former split symbols PlayerCallback_SetStatePassthrough (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", PlayerCallback_ClimbPoleMoveInputHandler); /* src/cxx/player_states.cc */

/* PlayerCallback_DebugCameraInput: unit spans 0x80060E24..0x80061180 — absorbs former split symbols PlayerCallback_DebugCameraVertical, PlayerCallback_DebugCameraUpdate (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", PlayerCallback_DebugCameraInput); /* src/cxx/playst_collide.cc */

/* Integrates the per-frame motion vectors (frameMotionX/Y, 16.16 fixed) into
 * the entity's position, treating worldX/Y as the integer part and
 * velocityX/Y as the fractional part of a 32-bit fixed-point position.
 * facing/flipY select whether each axis' motion is subtracted or added. */
INCLUDE_ASM("build/cxx", ApplyEntityPositionUpdate); /* src/cxx/playst_basics.cc */

/* PlayerCallback_HorizontalWallCollision: unit spans 0x8006120C..0x8006187C — absorbs former split symbols PlayerCallback_ProcessBounceWrapper3, func_80061774, PlayerCallback_SetStatePassthrough2 (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", PlayerCallback_HorizontalWallCollision); /* src/cxx/playst_collide.cc */

/* Vertical collision resolution: probes 7px above the player's feet for a
 * ground/ceiling collision (result byte in [1,0x3B]); if none, probes 2px
 * below. On a hit, snaps worldY to the collision-adjusted value returned by
 * PlayerApplyPositionWithCollision (passing the collision type through). */
INCLUDE_ASM("build/cxx", PlayerCallback_VerticalCollisionCheck); /* src/cxx/playst.cc */

/* PlayerCallback_RidingPlatformPhysics: unit spans 0x80061934..0x800625B4 —
 * absorbs former split symbols PlayerCallback_ProcessBounceWrapper1,
 * PlayerRidingPlatformUpdate, PlayerCallback_ScaleBoundsWrapper,
 * PlayerCallback_ScaleBoundsAndCollision, PlayerCallback_RidingPositionUpdate,
 * PlayerCallback_ScaleBoundsOffset, PlayerCallback_ScaleBoundsCore
 * (j/branch-only intra-function labels with no external references;
 * merged 2026-07-03 full-ROM ref scan). */
/* C++: src/cxx/playst.cc */
INCLUDE_ASM("build/cxx", PlayerCallback_RidingPlatformPhysics);

INCLUDE_ASM("build/cxx", PlayerCallback_PlatformFollowUpdate); /* src/cxx/playst_collide.cc */

/* C++: src/cxx/playst.cc */
INCLUDE_ASM("build/cxx", PlayerCallback_WalkingOnPlatform);

INCLUDE_ASM("build/cxx", PlayerCallback_HandleMovementAndCollision); /* src/cxx/playst_collide.cc */

/* C++: src/cxx/playst.cc */
INCLUDE_ASM("build/cxx", PlayerCallback_IdleOnPlatform);

INCLUDE_ASM("build/cxx", PlayerCallback_WalkingCollisionHandler); /* src/cxx/playst_collide.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_FallingPhysicsMain); /* src/cxx/playst_collide.cc */

/* Inlined tile-override check (mirrors CheckTileCollisionOverride in player.c):
 * destructible tiles are phased through while invincible (rewriting the probe
 * result to PLAYER_TILE_PASSABLE) and block otherwise. */

INCLUDE_ASM("build/cxx", PlayerCallback_ClimbPolePhysics); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_ElevatorPhysics); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_Idle); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_SetIdleStateCallbacks); /* src/cxx/player_states.cc */

/*
 * PlayerState_IdleLookAround (0x80066F60, 0x15C) — MATCHED 2026-07-04.
 * Frame-0x68 FSM installer, structural twin of PlayerStateInit_RunStart but
 * with NO jumpParam store. Cracked with the same idiom: aggregate-struct slot
 * group + per-slot fn-into-KEEP_LIVE-temp-before-markers (tick fn computed
 * first). See [[playst-fsm-frame-coinflip]].
 */

INCLUDE_ASM("build/cxx", PlayerState_IdleLookAround); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerState_PlayRandomIdleAnimation); /* src/cxx/playst_collide.cc */

INCLUDE_ASM("build/cxx", PlayerState_UpdateTPageAndHideHalo); /* src/cxx/playst_basics.cc */

/* PlayerStateInit_RunStart / PlayerStateInit_Turn (0x160 each)
 *
 * Installs the walking FSM: clears jumpParam, then tick/event/input/render
 * callback slots (render routed to WalkingOnPlatform when standing on an
 * interact entity, else the normal movement/collision handler),
 * SetEntitySpriteId(e, <spriteId>, 1), then queues the next state.
 * Same slot-install shape as PlayerState_IdleLookAround.
 *
 * The two functions are a structural TWIN pair (identical modulo four
 * literals): swap PlayerCallback_EventHandlerWithQueue -> _RunStartEventHandler
 * (event fn), spriteId 0x292E8480 -> 0x18298210, and PlayerStateInit_Run ->
 * PlayerStateInit_Idle (queued-state fn). The verified C below is byte-exact
 * for both bodies with only those literals changed (see docs/analysis/
 * function-families.md — exemplar-sweep candidate).
 *
 * SHELVED at a ~6-instruction prologue-scheduling residual (was the whole
 * frame layout — now CRACKED). Everything matches: frame size 0x68, all six
 * stack-slot offsets, the full install body, the render conditional, the
 * sprite call, and the tail. Remaining diff is only prologue instruction order
 * (sw ra vs sw s1, li s1 position, fn-load vs marker-store within the first
 * slots) — a sched1 coin-flip; decomp-permuter floors at ~325 from base 1080.
 *
 * FRAME CRACK (the reusable idiom): separate CallbackSlot locals are each
 * BLKmode → assign_stack_local forces 8-align (gcc mips.h BIGGEST_ALIGNMENT
 * 64), so they pack tight at sp+0x10 and can NEVER hit the target's 4-aligned
 * origin (sp+0x14). The target's tick/event/input/render are FIELDS OF ONE
 * aggregate whose 8-aligned base + a leading s32 puts the first slot at 0x14
 * and pushes scratch to 0x38; a 4-pad staging struct lands the copy-temp at
 * 0x44 with the right trailing pad. This reproduces the exact 6-slot layout
 * that ~8 hand attempts and 11k permuter iterations on separate locals could
 * not. Should transfer to the whole playst frame-0x68 FSM family (see
 * docs/analysis/function-families.md, [[playst-fsm-frame-coinflip]]).
 *
 * The two functions are a structural TWIN pair (identical modulo four
 * literals): event.fn EventHandlerWithQueue->RunStartEventHandler, spriteId
 * 0x292E8480->0x18298210, tick.fn(fall) PlayerStateInit_Run->PlayerStateInit_Idle.
 * Verified near-match C (byte-exact but for the prologue-schedule residual;
 * Turn is the same body with those three literals swapped):
 *
 *   extern void PlayerTickCallback(), PlayerCallback_RunStartInputHandler(),
 *               PlayerCallback_WalkingOnPlatform(),
 *               PlayerCallback_HandleMovementAndCollision(), PlayerStateInit_Run();
 *   // PlayerCallback_EventHandlerWithQueue, SetEntitySpriteId declared above.
 *
 *   void PlayerStateInit_RunStart(PlayerEntity *e) {
 *       struct { s32 lead; CallbackSlot tick, event, input, render; } g;
 *       CallbackSlot scratch;
 *       struct { s32 pad; CallbackSlot s; s32 tail[2]; } curP;  // staging temp @0x44 + trailing pad
 *       void (*rfn)();
 *       register s16 m1 asm("$17");         // markerHi=-1, survives sprite call
 *       e->jumpParam = 0;
 *       m1 = -1;
 *       g.tick.markerLo = 0;  g.tick.markerHi = m1;  g.tick.fn = (void (*)())PlayerTickCallback;
 *       do {} while (0);                    // per-slot fences: keep marker+fn stores together
 *       g.event.markerLo = 0; g.event.markerHi = m1; g.event.fn = (void (*)())PlayerCallback_EventHandlerWithQueue;
 *       do {} while (0);
 *       g.input.markerLo = 0; g.input.markerHi = m1; g.input.fn = (void (*)())PlayerCallback_RunStartInputHandler;
 *       do {} while (0);
 *       scratch.markerLo = 0; scratch.markerHi = m1;
 *       rfn = (void (*)())PlayerCallback_HandleMovementAndCollision;  // default; one store
 *       if (e->interactEntity != NULL) rfn = (void (*)())PlayerCallback_WalkingOnPlatform;
 *       scratch.fn = rfn;
 *       g.render = scratch;
 *       FSM_COMMIT_SLOT(curP.s, g.tick, e->sprite.base.tickMarker);
 *       FSM_COMMIT_SLOT(curP.s, g.event, e->sprite.base.eventMarker);
 *       FSM_COMMIT_SLOT(curP.s, g.input, e->inputStateMarker);
 *       FSM_COMMIT_SLOT(curP.s, g.render, e->sprite.base.renderMarker);
 *       SetEntitySpriteId(e, 0x292E8480, 1);
 *       g.tick.markerLo = 0; g.tick.markerHi = m1;
 *       g.tick.fn = (void (*)())PlayerStateInit_Run;
 *       *(CallbackSlot *)&e->sprite.queuedStateMarker = g.tick;  // fall slot: DIRECT copy
 *   }
 */

INCLUDE_ASM("build/cxx", PlayerStateInit_RunStart); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_Turn); /* src/cxx/playst_basics.cc */

/*
 * PlayerStateInit_RunStartFromTurn (0x8006762C, 0x16C) — MATCHED 2026-07-04.
 * Twin of PlayerStateInit_RunStart (jumpParam variant) with event=
 * RunStartEventHandler and an extra SetAnimationFrameIndex(e,1) after the
 * sprite call. See [[playst-fsm-frame-coinflip]].
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_RunStartFromTurn); /* src/cxx/playst_basics.cc */

/* PlayerStateInit_ContinueShootRunning @ 0x80067798 (0x13C, frame 0x28) -- MATCHED. Member of
 * the frame-0x28 shoot-state installer family (twin of ContinueShootStandingFromAir/FromRun). Seeds
 * shotOffsetY(0x136)=-0x28, velocityY_fixed(0x110)=0, jumpParam(0x156)=0,
 * isShooting(0x135)=1, then installs five (markerLo,markerHi,fn) slots via
 * a single reused PadSlot scratch (sp+0x14): tick(0x0)->PlayerTickCallback,
 * event(0x8)->PlayerCallback_ShootEventHandler, input(0x104)->
 * PlayerCallback_RunStartInputHandler, render(0x1C) if/else on interactEntity
 * (WalkingOnPlatform / HandleMovementAndCollision), SetAnimationSpriteFlags(
 * e,0x88B9833C,1), queued(0x98)->PlayerStateInit_Run, then
 * EntitySetCallback(e, D_800A5F04, D_800A5F08).
 * KEY LEVER: `register s16 m1 asm("$6")` pins the held -1 to $a2 across the four
 * fixed slots (cracks the coin-flip that had shelved this). Tick fn via `rfn`
 * temp before m1=-1 (prologue const order); render fn via per-arm `rfn`/
 * `markerLo=0` (asymmetric delay-slot fill); queued fn via `qfn` pinned with
 * FSM_KEEP_LIVE (fn in $v1 before fresh `li v0,-1`). */
INCLUDE_ASM("build/cxx", PlayerStateInit_ContinueShootRunning); /* src/cxx/playst_basics.cc */

/*
 * PlayerStateInit_Run (0x800678D4, 0x160) — MATCHED 2026-07-06.
 * Lightweight falling-state installer (entity kept in a caller-saved reg, no
 * early calls). Prologue zeroes Y velocity and seeds the jump-hold window
 * (jumpParam = 0xC when the previous sprite was one of the two jump banks,
 * else 0). Then installs the four state callbacks with a render slot that
 * flips to WalkingOnPlatform while interacting with a platform entity.
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_Run); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_RunStop); /* src/cxx/playst.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_RunStopUnused); /* src/cxx/player_states.cc */

/* PlayerStateInit_ContinueShootStandingFromRun @ 0x80067CF0 (0x138, frame 0x28) -- MATCHED. Sibling
 * of ContinueShootStandingFromAir; identical installer minus the velocityY store (this one only
 * zeroes carryMotionX). Single reused PadSlot scratch at sp+0x14. Sets
 * shotOffsetY(0x136)=-0x28, isShooting(0x135)=1, carryMotionX(0x10C)=0,
 * then five (markerLo,markerHi,fn) installs: tick(0x0)->PlayerTickCallback,
 * event(0x8)->PlayerCallback_ShootEventHandler, input(0x104)->
 * PlayerCallback_IdleInputHandler, render(0x1C) if/else on interactEntity
 * (RidingPlatformPhysics / HorizontalWallCollision), SetAnimationSpriteFlags(
 * e,0x8D01C734,1), queued(0x98)->PlayerStateInit_Idle, then
 * EntitySetCallback(e, D_800A5F04, D_800A5F08).
 * KEY LEVER: `register s16 m1 asm("$6")` pins the held -1 to $a2 across the four
 * fixed slots (cracks the $a2-vs-$v1 coin-flip that shelved this for months).
 * Tick fn via `rfn` temp before m1=-1 (prologue const order); render fn via
 * per-arm `rfn`/`markerLo=0` (asymmetric delay-slot fill); queued fn via `qfn`
 * pinned with FSM_KEEP_LIVE (fn in $v1 before fresh `li v0,-1`). */
INCLUDE_ASM("build/cxx", PlayerStateInit_ContinueShootStandingFromRun); /* src/cxx/playst_basics.cc */

/* PlayerStateInit_RunFast @ 0x80067E28 (0x168, frame 0x60) -- MATCHED. Aggregate-struct
 * installer variant (same shape as PlayerStateInit_RunStart): four slots staged
 * into a `g` struct then block-copied via a `curP` scratch. Prologue stops the
 * active SPU voice (soundHandle@0x174), starts the jump sound and stores the new
 * handle, sets jumpParam(0x156)=0xC. Slots: tick(0x0)->PlayerTickCallback,
 * event(0x8)->PlayerEntityEventHandler, input(0x104)->
 * PlayerCallback_RunFastInputHandler, render(0x1C) default->HandleMovementAndCollision
 * overridden to WalkingOnPlatform when interactEntity!=NULL. No queued store;
 * ends with SetEntitySpriteId(e,0x92B8480,1) then
 * EntitySetCallback(e, D_800A5F0C, D_800A5F10). Held -1 is a caller-saved TEMP
 * ($v0 pin) because it dies before the SetEntitySpriteId call (no queued store
 * to keep it live -- contrast RunStart which needs the $s1 pin). */
INCLUDE_ASM("build/cxx", PlayerStateInit_RunFast); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerState_StopSoundAndClear); /* src/cxx/playst_basics.cc */

/*
 * PlayerStateInit_PushWall (0x80067FC8, 0x168) — MATCHED.
 * Walking-state installer (frame 0x60, no queued store). Seeds jumpParam=0xC
 * and clears velocityY_fixed, installs the four state callbacks (tick=Player-
 * TickCallback, event=PlayerEntityEventHandler, input=PushWallInputHandler,
 * render=HandleMovementAndCollision / WalkingOnPlatform when riding an interact
 * entity), then sets sprite id 0x1E089010 and arms the walk animation via three
 * tail calls (SetAnimationSpriteCallback / SetAnimationLoopFrame /
 * SetAnimationFrameIndex).
 *
 * Register/scheduling notes (this variant has no queued store, so the shared
 * markerHi -1 dies before any call and lives in a *temp*, not the $s1 pin used
 * by the queued-store siblings). Matching required three levers together:
 *   - `register s16 m1 asm("$2")` pins -1 to $v0 so it time-shares the reg that
 *     held the 0xC jumpParam literal (both are short-lived temps in $v0).
 *   - `FSM_KEEP_LIVE(e)` after the velocityY store is a scheduling barrier that
 *     stops `li $v0,-1` from hoisting above the jumpParam store (which would
 *     evict 0xC from $v0).
 *   - the first `fn = PlayerTickCallback` is emitted *before* `m1 = -1`, and a
 *     per-slot `FSM_KEEP_LIVE(fn)` sits between the markerLo/Hi writes and the
 *     fn store, forcing the target's per-slot interleave
 *     (fn-load, markerLo, markerHi, fn-store) instead of clumping.
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_PushWall); /* src/cxx/playst_basics.cc */

/*
 * PlayerStateInit_PushWallRelease (0x80068130, 0x174) — MATCHED 2026-07-04.
 * RunStart-family installer: jumpParam=0xC + velocityY_fixed=0 prologue,
 * event=EventHandlerWithQueue, input=IdleInputHandler, render Horizontal/Riding,
 * spriteId 0x1E089010, SetAnimationFrameIndex(e,0xE), queued=Init_Idle.
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_PushWallRelease); /* src/cxx/playst_basics.cc */
/*
 * PlayerStateInit_CrouchSlide (0x800682A4, 0x130) — MATCHED 2026-07-05.
 * Heavy installer variant: s0=entity, s1=m1(-1). Input slot zeroed inline;
 * render is a direct unconditional callback (no interactEntity branch, no
 * scratch); queued store installs PlayerStateInit_TripGetUp. Frame 0x60 via
 * curP tail[3].
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_CrouchSlide); /* src/cxx/playst_basics.cc */

/*
 * PlayerStateInit_TripStunned (0x800683D4, 0x140) — MATCHED 2026-07-05.
 * Heavy Variant A: prologue byte store e->_pad17B[1]=3 (anchors reg saves),
 * s0=entity, s1=m1(-1), four real slots, queued=PlayerStateInit_TripGetUp.
 * Frame 0x58 via curP tail[1].
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_TripStunned); /* src/cxx/playst_basics.cc */

/*
 * PlayerStateInit_TripGetUp (0x80068514, 0x140) — MATCHED 2026-07-05.
 * Heavy Variant B but with SWAPPED saved regs: entity in $s1, m1(-1) in $s0
 * (pin m1 to $16). Four real slots, queued=PlayerStateInit_Idle. Frame 0x58
 * via curP tail[1]; leading fence anchors the reg saves.
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_TripGetUp); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_Fall); /* src/cxx/playst_hurt.cc */

/*
 * PlayerStateInit_Land (0x8006888C, 0x180) — installer (frame 0x68, s1-pin,
 * queued store). Clears velocityY_fixed and carryMotionX, picks the idle sprite
 * id (default 0x3838801A, override 0x1C395196 when e->currentSpriteId==0x388110),
 * installs tick=PlayerTickCallback, event=PlayerCallback_EventHandlerWithQueue,
 * input=PlayerCallback_IdleInputHandler, render chosen by e->interactEntity
 * (HorizontalWallCollision / RidingPlatformPhysics), then SetEntitySpriteId and
 * queues PlayerStateInit_Idle into the queued-state slot (0x98). The sprite-id
 * selection MUST be a ternary (not default+if-override): the ternary evaluates
 * the condition first, so cc1 materialises the compare constant (0x388110)
 * before the two result constants, matching the target's prologue emission order.
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_Land); /* src/cxx/playst_basics.cc */

/* PlayerStateInit_ContinueShootStandingFromAir @ 0x80068A0C (0x13C, frame 0x28) -- MATCHED. Twin of
 * the (previously shelved) ContinueShootStandingFromRun. Single reused PadSlot scratch at sp+0x14.
 * Prologue: shotOffsetY(0x136)=-0x28, isShooting(0x135)=1,
 * carryMotionX(0x10C)=0, velocityY(0x110)=0. Four slots with the constant
 * markerHi (-1) HELD in $a2 across the region (target reserves $v0/$v1 for the
 * block-copy temps): tick(0x0)->PlayerTickCallback, event(0x8)->
 * PlayerCallback_ShootEventHandler, input(0x104)->PlayerCallback_IdleInputHandler,
 * render(0x1C) if/else on interactEntity (RidingPlatformPhysics /
 * HorizontalWallCollision). SetAnimationSpriteFlags(e,0x8D01C734,1), then a
 * FRESH -1 for queued(0x98)->PlayerStateInit_Idle, then
 * EntitySetCallback(e, D_800A5F04, D_800A5F08).
 * KEY LEVER: `register s16 m1 asm("$6")` pins -1 to $a2 -- this cracks the
 * $a2-vs-$v1 held-constant coin-flip that had shelved the ContinueShootStandingFromRun twin.
 * The tick fn goes through an `rfn` temp (loaded before m1=-1) so the tick
 * lui/addiu schedules ahead of the `li a2,-1`; the render fn also flows through
 * `rfn` (per-arm value + explicit per-arm markerLo=0) to reproduce the
 * asymmetric branch delay-slot fill; the queued fn goes through a `qfn` temp
 * pinned live with FSM_KEEP_LIVE so it materialises (in $v1) before the fresh
 * `li v0,-1`. */
INCLUDE_ASM("build/cxx", PlayerStateInit_ContinueShootStandingFromAir); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_Jump); /* src/cxx/playst.cc */

INCLUDE_ASM("build/cxx", PlayerState_LandingFromRide); /* src/cxx/playst_hurt.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_ContinueShootJumping); /* src/cxx/playst_hurt.cc */

INCLUDE_ASM("build/cxx", PlayerState_ClearBounceFlag); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerState_ClearBounceAndShooting); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_ButtBounce); /* src/cxx/playst_hurt.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_BounceJumpAnimation); /* src/cxx/playst.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_BounceActive); /* src/cxx/player_states.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_ShootJumping); /* src/cxx/playst.cc */

/* PlayerStateInit_ShootStanding @ 0x800698B8 (0x184, frame 0x68) --
 * heavy render-conditional installer (pinned m1 $17 -> s1 saved -> frame 0x68).
 * Variant A 4-store prologue, queued=PlayerStateInit_Idle, trailing deferred
 * install EntitySetCallback(e, D_800A5F04, D_800A5F08). curP.tail[3]. */
INCLUDE_ASM("build/cxx", PlayerStateInit_ShootStanding); /* src/cxx/playst_basics.cc */

/* PlayerStateInit_ShootRunning @ 0x80069A3C (0x180, frame 0x68) -- sibling of
 * PlayerStateInit_ShootStanding: same heavy render-cond + deferred-install template,
 * but a 3-store prologue (no carryMotionX), input=WalkInputHandler, render
 * HandleMovementAndCollision/WalkingOnPlatform, sprite 0x88B9833C,
 * queued=PlayerStateInit_Run. Same D_800A5F04/08 deferred pair. */
INCLUDE_ASM("build/cxx", PlayerStateInit_ShootRunning); /* src/cxx/playst_basics.cc */

/* PlayerStateInit_ShootDucking @ 0x80069BBC (0x180, frame 0x68) -- sibling of
 * the ShootStanding/ShootRunning pair: 3-store prologue with shotOffsetY=-0x17, input=
 * DuckInputHandler, render HorizontalWallCollision/RidingPlatformPhysics,
 * sprite 0xD02DC3D5, queued=PlayerStateInit_DuckIdle, same deferred
 * D_800A5F04/08 pair. */
INCLUDE_ASM("build/cxx", PlayerStateInit_ShootDucking); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerState_ClearShooting); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_HurtStanding); /* src/cxx/player_states.cc */

INCLUDE_ASM("build/cxx", PlayerState_LevelExitComplete); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerState_DeathStart); /* src/cxx/player_dying.cc */

INCLUDE_ASM("build/cxx", PlayerState_Death); /* src/cxx/player_states.cc */

INCLUDE_ASM("build/cxx", PlayerState_LevelExitTeleporter); /* src/cxx/playst.cc */

/* PlayerState_HideAndClearBounce @ 0x8006A310 -- hides the player sprite and
 * parks the FSM: sets bounce_active_flag, installs EntityUpdateCallback as
 * tick and PlayerEvent_ZoneTriggerHandler as event slot, zeroes the input
 * (+0x104) and render (+0x1C) slots, freezes the anim frame, hides render +
 * sprite (spriteContext->enabled=0), then EntitySetCallback(HiddenIdle pair). */
INCLUDE_ASM("build/cxx", PlayerState_HideAndClearBounce); /* src/cxx/playst.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_EnterLevel); /* src/cxx/player_states.cc */

/*
 * PlayerStateInit_DuckDown (0x8006A584, 0x160) — MATCHED 2026-07-04.
 * Variant A installer: prologue carryMotionX=0, event=EventHandlerWithQueue,
 * input=DuckInputHandler, render Horizontal/Riding, spriteId 0x0A3A4051,
 * queued=PlayerStateInit_DuckIdle.
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_DuckDown); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_ContinueShootDucking); /* src/cxx/player_states.cc */
/* PlayerStateInit_DuckIdle @ 0x8006A818 -- installs the falling-with-
 * input FSM (lightweight: no early calls, entity stays in a caller-saved reg;
 * plain s16 m1 in v0). Four CallbackSlots to tick(0x0)/event(0x8)/input(0x104)/
 * render(0x1C), render fn conditional on e->interactEntity, then
 * SetEntitySpriteId(e, 0xE0AC230, 1). No queued store. Aggregate frame trick:
 * g (lead+4 slots) + curP.tail[3] -> frame 0x60. Variant B -> leading fence. */
INCLUDE_ASM("build/cxx", PlayerStateInit_DuckIdle); /* src/cxx/playst_basics.cc */

/*
 * PlayerStateInit_DuckTurn (0x8006A940, 0x15C) — MATCHED 2026-07-04.
 * Structural twin of PlayerState_IdleLookAround (no jumpParam, same render
 * pair). See [[playst-fsm-frame-coinflip]].
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_DuckTurn); /* src/cxx/playst_basics.cc */

/*
 * PlayerStateInit_DuckGetUp (0x8006AA9C, 0x15C) — MATCHED 2026-07-04.
 * IdleLookAround-family (Variant B) installer: no jumpParam, leading fence,
 * event=EventHandlerWithQueue, input=IdleInputHandler, render Horizontal/Riding,
 * spriteId 0x1A28C11A, queued=PlayerStateInit_Idle.
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_DuckGetUp); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_ContinueShootStandingFromDuck); /* src/cxx/player_states.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_HurtKnockbackUp); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_HurtKnockbackUpRight); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_HitKnockbackRight); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_HurtKnockbackDownRight); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_HurtKnockbackDown); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_HurtKnockbackDownLeft); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_HitKnockbackLeft); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_HurtKnockbackUpLeft); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_Hurt); /* src/cxx/playst_hurt.cc */

INCLUDE_ASM("build/cxx", PlayerState_TransitionToLevelExit); /* src/cxx/playst_basics.cc */

/*
 * PlayerStateInit_ClimbPoleIdle (0x8006B304, 0xF4) — MATCHED 2026-07-05.
 * Lightweight installer sub-family: entity stays in $a0 (no queued store after
 * the sprite call, so e never needs a callee-saved home) and markerHi(-1) lives
 * in a temp reg (no $s1 pin). Render slot is written zero unconditionally (no
 * interactEntity branch). Frame 0x58 reproduced with the lead-prefixed g
 * aggregate + curP double-buffer padded with tail[3].
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_ClimbPoleIdle); /* src/cxx/playst_basics.cc */

/*
 * PlayerStateInit_ClimbPoleUp (0x8006B3F8, 0xFC) — MATCHED 2026-07-05.
 * Lightweight installer twin; all four slots are real callbacks (markerHi=-1),
 * render is PlayerCallback_ClimbPolePhysics (not zeroed). Frame 0x50 via curP
 * tail[1]. No queued store.
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_ClimbPoleUp); /* src/cxx/playst_basics.cc */

/*
 * PlayerStateInit_ClimbPoleDown (0x8006B4F4, 0x140) — MATCHED 2026-07-06.
 * Damage-knockback installer: silences the active SPU voice, retriggers the
 * knockback sound effect, installs the four state callbacks (frame 0x50 via
 * curP tail[1], same as the lightweight ClimbPoleDown twin) and queues the
 * deferred next-state install via EntitySetCallback(D_800A5F34/D_800A5F38).
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_ClimbPoleDown); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerDestroyVoiceCallback); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_ClimbPoleStop); /* src/cxx/player_states.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_ClimbPoleLand); /* src/cxx/player_states.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_JumpOffPole); /* src/cxx/playst_hurt.cc */

/*
 * PlayerStateInit_ClimbPoleFall (0x8006BC04, 0x17C) — MATCHED 2026-07-06.
 * Damage-recoil fall setup: seeds the velocity cap from the turn-block button
 * mask, clears the landing/bounce/jump counters and alt-speed, floors the Y
 * velocity to -0x90000, then installs the four state callbacks (frame 0x50)
 * and queues the deferred next-state install (D_800A5F3C/D_800A5F40).
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_ClimbPoleFall); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerState_RemoveAttachedEntity); /* src/cxx/playst_basics.cc */

/*
 * PlayerStateInit_PhoenixHand (0x8006BDD4, 0x158) — MATCHED 2026-07-04.
 * Variant A installer with a NULL input slot (markerLo=0, markerHi=0, fn=NULL).
 * The zeroed input slot makes the target reserve an extra 8-byte stack scratch
 * (frame 0x70 vs 0x68); reproduced by enlarging curP.tail to [4]. event=PhoenixHand-
 * EventHandler, render Horizontal/Riding, spriteId 0x04084011, queued=Init_Idle.
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_PhoenixHand); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_PhartHead); /* src/cxx/player_states.cc */

INCLUDE_ASM("build/cxx", PlayerState_PhartHeadComplete); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", UniverseEnemaActivate); /* src/cxx/player_states.cc */

INCLUDE_ASM("build/cxx", UniverseEnemaKillAllEnemies); /* src/cxx/playst.cc */

/*
 * PlayerStateInit_SuperWillie (0x8006C3AC, 0x168) — NON-MATCHING (scheduler
 * residual, candidate for permuter).
 * Super Willie powerup (sprite SQ_KLAY_PU_SUPERWILLIE): sets
 * g_pGameState->checkpoint_restore_pending = 1 (held for the whole powerup
 * animation; cleared by PlayerState_SuperWillieComplete), zeroes the carried-
 * platform motion (e->carryMotionX), installs the four state callbacks (frame
 * 0x70; tick=PlayerTickCallback, event=PlayerCallback_SuperWillieEventHandler,
 * input=NULL, render=VerticalCollisionCheck / PlatformFollowUpdate when
 * e->interactEntity != NULL), sets sprite id 0x1C8C2437, and queues
 * PlayerStateInit_SuperWillieLand as the next installer.
 *
 * All substantive codegen matches byte-for-byte. The only residual is a
 * ~4-instruction prologue weave: the target uses barrier-free natural gcc
 * scheduling that hoists both fn address-loads to a0/a1 up top AND interleaves
 * the callee-save stores (sw s1 / sw ra) late with the g_pGameState load and
 * li v0 / li s1. Reproducing the a0/a1 hoist requires FSM_KEEP_LIVE barriers,
 * but a volatile-asm barrier fragments the scheduling region and forces the
 * saves to land right after a1 (early) instead of woven late — the two
 * requirements are mutually exclusive in C source. Deferred to the permuter.
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_SuperWillie); /* src/cxx/player_states.cc */

/*
 * PlayerStateInit_SuperWillieLand (0x8006C514, 0x154) — MATCHED 2026-07-05.
 * Clean-template Variant B installer with a zeroed input slot (frame 0x70 via
 * curP.tail[4]). event=SuperWillieEventHandler, render VerticalCollisionCheck/
 * PlatformFollowUpdate, spriteId 0x3838801A, queued=PlayerStateInit_SuperWillie-
 * Recover.
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_SuperWillieLand); /* src/cxx/playst_basics.cc */

/*
 * PlayerStateInit_SuperWillieRecover (0x8006C668, 0x164) — MATCHED 2026-07-05.
 * Variant B installer (no prologue store → leading fence) with a zeroed input
 * slot (frame 0x70 via curP.tail[4]). event=SuperWillieRecoverEventHandler, render Vertical-
 * CollisionCheck/PlatformFollowUpdate, spriteId 0x48204012. After the sprite id
 * it installs the deferred next-state via EntitySetCallback(e, D_800A5F54,
 * D_800A5F58), then queues PlayerStateInit_Idle.
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_SuperWillieRecover); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerState_SuperWillieComplete); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_WakeUp); /* src/cxx/player_states.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_ReturnToPhartHeadBody); /* src/cxx/playst_hurt.cc */

INCLUDE_ASM("build/cxx", PlayerEnterShrinkZone); /* src/cxx/playst.cc */

INCLUDE_ASM("build/cxx", PlayerExitShrinkZone); /* src/cxx/playst.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_ChuteOpen); /* src/cxx/playst_hurt.cc */

/*
 * PlayerStateInit_ChuteFloat (0x8006D270, 0x158, frame 0x50) --
 * up-front-fn installer, but WITHOUT the $s1 reg-save conflict that shelves the
 * ShootJumping/BounceActive twins (here only s0/ra are saved, so the eager-
 * load barriers flushing them to the top is exactly right). Clears the glide
 * entity's state flag, sets groundedFlag=1, resets the global bounce flag and
 * the player hitbox (width 0x28, y-offset -0x10), then installs the four state
 * callbacks (tick->CooldownTick, event->PlayerEntityCollisionHandler,
 * input->JumpInputAndCounters, render->FallingPhysicsMain) and the deferred
 * next-state install (D_800A5F5C/D_800A5F60). No queued store.
 */
INCLUDE_ASM("build/cxx", PlayerStateInit_ChuteFloat); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_ChuteTurn); /* src/cxx/player_states.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_ChuteClose); /* src/cxx/player_states.cc */

INCLUDE_ASM("build/cxx", PlayerCallback_RestoreNormalHitbox); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_Elevator); /* src/cxx/playst_hurt.cc */

INCLUDE_ASM("build/cxx", PlayerStateInit_DebugCamera); /* src/cxx/playst_hurt.cc */

/* Allocates+inits a shadow/mirror subentity: sprite from D_8009C254 at
 * z-order 0x424, installs the D_800117E4 collision vtable, stashes the owner
 * at +0x100 and allocSize 0x3E9, then wires ClimbPoleTackOnTickCallback as the
 * per-frame tick and ScaleX/YByEntityScale as the worldX/Y move-transform FSM
 * slots (marker 0xFFFF0000 = direct call). Returns the entity. */
INCLUDE_ASM("build/cxx", InitClimbPoleTackOnEntity); /* src/cxx/playst_basics.cc */

/* ClimbPoleTackOnTickCallback @ 0x8006DBBC (size 0x1DC): per-frame tick for the
 * shadow/mirror subentity. Copies the owner (source player, stashed at +0x100
 * by InitClimbPoleTackOnEntity) facing/position, remaps the owner's active
 * sprite id through a fixed 6-entry lookup, syncs the animation frame, mirrors
 * the owner's RGB tint (+ a sprite-context flag byte), and inherits its render
 * and powerup scales before running the standard render update.
 *
 * SHELVED: register-allocation coin-flip in the trailing field-copy tail. The
 * switch decision-tree (the source-reachable logic) matches byte-for-byte after
 * ordering the case bodies as below. The residual is entirely non-source:
 *   (1) the SetAnimationFrameIndex arg lands in v0 (re-sign-extended into a1 via
 *       sll/sra) in the target vs directly in a1 (lh) in the build;
 *   (2) the 3-byte RGB copy (tint local + struct-copy to spriteContext+0x34)
 *       keeps all three bytes live in a0/a1/v1 in the target but only v0/v1 in
 *       the build, forcing lbu reloads from the dead sp temp;
 *   (3) that pressure cascades into the +0x38 copy and scale-block scheduling
 *       (a stray pInput reload).
 * None of (1)-(3) is reachable from C source form; verified C below.
 *
 *   extern void SetAnimationFrameIndex(Entity *e, s32 frame);
 *   typedef struct { u8 r; u8 g; u8 b; } RgbTriple;
 *
 *   void ClimbPoleTackOnTickCallback(PlayerEntity *e) {
 *       u32 spriteId;
 *       RgbTriple tint;
 *
 *       e->sprite.base.facing = ((PlayerEntity *)e->pInput)->sprite.base.facing;
 *       *(u16 *)&e->sprite.base.worldX = *(u16 *)&((PlayerEntity *)e->pInput)->sprite.base.worldX;
 *       *(u16 *)&e->sprite.base.worldY = *(u16 *)&((PlayerEntity *)e->pInput)->sprite.base.worldY;
 *
 *       spriteId = e->sprite.currentSpriteId;
 *       switch (((PlayerEntity *)e->pInput)->sprite.currentSpriteId) {
 *       case 0x0628A800: spriteId = 0xA628E009; break;
 *       case 0x112AE088: spriteId = 0x8139A088; break;
 *       case 0x8569A090: spriteId = 0x9629A000; break;
 *       case 0x0708A4A0: spriteId = 0xD70880A4; break;
 *       case 0x052AA082: spriteId = 0x0538A2EA; break;
 *       case 0x8524A880: spriteId = 0x2524E089; break;
 *       }
 *       if (spriteId != e->sprite.currentSpriteId) {
 *           SetEntitySpriteId(e, spriteId, 1);
 *       }
 *
 *       if (((PlayerEntity *)e->pInput)->sprite.currentFrame != e->sprite.currentFrame) {
 *           SetAnimationFrameIndex((Entity *)e, ((PlayerEntity *)e->pInput)->sprite.currentFrame);
 *       }
 *
 *       tint.r = ((PlayerEntity *)e->pInput)->currentRGB[0];
 *       tint.g = ((PlayerEntity *)e->pInput)->currentRGB[1];
 *       tint.b = ((PlayerEntity *)e->pInput)->currentRGB[2];
 *       *(RgbTriple *)((u8 *)e->sprite.base.spriteContext + 0x34) = tint;
 *       *(u8 *)((u8 *)e->sprite.base.spriteContext + 0x38) =
 *           *(u8 *)((u8 *)((PlayerEntity *)e->pInput)->sprite.base.spriteContext + 0x38);
 *
 *       e->sprite.base.scaleRender = ((PlayerEntity *)e->pInput)->sprite.base.scaleRender;
 *       e->sprite.base.scaleRender2 = ((PlayerEntity *)e->pInput)->sprite.base.scaleRender;
 *       e->sprite.base.scalePowerupX = ((PlayerEntity *)e->pInput)->sprite.base.scalePowerupX;
 *       e->sprite.base.scalePowerupY = ((PlayerEntity *)e->pInput)->sprite.base.scalePowerupX;
 *       EntityUpdateCallback((Entity *)e);
 *   }
 */
INCLUDE_ASM("build/cxx", ClimbPoleTackOnTickCallback); /* src/cxx/pole_front.cc */

/* Allocates+inits a HUD animated entity (sprite 0x1E1000B3 at z 0x3E7), installs
 * the D_800117C4 vtable, allocSize 0x3E9, and facing byte. Unless the anchor
 * value is 0x10000 (the "no anchor" sentinel), it stashes the anchor into the
 * four words at +0x50..+0x5C and wires ScaleX/YByEntityScale as the worldX/Y
 * move-transform FSM slots. Finally installs the frame callback FE_RUN_FARTHEAD_SMOKE (0x182D840C) and
 * clears render flags. Returns the entity. */
INCLUDE_ASM("build/cxx", InitPhartHeadBodyEntity); /* src/cxx/playst_basics.cc */

/*
 * CreateHaloEntity(Entity *e, Entity *owner) -> Entity*
 *
 * Sub-entity constructor for the player "halo" indicator. Sets up the menu
 * entity base + destructor vtable, installs the per-frame tick callback
 * (FinnSubentityUpdatePositionFromParent) into the tick slot at e+0x00, heap-
 * allocates and initialises a child HUD-icon entity (stored at e+0x24, with a
 * flag byte set at child+0x1E7), then seeds this entity's screen position from
 * the stored owner (e+0x1C): worldX from owner+0x68, and 0x22 from
 * owner->worldY (owner+0x6A) + owner->renderOffsetY (owner+0x3A). The
 * renderOffsetY read comes via an 8-byte alignment-1 by-value copy of the
 * owner's render-bounds block (owner+0x38..0x3F) into a stack temp that gcc
 * keeps un-scalarised (lwl/lwr + swl/swr), reading back only the halfword at
 * +2. */
INCLUDE_ASM("build/cxx", CreateHaloEntity); /* src/cxx/playst.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_FreeResourceAt24); /* src/cxx/playst_basics.cc */

/* playst .sdata (0x800A5D38..0x800A5F64): {marker=0xFFFF0000, callback} descriptor
 * pairs for the player state machine (bounce / respawn / death / powerup / swim /
 * knockback / jump / pickup / level-exit transitions). Migrated from the pooled asm
 * sdata blob (sdata-under-split Phase 4). Address order == declaration order (cc1
 * 2.7.2 emits initialized .sdata in decl order). Friendly-named pairs have
 * uninitialized tentative-defs earlier in this file; a same-TU (same C name)
 * tentative-def + initialized strong-def merges to one .sdata entry, so those
 * decls are left in place. Callbacks defined elsewhere are extern-declared; all
 * cast to EntityCallback. */
u32 D_800A5D38 asm("D_800A5D38") = 0xFFFF0000;
EntityCallback D_800A5D3C asm("D_800A5D3C") = (EntityCallback)PlayerStateInit_HurtKnockbackDownRight;
u32 D_800A5D40 asm("D_800A5D40") = 0xFFFF0000;
EntityCallback D_800A5D44 asm("D_800A5D44") = (EntityCallback)PlayerStateInit_HurtKnockbackDown;
u32 D_800A5D48 asm("D_800A5D48") = 0xFFFF0000;
EntityCallback D_800A5D4C asm("D_800A5D4C") = (EntityCallback)PlayerStateInit_HurtKnockbackDownLeft;
u32 PlayerBounceDownMarker asm("D_800A5D50") = 0xFFFF0000;
EntityCallback PlayerBounceDownFn asm("D_800A5D54") = (EntityCallback)PlayerStateInit_HitKnockbackRight;
u32 PlayerQuickTurnMarker asm("D_800A5D58") = 0xFFFF0000;
EntityCallback PlayerQuickTurnFn asm("D_800A5D5C") = (EntityCallback)PlayerStateInit_HitKnockbackLeft;
u32 D_800A5D60 asm("D_800A5D60") = 0xFFFF0000;
EntityCallback D_800A5D64 asm("D_800A5D64") = (EntityCallback)PlayerStateInit_HurtKnockbackUpRight;
u32 D_800A5D68 asm("D_800A5D68") = 0xFFFF0000;
EntityCallback D_800A5D6C asm("D_800A5D6C") = (EntityCallback)PlayerStateInit_HurtKnockbackUp;
u32 D_800A5D70 asm("D_800A5D70") = 0xFFFF0000;
EntityCallback D_800A5D74 asm("D_800A5D74") = (EntityCallback)PlayerStateInit_HurtKnockbackUpLeft;
u32 PlayerRespawnMarker asm("D_800A5D78") = 0xFFFF0000;
EntityCallback PlayerRespawnFn asm("D_800A5D7C") = (EntityCallback)PlayerStateInit_ReturnToPhartHeadBody;
u32 PlayerDeathMarker asm("D_800A5D80") = 0xFFFF0000;
EntityCallback PlayerDeathFn asm("D_800A5D84") = (EntityCallback)PlayerState_Death;
u32 D_800A5D88 asm("D_800A5D88") = 0xFFFF0000;
EntityCallback D_800A5D8C asm("D_800A5D8C") = (EntityCallback)PlayerStateInit_CrouchSlide;
u32 D_800A5D90 asm("D_800A5D90") = 0xFFFF0000;
EntityCallback D_800A5D94 asm("D_800A5D94") = (EntityCallback)PlayerStateInit_DebugCamera;
u32 PLAYER_DEATH_STATE_MARKER asm("D_800A5D98") = 0xFFFF0000;
EntityCallback PLAYER_DEATH_STATE_CALLBACK asm("D_800A5D9C") = (EntityCallback)PlayerState_DeathStart;
u32 D_800A5DA0 asm("D_800A5DA0") = 0xFFFF0000;
EntityCallback D_800A5DA4 asm("D_800A5DA4") = (EntityCallback)PlayerState_PlayRandomIdleAnimation;
u32 D_800A5DA8 asm("D_800A5DA8") = 0xFFFF0000;
EntityCallback D_800A5DAC asm("D_800A5DAC") = (EntityCallback)PlayerState_IdleLookAround;
u32 PLAYER_JUMP_STATE_MARKER asm("D_800A5DB0") = 0xFFFF0000;
EntityCallback PLAYER_JUMP_STATE_CALLBACK asm("D_800A5DB4") = (EntityCallback)PlayerStateInit_Jump;
u32 PlayerZoneEnterMarker asm("D_800A5DB8") = 0xFFFF0000;
EntityCallback PlayerZoneEnterFn asm("D_800A5DBC") = (EntityCallback)PlayerState_LevelExitTeleporter;
u32 PlayerZoneWarpMarker asm("D_800A5DC0") = 0xFFFF0000;
EntityCallback PlayerZoneWarpFn asm("D_800A5DC4") = (EntityCallback)PlayerStateInit_EnterLevel;
u32 D_800A5DC8 asm("D_800A5DC8") = 0xFFFF0000;
EntityCallback D_800A5DCC asm("D_800A5DCC") = (EntityCallback)PlayerStateInit_ButtBounce;
u32 PlayerRunStartFromTurnMarker asm("D_800A5DD0") = 0xFFFF0000;
EntityCallback PlayerRunStartFromTurnFn asm("D_800A5DD4") = (EntityCallback)PlayerStateInit_RunStartFromTurn;
u32 PlayerPowerupPhoenixMarker asm("D_800A5DD8") = 0xFFFF0000;
EntityCallback PlayerPowerupPhoenixFn asm("D_800A5DDC") = (EntityCallback)PlayerStateInit_PhoenixHand;
u32 PlayerPowerupPhartHeadMarker asm("D_800A5DE0") = 0xFFFF0000;
EntityCallback PlayerPowerupPhartHeadFn asm("D_800A5DE4") = (EntityCallback)PlayerStateInit_PhartHead;
u32 PlayerPowerupUniverseEnemaMarker asm("D_800A5DE8") = 0xFFFF0000;
EntityCallback PlayerPowerupUniverseEnemaFn asm("D_800A5DEC") = (EntityCallback)UniverseEnemaActivate;
u32 PlayerPowerupSuperWillieMarker asm("D_800A5DF0") = 0xFFFF0000;
EntityCallback PlayerPowerupSuperWillieFn asm("D_800A5DF4") = (EntityCallback)PlayerStateInit_SuperWillie;
u32 D_800A5DF8 asm("D_800A5DF8") = 0xFFFF0000;
EntityCallback D_800A5DFC asm("D_800A5DFC") = (EntityCallback)PlayerStateInit_ShootStanding;
u32 D_800A5E00 asm("D_800A5E00") = 0xFFFF0000;
EntityCallback D_800A5E04 asm("D_800A5E04") = (EntityCallback)PlayerStateInit_ContinueShootJumping;
u32 D_800A5E08 asm("D_800A5E08") = 0xFFFF0000;
EntityCallback D_800A5E0C asm("D_800A5E0C") = (EntityCallback)PlayerStateInit_ContinueShootRunning;
u32 D_800A5E10 asm("D_800A5E10") = 0xFFFF0000;
EntityCallback D_800A5E14 asm("D_800A5E14") = (EntityCallback)PlayerStateInit_RunStart;
u32 D_800A5E18 asm("D_800A5E18") = 0xFFFF0000;
EntityCallback D_800A5E1C asm("D_800A5E1C") = (EntityCallback)PlayerStateInit_Turn;
u32 D_800A5E20 asm("D_800A5E20") = 0xFFFF0000;
EntityCallback D_800A5E24 asm("D_800A5E24") = (EntityCallback)PlayerStateInit_PushWall;
u32 D_800A5E28 asm("D_800A5E28") = 0xFFFF0000;
EntityCallback D_800A5E2C asm("D_800A5E2C") = (EntityCallback)PlayerStateInit_ContinueShootDucking;
u32 D_800A5E30 asm("D_800A5E30") = 0xFFFF0000;
EntityCallback D_800A5E34 asm("D_800A5E34") = (EntityCallback)PlayerStateInit_DuckDown;
u32 D_800A5E38 asm("D_800A5E38") = 0xFFFF0000;
EntityCallback D_800A5E3C asm("D_800A5E3C") = (EntityCallback)PlayerStateInit_ShootRunning;
u32 D_800A5E40 asm("D_800A5E40") = 0xFFFF0000;
EntityCallback D_800A5E44 asm("D_800A5E44") = (EntityCallback)PlayerStateInit_ContinueShootStandingFromRun;
u32 D_800A5E48 asm("D_800A5E48") = 0xFFFF0000;
EntityCallback D_800A5E4C asm("D_800A5E4C") = (EntityCallback)PlayerStateInit_RunStop;
u32 D_800A5E50 asm("D_800A5E50") = 0xFFFF0000;
EntityCallback D_800A5E54 asm("D_800A5E54") = (EntityCallback)PlayerStateInit_RunFast;
u32 D_800A5E58 asm("D_800A5E58") = 0xFFFF0000;
EntityCallback D_800A5E5C asm("D_800A5E5C") = (EntityCallback)PlayerStateInit_Run;
u32 D_800A5E60 asm("D_800A5E60") = 0xFFFF0000;
EntityCallback D_800A5E64 asm("D_800A5E64") = (EntityCallback)PlayerStateInit_PushWallRelease;
u32 D_800A5E68 asm("D_800A5E68") = 0xFFFF0000;
EntityCallback D_800A5E6C asm("D_800A5E6C") = (EntityCallback)PlayerStateInit_ShootJumping;
u32 D_800A5E70 asm("D_800A5E70") = 0xFFFF0000;
EntityCallback D_800A5E74 asm("D_800A5E74") = (EntityCallback)PlayerStateInit_ChuteOpen;
u32 D_800A5E78 asm("D_800A5E78") = 0xFFFF0000;
EntityCallback D_800A5E7C asm("D_800A5E7C") = (EntityCallback)PlayerStateInit_ChuteClose;
u32 D_800A5E80 asm("D_800A5E80") = 0xFFFF0000;
EntityCallback D_800A5E84 asm("D_800A5E84") = (EntityCallback)PlayerStateInit_ChuteTurn;
u32 D_800A5E88 asm("D_800A5E88") = 0xFFFF0000;
EntityCallback D_800A5E8C asm("D_800A5E8C") = (EntityCallback)PlayerStateInit_ShootDucking;
u32 D_800A5E90 asm("D_800A5E90") = 0xFFFF0000;
EntityCallback D_800A5E94 asm("D_800A5E94") = (EntityCallback)PlayerStateInit_DuckTurn;
u32 D_800A5E98 asm("D_800A5E98") = 0xFFFF0000;
EntityCallback D_800A5E9C asm("D_800A5E9C") = (EntityCallback)PlayerStateInit_ContinueShootStandingFromDuck;
u32 D_800A5EA0 asm("D_800A5EA0") = 0xFFFF0000;
EntityCallback D_800A5EA4 asm("D_800A5EA4") = (EntityCallback)PlayerStateInit_DuckGetUp;
u32 D_800A5EA8 asm("D_800A5EA8") = 0xFFFF0000;
EntityCallback D_800A5EAC asm("D_800A5EAC") = (EntityCallback)PlayerStateInit_JumpOffPole;
u32 D_800A5EB0 asm("D_800A5EB0") = 0xFFFF0000;
EntityCallback D_800A5EB4 asm("D_800A5EB4") = (EntityCallback)PlayerStateInit_ClimbPoleUp;
u32 D_800A5EB8 asm("D_800A5EB8") = 0xFFFF0000;
EntityCallback D_800A5EBC asm("D_800A5EBC") = (EntityCallback)PlayerStateInit_ClimbPoleDown;
u32 PlayerClimbPoleStopMarker asm("D_800A5EC0") = 0xFFFF0000;
EntityCallback PlayerClimbPoleStopFn asm("D_800A5EC4") = (EntityCallback)PlayerStateInit_ClimbPoleStop;
char g_FntFmt_PercentS[4] asm("g_FntFmt_PercentS") = "%s";
u32 D_800A5ECC asm("D_800A5ECC") = 0xFFFF0000;
EntityCallback D_800A5ED0 asm("D_800A5ED0") = (EntityCallback)PlayerStateInit_Elevator;
u32 D_800A5ED4 asm("D_800A5ED4") = 0xFFFF0000;
EntityCallback D_800A5ED8 asm("D_800A5ED8") = (EntityCallback)PlayerStateInit_ClimbPoleLand;
u32 D_800A5EDC asm("D_800A5EDC") = 0xFFFF0000;
EntityCallback D_800A5EE0 asm("D_800A5EE0") = (EntityCallback)PlayerState_LandingFromRide;
u32 D_800A5EE4 asm("D_800A5EE4") = 0xFFFF0000;
EntityCallback D_800A5EE8 asm("D_800A5EE8") = (EntityCallback)PlayerStateInit_ContinueShootStandingFromAir;
u32 D_800A5EEC asm("D_800A5EEC") = 0xFFFF0000;
EntityCallback D_800A5EF0 asm("D_800A5EF0") = (EntityCallback)PlayerStateInit_Land;
u32 PlayerClimbPoleFallMarker asm("D_800A5EF4") = 0xFFFF0000;
EntityCallback PlayerClimbPoleFallFn asm("D_800A5EF8") = (EntityCallback)PlayerStateInit_ClimbPoleFall;
u32 D_800A5EFC asm("D_800A5EFC") = 0xFFFF0000;
EntityCallback D_800A5F00 asm("D_800A5F00") = (EntityCallback)PlayerState_UpdateTPageAndHideHalo;
u32 PlayerShootEndMarker asm("D_800A5F04") = 0xFFFF0000;
EntityCallback PlayerShootEndFn asm("D_800A5F08") = (EntityCallback)PlayerState_ClearShooting;
u32 PlayerRunFastEndMarker asm("D_800A5F0C") = 0xFFFF0000;
EntityCallback PlayerRunFastEndFn asm("D_800A5F10") = (EntityCallback)PlayerState_StopSoundAndClear;
u32 PlayerHiddenIdleMarker asm("D_800A5F14") = 0xFFFF0000;
EntityCallback PlayerHiddenIdleFn asm("D_800A5F18") = (EntityCallback)PlayerState_ClearBounceFlag;
u32 D_800A5F1C asm("D_800A5F1C") = 0xFFFF0000;
EntityCallback D_800A5F20 asm("D_800A5F20") = (EntityCallback)PlayerState_ClearBounceAndShooting;
u32 D_800A5F24 asm("D_800A5F24") = 0xFFFF0000;
EntityCallback D_800A5F28 asm("D_800A5F28") = (EntityCallback)PlayerState_TransitionToLevelExit;
u32 PlayerLevelExitMarker asm("D_800A5F2C") = 0xFFFF0000;
EntityCallback PlayerLevelExitFn asm("D_800A5F30") = (EntityCallback)PlayerState_LevelExitComplete;
u32 PlayerClimbPoleDownEndMarker asm("D_800A5F34") = 0xFFFF0000;
EntityCallback PlayerClimbPoleDownEndFn asm("D_800A5F38") = (EntityCallback)PlayerDestroyVoiceCallback;
u32 PlayerClimbPoleFallEndMarker asm("D_800A5F3C") = 0xFFFF0000;
EntityCallback PlayerClimbPoleFallEndFn asm("D_800A5F40") = (EntityCallback)PlayerState_RemoveAttachedEntity;
u32 D_800A5F44 asm("D_800A5F44") = 0xFFFF0000;
EntityCallback D_800A5F48 asm("D_800A5F48") = (EntityCallback)PlayerState_PhartHeadComplete;
u32 D_800A5F4C asm("D_800A5F4C") = 0xFFFF0000;
EntityCallback D_800A5F50 asm("D_800A5F50") = (EntityCallback)UniverseEnemaKillAllEnemies;
u32 PlayerSuperWillieEndMarker asm("D_800A5F54") = 0xFFFF0000;
EntityCallback PlayerSuperWillieEndFn asm("D_800A5F58") = (EntityCallback)PlayerState_SuperWillieComplete;
u32 PlayerRestoreShrinkNextMarker asm("D_800A5F5C") = 0xFFFF0000;
EntityCallback PlayerRestoreShrinkNextFn asm("D_800A5F60") = (EntityCallback)PlayerCallback_RestoreNormalHitbox;

/* .data island 0x8009C254..0x8009C270 (28B, playst table) migrated from asm. */
/* group island: 0-byte pad at 0x8009C254, 1 aliased symbol(s); anchor D_8009C254 (28B). */
u8 D_8009C254[28] asm("D_8009C254") = {
    0x88, 0xA0, 0x39, 0x81, 0x00, 0xA0, 0x29, 0x96,
    0xA4, 0x80, 0x08, 0xD7, 0x09, 0xE0, 0x28, 0xA6,
    0xEA, 0xA2, 0x38, 0x05, 0x89, 0xE0, 0x24, 0x25,
    0x00, 0x00, 0x00, 0x00,
};

/* 8-byte all-u16 struct (align 2) — the copy from parent+0x38 is compiled
 * as lwl/lwr + swl/swr because of the 2-byte alignment. */

/* Halo/sub-entity tick: track the parent (+0x1C) — copy its render list ptr
 * (+0x58), screen X (+0x68), and Y = parent+0x6A plus the +0x3A word of the
 * parent's +0x38 quad. If flagged (+0x2C), hide the +0x24 sibling. */
INCLUDE_ASM("build/cxx", FinnSubentityUpdatePositionFromParent); /* src/cxx/playst_basics.cc */

/* FINN render callback: projects the entity's world position into its render
 * prim's screen coords (-camera). scale == 1.0 takes the direct path; any
 * other scale multiplies the (signed) world coords by the 16.16 scale first.
 * Then bumps the prim's phase byte (+0x1E7) so the renderer sees fresh input
 * (same handshake as RippleEffectRenderCallback's +0x3A7).
 * (Formerly split into FINNRenderCallback_UpdateScreenPosition /
 * func_8006E0CC / FINNRenderCallback_UpdateScaledPosition — phantom symbols,
 * merged 2026-07-02.) */
INCLUDE_ASM("build/cxx", FinnRenderCallback_ProjectToScreen); /* src/cxx/playst_basics.cc */

/* If entity flag +0x2C is set, dispatch g_pGameState's event FSM callback
 * (marker +0x8/0xA, fn +0xC) with eventId 3, forwarding entity+0x24 as the arg
 * and the entity as srcEntity. Same FSM-slot forwarder as DispatchGsEventOnFlag34 (the
 * dispatch body was mis-split as a bogus FINNCallback_DispatchToStateHandler
 * symbol; merged here). fn/then-fn pinned to $t2/$t1. */

INCLUDE_ASM("build/cxx", FinnDispatchGsEventOnFlag); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", CreateYellowBirdEntity); /* src/cxx/yellow_bird.cc */

INCLUDE_ASM("build/cxx", EntityTick_FollowPlayerWithInterpolation); /* src/cxx/playst_follow.cc */

INCLUDE_ASM("build/cxx", FinnSubentityFollowWithDistanceCheck); /* src/cxx/yellow_bird.cc */

INCLUDE_ASM("build/cxx", FinnSubEvent_ProcessQueueOnReady); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", ClearEntityStateFlag); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", SetEntityStateFlagWithValue); /* src/cxx/playst_basics.cc */

/* Subentity state switch: clears the event-callback slot, switches sprite
 * to 0xC87CA082 (the idle sprite), and pauses the animation if the
 * paused-flag at +0x10E is not already set. Used by FINNCallback_DispatchTo
 * to put a subentity into its "frozen idle" state. */
INCLUDE_ASM("build/cxx", FinnSubState_SetIdleSpriteAndPause); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", FinnSubState_FaceRightAndAnimate); /* src/cxx/yellow_bird.cc */

INCLUDE_ASM("build/cxx", FinnSubState_AnimateAndQueueIdle); /* src/cxx/yellow_bird.cc */

INCLUDE_ASM("build/cxx", FinnSubentityDestroyCallback_Vtable0x80011784); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", SetFinnPointerSmallFlag); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", ArmFinnPointerTargetTimer); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", GetFinnPointerTarget); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", FinnSubentityDestroyCallback_Vtable0x800117c4); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", FinnSubentityDestroyCallback_Vtable0x800117e4); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", SetPlayerFireHeadsCheatFlag); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", SetPlayerShrinkFlag); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", SetPlayerParticleFlag); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", IsNonzeroAndBelow60); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", SetFinnPairValue); /* src/cxx/playst_basics.cc */

/* FINNCallback_DispatchToEntityHandler @ 0x8006EC60 — dispatch to a per-state
 * handler selected by e[0x106]: 0 = no-op; >0 indexes the state table at
 * *(e + e[0x108]) (0x8-byte entries: [.-8] a signed position offset, [.-4] the
 * handler fn); <=0 uses the direct handler at *(e+0x108). Handler runs on e
 * advanced by the offset (+ e[0x104]). Body fully derived, but cc1's root
 * register choice for the index diverges (idx->$v1 vs ROM's $a1) and cascades.
 * Permuter base kept at nonmatchings/FINNCallback_DispatchToEntityHandler. */
INCLUDE_ASM("build/cxx", FINNCallback_DispatchToEntityHandler); /* src/cxx/playst_vehicle.cc */

INCLUDE_ASM("build/cxx", GetPlayerCurrentRGB); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", SetPlayerCurrentRGB); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", GetFinnStateValue); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", SetFinnStateValue); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", FinnNoopCallback_8006ED44); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", FinnNoopCallback_8006ED4C); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", FinnSubentityDestroyCallback_Simple); /* src/cxx/playst_basics.cc */

INCLUDE_ASM("build/cxx", FreeEntityNoTeardown_8006ed88); /* src/cxx/playst_basics.cc */

/* finn .sdata (0x800A5F64..0x800A5FAC): {marker=0xFFFF0000, callback} descriptor
 * pairs for the FINN sub-state / init state machines, with two "END2" (0x32444E45)
 * sentinel+pad terminators embedded mid-table. Migrated from the pooled asm sdata
 * blob (sdata-under-split Phase 4). Address order == declaration order (cc1 2.7.2
 * emits initialized .sdata in decl order). D_800A5F8C/D_800A5F90 also carry
 * friendly names (forward-declared above) used by matched code earlier in the
 * file. Callbacks with non-Entity* signatures are cast to EntityCallback. */
u32 D_800A5F64 asm("D_800A5F64") = 0xFFFF0000;
EntityCallback D_800A5F68 asm("D_800A5F68") = (EntityCallback)FinnSubState_SetIdleSpriteAndPause;
u32 D_800A5F6C asm("D_800A5F6C") = 0xFFFF0000;
EntityCallback D_800A5F70 asm("D_800A5F70") = (EntityCallback)FinnSubState_AnimateAndQueueIdle;
u32 D_800A5F74 asm("D_800A5F74") = 0xFFFF0000;
EntityCallback D_800A5F78 asm("D_800A5F78") = (EntityCallback)FinnSubState_FaceRightAndAnimate;
