#include "common.h"
#include "Game/entity.h"

extern void MonkeyMageLightningState_Idle();
extern void MonkeyMageLightningState_Hit();
extern void MonkeyMageState_Idle();
extern void MonkeyMageState_Die();
extern void MonkeyMageState_Hit();
extern void EntityStopSound();
extern void GlennYntisState_Idle();
extern void HazardSelectRandomBehavior();
extern void GlennYntisState_Aggro();
extern void GlennYntisState_Hit1();
extern void GlennYntisDefeatedState();
extern void GlennYntisState_Hit2();
extern void HazardStopSound();
extern void HazardStopSoundAlt();
extern void GlennYntisAnimStateB();
extern void GlennYntisIdleAnimState();
extern void GlennYntisAnimStateC();
extern void BossRandomAttackChoice();
extern void ShrineyGuardAttackCounterState();
extern void ShrineyGuardDeathState();
extern void ShrineyGuardStartLoopingAttackState();
extern void ShrineyGuardReadyAttackState();
extern void ShrineyGuardAttackAnimState();
extern void ShrineyGuardIdleState();
extern void JoeHeadJoeSelectAttackPattern();
extern void JoeHeadJoeDeathAnimState();
extern void JoeHeadJoeState_Hit();
extern void JoeHeadJoeState_Attack1();
extern void JoeHeadJoeState_Attack2();
extern void JoeHeadJoeClearVoice();
extern void JoeHeadJoeClearVoiceAlt();
extern void KloggState_Idle();
extern void KloggDefeatState();
extern void KloggState_Hit();

/* The port takes the PSX argument register as a packed word. */

/* Both receivers use the event slot at +8. Unlike GS_NOTIFY_DISPATCH,
 * an empty slot skips just this notification, not the rest of removal. */

INCLUDE_ASM("build/cxx", InitBackgroundParticleEmitter); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", ParticleEmitterTickCallback); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", EntitySetReadyFlag); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", InitBackgroundSparkleEntity); /* src/cxx/mage_parts.cc */

/* Per-tick fade-in/fade-out animator for background sparkle effects.
 * Counts down revealTimer from its initial value, and uses it to drive a
 * triangle-wave R/G tint on the sprite context: brightness ramps up from
 * 0x40 to 0x150 over the first 11 ticks, then back down. Blue stays
 * pegged at 0x40 to give the sparkle a warm white-yellow tone. When
 * revealTimer hits 0 the fade stops being touched and EntityUpdateCallback
 * is called bare so the sparkle is just rendered statically.
 *
 * SHELVED (1030-byte diff, structurally complete): body matches with
 *     u8 t;
 *     if (e->revealTimer != 0) {
 *         s32 fade = (s32)e->revealTimer - 1;
 *         t = fade;                                      // forces move v0,v1
 *         e->revealTimer = t;
 *         if (t < 0xB) {
 *             brightness = fade << 4;
 *         } else {
 *             brightness = (0x14 - fade) << 4;
 *         }
 *         brightness += 0x40;
 *         u8 *color = e->sprite.base.spriteContext;
 *         color[0x34] = brightness;
 *         color[0x35] = brightness;
 *         color[0x36] = 0x40;
 *     }
 *     EntityUpdateCallback((Entity *)e);
 * but cc1 cross-jumps the if/else arms: it places the simple then-arm's
 * `sll fade<<4` in the bnez delay slot and merges both arms into the
 * fall-through common-code path, eliminating the `j L134` that TARGET
 * keeps. Inline-asm barriers in either arm only partially help (swaps
 * arm order, still removes the j). No clean C-level idiom defeats cc1's
 * tail-merge for this specific shape. */
/* BackgroundSparkleFadeTickCallback @ 0x800470F4 — ramps the sparkle's RGB
 * tint (prim +0x34/+0x35) up then down as the 0x101 countdown decrements
 * (level = counter*16 while counter&0xFF < 0xB, else (0x14-counter)*16; +0x40
 * bias, blue +0x36 pinned 0x40), then runs EntityUpdateCallback. Body verified,
 * but cc1 reorders the e[0x101] store into a branch delay slot and inverts the
 * branch sense, and the ROM keeps a redundant `move v0,v1` copy of the stored
 * value — scheduling/coloring wall (permuter territory). Shelved. */
INCLUDE_ASM("build/cxx", BackgroundSparkleFadeTickCallback); /* src/cxx/mage_parts.cc */

INCLUDE_ASM("build/cxx", BackgroundSparkleContactEventHandler); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", InitBackgroundSparkleRevealState); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", SetEntityAnimationState); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", StartBackgroundSparkleFade); /* src/cxx/bosses_basics.cc */
u32 D_800A5B58[2] asm("D_800A5B58") = {0x32444E45, 0x00000000};

/* gp_rel sdata: strong initialized defs live in the address-ordered block at the
 * end of this file (sdata-under-split Phase 4). These are forward declarations. */

INCLUDE_ASM("build/cxx", InitMonkeyMageLightningEntity); /* src/cxx/mage_parts.cc */

/* Standard entity tick + ready-flag check: when +0x101 is set, notify the
 * GameState event FSM (EVT_GAME_NOTIFY, arg 0, srcEntity=e). S-reg
 * dispatch family (slot pair $s0/$s1, fn $t0, self $s2). */
INCLUDE_ASM("build/cxx", EntityTickWithReadyCheck); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", EntityTickWithTimer); /* src/cxx/bosses.cc */

INCLUDE_ASM("build/cxx", MonkeyMageLightningLightTickCallback); /* src/cxx/mage_bolt_light.cc */

