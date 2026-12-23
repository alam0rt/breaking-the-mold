#include "common.h"
#include "Game/entity.h"

typedef struct {
    u32 marker;
    EntityCallback fn;
} AnimSequenceStep;
extern void StartAnimSequence4A();
extern void StartAnimSequence4B();
extern void StartAnimSequence4C();
extern void EnemyStartMovingWithSound();
extern void EnemyEnterSoundEmitterState();
extern void JumpMonkeyState_Jump();
extern void JumpMonkeyState_Idle();
extern void JumpMonkey2State_Idle();
extern void JumpMonkey2State_JumpB();
extern void StartAnimSequence3A();
extern void StartAnimSequence3B();
extern void StartAnimSequence9Frames();
extern void HeadShooterMonkeyState_ShootFirst();
extern void PokeMonkeyState_Poke();
extern void PokeMonkeyState_Idle();
extern void EatMonkeyState_Idle();
extern void EntitySetFacingRight();
extern void EntityStartWalkWithTimer0x2d();
extern void WalkerState_RunDelay1();
extern void WalkerState_Turn();
extern void WalkerState_RunDelay2();
extern void WalkerState_RunDelay3();
extern void ShootMonkeyState_IdleLow60();
extern void ShootMonkeyState_ShootLow();
extern void ShootMonkeyState_IdleHigh60();
extern void ShootMonkeyState_ShootHigh();
extern void ShootMonkeyState_IdleHigh30();
extern void ShootMonkeyState_Lower();
extern void ShootMonkeyState_IdleLow30();
extern void ShootMonkeyState_Raise();

/* -----------------------------------------------------------------------------
 * Local helpers for the FSM callback-slot install/clear pattern.
 *
 * The engine stores each callback as an 8-byte {markerLo, markerHi, fn} slot
 * scattered through the Entity struct (see include/Game/callback_slot.h).
 * cc1 2.7.2 -O2 emits the install/copy sequence cleanly when the slot is
 * built on the stack and assigned through a scratch local — these macros
 * wrap that boilerplate.
 *
 * Preferred matching idiom (see docs/compiler-quirks.md Quirk 6k):
 *   PaddedSlotPair slot;        (* or PadSlot for the 0x28-frame variant *)
 *   s16  m1;
 *   void (*fn)();
 *   ... preamble (callees, vtable, sprite-table stores) ...
 *   do {} while (0);   // @hack BB boundary - pins scheduler
 *   fn = MyTickFn;     // fn-first vs m1-first is per-function; check fdiff
 *   m1 = -1;
 *   SLOT_STORE(slot.s[0], e->tickMarker,  m1, fn);
 *   fn = MyEventFn;
 *   SLOT_STORE(slot.s[0], e->eventMarker, m1, fn);
 *
 * `do {} while (0);` is a zero-instruction basic-block boundary that cc1's
 * sched1 obeys — it replaces the older `__asm__ volatile("" ::: "memory");`
 * + per-fn `__asm__ volatile("" : "=r"(fn) : "0"(fn));` armor for nearly
 * all multi-slot installers. The named `m1`/`fn` locals still drive register
 * coloring (Quirk 6b: fn -> $v1, -1 -> $v0).
 *
 * Single-slot tail installers (e.g. FlyingBirdState_Fly) need TWO boundaries:
 * one before `fn = ...;` (pins `sw ra`) and one between `fn` and the slot
 * stores (pins fn coloring).
 *
 * Cases still using the explicit `__asm__ volatile` fn-barrier:
 *   - rand-conditional fn pointers (JumpMonkeyState_Jump, etc.)
 *   - register-asm sprite-id patterns (EatMonkeyState_Run)
 *   - pointer-coalesce barriers (Quirk 6i, e.g. InitScrollingLayerEntity)
 * -------------------------------------------------------------------------- */

/* gp_rel sdata: strong initialized defs live in the end-of-file block (Phase 4). */

