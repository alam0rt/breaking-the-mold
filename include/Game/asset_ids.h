#ifndef ASSET_IDS_H
#define ASSET_IDS_H

/* =============================================================================
 * Asset IDs (calcHash names) - Skullmonkeys (PAL SLES-01090)
 *
 * 32-bit asset ids are ToolX build-time hashes of the asset name, using the
 * Neverhood `calcHash` (cumulative single-bit-toggle). Hash full reconstructed
 * names directly. The former namespace keys are prefix states (hash, shift):
 *   SQ_OPTION_PAUSE (0x28C0E011,27), SQ_OBJECT (0x88200080,27),
 *   SQ_BOSS (0x08280150,27). Other SQ_ prefixes need not end at shift 27.
 *
 * CLEAN-ROOM: these are reconstructed labels. Hash equality alone does not
 * prove the original spelling or role; case and separators are ignored, and
 * distinct alphanumeric strings can collide. C identifiers describe usage
 * and may differ from the sequence name. Full names and evidence:
 *   docs/analysis/asset-identification/cracked_names.csv
 *   docs/reference/asset-hash-ids.md
 *   docs/analysis/asset-identification/footstep-remap-table.md
 * ============================================================================= */

/* ---- Audio (Asset 601), RAW namespace: id = calcHash("FX_..._...") ---------- */
#define FX_AMBIENT_BLIZZARD                0x80a0c240u
#define FX_AMBIENT_BOILER                  0x9980d651u
#define FX_AMBIENT_CAVERN                  0x9180d446u
#define FX_AMBIENT_CHAINS                  0x90985240u
#define FX_AMBIENT_CRYSTAL                 0x10904443u
#define FX_AMBIENT_DRIP_1                  0xb0807444u
#define FX_AMBIENT_DRIP_2                  0xb0b07444u
#define FX_AMBIENT_DRIP_3                  0xb0d07444u
#define FX_AMBIENT_DRIP_4                  0xb0107444u
#define FX_AMBIENT_DRIP_5                  0xb1907444u
#define FX_AMBIENT_DRIP_6                  0xb2907444u
#define FX_AMBIENT_DRAIN                   0xd0b04444u  /* CANDIDATE (gist ledger; alternatives exist) */
#define FX_AMBIENT_FOUNTAIN                0x90d85954u
#define FX_AMBIENT_LIGHTNING               0x9cc87050u
#define FX_AMBIENT_RIVER                   0x9291d400u
#define FX_AMBIENT_TORCH                   0xd0cc5442u
#define FX_AMBIENT_WATERFALL_LARGE         0x10f0e983u
#define FX_AMBIENT_WATERFALL_SMALL         0x92f8f1c0u
#define FX_AMBIENT_WIND                    0xd0a14440u
#define FX_BIRD_FLY_01                     0xc8830661u
#define FX_BIRD_SQUISH_01                  0xd914004fu
#define FX_BOSS_HEAD_ATTACK_01             0xf03391e9u
#define FX_BOSS_HEAD_ATTACK_02             0xf033a1e9u
#define FX_BOSS_HEAD_HIT                   0x612010c9u
#define FX_BOSS_HEAD_IDLE_01               0x603588e8u
#define FX_BOSS_HEAD_TURN                  0x682080cdu
#define FX_BOSS_HEAD_WALK                  0xa06088c9u
#define FX_BOSS_KLOGG_EXPLOSION            0x5862f614u
#define FX_BOSS_KLOGG_FIRE_1               0x49609640u
#define FX_BOSS_KLOGG_FIRE_2               0x49a09640u
#define FX_BOSS_KLOGG_FIRE_3               0x48209640u
#define FX_BOSS_KLOGG_HIT                  0x4c22d240u
#define FX_BOSS_KLOGG_HIT_1                0x4c02d240u
#define FX_BOSS_KLOGG_HIT_2                0x4c62d240u
#define FX_BOSS_KLOGG_HIT_3                0x4ca2d240u
#define FX_BOSS_KLOGG_IDLE                 0x486492c4u
#define FX_BOSS_MEGA_DIE                   0x502840c3u
#define FX_BOSS_MEGA_IDLE                  0x512061c1u
#define FX_BOSS_MEGA_ROLL                  0x502141c3u
#define FX_BOSS_MEGA_SPIT                  0x4824c0c5u
#define FX_BOSS_MEGA_TURN                  0x402044c9u
#define FX_BOSS_WIZARD_ATTACK              0x08089081u
#define FX_BOSS_WIZARD_BEAM                0x48017101u
#define FX_BOSS_WIZARD_HIT                 0x40815801u
#define FX_BOSS_WIZARD_IDLE                0xc0099011u
#define FX_BOSS_YNT_ATTACK                 0x7623c165u  /* GLEN-only; suffix spelling uncertain */
#define FX_BOSS_YNT_ATTACK_2               0x7622c165u
#define FX_BOSS_YNT_HIT                    0x5101c047u
#define FX_BOSS_YNT_IDLE_01                0x7a318245u
#define FX_BOSS_YNT_IDLE_02                0x62318245u
#define FX_BOSS_WIZARD_TAUNT_1             0x0e041001u
#define FX_BOSS_WIZARD_TAUNT_2             0x08041001u
#define FX_BOSS_WIZARD_TAUNT_3             0x04041001u
#define FX_BUTTON_PAUSE                    0x65281e40u
#define FX_BUTTON_POWERUP                  0x760106c1u
#define FX_EXPLODE_NORMAL                  0x29808408u
#define FX_GUM_PIERCE_DN                   0xc00200c9u
#define FX_KLAY_DIE_EXPLODE                0x146ce002u
#define FX_KLAY_DIE_FALL                   0x507883c3u
#define FX_KLAY_DUCK_DOWN                  0x4428c941u
#define FX_KLAY_FART                       0x50008340u
#define FX_KLAY_FOOTSTEP_LEFT_ECHO         0x001822d8u
#define FX_KLAY_FOOTSTEP_LEFT_METAL        0x486002dbu
#define FX_KLAY_FOOTSTEP_LEFT_NORMAL       0x70d006d8u
#define FX_KLAY_FOOTSTEP_LEFT_SOFT         0x401106dau
#define FX_KLAY_FOOTSTEP_LEFT_WOOD         0x40400270u
#define FX_KLAY_FOOTSTEP_QUIET             0x44d4c8d8u
#define FX_KLAY_FOOTSTEP_QUIET_ECHO        0x4cddccd8u
#define FX_KLAY_FOOTSTEP_QUIET_METAL       0x25d2c8d8u
#define FX_KLAY_FOOTSTEP_QUIET_SOFT        0x04dce858u
#define FX_KLAY_FOOTSTEP_QUIET_WOOD        0x44d6c8cdu
#define FX_KLAY_FOOTSTEP_RIGHT_ECHO        0x0462e0bbu
#define FX_KLAY_FOOTSTEP_RIGHT_METAL       0x0478a37au
#define FX_KLAY_FOOTSTEP_RIGHT_NORMAL      0x246166fau
#define FX_KLAY_FOOTSTEP_RIGHT_SOFT        0x2470e0f2u
#define FX_KLAY_FOOTSTEP_RIGHT_WOOD        0x0120e27au
#define FX_KLAY_HIT_HEAD                   0x50f08207u
#define FX_KLAY_HURT                       0x00e49240u
#define FX_KLAY_IDLE_SCREAM                0x5d40a249u
#define FX_KLAY_JUMP                       0x4a60ca40u
#define FX_KLAY_LAND                       0x5860c640u
#define FX_KLAY_LAND_ECHO                  0x1828e640u
#define FX_KLAY_LAND_METAL                 0x5050c643u
#define FX_KLAY_LAND_SOFT                  0x5821c242u
#define FX_KLAY_LAND_WOOD                  0x5870c6e8u
#define FX_KLAY_RUN_FAST                   0x00248e52u
#define FX_KLAY_RUN_FAST_ECHO              0x04a68e56u
#define FX_KLAY_RUN_FAST_METAL             0x83248e62u
#define FX_KLAY_RUN_FAST_SOFT              0x0434ce72u
#define FX_KLAY_RUN_FAST_WOOD              0x012484d2u
#define FX_KLAY_SHOOT_NORMAL               0x53608b64u
#define FX_KLAY_UNIVERSE_ENEMA             0x412e8311u
#define FX_MENU_PASSWORD                   0x00880c1eu
#define FX_MENU_SELECT                     0x90810000u
#define FX_MENU_SKULL_SCREAM               0x421d1000u
#define FX_MENU_WILLIE_EXIT                0x42590440u
#define FX_OBJECT_CHECKPOINT               0x2b2ca36bu
#define FX_OBJECT_ELEVATOR                 0x06e0a824u  /* CANDIDATE (demoted 2026-07-02): code use is player-swim/HUD, no elevator context */
#define FX_OBJECT_GLIDEY_BIRD              0x563ba142u
#define FX_OBJECT_HAMSTER                  0x22a4aa42u
#define FX_OBJECT_PHOENIX_FLY              0x1b610064u
#define FX_OBJECT_SMOKE                    0x02102152u
#define FX_OBJECT_SPLASH                   0x0220a173u
#define FX_OBJECT_WILLIE                   0x0a409040u
#define FX_PICKUP_1970                     0x408a6461u
#define FX_PICKUP_1970_03                  0x428a6465u
#define FX_PICKUP_FARTHEAD                 0xc0034658u
#define FX_PICKUP_GLIDEY                   0x6082c120u
#define FX_PICKUP_GROW                     0x40864668u
#define FX_PICKUP_OBJECT                   0x4a806042u
#define FX_PICKUP_ONE_UP                   0x428254e2u
#define FX_PICKUP_PHOENIX                  0x44c26454u
#define FX_PICKUP_SHIELD                   0xe0880448u
#define FX_PICKUP_SHRINK                   0x62000441u  /* cross-corroborated with SPR_PREFIX_SHRINK (same 2 levels) */
#define FX_PICKUP_SUPER_WILLIE             0xe48744c4u
#define FX_PICKUP_UNIVERSE_ENEMA           0xc88a346au
#define FX_PUFF_FALL_3                     0x40e0824cu
#define FX_RAT_DASH_END                    0x71030240u
#define FX_SKULL_BITE_01                   0x74182b40u
#define FX_SKULL_EAT                       0x7000c248u
#define FX_SKULL_FIRE_01                   0x61200640u
#define FX_SKULL_FIRE_02                   0x51200640u
#define FX_SKULL_FLAP                      0x68009240u
#define FX_SKULL_FLY_01                    0x7c108242u
#define FX_SKULL_FLY_02                    0x7c108244u
#define FX_SKULL_FOOTSTEP_LEFT             0x1000c042u
#define FX_SKULL_FOOTSTEP_RIGHT            0x991003c2u
#define FX_SKULL_GRUNT_01                  0xf2810224u
#define FX_SKULL_LAND_01                   0x70404350u
#define FX_SKULL_LAND_02                   0x70204350u
#define FX_SKULL_SCREAM_01                 0xe0c00650u
#define FX_SKULL_SPRING_01                 0x302010c4u
#define FX_SKULL_SPRING_02                 0x302016c4u
#define FX_SKULL_UP                        0x30004240u
#define FX_YNT_FLY_01                      0xc2820c70u  /* CANDIDATE: single grammar hit; EGGS/GLID/WEED fits flying Ynts; no _02 sibling */
#define KLAYMEN_IDLEHEAD_SOUND             0x9d406340u