INCLUDE_ASM("build/cxx", MonkeyMageLightningEventHandler); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageLightningEventHandlerWithComplete); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageLightningEventHandlerWithCounter); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageLightningState_Idle); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", MonkeyMageLightningState_Attack); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", MonkeyMageLightningState_AttackWait); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageLightningState_Light); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageLightningState_AttackResume); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageLightningState_Hit); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", InitMonkeyMageBoss); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", MonkeyMageTickCallback); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", EntityTickWithShortTimer); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", MonkeyMageEventHandler); /* src/cxx/bosses.cc */

INCLUDE_ASM("build/cxx", MonkeyMageEventHandlerWithComplete); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", MonkeyMageIdleEventHandler); /* src/cxx/bosses_basics.cc */

/* Single-step waypoint follower. While there are still entries left,
 * copies the current path[idx].x/.y into the entity's worldX/worldY
 * (+0x68/+0x6A) and bumps the counter. Once the counter hits the total
 * waypoint count, dispatches to the queued state via
 * EntityProcessCallbackQueue (which is what wakes up the entity's
 * pending FSM event, typically "arrived at destination").
 *
 * Match notes: cc1 re-reads e->nextWaypointIndex *three* times — once
 * for the bounds check / first index, once between the +0x68 and +0x6A
 * stores, and once for the increment-and-store. Writing it that way
 * in C is the only thing that lines up the lbu/sll/addu sequence. */
INCLUDE_ASM("build/cxx", EntityFollowPathTick); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", MonkeyMageState_Idle); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", EntityStopSound); /* src/cxx/bosses_basics.cc */

/* MonkeyMageState_HitRecover — queued by MonkeyMageState_Hit once the
 * SQ_BOSS_WIZARD_HIT_01 animation ends. Puts the invulnerability bubble
 * (e2, linked at +0x134, sprite SQ_BOSS_WIZARD_INVULNERABLE_BUBBLE) back up:
 * visible, looping START_LOOP..GOTO_START_LOOP from frame 0. The boss (e1)
 * then returns to idle at anim frame 8 with +0x111 = 2. */
INCLUDE_ASM("build/cxx", MonkeyMageState_HitRecover); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", MonkeyMageState_Attack); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageState_Hit); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageState_Die); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageState_DeathWait); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageState_FallBack); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageState_FallFront); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageState_DeathEnd); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", EntitySwapChildPointer); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", InitBonusItemEntity); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", BossHPBarTickCallback); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", InitGlennYntisBoss); /* src/cxx/boss_make.cc */

/* Destructor referenced from boss vtables. Three-phase teardown:
 *   1. Swap collisionVtable to BOSS_SPU_STOP_PRE_VTABLE (D_800112C8) so the
 *      SPU callback (if any) sees the "stopping" vtable, then call
 *      StopSPUVoice with the handle at +0x118.
 *   2. Clear voiceHandle to -1, swap collisionVtable to
 *      BOSS_SPU_CLEANUP_VTABLE (D_80011388), then DestroyEntityAndFreeMemory.
 *   3. If flags bit 0 set, return the BLB-heap allocation.
 *
 * Both vtable writes target the same +0x18 field (collisionVtable); the
 * intermediate D_800112C8 swap is the boss-specific quirk that distinguishes
 * this from playdtor's single-vtable destructor.
 *
 * Match recipe: the lw of voiceHandle MUST be on the line BEFORE the
 * lui/addiu for D_800112C8 because cc1 schedules it into the StopSPUVoice
 * call's delay slot. Likewise the -1 store at +0x118 is folded into the
 * second vtable lui's delay slot. Writing the function as a flat sequence
 * (no temps) produces this. */
INCLUDE_ASM("build/cxx", EntityDestructor_WithSPUVoiceStopAndClear); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", Hazard_TickWithBehaviorTransition); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", GlennYntisEventHandler); /* src/cxx/boss_states.cc */

INCLUDE_ASM("build/cxx", GlennYntisDamageEventHandler); /* src/cxx/glenn_events.cc */

INCLUDE_ASM("build/cxx", GlennYntisAttackEventHandler); /* src/cxx/glenn_events.cc */

INCLUDE_ASM("build/cxx", GlennYntisDeathEventHandler); /* src/cxx/boss_make.cc */

/* GlennYntisState_Idle — boss idle (SQ_BOSS_YNT_IDLE_1) with looping voice.
 * Spawns a positional voice (id 0x7A318245), stashes its handle at +0x118
 * so HazardStopSound can release it later, primes the behaviour timer at
 * +0x114 to 0x12C (300 frames), installs the Glenn-Yntis event handler and
 * the Hazard tick (which decrements the timer and dispatches to
 * HAZARD_TIMER_EXPIRED_STATE), sets the active sprite (0x8068815C), and
 * queues the HAZARD_STOP_SOUND_STATE on the regular queued-state slot. */
INCLUDE_ASM("build/cxx", GlennYntisState_Idle); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", HazardStopSound); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", GlennYntisState_Aggro); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", GlennYntisState_Hit1); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", HazardStopSoundAlt); /* src/cxx/bosses_basics.cc */

/* GlennYntis second hit reaction (SQ_BOSS_YNT_HIT_2): installs the attack
 * event handler on +0x08, CollectibleTickCallback on the tick slot, sets
 * the active sprite (0x407801DC), clears the attack-counter and phase
 * timer (+0x111/+0x112), then queues GlennYntisSetPhaseFromHP on the
 * queued-state slot. */
INCLUDE_ASM("build/cxx", GlennYntisState_Hit2); /* src/cxx/bosses_basics.cc */

/* Re-arms a boss-state countdown (+0x112 = idleTimeout) to (5 - boss_hp)
 * frames, picks a fresh idle animation via GlennYntisSelectRandomAnimState,
 * then installs GlennYntisState_Idle on the queued-state slot
 * (sprite.queuedStateMarker @ +0x98). Used when a phase transition starts. */