/* One entry of a scripted animation callback sequence played by
 * StartAnimationSequence / StepAnimationSequence (SpriteEntity+0x94). Each
 * step installs (marker, fn) into the entity's active-state slot in turn.
 * marker is always 0xFFFF0000 for these enemy sequences. */

/* The port takes the PSX argument register as a packed word. */

/* gp_rel sdata tentative defs -> now forward declarations; strong initialized
 * defs live in the address-ordered block at the end of this file (Phase 4). */

INCLUDE_ASM("build/cxx", LineSegmentIntersectsRect); /* src/cxx/line_box.cc */

INCLUDE_ASM("build/cxx", InitCollectibleEntityFromSpawn); /* src/cxx/enemies_states.cc */

/* Same shape as InitCollectibleEntityFromSpawn but takes a sprite-table
 * pointer (resolved through InitEntityWithSprite) instead of a packed
 * sprite-ID, and uses z=0x3CA. */
INCLUDE_ASM("build/cxx", CreateCollectibleFromSpawn); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", InitCollectibleEntityDirect); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", CreateCollectibleAtPosition); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", InitCollectibleEntity); /* src/cxx/enemies_made.cc */

INCLUDE_ASM("build/cxx", CalcEntityYFromTileHeight); /* src/cxx/enemies.cc */

INCLUDE_ASM("build/cxx", UpdateCollectibleTriggerZone); /* src/cxx/zone_tint.cc */

INCLUDE_ASM("build/cxx", CheckCollectibleOffscreen); /* src/cxx/enemies_made.cc */

INCLUDE_ASM("build/cxx", CollectibleTickCallback); /* src/cxx/foe_tick.cc */

/* Per-frame tick for a collectible with a countdown: decrements the +0x100
 * timer and, when it hits 0, fires the queued state-transition callback, then
 * runs the standard collectible tick (offscreen cull + collision pickup). */
INCLUDE_ASM("build/cxx", TimedCollectibleTickCallback); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", CollectibleTickFinnMode); /* src/cxx/finn_enemy.cc */

/* Attack-token arbitration handler installed while the enemy is in its WALK
 * state. Despite "Walk", the body does no movement — it manages the
 * single-attacker token at +0x108 (holder id) and the +0x106 "ready" flag:
 *   EVT_TOKEN_QUERY  - mark ready; if `attacker` is the current holder, release
 *                      the token; return self (the candidate).
 *   EVT_SET_READY    - mark ready.
 *   EVT_TOKEN_CLAIM  - claim the token if free, returning 1 on success.
 * (NAME reflects the installing state, not behavior — see EntityEventHandlerIdle
 * for the identical logic + an EVT_ANIM_END callback-queue pump.) */
INCLUDE_ASM("build/cxx", EntityEventHandlerWalk); /* src/cxx/enemies_states.cc */

/* Attack-token arbitration installed while IDLE — identical token/ready logic
 * to EntityEventHandlerWalk, plus it pumps the callback queue on EVT_ANIM_END (so
 * an idle enemy still advances its queued state transitions). */
INCLUDE_ASM("build/cxx", EntityEventHandlerIdle); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", SpawnCollectibleParticles); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", CreateCollectibleWithFlags); /* src/cxx/enemies_made.cc */

/* Per-tick "twinkle" driver for sparkle collectibles: runs the base collectible
 * tick, then (while enabled) pulses the sprite brightness through a 4-phase
 * cycle (phase 0 brighten +0xC, 1 hold 0xBF + spawn particle, 2 dim -0xC,
 * 3 rest) and, during the bright hold-phase, periodically spawns a short-lived
 * sparkle particle jittered by rand()&0x1F around the entity's position. The
 * two rand() results are packed as (X | Y<<16) into one InitParticleEntity arg;
 * the spawned particle's TPage is computed via GetTPage(colorMode, 1,
 * vramX & ~0x3F, vramY & ~0xFF) using the same s32-locals idiom as
 * InitFireBall. */