/* Role-named audio (ids verified, exact asset names still uncracked).
 * FX_BUTTON_UNPAUSE: trigger-context cracked in SESSION10 usage notes
 * (PauseGameWithFadeOut). FX_MENU_CYCLE: only call sites are the four
 * menu cycle up/down handlers in src/menu.c. */
#define FX_BUTTON_UNPAUSE                  0x4c60f249u  /* PauseGameWithFadeOut */
#define FX_MENU_CYCLE                      0x686c1c97u  /* level/option cycle */

/* ---- Sprites (Asset 600). SPR_PREFIX_* uses the SQ_OBJECT prefix. --------- */
#define SPR_PREFIX_FARTHEAD                0x8c510186u  /* SQ_OBJECT_FARTHEAD */
#define SPR_PREFIX_GROW                    0x8c30008cu  /* SQ_OBJECT_GROW */
#define SPR_PREFIX_HAMSTER                 0xa9228088u  /* SQ_OBJECT_HAMSTER */
#define SPR_PREFIX_ONE_UP                  0xa9240484u  /* SQ_OBJECT_ONE_UP */
#define SPR_PREFIX_UNIVERSE_ENEMA_1        0x6a351094u  /* SQ_OBJECT_UNIVERSE_ENEMA_1 */
#define SPR_PREFIX_UNIVERSE_ENEMA_2        0x6c351094u  /* SQ_OBJECT_UNIVERSE_ENEMA_2 */
#define SPR_PREFIX_SHRINK                  0x08624580u  /* SQ_OBJECT_SHRINK — BRG1/SOAR only, pairs with FX_PICKUP_SHRINK */
#define SPR_PREFIX_WILLIE                  0x902c0002u  /* SQ_OBJECT_WILLIE */
#define SPR_PREFIX_STATUSNUMBERS           0x00e2f188u  /* SQ_OBJECT_STATUSNUMBERS — HUD counter digits */
#define SPR_CONTINUE                       0x69c04050u  /* SQ_OPTION_PAUSE_CONTINUE */
#define FX_PLAYER_SWIM_PRE                 0x46346040u  /* CANDIDATE (demoted 2026-07-02): FX-style name on a sprite-container id; only use is clayball debris spawn — likely collision */
#define SPR_KLAYMEN_IDLEBLINK_ANIM         0x5900c41eu  /* SQ_KLAY_IDLE_BLINK */
#define SPR_NO                             0x29c0e211u  /* SQ_OPTION_PAUSE_NO */
#define SPR_PAUSED                         0x0ad0f813u  /* SQ_OPTION_PAUSE_PAUSED */
#define SPR_QUIT                           0x68c0f413u  /* SQ_OPTION_PAUSE_QUIT */
#define SPR_QUIT_GAME                      0x69c8f473u  /* SQ_OPTION_PAUSE_QUIT_GAME */
#define SPR_YES                            0x2ad0f011u  /* SQ_OPTION_PAUSE_YES */