INCLUDE_ASM("build/cxx", GlennYntisSetPhaseFromHP); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", HazardSelectRandomBehavior); /* src/cxx/bosses_basics.cc */

/* GlennYntisSelectRandomAnimState — rolls rand() & 7 and dispatches to
 * one of three anim sub-states via EntitySetState (so the next-frame
 * processor consumes it). Distribution: r in [0,3) → AnimStateB,
 * r in [3,6) → IdleAnimState, r in [6,8) → AnimStateC. Then queues
 * GlennYntisState_Idle on the queued-state slot to re-emit the
 * sound-effect on the following tick. */
INCLUDE_ASM("build/cxx", GlennYntisSelectRandomAnimState); /* src/cxx/bosses_basics.cc */

/* Glenn Yntis boss "idle anim" state: installs the attack event handler
 * on the event slot (+0x08) and CollectibleTickCallback on the tick slot
 * (+0x00), switches sprite to 0x2D688254 (boss idle frame), and clears
 * the +0x111 active-timer byte. Called by GlennYntisSelectRandomAnimState
 * when the idle animation is picked. */
INCLUDE_ASM("build/cxx", GlennYntisIdleAnimState); /* src/cxx/bosses_basics.cc */

/* Sibling of GlennYntisIdleAnimState — same handler/tick install, just
 * uses sprite-id 0x2B79835D (alt boss frame B). */
INCLUDE_ASM("build/cxx", GlennYntisAnimStateB); /* src/cxx/bosses_basics.cc */

/* Sibling of GlennYntisIdleAnimState — same handler/tick install, just
 * uses sprite-id 0x69588258 (alt boss frame C). */
INCLUDE_ASM("build/cxx", GlennYntisAnimStateC); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", GlennYntisDefeatedState); /* src/cxx/boss_states.cc */

INCLUDE_ASM("build/cxx", GlennYntisVictoryCallback); /* src/cxx/bosses_basics.cc */

/* =========================================================================
 *  SHRINEY GUARD (a.k.a. "Shriney Guard" / boss of MEGA level 5)
 * =========================================================================
 *
 *  Entity type  : ENTITY_TYPE_101_BOSS_SHRINEY_GUARD (0x65)
 *  Vtable       : SHRINEY_GUARD_VTABLE  @ D_800112A8
 *  Aux alloc    : 0x2710 (10000) bytes from BLB heap (auxiliary sprite stack)
 *  Init sprite  : 0xA8482860  (DOWN_MOUNTLET — boss base sprite, 0xA2 x 0xF0)
 *  Sprite roster:
 *      0xA8482860  BASE       — initial sprite (set in InitEntitySprite)
 *      0x09382152  IDLE       — passive idle pose
 *      0x4C106054  WINDUP     — attack windup (single-attack path)
 *      0x40106054  LOOP_LINK  — first frame of the looping-attack chain
 *      0x2C182010  LOOP_START — looping attack stun-window stance
 *      0x08192250  READY      — facing the player just before a slam
 *      0x085860D4  SLAM       — the actual slam animation (movement-driven)
 *      0x0A1820D4  DEATH      — death pose (set in ShrineyGuardDeathState)
 *  Anim helpers:
 *      SetAnimationLoopFrame(FE_START_LOOP) — slam-anim loop frame id
 *      SetAnimationLoopFrame(ANIM_SHRINEY_GUARD_LOOP_KEYFRAME) — looping-attack second-loop id
 *      SetAnimationSpriteCallback(FE_GOTO_START_LOOP) — anim-finished callback hash
 *
 *  Health: PlayerState.boss_hp (PLAYER_STATE_DATA[+0x1D]) is set to 3 by
 *  InitShrineyGuardBoss. ShrineyGuardBossEventHandler decrements it on damage event 0x1002
 *  and dispatches into ShrineyGuardStartLoopingAttackState while hp>0, or
 *  ShrineyGuardDeathState when hp reaches 0. Confirmed by runtime trace
 *  game_watcher/logs/struct_watch_20260621_110109.jsonl (boss_hp 3→2→1→0,
 *  three damage hits, then respawn on player death):
 *      f0405: spawn (boss_hp 0->3)
 *      f0592: hit 1 (shake=19, hp 3->2)
 *      f0805: hit 2 (shake=19, hp 2->1)
 *      f0929: player death  (shake=28)
 *      f1053: respawn (boss_hp 0->3)
 *      f1180,f1360,f1541: three damage hits → death (shake=19 throughout)
 *
 *  FSM markers (gp_rel pair: marker | callback):
 *      D_800A5BE8/EC  init-state         → BossRandomAttackChoice
 *      D_800A5BF0/F4  idle-timeout fires → ShrineyGuardAttackCounterState
 *      D_800A5BF8/FC  damage to death    → ShrineyGuardDeathState
 *      D_800A5C00/04  damage but alive   → ShrineyGuardStartLoopingAttackState
 *      D_800A5C08/0C  slam decel == 0    → ShrineyGuardReadyAttackState
 *      D_800A5C10/14  repeat (<3 attacks)→ ShrineyGuardAttackAnimState
 *      D_800A5C18/1C  finish (3 attacks) → ShrineyGuardIdleState
 *  (markers are tag 0xFFFF0000 so EntitySetState matches against them.)
 *
 *  Per-entity scratch layout (overlay on SpriteEntity, see ShrineyGuardEntity
 *  typedef above):
 *      +0x10C  readyFlag   — 0=idle, 1=slam-armed (set by AttackEventHandler),
 *                            2=stun/death (set by StartLoop & DeathState)
 *      +0x110  destLevel   — level number written to GS.direct_level_load on
 *                            victory (read from EntitySpawnData[+0xC] in init)
 *      +0x111  activeTimer — ShrineyGuardActiveEventHandler decrement target
 *      +0x112  idleTimeout — frames until boss issues next attack (init 0xB4
 *                            = 180 frames; BossRandomAttackChoice resets 0x5A)
 *      +0x113  stunTimer   — StartLoopAttackState arms with 5; StunTick decays
 *      +0x114  attackCounter — number of consecutive slams (resets at 3)
 *      +0x115  stunActive  — 1 while ReadyAttack windup is playing
 *      +0x118  slamVelocity  (s32, 16.16 fixed)  — see MoveCallback below
 *      +0x11C  slamFrameCounter (u8)             — see MoveCallback below
 *
 *  Slam physics (ShrineyGuardMoveCallback):
 *      max velocity = 0x50000   (~5.0 world-units per frame)
 *      accel        = +0x8000   (~0.5/frame) for the first 25 (0x19) frames
 *      decel        = -0x1800   (~0.094/frame) after frame 25
 *      direction    = sign from entity facing byte (+0x74: 0=right, 1=left)
 *      total slam   ≈ 78 frames (~1.56 s at 50fps) before vel reaches 0
 *      on vel == 0  → EntitySetState(D_800A5C08, ShrineyGuardReadyAttackState)
 *
 *  Magic event ARG constants (consumed by ShrineyGuardBossEventHandler, event==0x0001):
 *      FE_START_PROJECTILE (0x400B43A0)  spawn directional projectile  (offset ±0x38 X from facing)
 *      FE_SCREEN_SHAKE (0x18443181)  set GS+0x11A = 0x14           (intro/cinematic trigger)
 *      FE_START_FADE (0x46384180)  clear GS.level_active +
 *                  CreateFadeOverlayEntity()     (level-end fade)
 *  Magic event ARG (consumed by ShrineyGuardAttackEventHandler, event==1):
 *      FE_START_LOOP  player landed on head: install ShrineyGuardMoveCallback on
 *                  +0x1C/0x20 movement slot, set readyFlag=1, stunActive=0
 *
 *  Companion entities:
 *    - The shriney-styled sound-emitting CLAYBALL (entity type 0x5D) shares
 *      a name prefix but is implemented in clayball.c
 *      (InitBonusClayballEntity / ShrineyGuardSoundUpdateTick /
 *       ShrineyGuardEventWithSound / ShrineyGuardDestroyWithSoundCleanup).
 *      It is the audio-driven rolling variant the boss summons; it manages
 *      its own SPU voices and is NOT the boss entity itself.
 *
 *  Cross-references:
 *      docs/systems/boss-ai/boss-shriney-guard.md  (per-boss design notes)
 *      docs/systems/boss-entity-pattern.md         (shared boss layout)
 *      docs/systems/player/trace-findings.md       (runtime trace evidence)
 * ========================================================================= */