INCLUDE_ASM("build/cxx", CollectibleSparkleTickCallback); /* src/cxx/enemies.cc */

INCLUDE_ASM("build/cxx", TimedSparkleCollectibleTick); /* src/cxx/enemies_states.cc */

/* Per-tick AI driver for the "random behavior" ground enemy (the standard
 * Skullmonkey). Counts down walkDelay (+0x112); when it expires, re-rolls the
 * next state: if the attack-enabled flag (+0x118) is set, 50% chance to attack;
 * otherwise a coin flip between idle and a fresh random behavior. Independently
 * counts down stateTimer (+0x104) to flush the queued-state slot, then runs the
 * shared sparkle/render tick. */
INCLUDE_ASM("build/cxx", WalkerIdleTick); /* src/cxx/enemies_states.cc */

/* Same 0x1001/0x1002/0x1008 switch skeleton as EntityEventHandlerIdle, plus an
 * EVT_ANIM_END countdown on +0x110 (queue at 0, SetAnimationTargetFrameIndex(-1) at 1). */
INCLUDE_ASM("build/cxx", EntityEventHandler0x1001_1002_1008); /* src/cxx/enemies.cc */

/* Behaviorally identical to EntityEventHandlerIdle (attack-token arbitration +
 * EVT_ANIM_END callback-queue pump) — a second copy at its own address. NAME is a
 * placeholder (the hash is just the three handled event ids 0x1001/2/8); it's
 * really another idle-state token handler. */
INCLUDE_ASM("build/cxx", EntityEventHandler0x1001_1002_1008_V2); /* src/cxx/enemies_states.cc */

/* Attack-token arbitration (same as Idle) but on EVT_ANIM_END it arms a random
 * walk-hold timer at +0x112 (rand()&0xF + 8 frames) and transitions the enemy
 * into its walk state — i.e. idle enemies that periodically wander. */
INCLUDE_ASM("build/cxx", EntityEventHandlerWithRandomWalk); /* src/cxx/enemies_states.cc */

/* Idle-skeleton switch + EVT_ANIM_END delay countdown (rand/SetWalk at 0, */
INCLUDE_ASM("build/cxx", EntityEventHandlerWithDelayedWalk); /* src/cxx/enemies.cc */

/* As EntityGroundSnapMovementCallback, but gated by the animation state: only
 * (re)applies the animation's position offsets when the current frame is 0 and
 * the one-shot +0x111 flag is set (clearing it), or unconditionally while the
 * frame is nonzero. Then runs the same two-probe (worldY-7 / worldY+2) ground
 * snap onto the first solid tile found. */
INCLUDE_ASM("build/cxx", EntityGroundSnapWithAnimation); /* src/cxx/enemies_states.cc */

/* Enter walk state with a random walk-hold (rand()&0xF + 4 frames) and a
 * 0x2D-frame state timer before the next transition. */
INCLUDE_ASM("build/cxx", EntityStartWalkWithTimer0x2d); /* src/cxx/enemies_states.cc */

/* As EntityStartWalkWithTimer0x2d but with a shorter 0xA-frame state timer. */
INCLUDE_ASM("build/cxx", EntityStartWalkWithTimer10); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", WalkerState_Idle); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", WalkerState_IdleBlink); /* src/cxx/enemies_states.cc */

/* Same WalkerState_Idle/Idle 3-slot install idiom (event/render-clear/tick),
 * but the event handler is chosen by rand()&1 (EntityEventHandlerWithRandomWalk
 * vs EntityEventHandlerWalk); tick is TimedSparkleCollectibleTick; sprite from
 * spriteIds[4]. */
INCLUDE_ASM("build/cxx", WalkerState_IdleBob); /* src/cxx/enemies.cc */

/* Walker state: second idle (spriteIds[5]). Loops from START_LOOP and arms
 * stateDelay = 3 for EntityEventHandlerWithDelayedWalk.
 *
 * Walker sprite tables hold run, idle, turn, blink, bob, second idle
 * (D_8009D9FC and D_8009DA34 skullmonkeys, D_8009DA18 Ynts). */