/* Role-named MENU sprites. */
#define SPR_MENU_BUTTON_NAV                0x10094096u  /* universal menu/back button; candidate SQ_CURSOR */
#define SPR_MENU_HIGHLIGHT_IDLE            0x39900619u  /* button highlight idle */
#define SPR_MENU_HIGHLIGHT_IDLE_ALT        0x33808e1bu  /* SQ_OPTION_ICON_DANCE */
#define SPR_MENU_HIGHLIGHT_ACTIVE          0x63848e59u  /* SQ_OPTION_ICON_SELECTED */
#define SPR_MENU_SKULL_ICON                0x81100030u  /* skull/options icon */

/* Role-named gameplay sprites consumed by the EntityType*_Init dispatch
 * table in src/entinit.c. Ids are verified asset hashes (status=uncracked
 * in cracked_names.csv); names are working RE labels grouped by spawning
 * function. */
#define SPR_PLATFORM_BALL_A                0x98f8221eu  /* Type 001/049/057 generic platform/clayball */
#define SPR_PLATFORM_BALL_B                0x88783718u  /* Type 005/050/058 generic platform/clayball */
#define SPR_PLATFORM_BALL_C                0x8818a018u  /* Type 006/051/059 generic platform/clayball */
#define SPR_PLATFORM_VARIANT_D             0x9299c307u  /* Type 012 moving platform variant C */
#define SPR_ENEMY_CLUSTER_A                0x93c9a20fu  /* Type 017 enemy-cluster sprite */
#define SPR_ENEMY_CLUSTER_B                0x9ab9a209u  /* Type 018 enemy-cluster sibling */
#define SPR_CLOCK_PLATFORM_A               0x93043811u  /* Type 019 clock-platform variant A */
#define SPR_CLOCK_PLATFORM_B               0xd2801814u  /* Type 020 clock-platform variant B */
#define SPR_CLOCK_PLATFORM_C               0x12800031u  /* Type 021 clock-platform variant C */
#define SPR_CLAYBALL_DECOR_A               0x88a16190u  /* Type 062 clayball decor variant A */
#define SPR_CLAYBALL_DECOR_B               0xdcb92390u  /* Type 063 clayball decor variant B */
#define SPR_PARTICLE_DECOR                 0x80b92212u  /* Type 064 particle/passive decor */
#define SPR_CLAYBALL_PARALLAX_A            0xb69c8356u  /* Type 066 clayball parallax variant */
#define SPR_CLAYBALL_PARALLAX_B            0xb7cce25eu  /* Type 067 clayball parallax variant */
#define SPR_CLAYBALL_PARALLAX_C            0xbebce258u  /* Type 068 clayball parallax variant */
#define SPR_SWITCH_CLAYBALL_A              0xd89c319au  /* Type 090 switch-block clayball A */
#define SPR_SWITCH_CLAYBALL_B              0xc89e9158u  /* Type 091 switch-block clayball B */
#define SPR_SWITCH_CLAYBALL_C              0xc48c7158u  /* Type 092 switch-block clayball C */
#define SPR_BONUS_CLAYBALL                 0x10882010u  /* Type 093 bonus/score clayball */
#define SPR_LEVEL_FLAG2_EXTRA              0x168254b5u  /* level-flag-2 extra sprite (LoadLevelSpriteAssets) */