/* Boss-entity constructor invoked from EntityType101_Boss_ShrineyGuard_Init
 * in entinit.c. Allocates the 0x2710-byte auxiliary sprite stack from the
 * BLB heap, copies the player-state boss_hp byte (now 3) into aux[+0x100],
 * pointer-chases EntitySpawnData[+0xC] into main[+0x110] to remember the
 * destination level, installs SHRINEY_GUARD_VTABLE at +0x18, writes
 * PLAYER_STATE_DATA[+0x1D] = 3 (boss HP), then EntitySetState into the
 * D_800A5BE8 marker which dispatches BossRandomAttackChoice. Finally sets
 * the idle timeout (+0x112) to 0xB4 (180 frames) and arms +0x115. */
INCLUDE_ASM("build/cxx", InitShrineyGuardBoss); /* src/cxx/boss_make.cc */

/* Shared enemy per-tick driver used by the Shriney Guard, Glenn Yntis and
 * other "hit-on-bounce" enemies. Runs the entity's own update callback,
 * then — unless readyFlag (+0x10C) == 2 (stunned/death lockout) — invokes
 * the standard collision wrapper (CollisionCheckWrapper(2, 0x1000)) which
 * dispatches events 0x1001/0x1002 to whoever hits the boss. Finally
 * inspects the +0x106 death flag and runs the queued callback slot at
 * +0x98/0x9C if the entity has been marked dead. */
INCLUDE_ASM("build/cxx", EnemyUpdateWithCollisionAndDeath); /* src/cxx/foe_deaths.cc */

/* Per-tick callback installed by ShrineyGuardIdleState. Decrements the
 * idle-timeout byte and, when it hits 0, transitions through
 * D_800A5BF0 → ShrineyGuardAttackCounterState (i.e. boss has been idle
 * long enough; pick the next attack). Always also runs the shared
 * EnemyUpdateWithCollisionAndDeath tick so collision still fires. */
INCLUDE_ASM("build/cxx", ShrineyGuardIdleTickCallback); /* src/cxx/bosses_basics.cc */

/* Per-tick callback installed by ShrineyGuardStartLoopingAttackState. Counts
 * the 5-frame stun window down; once it elapses the boss is re-armed by
 * clearing stunActive (+0x115) and re-asserting readyFlag (+0x10C) = 1, so
 * the next player-bounce hit will trigger AttackEventHandler again. */
INCLUDE_ASM("build/cxx", ShrineyGuardStunTickCallback); /* src/cxx/bosses_basics.cc */