INCLUDE_ASM("build/cxx", WalkerState_IdleAlt); /* src/cxx/enemies_states.cc */

/* Walker state: turn around (spriteIds[2]). Faces dir 2 and moves by the
 * animation's own position offsets. */
INCLUDE_ASM("build/cxx", WalkerState_Turn); /* src/cxx/enemies_states.cc */

/* WalkerState_RunDelay{3,2,1}: enter the run state with stateDelay preset
 * to 3/2/1. */
INCLUDE_ASM("build/cxx", WalkerState_RunDelay3); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", WalkerState_RunDelay2); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", WalkerState_RunDelay1); /* src/cxx/enemies_states.cc */

/* Walker state: run (spriteIds[0]). Sets the +0x111 flag, snaps to the ground
 * while moving and loops from START_LOOP. */
INCLUDE_ASM("build/cxx", WalkerState_Run); /* src/cxx/enemies_states.cc */

/* StartAnimSequence4{A,B,C}: kick off a 4-frame canned animation sequence from
 * the corresponding ENEMY_ANIM_SEQUENCE_4{A,B,C}_DATA table. */
INCLUDE_ASM("build/cxx", StartAnimSequence4A); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", StartAnimSequence4B); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", StartAnimSequence4C); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", InitPathFollowingEnemy); /* src/cxx/path_enemy.cc */

INCLUDE_ASM("build/cxx", DestroySoundEmitterEntity); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", SoundEmitterTickCallback); /* src/cxx/path_enemy.cc */

/* Tick while a sound-emitter enemy is stunned: counts the stun timer down and,
 * at 0, transitions to the stun-expired state; then runs the normal update +
 * offscreen cull each frame. */
INCLUDE_ASM("build/cxx", SoundEmitterStunnedTickCallback); /* src/cxx/enemies_states.cc */

/* Minimal event handler: pumps the callback queue on EVT_ANIM_END, ignores
 * everything else, always returns 0. Installed by entities whose only
 * per-frame need is advancing queued state transitions. */
INCLUDE_ASM("build/cxx", EntitySimpleEventPassthrough); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityFollowPathWithWrapping); /* src/cxx/enemies_made.cc */

INCLUDE_ASM("build/cxx", EnemyStartMovingWithSound); /* src/cxx/enemies_made.cc */

/* Re-arms a sound-emitter enemy to its walking-and-emitting state:
 * installs EntityEventHandlerWalk on the +0x08 event slot and
 * SoundEmitterTickCallback on the +0x00 tick slot, then switches the
 * sprite to *e->spriteIdPtr (sprite-id table loaded via the +0x120
 * pointer). Called when the enemy transitions back to active state. */
INCLUDE_ASM("build/cxx", EntityInitSoundEmitterState); /* src/cxx/enemies_states.cc */

/* Sound-emitter "enter idle/stunned" entry: faces the enemy down (dir=2),
 * installs the idle/sound-emit handlers, switches sprite to the second
 * id in the table (e->spriteIdPtr[1]), and queues EntityInitSoundEmitterState
 * as the next state callback (so the enemy automatically re-arms after
 * the stun timer). */
INCLUDE_ASM("build/cxx", EnemyEnterSoundEmitterState); /* src/cxx/enemies_states.cc */

/* Types 24 and 118 share the jumping skullmonkey's sprite bank. Only
 * type 118 receives the green tint and the three-projectile death burst. */

INCLUDE_ASM("build/cxx", InitJumpMonkey); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", JumpMonkeyTick); /* src/cxx/enemies_states.cc */

/* Jumping-monkey idle tick: runs its queued transition once every 0x80 frames
 * (when the low 7 bits of the global frame counter match this entity's phase),
 * then the common tick, which fires three shots on death for type 118. */
