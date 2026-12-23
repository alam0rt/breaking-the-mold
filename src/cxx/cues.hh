/*
 * The marks on animation frames that the code waits for. A marked frame sends
 * EV_ANIM_CUE with its mark, and SetFrameByCue and its kin look for one.
 *
 * Marks are hashes of names, as sprite and sound ids are, and many are the id of
 * the sound that goes with the frame. The original names are not known: these
 * say what the game does at the mark.
 */
#ifndef CUES_HH
#define CUES_HH

/* Any animation. */
#define CUE_LOOP_START          0x01084280
#define CUE_LOOP_END            0x02421405
#define CUE_EXPLODE             0x080CA433  /* the flash, and the pieces */
#define CUE_EXPLODE_PIECE       0x0C44CB02  /* one more small explosion */
#define CUE_FADE_OUT            0x46384180  /* a boss is dead: the picture fades */
#define CUE_LET_GO              0x10022814  /* a bomb, a puff, what is in the box */
#define CUE_THUMP               0x18443181  /* shakes the picture */

/* Klaymen. */
#define CUE_SHOOT               0x2809A510
#define CUE_MUZZLE_FLASH        0x382C92C1
#define CUE_NEXT_SHOT           0x221017CA
#define CUE_TAKE_OFF            0x1A800898
#define CUE_OFF_POLE            0x50900004
#define CUE_TURNED              0x1210CD03
#define CUE_HEAD_BACK           0x182D840C
#define CUE_NIPPLES             0x11022025  /* the things he does when idle */
#define CUE_HEAD_BOUNCE         0x1020AC7D
#define CUE_ARM_WAVE            0x70032814
#define CUE_HEAD_EXPLODES       0x1002A434
#define CUE_HEAD_SMOKES         0x20833814
#define CUE_IN_BALL             0x4A212247

/* The Universe Enema, in the order the code has them. */
#define CUE_ENEMA_BLACK         0x920E2062
#define CUE_ENEMA_GREY          0x8C5E41E4
#define CUE_ENEMA_FADE          0x89038298
#define CUE_ENEMA_RING          0x1023281C
#define CUE_ENEMA_TRAIL_FRONT   0x10062824
#define CUE_ENEMA_TRAIL_1       0x80062824
#define CUE_ENEMA_TRAIL_2       0x92062824
#define CUE_ENEMA_TRAIL_3       0x94062824
#define CUE_ENEMA_TRAIL_BLACK   0x98062824
#define CUE_ENEMA_TRAIL_4       0xB0062824
#define CUE_ENEMA_TRAIL_5       0xD0062824
#define CUE_ENEMA_SHOCK         0x11232C94
#define CUE_ENEMA_BOLT_UP       0x94222814
#define CUE_ENEMA_BOLT_DOWN     0x94422814
#define CUE_ENEMA_FLASH         0x12820D34
#define CUE_ENEMA_WHITE         0x0105080E
#define CUE_ENEMA_FLASH_FRONT   0x1C0C66F2
#define CUE_ENEMA_FLASH_2       0x384D0812
#define CUE_ENEMA_BURST         0x92120854
#define CUE_ENEMA_WIPE          0x30160814
#define CUE_ENEMA_GLOW          0x404082C4

/* Enemies and objects. */
#define CUE_SMOKE               0x16287381
#define CUE_END_WAIT            0x20140828
#define CUE_MINE_WAIT           0x84100084
#define CUE_DROP_BALLS          0x3A130A24
#define CUE_THROW_DOG           0x7048025C
#define CUE_SIDE_BLAST          0x070E0185
#define CUE_SIDE_BLAST_2        0x870E0184
#define CUE_SECOND_BLAST        0x6C1951CD
#define CUE_RAISE               0x00291E04  /* comes in front of its neighbours */
#define CUE_LOWER               0x24315A00
#define CUE_SHIELD_ON           0x10022C1C
#define CUE_SHIELD_AGAIN        0x1002201C

/* Bosses. */
#define CUE_KLOGG_THROW         0x684D3884
#define CUE_KLOGG_BLAST         0x0E1C40AD
#define CUE_KLOGG_PIECE         0x063C00AD
#define CUE_KLOGG_LAST_BLAST    0x021444AD
#define CUE_KLOGG_TALK          0x308B4800
#define CUE_KLOGG_MUTTER        0x24825800
#define CUE_GLENN_BLAST_1       0x06284680
#define CUE_GLENN_BLAST_2       0x0629C680
#define CUE_GLENN_BLAST_3       0x062AC680
#define CUE_GLENN_HEAD_OFF      0x06394380
#define CUE_GLENN_ARM_MID       0x0C088092
#define CUE_GLENN_ARM_LOW       0x00088383
#define CUE_GLENN_ARM_HIGH      0x8448C1C2
#define CUE_GUARD_SHOOT         0x400B43A0
#define CUE_MAGE_SHIELD_OFF     0xB0C10420
#define CUE_MAGE_SHIELD_ON      0x10D86282
#define CUE_MAGE_HUM            0x8CAA1108

/* The marks of path strips, which only say how to draw them. */
#define CUE_ROPE                0x00180104
#define CUE_ROPE_LIT            0x1498810C
#define CUE_RIBBON_LIT          0x08148080

/* Sprites and sounds whose names have not been found. */
#define SPR_UNNAMED_HUD_DIGITS      0x00E2F188
#define SPR_UNNAMED_RESULT_DIGITS   0xE4AC9451
#define SPR_UNNAMED_RESULTS         0xAA0DA270
#define SPR_UNNAMED_SIDE_BLAST      0xFC209480
#define SPR_UNNAMED_TIMED_MINE      0x52186E1C
#define SPR_UNNAMED_DART            0x518B11B2
#define SPR_UNNAMED_SHOT_END        0x9C6584D2
#define SPR_UNNAMED_CROUCH_SLIDE    0x4A298690
#define FX_UNNAMED_EXTRA_LIFE       0x428254E2
#define FX_UNNAMED_MENU_KEY         0x00880C1E
#define FX_UNNAMED_RESULTS_DONE     0x02990901
#define FX_UNNAMED_RESULTS_COUNT    0x121941C4
#define FX_UNNAMED_DYING            0x4810C2C4
#define FX_UNNAMED_FOOTSTEP         0x00248E52
#endif