/* Master event dispatcher for boss-class entities (shared by Shriney
 * Guard, Glenn Yntis, Joe-Head-Joe, Klogg). Handles:
 *   event 0x0001 (script triggers) — fires several arg2-keyed magic
 *     constants:
 *       FE_START_PROJECTILE (0x400B43A0) → spawn a directional projectile via
 *                    InitDirectionalPositionEntity (X offset ±0x38 based
 *                    on facing +0x74).
 *       FE_SCREEN_SHAKE (0x18443181) → write GS+0x11A = 0x14 (intro/cinematic flag).
 *       FE_START_FADE (0x46384180) → clear GS.level_active + spawn a fade-overlay entity
 *                    (CreateFadeOverlayEntity), triggering the end-of-
 *                    level transition.
 *   event 0x1001 (player bounce land)  — sets readyFlag (+0x10C)=1 unless
 *     stunActive (+0x115) already set; dispatches the queued state slot.
 *   event 0x1002 (player attack hit)   — decrements PLAYER_STATE_DATA
 *     [+0x1D] (boss_hp). If hp>0 → EntitySetState(D_800A5C00,
 *     ShrineyGuardStartLoopingAttackState). If hp==0 → EntitySetState
 *     (D_800A5BF8, ShrineyGuardDeathState).
 *   event 0x1008 (force-death/cleanup) — synchronous teardown path. */
INCLUDE_ASM("build/cxx", ShrineyGuardBossEventHandler); /* src/cxx/guard_events.cc */

/* Wrapper-event-handler installed by ShrineyGuardReadyAttackState /
 * StartLoopAttackState / DeathState. Forwards events to ShrineyGuardBossEventHandler
 * (so damage/spawn/level-end still works) but also services event 0x0002
 * which is the per-tick "anim heartbeat" — used to count down activeTimer
 * (+0x111) and call SetAnimationTargetFrameIndex(-1) to drop the current animation
 * once it reaches zero (effectively a finite-time sprite). When the timer
 * is already 0, advances the queued-state slot. */
INCLUDE_ASM("build/cxx", ShrineyGuardActiveEventHandler); /* src/cxx/bosses_basics.cc */

/* Event handler installed by ShrineyGuardAttackAnimState (the slam-anim).
 * On event 0x0001 with arg2 == FE_START_LOOP (an anim-keyframe trigger fired
 * from inside the slam animation), it overwrites the entity's movement
 * slot (+0x1C/0x20) with ShrineyGuardMoveCallback, sets readyFlag
 * (+0x10C) = 1 and clears stunActive (+0x115). This is what kicks off
 * the horizontal slam: until this frame the boss was rooted; from this
 * frame on MoveCallback drives the velocity ramp. */
INCLUDE_ASM("build/cxx", ShrineyGuardAttackEventHandler); /* src/cxx/bosses_basics.cc */

/* Movement callback installed mid-animation by AttackEventHandler. Each
 * tick:
 *   - increment +0x11C (slamFrameCounter, u8) — gated against 0xFF
 *   - if slamFrameCounter < 0x19 (25): add 0x8000 to +0x118
 *     (slamVelocity, s32 16.16), clamp at 0x50000 (~5.0/frame)
 *   - else: subtract 0x1800 from slamVelocity; if it reaches 0 dispatch
 *     EntitySetState(D_800A5C08, ShrineyGuardReadyAttackState).
 *   - apply ±slamVelocity to (worldX hi:lo at +0x68:+0x6C) according to
 *     facing byte (+0x74) — 0 = move right, 1 = move left.
 * Net effect: a 25-frame acceleration ramp followed by a 53-frame decel,
 * ~78 frames total (≈1.56 s at 50 fps PAL). */
INCLUDE_ASM("build/cxx", ShrineyGuardMoveCallback); /* src/cxx/boss_states.cc */

/* State entered from D_800A5BE8 (init) and from the idle-timeout marker.
 * Resets idleTimeout to 0x5A (90 frames ≈ 1.8 s — the time the boss
 * "shows" its next attack), then 50/50 RNG picks between the single
 * attack-windup path (ShrineyGuardSetAttackState) and the looping
 * attack path (ShrineyGuardSetLoopingAttackState). */
INCLUDE_ASM("build/cxx", BossRandomAttackChoice); /* src/cxx/bosses_basics.cc */

/* Reached when the idle-timeout marker fires (boss has been idle long
 * enough). Counts how many slams have already been queued in this idle
 * cycle (+0x114, attackCounter): if < 3 → loop back through
 * SHRINEY_GUARD_REPEAT_ATTACK_STATE (ShrineyGuardAttackAnimState);
 * otherwise reset counter and dispatch SHRINEY_GUARD_FINISH_ATTACK_STATE
 * (ShrineyGuardIdleState) so the boss returns to the idle pose. */
INCLUDE_ASM("build/cxx", ShrineyGuardAttackCounterState); /* src/cxx/bosses_basics.cc */

/* Switches the boss into its single attack-windup state: installs
 * ShrineyGuardBossEventHandler on the +0x08 event slot and ShrineyGuardIdleTickCallback
 * on the +0x00 tick slot, then switches the sprite to 0x4C106054
 * (WINDUP — animation frame the player can bounce on to trigger the
 * slam via AttackEventHandler/FE_START_LOOP). */
INCLUDE_ASM("build/cxx", ShrineyGuardSetAttackState); /* src/cxx/bosses_basics.cc */

/* Variant of ShrineyGuardSetAttackState used for the chained/looping
 * attack: same handler+tick install but the sprite-id is 0x40106054 (the
 * LOOP_LINK frame), and additionally calls SetAnimationLoopFrame
 * (ANIM_SHRINEY_GUARD_LOOP_KEYFRAME) with ((u8*)e)[0x111]=2 packed in the delay slot, plus
 * SetAnimationSpriteCallback(FE_GOTO_START_LOOP) + SetAnimationFrameIndex(0)
 * to drive the looping-attack second-loop, and queues
 * ShrineyGuardSetAttackState on the +0x98 queued-state slot so each loop
 * iteration falls through to a single-attack windup. */
INCLUDE_ASM("build/cxx", ShrineyGuardSetLoopingAttackState); /* src/cxx/bosses_basics.cc */