INCLUDE_ASM("build/cxx", JumpMonkeyIdleTick); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityEventHandlerWithCountdownToWalk); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", JumpMonkeyState_Idle); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", JumpMonkeyState_IdleLook); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", JumpMonkeyState_Jump); /* src/cxx/enemies_states.cc */

/* Type 41 uses the second jumping skullmonkey bank, alternating between
 * two sets of jump frames each time JumpMonkey2State_JumpA runs. */
INCLUDE_ASM("build/cxx", InitJumpMonkey2); /* src/cxx/enemies_states.cc */

/* Both receivers use the event slot at +8. Unlike GS_NOTIFY_DISPATCH,
 * an empty slot skips just this notification, not the rest of removal. */

INCLUDE_ASM("build/cxx", EnemyDeathWithParticles); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityTimerDeathWithParticles); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityEventHandlerSpawnParticle); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityFallingGravityWithCollision); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", JumpMonkey2State_Idle); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", JumpMonkey2State_JumpA); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", JumpMonkey2State_JumpB); /* src/cxx/enemies_states.cc */

/* True if the entity (after parallax) sits more than 0x140 px left of the
 * camera. Resolves its X via the moveCallbackX FSM slot (GetEntityXPosition
 * dispatch shape, fn $a2 / then-fn $s3), passing the render-bounds value from
 * CalculateEntityRenderBounds. Instruction-perfect; residual is a 2-instr
 * coloring (final (s16)val sra lands $a1 vs target $v0). Permuter. */
INCLUDE_ASM("build/cxx", CheckEntityBehindCamera); /* src/cxx/enemies.cc */

INCLUDE_ASM("build/cxx", InitSnoBloEnemy); /* src/cxx/snoblo.cc */

INCLUDE_ASM("build/cxx", EntityEventHandlerSpawnProjectile); /* src/cxx/thrower.cc */

INCLUDE_ASM("build/cxx", ShootMonkeyState_IdleHigh30); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", ShootMonkeyState_IdleLow30); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", ShootMonkeyState_IdleHigh60); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", ShootMonkeyState_IdleLow60); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", ShootMonkeyState_ShootHigh); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", ShootMonkeyState_ShootLow); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", ShootMonkeyState_Raise); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", ShootMonkeyState_Lower); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", StartAnimSequence3A); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", StartAnimSequence3B); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", StartAnimSequence9Frames); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", InitHeadShooterMonkey); /* src/cxx/enemies_made.cc */

INCLUDE_ASM("build/cxx", EntityEventHandlerSpawnWalkingEnemy); /* src/cxx/dog_keeper.cc */

/* Head-shooting monkey: regrow its head (SQ_SKULL_NORM_SHOOT_HEAD_REGROW_1).
 * Alternates with HeadShooterMonkeyState_Shoot (entity types 47/48).
 * Reads the extended EntityDefinition pointer at +0x100 to pick a
 * "speed/step" byte: 8 if entityType == 0x2F (type 47),
 * otherwise 3 - stored at +0x110. Then loads the regrow sprite
 * (0x35289FAE) and standard animation triad, and queues B as the next
 * state so the next pulse swaps to the sister function.
 *
 * Pulling the entityType field into a u16 temp before the compare colors the
 * (8|3) result into $v0 to match TARGET (cc1 picks $a0 with an inline field
 * read); the do{}while(0) after the store keeps it ahead of the call setup.
 * (Same recipe cracked the sister HeadShooterMonkeyState_Shoot via permuter.) */
INCLUDE_ASM("build/cxx", HeadShooterMonkeyState_Regrow); /* src/cxx/enemies_states.cc */

/* Head-shooting monkey: shoot its head. The sister of HeadShooterMonkeyState_Regrow.
 * Same (8 if entityType==0x2F else 3) speed byte at +0x110, loads the
 * shoot sprite (0x212A9C2D) + standard animation triad, and queues A as
 * the next state so the following pulse swaps back. The entityType field is
 * pulled into a u16 temp before the compare so cc1 colors the (8|3) result
 * into $v0 (matching TARGET) instead of $a0; the do{}while(0) after the store
 * keeps the +0x110 write ahead of the SetEntitySpriteId argument setup. */