/* ---- Boss sprite roster, BOSS namespace (id = 0x08280150 ^ rotl(calcHash, 27))
 * Substituting these constants is documentation only — the consuming
 * functions live in asm/ and use the bare u32 literals. The grouping mirrors
 * the FSM in src/bosses.c (Shriney Guard is fully documented; the other
 * bosses' sprite slots are recorded as RE labels). */

/* SHRINEY GUARD (MEGA level 5) — see src/bosses.c "SHRINEY GUARD" section.
 * Decoded BOSS-namespace names (hash-exact, gist Session audit): the ToolX
 * entity word is MEGA (the level code). Define names below stay as the
 * FSM-role labels used by src/bosses.c; the decoded literal name is in the
 * comment. Where role and decoded action word disagree (e.g. IDLE pose
 * decodes as MEGA_SPIT), treat the decode as name, the label as behavior. */
#define SPR_SHRINEY_GUARD_BASE             0xa8482860u  /* SQ_BOSS_MEGA_POINTER */
#define SPR_SHRINEY_GUARD_IDLE             0x09382152u  /* passive idle pose        = MEGA_SPIT   */
#define SPR_SHRINEY_GUARD_WINDUP           0x4c106054u  /* attack-windup            = MEGA_IDLE_1 */
#define SPR_SHRINEY_GUARD_LOOP_LINK        0x40106054u  /* looping-attack 1st frame = MEGA_IDLE_2 */
#define SPR_SHRINEY_GUARD_LOOP_START       0x2c182010u  /* stun-window pose         = MEGA_HIT    */
#define SPR_SHRINEY_GUARD_READY            0x08192250u  /* re-aim between slams     = MEGA_TURN   */
#define SPR_SHRINEY_GUARD_SLAM             0x085860d4u  /* slam animation           = MEGA_ROLL   */
#define SPR_SHRINEY_GUARD_DEATH            0x0a1820d4u  /* death pose               = MEGA_DIE    */
/* Shared engine-wide animation hashes (NOT Shriney-specific: passed to
 * SetAnimationLoopFrame / SetAnimationSpriteCallback by many enemy and boss
 * states alike — see src/enemies.c as well as the Shriney FSM). Shriney's
 * AttackEventHandler also compares arg2 against ANIM_LOOP_DEFAULT. */
#define ANIM_LOOP_DEFAULT                  0x01084280u  /* default loop-frame keyframe hash   */
#define ANIM_FINISHED_CB                   0x02421405u  /* default anim-finished callback hash*/
/* Shriney-only looping-attack second-loop frame (collides in value with
 * FX_GUM_PIERCE_DN; appears only in docs/comments, no raw literal in src/). */
#define ANIM_SHRINEY_GUARD_LOOP_KEYFRAME   0xc00200c9u  /* looping-attack second-loop frame   */

/* GLENN YNTIS (GLEN level 2 mini-boss) — shares boss vtable family with Shriney. */
#define SPR_GLENN_YNTIS_ANIM_A             0x2d688254u  /* GlennYntisIdleAnimState (boss frame A)*/
#define SPR_GLENN_YNTIS_ANIM_B             0x2b79835du  /* GlennYntisAnimStateB (boss frame B)   */
#define SPR_GLENN_YNTIS_ANIM_C             0x69588258u  /* GlennYntisAnimStateC (boss frame C)   */
/* Glenn Yntis decoded BOSS-namespace roster (entity word YNT). Different ids
 * from the ANIM_A/B/C slots above; hash-exact incl. frame suffixes. */
#define SPR_YNT_IDLE_1                     0x8068815cu  /* YNT_IDLE_1 */
#define SPR_YNT_HIT_1                      0x407801d0u  /* YNT_HIT_1  */
#define SPR_YNT_HIT_2                      0x407801dcu  /* YNT_HIT_2  */
#define SPR_YNT_DIE                        0x0c78005cu  /* YNT_DIE    */

/* MONKEY MAGE (WIZZ level 4 boss) — decoded BOSS-namespace roster, entity word
 * WIZARD; frame suffixes hash-exact (_01/_02 spelling uncertain, hash certain). */
#define SPR_WIZARD_IDLE_01                 0x02ed1470u  /* WIZARD_IDLE_01   */
#define SPR_WIZARD_ATTACK_01               0x022e3442u  /* WIZARD_ATTACK_01 */
#define SPR_WIZARD_HIT_01                  0x60de1050u  /* WIZARD_HIT_01    */
#define SPR_WIZARD_FALL_01                 0x81421850u  /* WIZARD_FALL_01   */
#define SPR_WIZARD_FALL_02                 0x82421850u  /* WIZARD_FALL_02   */
#define SPR_WIZARD_DIE_01                  0x424d1840u  /* WIZARD_DIE_01    */

/* KLOGG (KLOG final boss) — decoded BOSS-namespace roster, entity word KLOGG. */
#define SPR_KLOGG_IDLE_1                   0x193ca112u  /* KLOGG_IDLE_1 */
#define SPR_KLOGG_HIT                      0x08bc8013u  /* KLOGG_HIT    */
#define SPR_KLOGG_SHOOT                    0x1a2c8516u  /* KLOGG_SHOOT  */
#define SPR_KLOGG_DIE                      0x18248010u  /* KLOGG_DIE    */

/* ---- Footstep surface variants referenced by the remap table @0x8009d0fc ----
 * modes 5/6 (ELECTRIC/SQUISH) are referenced by the table but absent from the
 * shipped asset-id list (cut/unused). Names cracked 5/5 per row; ids are real
 * calcHash outputs. See docs/analysis/asset-identification/footstep-remap-table.md */