/* Passive idle state, dispatched from the FINISH_ATTACK marker (after the
 * boss has slammed 3 times). Installs ShrineyGuardActiveEventHandler on
 * +0x08, clears activeTimer (+0x111) = 0, installs
 * EnemyUpdateWithCollisionAndDeath on +0x00, sets sprite-id 0x09382152
 * (IDLE pose), and queues BossRandomAttackChoice on the +0x98 queued-state
 * slot so the next idle-timeout will pick a fresh attack pattern. */
INCLUDE_ASM("build/cxx", ShrineyGuardIdleState); /* src/cxx/bosses_basics.cc */

/* Slam-animation state, dispatched via the REPEAT_ATTACK marker (and
 * also re-entered each loop iteration). Installs ShrineyGuardAttack
 * EventHandler on +0x08 and EnemyUpdateWithCollisionAndDeath on +0x00,
 * sprite-id 0x085860D4 (SLAM frame), clears slamVelocity (+0x118) and
 * slamFrameCounter (+0x11C) so the upcoming AttackEventHandler/FE_START_LOOP
 * trigger can start the ramp from zero. Sets the anim loop frame to
 * FE_START_LOOP (so the keyframe fires) and the sprite callback to
 * FE_GOTO_START_LOOP (the shared anim-finished hash). */
INCLUDE_ASM("build/cxx", ShrineyGuardAttackAnimState); /* src/cxx/bosses_basics.cc */
/* Entered from the D_800A5C08 marker (set by MoveCallback when the slam
 * velocity decays to 0). Sets stunActive (+0x115) = 1, calls
 * SetEntityFacingDirection(e, 2) (face the player), clears readyFlag
 * (+0x10C) = 0, installs ShrineyGuardActiveEventHandler on +0x08, clears
 * activeTimer (+0x111) = 0, installs EnemyUpdateWithCollisionAndDeath on
 * +0x00, sprite-id 0x08192250 (READY pose), and queues
 * BossRandomAttackChoice on +0x98 so the windup completion advances the
 * FSM. This is the "stand up and re-aim" moment between slams. */
/* ShrineyGuardReadyAttackState — sets stunActive (+0x115) = 1, readyFlag
 * (+0x10C) = 0, calls SetEntityFacingDirection(e, 2), installs
 * ShrineyGuardActiveEventHandler on +0x08, clears activeTimer (+0x111),
 * installs EnemyUpdateWithCollisionAndDeath on +0x00, sprite 0x08192250,
 * clears render slot, queues BossRandomAttackChoice on +0x98. */
INCLUDE_ASM("build/cxx", ShrineyGuardReadyAttackState); /* src/cxx/bosses_basics.cc */

/* Entered from ShrineyGuardBossEventHandler/event 0x1002 (damage but hp > 0). Sets
 * stunTimer (+0x113) = 5, clears stunActive (+0x115), sets readyFlag
 * (+0x10C) = 2 (stun lockout — prevents EnemyUpdateWithCollisionAndDeath
 * from re-firing collision until the stun expires), installs
 * ShrineyGuardActiveEventHandler on +0x08, clears activeTimer (+0x111) = 0,
 * installs ShrineyGuardStunTickCallback on +0x00, sprite-id 0x2C182010
 * (LOOP_START / stun pose), and queues ShrineyGuardAttackCounterState
 * on +0x98 so after the 5-frame stun the boss decides whether to repeat
 * or finish its attack chain.
 *
 * SKIP: cc1 register allocator picks v1 for fn-ptr load (v0 busy with byte
 * write constants 5/2), produces same 57 instrs but different reg choice. */
INCLUDE_ASM("build/cxx", ShrineyGuardStartLoopingAttackState); /* src/cxx/boss_states.cc */

/* Entered from ShrineyGuardBossEventHandler/event 0x1002 when boss_hp reaches 0.
 * Sprite-id 0x0A1820D4 (DEATH pose), writes g_pGameState[+0x19C] = 1 and
 * g_pGameState[+0x19D] = entity[+0x110] (the destination-level number
 * cached at init), sets readyFlag (+0x10C) = 2 (death lockout), installs
 * ShrineyGuardActiveEventHandler + EnemyUpdateWithCollisionAndDeath,
 * EntitySetRenderFlags(e, 0) to drop visibility, and queues
 * ShrineyGuardDeathCallback on +0x98 so the next queued-state dispatch
 * actually triggers the level transition. */
INCLUDE_ASM("build/cxx", ShrineyGuardDeathState); /* src/cxx/boss_states.cc */

/* Final death tick: copies the cached destination-level byte (+0x110,
 * set at init from EntitySpawnData[+0xC]) into GS.direct_level_load
 * (== 99 in vanilla MEGA → main menu / credits) and sets the entity-dead
 * flag (+0x106) = 1 so the entity-manager garbage-collects the boss next
 * tick. The DispatcherTickCallback running game-state then sees
 * direct_level_load != 0 and performs the cross-level transition. */
INCLUDE_ASM("build/cxx", ShrineyGuardDeathCallback); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", InitJoeHeadJoeBoss); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeBossDestructor); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeUpdateWithCollisionCheck); /* src/cxx/breakables.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoe_CheckAttackAndUpdate); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeAttackEventHandler); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeBounceEventHandler); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeDeathEventHandler); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeSelectAttackPattern); /* src/cxx/boss_states.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeCheckPlayerInAttackRange); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeSetIdleState); /* src/cxx/boss_states.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeClearVoice); /* src/cxx/bosses_basics.cc */

/* JoeHeadJoeState_Turn — faces the player (direction = 2), clears
 * the misc counter at +0x117, re-arms the standard tick + bounce-event
 * handlers, sets the attack sprite (0x8A3809F2), and queues
 * JoeHeadJoeSetIdleState on the queued-state slot so the boss returns to
 * idle once the attack callback finishes. The byte-clear at +0x117 lives
 * in the SetEntityFacingDirection delay slot. */