INCLUDE_ASM("build/cxx", HeadShooterMonkeyState_Shoot); /* src/cxx/enemies_states.cc */

/* Head-shooting monkey: first shot after init (SQ_SKULL_NORM_SHOOT_HEAD_1).
 * Queues HeadShooterMonkeyState_Regrow, which then alternates with _Shoot. */
INCLUDE_ASM("build/cxx", HeadShooterMonkeyState_ShootFirst); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", InitTimerBasedMenuEntity); /* src/cxx/enemies_made.cc */

INCLUDE_ASM("build/cxx", EnemySpawnerTickCallback); /* src/cxx/kennel.cc */

INCLUDE_ASM("build/cxx", InitPathFollowingHazard); /* src/cxx/enemies_made.cc */

INCLUDE_ASM("build/cxx", DestroySoundEntityWithVoice); /* src/cxx/enemies_states.cc */

/* Idle tick for a path-following sound emitter: pans its voice, and once the
 * global frame counter has advanced past 0xAA (and the render slot is empty),
 * installs the path-follower render callback. Then runs the standard
 * update + damage collision check. */
INCLUDE_ASM("build/cxx", SoundEmitterIdleTickCallback); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityPathFollowerWithTriggerZone); /* src/cxx/drifting.cc */

INCLUDE_ASM("build/cxx", InitPokeMonkey); /* src/cxx/enemies_made.cc */

INCLUDE_ASM("build/cxx", ConditionalCollectibleTick); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityEventHandlerCountdownToWalkWithSprite); /* src/cxx/enemies_made.cc */

INCLUDE_ASM("build/cxx", PokeMonkeyState_Idle); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", PokeMonkeyState_IdleAlt); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", PokeMonkeyState_Poke); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", InitAnimatedTimedCollectible); /* src/cxx/enemies_made.cc */

/* Collectible tick gated by a per-entity frame phase: once every 152 global
 * frames (when frame_counter % 152 matches this entity's phase), retargets the
 * animation to frame (frame_counter / 76), rewinds it, and reinstalls
 * CollectibleTickCallback into the tick slot. Runs the collectible tick every
 * frame regardless. */
INCLUDE_ASM("build/cxx", CollectibleFrameConditionalTick); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", InitEatMonkey); /* src/cxx/enemies_made.cc */

INCLUDE_ASM("build/cxx", InitEntityWithDeathSpawn); /* src/cxx/burster.cc */

INCLUDE_ASM("build/cxx", EntityTimerCountdownDeathSpawn); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityEventHandlerAnimationSwitch); /* src/cxx/enemies_made.cc */

INCLUDE_ASM("build/cxx", EntityEventHandlerTimerCountdown); /* src/cxx/enemies_made.cc */

INCLUDE_ASM("build/cxx", EatMonkeyState_PickIdle); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EatMonkeyState_Idle); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EatMonkeyState_Run); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntitySetFacingRight); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EatMonkeyState_IdleEat); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", InitProjectilePathEntity); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", ProjectilePathFollowerTick); /* src/cxx/enemies.cc */

INCLUDE_ASM("build/cxx", SpawnProjectileEntityDef); /* src/cxx/enemies_made.cc */

INCLUDE_ASM("build/cxx", InitHoverRobot); /* src/cxx/enemies_made.cc */

INCLUDE_ASM("build/cxx", DestroyEntityWithSoundAndChild); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", CollectibleTickWithSoundPanning); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityEventHandlerSpawnMultipleProjectiles); /* src/cxx/bomber.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010C64); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010DE4); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010DE4_800410bc); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010DE4_80041120); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010E04); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010DE4_800411cc); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010DE4_80041230); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010DE4_80041294); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010DE4_800412f8); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010DE4_8004135c); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010DE4_800413c0); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", NopStub_80041424); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", NopStub_8004142c); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80010E04_80041434); /* src/cxx/enemies_states.cc */