#define FX_KLAY_FOOTSTEP_LEFT_ELECTRIC     0xca182248u  /* unshipped (mode 5) */
#define FX_KLAY_FOOTSTEP_RIGHT_ELECTRIC    0x00e4b0bbu  /* unshipped */
#define FX_KLAY_FOOTSTEP_QUIET_ELECTRIC    0x559dcccau  /* unshipped */
#define FX_KLAY_RUN_FAST_ELECTRIC          0xa4a6875au  /* unshipped */
#define FX_KLAY_LAND_ELECTRIC              0xd228e6d0u  /* unshipped */
#define FX_KLAY_FOOTSTEP_LEFT_SQUISH       0x40550a52u  /* unshipped (mode 6) */
#define FX_KLAY_FOOTSTEP_RIGHT_SQUISH      0x4030e2d2u  /* unshipped */
#define FX_KLAY_FOOTSTEP_QUIET_SQUISH      0x04d469c9u  /* unshipped */
#define FX_KLAY_RUN_FAST_SQUISH            0x007406f2u  /* unshipped */
#define FX_KLAY_LAND_SQUISH                0x5865cecau  /* unshipped */

/* ---- Cracked names from cracked_names.csv, "verified" grade only ------------
 * Hash-exact, and consistent with family, image or levels; original spelling not
 * proven. SPR_<X> is calcHash("SQ_<X>"); FX_<X> is calcHash("FX_<X>"). */
#define FX_BOSS_HEAD_EYE_POP                       0x662096e9u
#define FX_BOSS_HEAD_EYE_ROLL                      0x70a09ce1u
#define FX_BOSS_KLOGG_MISS_1                       0xc8648260u
#define FX_BOSS_KLOGG_MISS_2                       0xc864b260u
#define FX_BOSS_KLOGG_MISS_3                       0xc864d260u
#define FX_BOSS_WIZARD_FALL_BACK                   0x424129a1u
#define FX_BOSS_WIZARD_FALL_FRONT                  0x66017821u
#define FX_BOSS_YNT_PINCHER                        0x56a1c2c0u
#define FX_KLAY_BUTT_BOUNCE                        0xc473c624u
#define FX_KLAY_BUTT_BOUNCE_03                     0xc672c624u
#define FX_KLAY_CAR_CATCH                          0x606c8061u
#define FX_KLAY_CAR_DRIVE                          0xcc6c8070u
#define FX_KLAY_CAR_SHOOT                          0x01680261u
#define FX_KLAY_CLIMB_POLE_DOWN                    0x421586c2u
#define FX_KLAY_CLIMB_POLE_LAND                    0x001882e0u
#define FX_KLAY_CLIMB_POLE_UP                      0x08148ac2u
#define FX_KLAY_DRIVEY_DIE                         0x40784034u
#define FX_KLAY_DRIVEY_LAND                        0x60680076u
#define FX_KLAY_DRIVEY_RUN                         0x40f8c274u
#define FX_KLAY_DRIVEY_STOP                        0x4148c374u
#define FX_KLAY_GLIDEY_CHUTE_CLOSE                 0x51910816u
#define FX_KLAY_GLIDEY_CHUTE_OPEN                  0x40110e26u
#define FX_KLAY_GLIDEY_CHUTE_TURN                  0x45310a04u
#define FX_KLAY_IDLE_HEAD_LAND                     0x9940bb40u
#define FX_KLAY_IDLE_HEAD_SHAKE                    0xd144ab00u
#define FX_KLAY_SUB_BUMP                           0x6ae1a244u
#define FX_KLAY_SUB_EXPLODE                        0x02a48626u
#define FX_MENU_DOOR_CLOSE                         0x21e90ca0u
#define FX_MENU_DOOR_OPEN                          0x02e900c0u
#define FX_MENU_WILLIE_BLINK                       0xca1006c0u
#define FX_MENU_WILLIE_ENTER                       0xc2911461u
#define FX_OBJECT_BALL_BURST                       0x01a5b0d3u
#define FX_OBJECT_CLOCK_TICK                       0x4348b052u
#define FX_OBJECT_FIRE_PLATFORM                    0x03ecb851u
#define FX_PICKUP_BULLET                           0x02847462u
#define FX_PICKUP_CURLY                            0x42906465u
#define FX_PICKUP_CURLY_03                         0xc2906565u
#define FX_SKULL_BOMBER_DROP                       0x746048f1u
#define FX_SKULL_BOMBER_FLY                        0x74044081u
#define FX_SKULL_ROBOT_HOVER                       0x60889602u
#define FX_SKULL_SPEAR_01                          0x60041650u