INCLUDE_ASM("build/cxx", JoeHeadJoeState_Turn); /* src/cxx/bosses_basics.cc */

/* JoeHeadJoeState_Hit — install active-mode callbacks on a Joe-Head-
 * Joe boss. Resets the per-state misc counter at +0x117 and arms the
 * "active" flag at +0x116, installs the standard
 * JoeHeadJoeUpdateWithCollisionCheck tick + JoeHeadJoeBounceEventHandler
 * event handlers, sets the active sprite (0x1A3109B2), and queues the
 * JoeHeadJoeMoveAndCheckAttack callback on the queued-state slot. */
INCLUDE_ASM("build/cxx", JoeHeadJoeState_Hit); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeMoveAndCheckAttack); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeClearVoiceAlt); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeState_Attack1); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeState_Attack2); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeDeathAnimState); /* src/cxx/boss_states.cc */

INCLUDE_ASM("build/cxx", KloggDeathCallback); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", InitKloggBoss); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", KloggDestroyCallback); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", SpawnParticleAndMenuEntity); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", KloggUpdateWithSound); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", KloggUpdateWithTimer); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", KloggEventHandler); /* src/cxx/klogg_events.cc */

INCLUDE_ASM("build/cxx", EntityCollision_EnemyHitWithCallback); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", KloggDeathEventHandler); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", KloggMoveToTargetPosition); /* src/cxx/boss_states.cc */

INCLUDE_ASM("build/cxx", KloggSpawnProjectilesCallback); /* src/cxx/klogg_throw.cc */

INCLUDE_ASM("build/cxx", KloggSetMoveState); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", KloggState_Idle); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", KloggState_Hit); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", KloggDefeatState); /* src/cxx/boss_states.cc */

INCLUDE_ASM("build/cxx", MonkeyMageDeathCallback); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", MonkeyMageDestroyCallback); /* src/cxx/bosses.cc */

INCLUDE_ASM("build/cxx", MonkeyMagePartDestroyCallback); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", MonkeyMagePlatformDestroyCallback); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", MonkeyMageForceFieldDestroyCallback); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", MonkeyMageAuxDestroyCallback); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", MonkeyMageBossPartDestroyCallback); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", MonkeyMageHUDDestroyCallback); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", func_8004F024); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", func_8004F02C); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", MonkeyMageSimpleDestroyCallback); /* src/cxx/bosses_basics.cc */

INCLUDE_ASM("build/cxx", FreeEntityAllocOnly); /* src/cxx/bosses_basics.cc */

/* bosses .sdata (0x800A5B60..0x800A5D10): {marker=0xFFFF0000, callback} descriptor
 * pairs for the Monkey Mage lightning / Monkey Mage / hazard / GlennYntis / ShrineyGuard / JoeHeadJoe / projectile
 * / clayball boss state machines, with three "END2" (0x32444E45) sentinel+pad
 * terminators embedded mid-table. Migrated from the pooled asm sdata blob
 * (sdata-under-split Phase 4). Address order == declaration order (cc1 2.7.2 emits
 * initialized .sdata in decl order). Eleven pairs carry friendly names
 * (forward-declared near the top of the file) used by matched code; the rest use
 * D_ names. Callbacks defined elsewhere are extern-declared; all cast to EntityCallback. */