INCLUDE_ASM("build/cxx", FreeEntityNoTeardown_80041468); /* src/cxx/enemies_states.cc */

/* enemies .sdata (0x800A5A50..0x800A5B60): {marker=0xFFFF0000, callback}
 * descriptor pairs for the enemy / collectible / platform / hazard / teleporter
 * state machines, with three "END2" (0x32444E45) sentinel+pad terminators
 * embedded mid-table. Migrated from the pooled asm sdata blob (sdata-under-split
 * Phase 4). Address order == declaration order (cc1 2.7.2 emits initialized
 * .sdata in decl order). Five pairs carry friendly names (forward-declared
 * above) used by matched code earlier in the file; the rest use D_ names.
 * Callbacks defined elsewhere are extern-declared; all are cast to EntityCallback. */
u32 D_800A5A50 asm("D_800A5A50") = 0xFFFF0000;
EntityCallback D_800A5A54 asm("D_800A5A54") = (EntityCallback)StartAnimSequence4A;
u32 D_800A5A58 asm("D_800A5A58") = 0xFFFF0000;
EntityCallback D_800A5A5C asm("D_800A5A5C") = (EntityCallback)StartAnimSequence4B;
u32 D_800A5A60 asm("D_800A5A60") = 0xFFFF0000;
EntityCallback D_800A5A64 asm("D_800A5A64") = (EntityCallback)StartAnimSequence4C;
u32 SOUND_EMITTER_STUN_EXPIRED_STATE_MARKER asm("D_800A5A68") = 0xFFFF0000;
EntityCallback SOUND_EMITTER_STUN_EXPIRED_STATE_CALLBACK asm("D_800A5A6C") = (EntityCallback)EnemyStartMovingWithSound;
u32 D_800A5A70 asm("D_800A5A70") = 0xFFFF0000;
EntityCallback D_800A5A74 asm("D_800A5A74") = (EntityCallback)EnemyEnterSoundEmitterState;
u32 D_800A5A78 asm("D_800A5A78") = 0xFFFF0000;
EntityCallback D_800A5A7C asm("D_800A5A7C") = (EntityCallback)JumpMonkeyState_Jump;
u32 D_800A5A80 asm("D_800A5A80") = 0xFFFF0000;
EntityCallback D_800A5A84 asm("D_800A5A84") = (EntityCallback)JumpMonkeyState_Idle;
u32 D_800A5A88 asm("D_800A5A88") = 0xFFFF0000;
EntityCallback D_800A5A8C asm("D_800A5A8C") = (EntityCallback)JumpMonkey2State_Idle;
u32 D_800A5A90 asm("D_800A5A90") = 0xFFFF0000;
EntityCallback D_800A5A94 asm("D_800A5A94") = (EntityCallback)JumpMonkey2State_JumpB;
u32 D_800A5A98 asm("D_800A5A98") = 0xFFFF0000;
EntityCallback D_800A5A9C asm("D_800A5A9C") = (EntityCallback)StartAnimSequence3A;
u32 D_800A5AA0 asm("D_800A5AA0") = 0xFFFF0000;
EntityCallback D_800A5AA4 asm("D_800A5AA4") = (EntityCallback)StartAnimSequence3B;
u32 D_800A5AA8 asm("D_800A5AA8") = 0xFFFF0000;
EntityCallback D_800A5AAC asm("D_800A5AAC") = (EntityCallback)StartAnimSequence9Frames;
u32 D_800A5AB0 asm("D_800A5AB0") = 0xFFFF0000;
EntityCallback D_800A5AB4 asm("D_800A5AB4") = (EntityCallback)HeadShooterMonkeyState_ShootFirst;
u32 D_800A5AB8 asm("D_800A5AB8") = 0xFFFF0000;
EntityCallback D_800A5ABC asm("D_800A5ABC") = (EntityCallback)PokeMonkeyState_Poke;
u32 D_800A5AC0 asm("D_800A5AC0") = 0xFFFF0000;
EntityCallback D_800A5AC4 asm("D_800A5AC4") = (EntityCallback)PokeMonkeyState_Idle;
u32 D_800A5AC8 asm("D_800A5AC8") = 0xFFFF0000;
EntityCallback D_800A5ACC asm("D_800A5ACC") = (EntityCallback)EatMonkeyState_Idle;
u32 ENEMY_ANIMATED_CALLBACK_MARKER asm("D_800A5AD0") = 0xFFFF0000;
EntityCallback ENEMY_ANIMATED_CALLBACK_FN asm("D_800A5AD4") = (EntityCallback)EntitySetFacingRight;