#define SPR_BAD_DOG_BITE                           0x40098a60u
#define SPR_BAD_DOG_IDLE                           0x000cc8f8u
#define SPR_BAD_DOG_SHOT                           0x410808f9u
#define SPR_BAD_DOG_SHOT_2                         0x410800f9u
#define SPR_BAD_DOG_SHOT_3                         0x410818f9u
#define SPR_BOSS_JOEHEAD_ATTACK_1                  0x0b081dbbu
#define SPR_BOSS_JOEHEAD_ATTACK_2                  0x0b0811bbu
#define SPR_BOSS_JOEHEAD_DIE                       0x2b3889b2u
#define SPR_BOSS_JOEHEAD_EYEBALLS                  0x3a3a49b2u
#define SPR_BOSS_JOEHEAD_EYEBALLS_FALL             0x323ac9beu
#define SPR_BOSS_JOEHEAD_EYE_ROLL                  0x0239cb33u
#define SPR_BOSS_JOEHEAD_HIT                       0x1a3109b2u
#define SPR_BOSS_JOEHEAD_IDLE_1                    0x0b290ba2u
#define SPR_BOSS_JOEHEAD_POINTER                   0x06101db0u
#define SPR_BOSS_JOEHEAD_TURN                      0x8a3809f2u
#define SPR_BOSS_JOEHEAD_WALK                      0x0e3889beu
#define SPR_BOSS_KLOGG_PIECE_01                    0x800da116u
#define SPR_BOSS_KLOGG_PIECE_02                    0x800da11au
#define SPR_BOSS_KLOGG_PIECE_03                    0x800da102u
#define SPR_BOSS_KLOGG_PIECE_04                    0x800da132u
#define SPR_BOSS_KLOGG_PIECE_05                    0x800da152u
#define SPR_BOSS_KLOGG_PIECE_BIG                   0x888da193u
#define SPR_BOSS_KLOGG_POINTER                     0xcaadc032u
#define SPR_BOSS_WIZARD_HIT_LIGHTNING_01           0x08de7215u
#define SPR_BOSS_WIZARD_IDLE_LIGHTNING_01          0x883d14b4u
#define SPR_BOSS_WIZARD_POINTER                    0x181c3854u
#define SPR_BOSS_WIZARD_SCEPTRE                    0xa0cc18d0u
#define SPR_BOSS_WIZARD_SCEPTRE_2                  0xa0cc1cd0u
#define SPR_BOSS_WIZARD_STAR_BURST                 0xa0149114u
#define SPR_BOSS_YNT_ARM_HIGH                      0x48f843d4u
#define SPR_BOSS_YNT_ARM_LOW                       0x08ba0250u
#define SPR_BOSS_YNT_ARM_MID                       0x08b9135cu
#define SPR_BOSS_YNT_PIECE_01                      0x18e88310u
#define SPR_BOSS_YNT_PIECE_02                      0x18e88510u
#define SPR_BOSS_YNT_PIECE_03                      0x18e88910u
#define SPR_BOSS_YNT_PIECE_HEAD                    0x18e8c704u
#define SPR_BOSS_YNT_POINTER                       0x48d81135u
#define SPR_ELECTRO_BEAM_LARGE                     0x222222d8u
#define SPR_ELECTRO_BEAM_MEDIUM                    0x082e03d8u
#define SPR_ELECTRO_BEAM_SMALL                     0x262e0319u
#define SPR_FX_ROBOT_HOVER                         0x8429153cu
#define SPR_FX_ROBOT_SHOOT                         0x082c0536u
#define SPR_FX_UNIVERSE_ENEMA_BEAM                 0x02804e67u
#define SPR_FX_UNIVERSE_ENEMA_BOLT                 0x02c00e64u
#define SPR_FX_UNIVERSE_ENEMA_BURST                0x02a10c60u
#define SPR_FX_UNIVERSE_ENEMA_GLOW                 0x02841e65u
#define SPR_FX_UNIVERSE_ENEMA_SHOCK                0x0a921e2cu
#define SPR_FX_WATER_BUBBLE_EXPLODE                0x344210b1u
#define SPR_KLAY_BUTT_BOUNCE                       0x1cf99931u
#define SPR_KLAY_BUTT_BOUNCE_2                     0x1df99931u
#define SPR_KLAY_BUTT_BOUNCE_3                     0x1ef99931u
#define SPR_KLAY_CAR_DRIVE                         0x1b280c33u
#define SPR_KLAY_CAR_EXPLODE_PIECE_01              0x2e811804u
#define SPR_KLAY_CAR_EXPLODE_PIECE_02              0x2e809804u
#define SPR_KLAY_CAR_EXPLODE_PIECE_03              0x2e839804u
#define SPR_KLAY_CLIMB_POLE_BLINK                  0x112ae088u
#define SPR_KLAY_CLIMB_POLE_DOWN                   0x8569a090u
#define SPR_KLAY_CLIMB_POLE_FALL                   0x8524a880u
#define SPR_KLAY_CLIMB_POLE_IDLE                   0x0708a4a0u
#define SPR_KLAY_CLIMB_POLE_LAND                   0x0628a800u
#define SPR_KLAY_CLIMB_POLE_UP                     0x052aa082u
#define SPR_KLAY_DIE_EXPLODE                       0x1b301085u
#define SPR_KLAY_DIE_FALL                          0x1e28e0d4u
#define SPR_KLAY_DRIVEY_JUMP_NORMAL                0x1a202d81u
#define SPR_KLAY_DRIVEY_RUN_NORMAL                 0x3c389550u
#define SPR_KLAY_DRIVEY_RUN_START                  0x3eb98520u
#define SPR_KLAY_DUCK_DOWN                         0x0a3a4051u
#define SPR_KLAY_DUCK_GET_UP                       0x1a28c11au
#define SPR_KLAY_DUCK_IDLE                         0x0e0ac230u
#define SPR_KLAY_DUCK_TURN                         0x0aabc010u
#define SPR_KLAY_ENTER_LEVEL                       0x08208902u
#define SPR_KLAY_EXPLODE_HEAD                      0x3d348056u
#define SPR_KLAY_EXPLODE_PIECE_01                  0xbe68d0c6u
#define SPR_KLAY_EXPLODE_PIECE_02                  0xb868d0c6u
#define SPR_KLAY_EXPLODE_PIECE_03                  0xb468d0c6u
#define SPR_KLAY_FALL                              0x00388110u
#define SPR_KLAY_FLIGHTY_CHUTE_CLOSE               0x987101b9u
#define SPR_KLAY_FLIGHTY_CHUTE_OPEN                0x90b102a1u
#define SPR_KLAY_FLIGHTY_FLOAT                     0xd0a5f094u
#define SPR_KLAY_FLIGHTY_TURN                      0x90a19011u
#define SPR_KLAY_HURT_NORMAL                       0x393c80c2u
#define SPR_KLAY_IDLE_ARM_WAVE                     0x5838cc16u
#define SPR_KLAY_IDLE_DROP_PANTS                   0x52a08394u
#define SPR_KLAY_IDLE_EXPLODE_BODY                 0xd305d045u
#define SPR_KLAY_IDLE_EXPLODE_HEAD                 0xd167c005u
#define SPR_KLAY_IDLE_EXPLODE_SMOKE                0x91a9d01du
#define SPR_KLAY_IDLE_FLOWER_HEAD                  0x5a204c30u
#define SPR_KLAY_IDLE_JUGGLE_NIPPLES               0xf936c015u
#define SPR_KLAY_IDLE_NIPPLES                      0x54608016u
#define SPR_KLAY_IDLE_NORMAL                       0x48204012u
#define SPR_KLAY_JUMP_NORMAL                       0x1c3aa013u
#define SPR_KLAY_LAND_FROM_FALL                    0x1c395196u
#define SPR_KLAY_LAND_NORMAL                       0x3838801au
#define SPR_KLAY_PUSH_WALL                         0x1e089010u
#define SPR_KLAY_PU_FARTHEAD                       0x1e1000b3u
#define SPR_KLAY_PU_SUPERWILLIE                    0x1c8c2437u
#define SPR_KLAY_PU_UNIVERSE_ENEMA                 0x6c22083au
#define SPR_KLAY_RUN_FAST                          0x092b8480u
#define SPR_KLAY_RUN_NORMAL                        0x0b2084d0u
#define SPR_KLAY_RUN_START                         0x292e8480u
#define SPR_KLAY_RUN_STOP                          0x282b8491u
#define SPR_KLAY_SHOOT_DUCKING                     0xd02dc3d5u
#define SPR_KLAY_SHOOT_JUMPING                     0xc8099196u
#define SPR_KLAY_SHOOT_RUNNING                     0x88b9833cu
#define SPR_KLAY_SHOOT_STANDING                    0x8d01c734u
#define SPR_OBJECT_BALL_COLLECT_BURST              0xbb781481u
#define SPR_OBJECT_BALL_COLLECT_FIVE               0xfa700ce7u
#define SPR_OBJECT_BALL_COLLECT_ONE                0xb8700ca1u
#define SPR_OBJECT_FLIGHTY_BIRD_FLY                0xc87ca082u
#define SPR_OBJECT_FLIGHTY_BIRD_LET_GO             0x8b7ce0b2u
#define SPR_OBJECT_FLIGHTY_BIRD_TURN               0x8a7ce022u
#define SPR_OPTION_DEMO_TEXT                       0x28c080dfu
#define SPR_OPTION_GEAR_01                         0x3080840du
#define SPR_OPTION_GEAR_02                         0x3080820du
#define SPR_OPTION_GEAR_03                         0x30808e0du
#define SPR_OPTION_KLAY_01                         0x28a0c119u
#define SPR_OPTION_KLAY_02                         0x30a0c119u
#define SPR_OPTION_MONKEY_IDLE                     0x0005c699u
#define SPR_OPTION_MONKEY_SCREECH                  0x0305a4f5u
#define SPR_OPTION_PASSWORD_BUTTONS                0xec95689bu
#define SPR_OPTION_PASSWORD_CURSOR                 0x3099991bu
#define SPR_OPTION_WILLIE_01                       0x40b18011u
#define SPR_OPTION_WILLIE_02                       0x40b28011u
#define SPR_OPTION_WILLIE_03                       0x40b48011u
#define SPR_PROJECTILE_FIRE_SHOT_1                 0x8a1940e1u
#define SPR_PROJECTILE_SNOWBALL_01                 0x78d909e0u
#define SPR_SHUTTLE_CLOCK_HAND                     0x82886816u
#define SPR_SHUTTLE_EXPLODE                        0xd6bc2450u
#define SPR_SHUTTLE_EXPLODE_PIECE_01               0x463e6040u
#define SPR_SHUTTLE_EXPLODE_PIECE_02               0x46386040u
#define SPR_SHUTTLE_EXPLODE_PIECE_04               0x462c6040u
#define SPR_SKULL_EXPLODE_PIECE_02                 0x5a89815fu
#define SPR_SKULL_EXPLODE_PIECE_03                 0x5ab9815fu
#define SPR_SKULL_EXPLODE_PIECE_04                 0x5ad9815fu
#define SPR_SKULL_FLY                              0x0428801eu
#define SPR_SKULL_FLY_TURN                         0x0408c01eu
#define SPR_SKULL_GUTS                             0x804c881cu
#define SPR_SKULL_NORM_FLY_2                       0x004a981cu
#define SPR_SKULL_NORM_FLY_2_TURN                  0x024e981cu
#define SPR_SKULL_NORM_IDLE_01                     0x61581a0cu
#define SPR_SKULL_NORM_IDLE_02                     0x61981a0cu
#define SPR_SKULL_NORM_IDLE_03                     0x60181a0cu
#define SPR_SKULL_NORM_JUMP_2_A                    0x60a91c9cu
#define SPR_SKULL_NORM_JUMP_2_A_2                  0x61a91c9cu
#define SPR_SKULL_NORM_JUMP_2_B                    0x60aa1c9cu
#define SPR_SKULL_NORM_JUMP_2_B_2                  0x62aa1c9cu
#define SPR_SKULL_NORM_JUMP_IDLE_1                 0x60b98cbdu
#define SPR_SKULL_NORM_JUMP_IDLE_2                 0x60b9bcbdu
#define SPR_SKULL_NORM_JUMP_IDLE_2_B               0x60b93cbdu
#define SPR_SKULL_NORM_JUMP_IDLE_LOOK_1            0x64bb1cbeu
#define SPR_SKULL_NORM_POKE                        0x6c289c1cu
#define SPR_SKULL_NORM_POKE_IDLE_1                 0xed209c94u
#define SPR_SKULL_NORM_POKE_IDLE_2                 0x6d209c95u
#define SPR_SKULL_NORM_RUN_1                       0x400c989du
#define SPR_SKULL_NORM_RUN_2                       0x400c991du
#define SPR_SKULL_NORM_RUN_3                       0x400c9a1du
#define SPR_SKULL_NORM_SHOOT_HEAD_1                0x212a9c2du
#define SPR_SKULL_NORM_SHOOT_HIGH_1                0xa0299a4du
#define SPR_SKULL_NORM_SHOOT_HIGH_IDLE_1           0x006b9a6fu
#define SPR_SKULL_NORM_SHOOT_HIGH_LOWER            0x20211e5fu
#define SPR_SKULL_NORM_SHOOT_LOW_1                 0x21229c5cu
#define SPR_SKULL_NORM_SHOOT_LOW_IDLE_1            0x21a81d54u
#define SPR_SKULL_NORM_SHOOT_LOW_RAISE             0x53209c1cu
#define SPR_SKULL_STRONG_FLY_1                     0x004c9138u
#define SPR_SKULL_STRONG_FLY_TURN                  0x40489938u
#define SPR_SMALL_BIRD_FLY_01                      0xe4cb8330u
#define SPR_SMALL_BIRD_FLY_TURN_01                 0x458b0320u
#define SPR_SMALL_BIRD_RUN_01                      0xe6830101u
#define SPR_SMALL_BIRD_RUN_IDLE_01                 0xb4011101u
#define SPR_SMALL_BIRD_RUN_TURN_01                 0xe4834384u
#define SPR_SMALL_BIRD_SQUISH_01                   0xec000027u
#define SPR_SUB_DIE                                0x088c5011u
#define SPR_SUB_TRAVEL_01                          0x10b95a10u
#define SPR_SUB_TRAVEL_02                          0x10b95c10u
#define SPR_SUB_TRAVEL_03                          0x10b95010u
#define SPR_SUB_TRAVEL_04                          0x10b94810u
#define SPR_SUB_TRAVEL_05                          0x10b97810u
#define SPR_SUB_TRAVEL_06                          0x10b91810u
#define SPR_SUB_TRAVEL_07                          0x10b9d810u
#define SPR_SUB_TRAVEL_08                          0x10b85810u
#define SPR_SUB_TRAVEL_09                          0x10bb5810u
#define SPR_SUB_TRAVEL_10                          0x10b95a1cu
#define SPR_SUB_TRAVEL_11                          0x10b95c1cu
#define SPR_SUB_TRAVEL_12                          0x10b9501cu
#define SPR_SUB_TRAVEL_13                          0x10b9481cu
#define SPR_SUB_TRAVEL_14                          0x10b9781cu
#define SPR_SUB_TRAVEL_15                          0x10b9181cu
#define SPR_SUB_TRAVEL_16                          0x10b9d81cu
#define SPR_YNT_NORM_BLINK                         0x980c6211u
#define SPR_YNT_NORM_IDLE_01                       0x3a186940u
#define SPR_YNT_NORM_IDLE_02                       0x3a186980u
#define SPR_YNT_NORM_IDLE_TURN_02                  0xba094800u
#define SPR_YNT_NORM_LOOK                          0xb84968b0u
#define SPR_YNT_STRONG_FLY_1                       0xb12c0854u
#define SPR_YNT_STRONG_FLY_TURN                    0xb92c4850u