u32 D_800A5B60 asm("D_800A5B60") = 0xFFFF0000;
EntityCallback D_800A5B64 asm("D_800A5B64") = (EntityCallback)MonkeyMageLightningState_Idle;
u32 MONKEY_MAGE_LIGHTNING_HIT_STATE_MARKER asm("D_800A5B68") = 0xFFFF0000;
EntityCallback MONKEY_MAGE_LIGHTNING_HIT_STATE_CALLBACK asm("D_800A5B6C") = (EntityCallback)MonkeyMageLightningState_Hit;
u32 D_800A5B70 asm("D_800A5B70") = 0xFFFF0000;
EntityCallback D_800A5B74 asm("D_800A5B74") = (EntityCallback)MonkeyMageState_Idle;
u32 D_800A5B78 asm("D_800A5B78") = 0xFFFF0000;
EntityCallback D_800A5B7C asm("D_800A5B7C") = (EntityCallback)MonkeyMageState_Die;
u32 D_800A5B80 asm("D_800A5B80") = 0xFFFF0000;
EntityCallback D_800A5B84 asm("D_800A5B84") = (EntityCallback)MonkeyMageState_Hit;
u32 D_800A5B88 asm("D_800A5B88") = 0xFFFF0000;
EntityCallback D_800A5B8C asm("D_800A5B8C") = (EntityCallback)EntityStopSound;
u32 D_800A5B90 asm("D_800A5B90") = 0xFFFF0000;
EntityCallback D_800A5B94 asm("D_800A5B94") = (EntityCallback)GlennYntisState_Idle;
u32 HAZARD_TIMER_EXPIRED_STATE_MARKER asm("D_800A5B98") = 0xFFFF0000;
EntityCallback HAZARD_TIMER_EXPIRED_STATE_CALLBACK asm("D_800A5B9C") = (EntityCallback)HazardSelectRandomBehavior;
u32 D_800A5BA0 asm("D_800A5BA0") = 0xFFFF0000;
EntityCallback D_800A5BA4 asm("D_800A5BA4") = (EntityCallback)GlennYntisState_Aggro;
u32 D_800A5BA8 asm("D_800A5BA8") = 0xFFFF0000;
EntityCallback D_800A5BAC asm("D_800A5BAC") = (EntityCallback)GlennYntisState_Hit1;
u32 D_800A5BB0 asm("D_800A5BB0") = 0xFFFF0000;
EntityCallback D_800A5BB4 asm("D_800A5BB4") = (EntityCallback)GlennYntisDefeatedState;
u32 D_800A5BB8 asm("D_800A5BB8") = 0xFFFF0000;
EntityCallback D_800A5BBC asm("D_800A5BBC") = (EntityCallback)GlennYntisState_Hit2;
u32 HAZARD_STOP_SOUND_STATE_MARKER asm("D_800A5BC0") = 0xFFFF0000;
EntityCallback HAZARD_STOP_SOUND_STATE_CALLBACK asm("D_800A5BC4") = (EntityCallback)HazardStopSound;
u32 HAZARD_IDLE_WITH_SOUND_STATE_MARKER asm("D_800A5BC8") = 0xFFFF0000;
EntityCallback HAZARD_IDLE_WITH_SOUND_STATE_CALLBACK asm("D_800A5BCC") = (EntityCallback)HazardStopSoundAlt;
u32 GLENN_YNTIS_ANIM_B_STATE_MARKER asm("D_800A5BD0") = 0xFFFF0000;
EntityCallback GLENN_YNTIS_ANIM_B_STATE_CALLBACK asm("D_800A5BD4") = (EntityCallback)GlennYntisAnimStateB;
u32 GLENN_YNTIS_ANIM_IDLE_STATE_MARKER asm("D_800A5BD8") = 0xFFFF0000;
EntityCallback GLENN_YNTIS_ANIM_IDLE_STATE_CALLBACK asm("D_800A5BDC") = (EntityCallback)GlennYntisIdleAnimState;
u32 GLENN_YNTIS_ANIM_C_STATE_MARKER asm("D_800A5BE0") = 0xFFFF0000;
EntityCallback GLENN_YNTIS_ANIM_C_STATE_CALLBACK asm("D_800A5BE4") = (EntityCallback)GlennYntisAnimStateC;
u32 D_800A5BE8 asm("D_800A5BE8") = 0xFFFF0000;
EntityCallback D_800A5BEC asm("D_800A5BEC") = (EntityCallback)BossRandomAttackChoice;
u32 SHRINEY_GUARD_IDLE_TIMEOUT_STATE_MARKER asm("D_800A5BF0") = 0xFFFF0000;
EntityCallback SHRINEY_GUARD_IDLE_TIMEOUT_STATE_CALLBACK asm("D_800A5BF4") = (EntityCallback)ShrineyGuardAttackCounterState;
u32 D_800A5BF8 asm("D_800A5BF8") = 0xFFFF0000;
EntityCallback D_800A5BFC asm("D_800A5BFC") = (EntityCallback)ShrineyGuardDeathState;
u32 D_800A5C00 asm("D_800A5C00") = 0xFFFF0000;
EntityCallback D_800A5C04 asm("D_800A5C04") = (EntityCallback)ShrineyGuardStartLoopingAttackState;
u32 D_800A5C08 asm("D_800A5C08") = 0xFFFF0000;
EntityCallback D_800A5C0C asm("D_800A5C0C") = (EntityCallback)ShrineyGuardReadyAttackState;
u32 SHRINEY_GUARD_REPEAT_ATTACK_STATE_MARKER asm("D_800A5C10") = 0xFFFF0000;
EntityCallback SHRINEY_GUARD_REPEAT_ATTACK_STATE_CALLBACK asm("D_800A5C14") = (EntityCallback)ShrineyGuardAttackAnimState;
u32 SHRINEY_GUARD_FINISH_ATTACK_STATE_MARKER asm("D_800A5C18") = 0xFFFF0000;
EntityCallback SHRINEY_GUARD_FINISH_ATTACK_STATE_CALLBACK asm("D_800A5C1C") = (EntityCallback)ShrineyGuardIdleState;
u32 JOE_HEAD_JOE_ATTACK_TIMEOUT_STATE_MARKER asm("D_800A5C20") = 0xFFFF0000;
EntityCallback JOE_HEAD_JOE_ATTACK_TIMEOUT_STATE_CALLBACK asm("D_800A5C24") = (EntityCallback)JoeHeadJoeSelectAttackPattern;
u32 D_800A5C28 asm("D_800A5C28") = 0xFFFF0000;
EntityCallback D_800A5C2C asm("D_800A5C2C") = (EntityCallback)JoeHeadJoeDeathAnimState;
u32 D_800A5C30 asm("D_800A5C30") = 0xFFFF0000;
EntityCallback D_800A5C34 asm("D_800A5C34") = (EntityCallback)JoeHeadJoeState_Hit;
u32 D_800A5C38 asm("D_800A5C38") = 0xFFFF0000;
EntityCallback D_800A5C3C asm("D_800A5C3C") = (EntityCallback)JoeHeadJoeState_Attack1;
u32 D_800A5C40 asm("D_800A5C40") = 0xFFFF0000;
EntityCallback D_800A5C44 asm("D_800A5C44") = (EntityCallback)JoeHeadJoeState_Attack2;
u32 D_800A5C48 asm("D_800A5C48") = 0xFFFF0000;
EntityCallback D_800A5C4C asm("D_800A5C4C") = (EntityCallback)JoeHeadJoeClearVoice;
u32 D_800A5C50 asm("D_800A5C50") = 0xFFFF0000;
EntityCallback D_800A5C54 asm("D_800A5C54") = (EntityCallback)JoeHeadJoeClearVoiceAlt;
u32 D_800A5C58 asm("D_800A5C58") = 0xFFFF0000;
EntityCallback D_800A5C5C asm("D_800A5C5C") = (EntityCallback)KloggState_Idle;
u32 D_800A5C60 asm("D_800A5C60") = 0xFFFF0000;
EntityCallback D_800A5C64 asm("D_800A5C64") = (EntityCallback)KloggDefeatState;
u32 D_800A5C68 asm("D_800A5C68") = 0xFFFF0000;
EntityCallback D_800A5C6C asm("D_800A5C6C") = (EntityCallback)KloggState_Hit;