/* .data island 0x8009B55C..0x8009B634 (216B, enemy behavior dispatch tables) migrated from asm. */

AnimSequenceStep ENEMY_ANIM_SEQUENCE_4A_DATA[4] asm("D_8009B55C") = {
    {0xFFFF0000, (EntityCallback)EntityStartWalkWithTimer0x2d},
    {0xFFFF0000, (EntityCallback)WalkerState_RunDelay1},
    {0xFFFF0000, (EntityCallback)WalkerState_Turn},
    {0xFFFF0000, (EntityCallback)StartAnimSequence4A},
};

AnimSequenceStep ENEMY_ANIM_SEQUENCE_4B_DATA[4] asm("D_8009B57C") = {
    {0xFFFF0000, (EntityCallback)EntityStartWalkWithTimer0x2d},
    {0xFFFF0000, (EntityCallback)WalkerState_RunDelay2},
    {0xFFFF0000, (EntityCallback)WalkerState_Turn},
    {0xFFFF0000, (EntityCallback)StartAnimSequence4B},
};

AnimSequenceStep ENEMY_ANIM_SEQUENCE_4C_DATA[4] asm("D_8009B59C") = {
    {0xFFFF0000, (EntityCallback)EntityStartWalkWithTimer0x2d},
    {0xFFFF0000, (EntityCallback)WalkerState_RunDelay3},
    {0xFFFF0000, (EntityCallback)WalkerState_Turn},
    {0xFFFF0000, (EntityCallback)StartAnimSequence4C},
};

AnimSequenceStep ENEMY_ANIM_SEQUENCE_3A_DATA[3] asm("D_8009B5BC") = {
    {0xFFFF0000, (EntityCallback)ShootMonkeyState_IdleLow60},
    {0xFFFF0000, (EntityCallback)ShootMonkeyState_ShootLow},
    {0xFFFF0000, (EntityCallback)StartAnimSequence3A},
};

AnimSequenceStep ENEMY_ANIM_SEQUENCE_3B_DATA[3] asm("D_8009B5D4") = {
    {0xFFFF0000, (EntityCallback)ShootMonkeyState_IdleHigh60},
    {0xFFFF0000, (EntityCallback)ShootMonkeyState_ShootHigh},
    {0xFFFF0000, (EntityCallback)StartAnimSequence3B},
};

AnimSequenceStep ENEMY_ANIM_SEQUENCE_9_FRAME_DATA[9] asm("D_8009B5EC") = {
    {0xFFFF0000, (EntityCallback)ShootMonkeyState_IdleHigh30},
    {0xFFFF0000, (EntityCallback)ShootMonkeyState_ShootHigh},
    {0xFFFF0000, (EntityCallback)ShootMonkeyState_IdleHigh30},
    {0xFFFF0000, (EntityCallback)ShootMonkeyState_Lower},
    {0xFFFF0000, (EntityCallback)ShootMonkeyState_IdleLow30},
    {0xFFFF0000, (EntityCallback)ShootMonkeyState_ShootLow},
    {0xFFFF0000, (EntityCallback)ShootMonkeyState_IdleLow30},
    {0xFFFF0000, (EntityCallback)ShootMonkeyState_Raise},
    {0xFFFF0000, (EntityCallback)StartAnimSequence9Frames},
};