/* ---- Cracked names from cracked_names.csv, "verified" grade only ------------
 * Hash-exact, and consistent with family, image or levels; original spelling not
 * proven. SPR_<X> is calcHash("SQ_<X>"); FX_<X> is calcHash("FX_<X>"). */
#define FX_AMBIENT_LAVA_LAMP                       0x80808846u
#define FX_BIRD_SQUAWK_01                          0xc305034bu
#define FX_BOSS_KLOGG_KLAY_DIE                     0x0c3082c3u
#define FX_KLAY_PHOENIX_HANDS                      0xc92884e2u
#define FX_MENU_TOGGLE_UP_DOWN                     0x646c2cc0u
#define FX_SHUTTLE_CASTLE                          0x42464cc8u
#define FX_SHUTTLE_HOLOGRAM_OFF                    0x086e44c0u
#define FX_SHUTTLE_HOLOGRAM_ON                     0x204e44c0u
#define FX_SHUTTLE_HOLOGRAM_READY                  0x11eac4c0u
#define FX_SHUTTLE_HOLOGRAM_TIMER                  0x205e40c2u

#define SPR_FLARE_DISC_1                           0x09ce0610u
#define SPR_FLARE_DISC_2                           0x0ace0610u
#define SPR_FLARE_DISC_3                           0x0cce0610u
#define SPR_FLARE_DISC_4                           0x00ce0610u
#define SPR_FLARE_DISC_5                           0x18ce0610u
#define SPR_FLARE_DISC_6                           0x28ce0610u
#define SPR_GUN_SMOKE_01                           0x24002913u
#define SPR_KLAY_RUN_TRIP_GET_UP                   0x0a08c490u
#define SPR_LOADING_SPRITE                         0x8ab92024u
#define SPR_OBJECT_BUBBLE_BOUNCE_BURST             0x657c322cu
#define SPR_OBJECT_BUBBLE_BOUNCE_IDLE              0xf175320eu
#define SPR_OBJECT_BUBBLE_BOUNCE_RISE              0xa116220cu
#define SPR_OBJECT_RICOCHET_1                      0x8b603980u
#define SPR_SKULL_DRIVEY_RUN_BOMBER                0x12308128u
#define SPR_SKULL_DRIVEY_RUN_PROJECTILE            0x069480a0u
#define SPR_SKULL_DRIVEY_RUN_PROJECTILE_2          0x069580a0u
#define SPR_WIZARD_LIGHT                           0xca282402u

/* ---- Round 30: named from the animation frames that play them --------------- */
#define FX_BOSS_YNT_RICHOCHET                      0x50408b61u  /* sic */
#define FX_KLAY_HEEL_CLICK                         0x40e9a362u
#define FX_KLAY_SPROING                            0x506e8654u
#define FX_LEVEL_EXIT_BALL_SPLOOSH                 0x9d4dc260u
#define SPR_KLAYMEN_YNT_SUB_DIE                    0x4d09d01cu
#define SPR_KLAYMEN_YNT_SUB_IDLE                   0x0c01c014u
#define SPR_KLAYMEN_YNT_SUB_SHOT_1                 0x8c29e08cu

#endif /* ASSET_IDS_H */
