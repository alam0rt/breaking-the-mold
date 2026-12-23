/*
 * The state of the game: starting and leaving levels, loading them, making
 * their objects, and the cheat codes.
 */
#ifndef TARGET_PC
/* endingMovie, by its full address; see undefined_syms_auto.txt */
extern char endingMovieCell[];
#define ENDING_MOVIE endingMovieCell
#endif
#include "menu.hh"
#include "vehicle.hh"
#include "results.hh"
#include "hud.hh"
#include "player.hh"
#include "boss.hh"
#include "pickup.hh"
#include "platform.hh"
#include "asset_names.hh"
#include "pad.hh"

char endingMovie[] = "END2";

/* How high the ground is at each pixel across a tile, for the kinds of tile that
   can be stood on: level ones, then the slopes from steep to gentle. */
u8 slopes[][16] asm("D_8009D238") = {
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16 },
    { 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 },
    { 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14 },
    { 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13 },
    { 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12 },
    { 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11 },
    { 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10 },
    { 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9 },
    { 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8 },
    { 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7 },
    { 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6 },
    { 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 },
    { 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4 },
    { 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3 },
    { 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2 },
    { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 },
    { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 16, 15, 15, 14, 14, 13, 13, 12, 12, 11, 11, 10, 10, 9, 9 },
    { 8, 8, 7, 7, 6, 6, 5, 5, 4, 4, 3, 3, 2, 2, 1, 1 },
    { 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8 },
    { 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 16, 16 },
    { 16, 16, 16, 15, 15, 15, 14, 14, 14, 13, 13, 13, 12, 12, 12, 11 },
    { 11, 11, 10, 10, 10, 9, 9, 9, 8, 8, 8, 7, 7, 7, 6, 6 },
    { 6, 5, 5, 5, 4, 4, 4, 3, 3, 3, 2, 2, 2, 1, 1, 1 },
    { 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 5, 6 },
    { 6, 6, 7, 7, 7, 8, 8, 8, 9, 9, 9, 10, 10, 10, 11, 11 },
    { 12, 12, 12, 12, 13, 13, 13, 14, 14, 14, 15, 15, 15, 16, 16, 16 },
    { 16, 16, 16, 16, 15, 15, 15, 15, 14, 14, 14, 14, 13, 13, 13, 13 },
    { 12, 12, 12, 12, 11, 11, 11, 11, 10, 10, 10, 10, 9, 9, 9, 9 },
    { 8, 8, 8, 8, 7, 7, 7, 7, 6, 6, 6, 6, 5, 5, 5, 5 },
    { 4, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 2, 1, 1, 1, 1 },
    { 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4 },
    { 5, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 7, 8, 8, 8, 8 },
    { 9, 9, 9, 9, 10, 10, 10, 10, 11, 11, 11, 11, 12, 12, 12, 12 },
    { 13, 13, 13, 13, 14, 14, 14, 14, 15, 15, 15, 15, 16, 16, 16, 16 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 16, 16, 16, 16, 16, 16, 16, 15, 15, 15, 15, 15, 15, 15, 15 },
    { 14, 14, 14, 14, 14, 14, 14, 14, 13, 13, 13, 13, 13, 13, 13, 13 },
    { 12, 12, 12, 12, 12, 12, 12, 12, 11, 11, 11, 11, 11, 11, 11, 11 },
    { 10, 10, 10, 10, 10, 10, 10, 10, 9, 9, 9, 9, 9, 9, 9, 9 },
    { 8, 8, 8, 8, 8, 8, 8, 8, 7, 7, 7, 7, 7, 7, 7, 7 },
    { 6, 6, 6, 6, 6, 6, 6, 6, 5, 5, 5, 5, 5, 5, 5, 5 },
    { 4, 4, 4, 4, 4, 4, 4, 4, 3, 3, 3, 3, 3, 3, 3, 3 },
    { 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2 },
    { 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4 },
    { 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6 },
    { 7, 7, 7, 7, 7, 7, 7, 7, 8, 8, 8, 8, 8, 8, 8, 8 },
    { 9, 9, 9, 9, 9, 9, 9, 9, 10, 10, 10, 10, 10, 10, 10, 10 },
    { 11, 11, 11, 11, 11, 11, 11, 11, 12, 12, 12, 12, 12, 12, 12, 12 },
    { 13, 13, 13, 13, 13, 13, 13, 13, 14, 14, 14, 14, 14, 14, 14, 14 },
    { 15, 15, 15, 15, 15, 15, 15, 15, 16, 16, 16, 16, 16, 16, 16, 16 },
    { 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8 },
    { 15, 15, 15, 15, 14, 14, 14, 13, 13, 12, 11, 10, 9, 8, 6, 3 },
    { 3, 6, 8, 9, 10, 11, 12, 13, 13, 14, 14, 14, 15, 15, 15, 15 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};
/* What makes each type of object, by the number that the levels use. */
MakeFn objectMakers[] asm("D_8009D5F8") = {
    (MakeFn)&GameState::MakeSkullmonkey, (MakeFn)&GameState::MakePlatformA, (MakeFn)&GameState::MakeGreenBullet, (MakeFn)&GameState::MakeSkullmonkey,  /* 0 */
    (MakeFn)&GameState::MakeSkullmonkey, (MakeFn)&GameState::MakePlatformB, (MakeFn)&GameState::MakePlatformC, (MakeFn)&GameState::MakeClayPickup,
    (MakeFn)&GameState::MakeCatchableBall, (MakeFn)&GameState::MakeCheckpointFlag, (MakeFn)&GameState::MakeFlyingMonkey, (MakeFn)&GameState::MakeExtraLife,
    (MakeFn)&GameState::MakePushingPlatformA, 0, 0, 0,
    0, (MakeFn)&GameState::MakePushingPlatformB, (MakeFn)&GameState::MakePushingPlatformC, (MakeFn)&GameState::MakeClockPlatformA,
    (MakeFn)&GameState::MakeClockPlatformB, (MakeFn)&GameState::MakeClockPlatformC, (MakeFn)&GameState::MakeHaloPickup, (MakeFn)&GameState::MakePhoenixHand,  /* 20 */
    (MakeFn)&GameState::MakeJumpMonkey, (MakeFn)&GameState::MakePhartHead, (MakeFn)&GameState::MakeStrongFlyer, (MakeFn)&GameState::MakeRegrowingFlyer,
    (MakeFn)&GameState::MakeShrink, (MakeFn)&GameState::MakeGrow, (MakeFn)&GameState::MakeFireBall, (MakeFn)&GameState::MakeFireVentA,
    (MakeFn)&GameState::MakeFireVentA, (MakeFn)&GameState::MakeFireVentA, (MakeFn)&GameState::MakeFireVentB, (MakeFn)&GameState::MakeFireVentB,
    (MakeFn)&GameState::MakeFireVentB, (MakeFn)&GameState::MakeSideBlast, (MakeFn)&GameState::MakeSideBlast, (MakeFn)&GameState::MakeSmallBird,
    (MakeFn)&GameState::MakeFlyingBird, (MakeFn)&GameState::MakeHoleMonkey, (MakeFn)&GameState::MakeSnoBlo, (MakeFn)&GameState::MakeSnoBlo,  /* 40 */
    (MakeFn)&GameState::MakeSnoBlo, (MakeFn)&GameState::MakeBubble, (MakeFn)&GameState::MakeFireWall, (MakeFn)&GameState::MakeHeadShooter,
    (MakeFn)&GameState::MakeHeadShooter, (MakeFn)&GameState::MakePathPlatformA, (MakeFn)&GameState::MakePathPlatformB, (MakeFn)&GameState::MakePathPlatformC,
    (MakeFn)&GameState::MakeSmallBird, (MakeFn)&GameState::MakeSnoBlo, (MakeFn)&GameState::MakeSnoBlo, (MakeFn)&GameState::MakeSnoBlo,
    0, (MakeFn)&GameState::MakeStepPlatformA, (MakeFn)&GameState::MakeStepPlatformB, (MakeFn)&GameState::MakeStepPlatformC,
    (MakeFn)&GameState::MakeSnoBlo, (MakeFn)&GameState::MakeUniverseEnema, (MakeFn)&GameState::MakePlatformD, (MakeFn)&GameState::MakePlatformE,  /* 60 */
    (MakeFn)&GameState::MakePlatformF, (MakeFn)&GameState::MakePasswordSign, (MakeFn)&GameState::MakeHarmfulPlatformA, (MakeFn)&GameState::MakeHarmfulPlatformB,
    (MakeFn)&GameState::MakeHarmfulPlatformC, (MakeFn)&GameState::MakeIcon1970, (MakeFn)&GameState::MakeSwirlyQ, (MakeFn)&GameState::MakeMonkeyMage,
    (MakeFn)&GameState::MakeSuperWillie, 0, 0, (MakeFn)&GameState::MakeYellowBird,
    (MakeFn)&GameState::MakeMine, 0, 0, (MakeFn)&GameState::MakeDriftSource,
    (MakeFn)&GameState::MakeEnemySpawner, (MakeFn)&GameState::MakeHamster, (MakeFn)&GameState::MakePathHazard, (MakeFn)&GameState::MakePresentBall,  /* 80 */
    (MakeFn)&GameState::MakeFlyingYnt, (MakeFn)&GameState::MakeTeleporterIn, (MakeFn)&GameState::MakeYntMonkey, (MakeFn)&GameState::MakeYntMonkey,
    (MakeFn)&GameState::MakeYntMonkey, (MakeFn)&GameState::MakeGridLine, (MakeFn)&GameState::MakeSwitchedPlatformA, (MakeFn)&GameState::MakeSwitchedPlatformB,
    (MakeFn)&GameState::MakeSwitchedPlatformC, (MakeFn)&GameState::MakeTimedSwitch, (MakeFn)&GameState::MakeDecoration, (MakeFn)&GameState::MakeSoundSpot,
    (MakeFn)&GameState::MakeStrongYntFlyer, (MakeFn)&GameState::MakeGridLine, (MakeFn)&GameState::MakeGridLine, (MakeFn)&GameState::MakePokeMonkey,
    (MakeFn)&GameState::MakeGlennYntis, (MakeFn)&GameState::MakeShrineyGuard, (MakeFn)&GameState::MakeJoeHeadJoe, (MakeFn)&GameState::MakeKlogg,  /* 100 */
    (MakeFn)&GameState::MakeTeleporterIn, (MakeFn)&GameState::MakeTeleporterIn, (MakeFn)&GameState::MakeEatMonkey, (MakeFn)&GameState::MakeEatMonkey,
    (MakeFn)&GameState::MakeEatMonkey, (MakeFn)&GameState::MakeTimedMine, (MakeFn)&GameState::MakeGridLine, (MakeFn)&GameState::MakeGridLine,
    (MakeFn)&GameState::MakeHotMonkey, (MakeFn)&GameState::MakeHotMonkey, (MakeFn)&GameState::MakeHotMonkey, (MakeFn)&GameState::MakeFastMonkey,
    (MakeFn)&GameState::MakeFastMonkey, (MakeFn)&GameState::MakeFastMonkey, (MakeFn)&GameState::MakeJumpMonkey, (MakeFn)&GameState::MakeTextBox,
    (MakeFn)&GameState::MakeHoverRobot,  /* 120 */
};
/* The colours of the zones that tint whoever is inside them. */
struct ZoneTint { u8 r, g, b; };
ZoneTint zoneTints[] asm("D_8009D9C0") = {
    { 0, 0, 0 }, { 32, 32, 32 }, { 48, 48, 48 }, { 64, 64, 64 }, { 112, 112, 112 },
    { 160, 160, 160 }, { 255, 255, 255 }, { 96, 32, 32 }, { 64, 32, 32 }, { 32, 96, 32 },
    { 32, 64, 32 }, { 32, 32, 96 }, { 32, 32, 64 }, { 8, 96, 96 }, { 16, 64, 64 }, { 96, 8, 96 },
    { 64, 16, 64 }, { 96, 96, 8 }, { 64, 64, 16 }, { 64, 16, 96 }
};

/* The sprites each kind of enemy is shown with; 0 ends a list. */
u32 skullmonkeySprites[] asm("D_8009D9FC") = {
    SPR_SKULL_NORM_RUN_2, SPR_SKULL_NORM_IDLE_02, SPR_SKULL_NORM_IDLE_TURN_02,
    SPR_SKULL_NORM_IDLE_BLINK_02, SPR_SKULL_NORM_IDLE_BOB_02, SPR_SKULL_NORM_IDLE_BOB_02, 0
};
u32 yntMonkeySprites[] asm("D_8009DA18") = {
    SPR_YNT_NORM_RUN_02, SPR_YNT_NORM_IDLE_01, SPR_YNT_NORM_IDLE_TURN_02, SPR_YNT_NORM_BLINK,
    SPR_YNT_NORM_LOOK, SPR_YNT_NORM_IDLE_02, 0
};
u32 fastMonkeySprites[] asm("D_8009DA34") = {
    SPR_SKULL_NORM_RUN_2_FAST, SPR_SKULL_NORM_IDLE_02, SPR_SKULL_NORM_IDLE_TURN_02,
    SPR_SKULL_NORM_IDLE_BLINK_02, SPR_SKULL_NORM_IDLE_BOB_02, SPR_SKULL_NORM_IDLE_BOB_02, 0
};
u32 flyingMonkeySprites[] asm("D_8009DA50") = {
    SPR_SKULL_FLY, SPR_SKULL_FLY_TURN, 0
};
u32 strongFlyerSprites[] asm("D_8009DA5C") = {
    SPR_SKULL_STRONG_FLY_1, SPR_SKULL_STRONG_FLY_TURN, 0
};
u32 regrowingFlyerSprites[] asm("D_8009DA68") = {
    SPR_SKULL_NORM_FLY_2, SPR_SKULL_NORM_FLY_2_TURN, SPR_SKULL_NORM_FLY_REGEN_2, 0
};
u32 mineSprites[] asm("D_8009DA78") = {
    SPR_MINE, SPR_MINE, 0
};
u32 flyingYntSprites[] asm("D_8009DA84") = {
    SPR_YNT_FLY, SPR_YNT_FLY, 0
};
u32 strongYntFlyerSprites[] asm("D_8009DA90") = {
    SPR_YNT_STRONG_FLY_1, SPR_YNT_STRONG_FLY_TURN, 0
};
u32 firePlatformSprites[] asm("D_8009DA9C") = {
    SPR_OBJECT_SMOKE, SPR_OBJECT_FIRE_PLATFORM, 0
};
u32 fireWallSprites[] asm("D_8009DAA8") = {
    SPR_OBJECT_SMOKE, SPR_OBJECT_FIRE_WALL, 0
};
/* Kept in video memory during every level. */
u32 everyLevelSprites[] asm("D_8009DAB4") = {
    SPR_OBJECT_1970S_LEVEL, SPR_OBJECT_BALL_COLLECT_FIVE, SPR_OBJECT_BALL_COLLECT_ONE,
    SPR_OBJECT_BALL_SHOOT, SPR_OBJECT_CURLY_BONUS_EXIT, SPR_PREFIX_ONE_UP, SPR_PREFIX_STATUSNUMBERS,
    SPR_PROJECTILE_PHOENIX_FLY, SPR_PREFIX_WILLIE, SPR_FX_PICKUP_SPARKLE, 0
};

/* The buttons of each code, in the order they are pressed. */
u16 cheatCodes[22][8] asm("D_8009DAE0") = {
    { PADLdown, PADRright, PADR2, PADR1, PADRleft, PADL2, PADRup, PADLleft },
    { PADL1, PADRup, PADLdown, PADR1, PADRright, PADLright, PADLup, PADselect },
    { PADR2, PADRright, PADRright, PADLdown, PADR1, PADRright, PADLright, PADLup },
    { PADLdown, PADRright, PADLup, PADR2, PADLleft, PADRup, PADselect, PADselect },
    { PADR2, PADRright, PADRright, PADLdown, PADLleft, PADRright, PADLright, PADLdown },
    { PADL1, PADRup, PADLdown, PADLleft, PADRright, PADselect, PADRleft, PADLright },
    { PADLleft, PADRup, PADLright, PADLdown, PADRup, PADselect, PADselect, PADselect },
    { PADRleft, PADRup, PADR2, PADLleft, PADselect, PADRright, PADRup, PADLright },
    { PADR1, PADLleft, PADRleft, PADRup, PADL1, PADRup, PADR2, PADselect },
    { PADR1, PADLleft, PADLup, PADL1, PADL1, PADRleft, PADLright, PADselect },
    { PADR1, PADLright, PADRright, PADR2, PADR2, PADRleft, PADLright, PADselect },
    { PADselect, PADRright, PADLup, PADLleft, PADLdown, PADLup, PADLdown, PADRleft },
    { PADRup, PADL1, PADL1, PADRleft, PADLright, PADRright, PADRup, PADLdown },
    { PADLup, PADR1, PADRright, PADLright, PADLright, PADRleft, PADRup, PADLleft },
    { PADselect, PADLleft, PADRright, PADL1, PADL1, PADRright, PADselect, PADselect },
    { PADL2, PADLleft, PADRright, PADR2, PADLdown, PADRleft, PADRup, PADLdown },
    { PADL2, PADRright, PADRright, PADLleft, PADselect, PADL2, PADLup, PADLdown },
    { PADLdown, PADLright, PADRup, PADL2, PADLup, PADLleft, PADRup, PADselect },
    { PADL1, PADRup, PADLleft, PADLdown, PADR2, PADRup, PADLleft, PADselect },
    { PADLleft, PADRleft, PADR2, PADRright, PADR1, PADLdown, PADRright, PADR2 },
    { PADR1, PADLleft, PADRleft, PADRup, PADR1, PADLleft, PADRleft, PADRup },
    { PADLdown, PADRleft, PADRup, PADLdown, PADLdown, PADRleft, PADRleft, PADLright },
};

extern u8 *textures asm("D_800A595C");
extern "C" void StopAllSPUVoices();
extern "C" void FntLoad(s32 x, s32 y);
extern "C" s32 FntOpen(s32 x, s32 y, s32 w, s32 h, s32 clear, s32 size);
extern "C" void SetDumpFnt(s32 stream);
extern "C" void FreeAllLayerRenderSlots(u8 *t);
extern "C" {
void StartCDAudioForLevel(u8 level, u8 stage);
extern "C" Pad *player1Pad asm("D_800A5964");
extern "C" void *spriteTable asm("D_800A595C");
extern u16 jumpWith[] asm("D_800A596C");
extern u16 shootWith[] asm("D_800A596E");
extern u16 runWith[] asm("D_800A5970");
s32 strcmp(const char *a, const char *b);
void srand(u32 seed);
void FntLoad(s32 x, s32 y);
s32 FntOpen(s32 x, s32 y, s32 w, s32 h, s32 clear, s32 n);
void SetDumpFnt(s32 id);
u8 DisplayLoadingScreen(u16 sector, u16 count, u8 *buffer, u8 least, u8 most);
u8 PlayMovieFromCD(char *name, s32 frames, s32 sectors, u8 *buffer);
u8 PlayMovieFromBLBSectors(u16 sector, u16 count, u8 *buffer);
void UploadAudioToSPU(void *samples, void *table, u32 size);
void PopSPUUploadBlock();
void StopAllSPUVoices();
void StopCDStreaming();
void FreeAllLayerRenderSlots(u8 *slots);
void SaveAndMuteAllVoicePitches();
}

extern "C" {
void ResumeAllVoicePitches();
/* The sprites each kind is shown with; 0 ends a list. */
}

struct GridLine : Placed { u8 more[0x8]; GridLine(SpawnDef *s, s32 length, u8 vertical, s32 parallax); ~GridLine(); };
extern "C" void LoadSpriteHashArrayToVRAM(u8 *t, u32 *sprites);
extern "C" void LoadSpriteFramesToVRAM(u8 *t, u32 sprite);
extern "C" {
extern "C" u16 g_GameFlags;
}

GameState::GameState() { }
void GameState::Start(Pad *p) {
    g_pGameState->LoadHeader();
    LoadLevel(99);
    u8 world = g_pGameState->level.Level();
    if (world) {
        g_pPlayerState->level = world;
        g_pPlayerState->stage = level.Stage();
    } else {
        g_pPlayerState->level = 1;
        g_pPlayerState->stage = 1;
    }
    for (s16 i = 0; i < 8; i++) keys[i] = 0;
    keyPos = 0;
    frameStep = 0;
    frozen = 0;
    bossPlayer = 0;
    addPlayer = 0;
    resumed = 0;
    resumeMode = 0;
    SetResumeTint(0x40, 0x40, 0x40);
    polygons = 0;
    pad = p;
    resumeSmall = 0;
    savedDefs = 0;
    savedTicking = 0;
    playerDead = 0;
    deathShown = 0;
    levelOver = 0;
    quit = 0;
    nextLevel = 0;
    freezeWorld = 0;
    worldFrozen = 0;
    paused = 0;
    unpauseAtZero = 0;
    demo = 0;
    bonusLevel = 0;
    bonusTarget = 0;
    pauseTimer = 0;
    SetTick((TickFn)&GameState::Tick);
    RenumberObjects();
    paths = level.Paths();
    pathCount = level.PathCount();
    ForgetShownPaths();
    makers = objectMakers;
    makerCount = 121;
    StartCDAudioForLevel(level.Level(), level.Stage());
    menuStage = 0;
    for (u8 i = 0; i < level.LevelCount(); i++) {
        if (menuStage < 10 && level.LevelHasPassword(i)) {
            u8 n = level.LevelNumber(i);
            if (n) {
                password[menuStage] = n;
                menuStage++;
            }
        }
    }
    g_pPlayerState->secrets = level.Secrets();
    MakePlayer();
}

void GameState::Respawn() {
    StopAllSPUVoices();
    g_pBlbHeapBase->ClearLists();
    DrawSync(0);
    SCREEN->SetBackground(0, 0, 0);
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    WaitForVBlankIfNeeded(g_pBlbHeapBase);
    newBackground = 1;
    FntLoad(0x3C0, 0x100);
    SetDumpFnt(FntOpen(16, 32, 288, 200, 0, 512));
    if (worldFrozen) {
        Unfreeze();
        freezeWorld = 0;
    }
    if (savedDefs) {
        defs = savedDefs;
        savedDefs = 0;
    }
    g_pPlayerState->small = resumeSmall;
    levelOver = 0;
    quit = 0;
    playerDead = 0;
    deathShown = 0;
    nextLevel = 0;
    lead.x = 0;
    lead.y = 0;
    bouncing = 0;
    frame = 0;
    FreeLists();
    FreeAllLayerRenderSlots(textures);
    ForgetDead();
    ForgetShownPaths();
    g_pPlayerState->LoseLife();
    LoadBackColour();
    AddPalettes();
    MakeMovingTiles();
    MakeLayers();
    MakePlayer();
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
}
void GameState::StartOver(u8 next) {
    if (next) level.SeekLast();
    else level.SeekLevel(0, 1, 0);
    if (!StartLevel(99)) g_pPlayerState->Reset();
}
static inline u8 ShowLoading(GameState *gs) {
    return DisplayLoadingScreen(gs->level.Sector(), gs->level.Sectors(), gs->buffer,
        gs->level.MinSeconds(), gs->level.MaxSeconds());
}

static inline void UploadSounds(LevelData *level) {
    UploadAudioToSPU(level->Sounds(), level->SoundPalette(), level->SoundsSize());
}
/* The first film of the introduction and of the credits. */
char introMovie[] = "INT1", creditsMovie[] = "CRD1";
#ifdef TARGET_PC
#define introCell introMovie
#define creditsCell creditsMovie
#else
extern char introCell[], creditsCell[];     /* these two, by their full address */
#endif
s32 nextBackground asm("D_800A60A4") = 0;    /* which menu background comes next */

/* Load a stage. 99 goes on with the running order of the disc: films, loading
 * screens and then the next level. */
u8 GameState::LoadLevel(u8 stage) {
    SCREEN->SetBackground(0, 0, 0);
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    WaitForVBlankIfNeeded(g_pBlbHeapBase);
    u8 skipped = 0;
    FreeTiles();
    FreePalettes();
    ClearDefs();
    PopSPUUploadBlock();
    if (stage == 99) {
        PopSPUUploadBlock();
        stage = 1;
        u8 mode;
        do {
            mode = level.Advance();
            switch (mode) {
            case 0:
                level.SeekLevel(0, 1, 0);
                break;
            case 4:
            case 5:
                FlushDebugFontAndEndFrame(g_pBlbHeapBase);
                WaitForVBlankIfNeeded(g_pBlbHeapBase);
                skipped = !ShowLoading(this);
                if (skipped) {
                    level.SeekLevel(0, 1, 0);
                    mode = level.Advance();
                    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
                    WaitForVBlankIfNeeded(g_pBlbHeapBase);
                    ShowLoading(this);
                    level.SeekLevel(g_pPlayerState->level, 0, 0);
                    stage = g_pPlayerState->stage;
                    g_pPlayerState->Init();
                }
                break;
            case 1:
                if (strcmp(level.Movie(), ENDING_MOVIE) == 0 && g_pPlayerState->swirlyQTotal < 48) break;
                if (PlayMovieFromCD(level.MoviePath(), level.MovieReserved(), level.MovieSectors(), buffer)) break;
                if (strcmp(level.StepId(), introCell) != 0) break;
                level.Advance();
                level.Advance();
                level.Advance();
                break;
            case 2:
                if (PlayMovieFromBLBSectors(level.Sector(), level.Sectors(), buffer)) break;
                if (strcmp(level.StepId(), creditsCell) != 0) break;
                level.Advance();
                break;
            }
        } while (mode != 3 && mode != 6);
        level.LoadLevel(buffer);
        UploadSounds(&level);
    }
    /* The menu's title page takes turns between three backgrounds. */
    if (level.Level() == 0 && stage == 1) {
        s32 turn = nextBackground;
        if (turn == 4) {
            stage = 5;
            nextBackground = 0;
        } else {
            if (turn == 0 || turn == 2) stage = 1;
            else stage = 6;
            nextBackground = turn + 1;
        }
    }
    level.LoadStage(stage, 1);
    UploadSounds(&level);
    s32 whole = level.LevelSize();
    s32 kept = (level.StageSize() + 15) & ~15;
    if (kept == 0) kept = whole;
    s32 spare = whole - kept;
    u8 *start = buffer + kept;
    g_pBlbHeapBase->SetMemory(start, 0x801FC000 - (s32)start);
    g_pBlbHeapBase->InitRuns();
    void *hold = 0;
    if (spare) hold = AllocateFromHeap(g_pBlbHeapBase, 1, spare, 1);
    g_pBlbHeapBase->FillFree(0xEEEEEEEE);
    s32 a = level.TexturePages(0);
    s32 b = level.TexturePages(1);
    if (!a && !b) b = 2;
    g_pBlbHeapBase->SetTexturePages(a, b);
    tileCount = 0;
    tiles = 0;
    SetTick((TickFn)&GameState::Tick);
    SetEvent((EventFn)&World::Event);
    ticking = 0;
    drawing = 0;
    solids = 0;
    defs = 0;
    subject = 0;
    player = 0;
    camVelX = 0;
    camVelY = 0;
    limitLeft = 0;
    limitTop = 0;
    limitRight = 0;
    limitBottom = 0;
    bouncing = 0;
    camSubX = 0;
    camSubY = 0;
    camLow = 0;
    lookBehind = 0;
    shake = 0;
    lastSeen.x = 0;
    lastSeen.y = 0;
    removing = 0;
    removingShape = 0;
    zones = 0;
    zoneCount = 0;
    makers = 0;
    makerCount = 0;
    camX = 0;
    camY = 0;
    frame = 0;
    palettes = 0;
    paletteCount = 0;
    camFrozen = 0;
    lead.x = 0;
    lead.y = 0;
    lookAhead = 40;
    LoadTiles();
    level.LoadStage(stage, 0);
    if (hold) FreeFromHeap(g_pBlbHeapBase, hold, spare, 1);
    g_pBlbHeapBase->FillFree(0xEEEEEEEE);
    SCREEN->lowest = SCREEN->unitsLeft;
    LoadStart();
    LoadBackColour();
    LoadSecondColour();
    AddPalettes();
    LoadTileKinds();
    LoadObjects();
    MakeMovingTiles();
    MakeLayers();
    return skipped;
}

/* End the running level and start another. */
u8 GameState::StartLevel(u8 stage) {
    StopAllSPUVoices();
    StopCDStreaming();
    g_pBlbHeapBase->ClearLists();
    DrawSync(0);
    if (stage == 98) {
        this->level.Advance();
        this->level.Advance();
        stage = 99;
    }
    if (stage < 98 || (stage == 99 && this->level.NextKind() == 6)) ShowLoadingPicture();
    FntLoad(0x3C0, 0x100);
    SetDumpFnt(FntOpen(16, 32, 288, 200, 0, 512));
    if (worldFrozen) {
        Unfreeze();
        freezeWorld = 0;
    }
    if (savedDefs) {
        defs = savedDefs;
        savedDefs = 0;
    }
    if (polygons) {
        FreeFromHeap(g_pBlbHeapBase, polygons, 0, 0);
        polygons = 0;
    }
    resumed = 0;
    resumeMode = 0;
    SetResumeTint(0x40, 0x40, 0x40);
    resumeSmall = 0;
    levelOver = 0;
    quit = 0;
    nextLevel = 0;
    playerDead = 0;
    deathShown = 0;
    worldFrozen = 0;
    frame = 0;
    FreeLists();
    FreeAllLayerRenderSlots((u8 *)spriteTable);
    SCREEN->nextCell = 0;
    g_pPlayerState->LeaveLevel();
    if (stage >= 98) g_pPlayerState->NoSwirlyQs();
    u8 skipped = LoadLevel(stage);
    u8 level = g_pGameState->level.Level();
    if (level) {
        g_pPlayerState->level = level;
        g_pPlayerState->stage = this->level.Stage();
    }
    paths = this->level.Paths();
    pathCount = this->level.PathCount();
    ForgetShownPaths();
    SetTick((TickFn)&GameState::Tick);
    RenumberObjects();
    makers = objectMakers;
    makerCount = 121;
    StartCDAudioForLevel(this->level.Level(), this->level.Stage());
    if (demo) {
        jumpWith[0] = PADRdown;
        shootWith[0] = PADRright;
        runWith[0] = PADRleft;
        srand(1);
        pad->SetRecording(this->level.Demo());
        pad->Play(1);
        Entity *sign = new Entity(SPR_OPTION_DEMO_TEXT, 30000, 160, 32, 0);
        sign->SetXform(&Placed::FixedX);
        sign->SetYform(&Placed::FixedY);
        sign->ctx->SetBlend(1);
        Add(sign);
    }
    g_pPlayerState->secrets += this->level.Secrets();
    bool normal = !(this->level.Flags() & LEVEL_MENU) && !(this->level.Flags() & LEVEL_RESULTS);
    if (normal) g_pPlayerState->LimitToLevel(g_pGameState->level.Level());
    MakePlayer();
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    return skipped;
}

/* Draw one sprite by hand, outside the lists, before a level loads. */
void GameState::ShowLoadingPicture() {
    Entity *e = new Entity(SPR_LOADING_SPRITE, 30000, 160, 124, 0);
    e->SetXform(&Placed::FixedX);
    e->SetYform(&Placed::FixedY);
    e->ctx->SetColour(0x40, 0x40, 0x40);
    if (e->tick) (e->*(e->tick))();
    e->Place();
    e->Flush();
    e->ctx->Draw();
    DrawSync(0);
    e->Flush();
    DrawSync(0);
    SCREEN->SetBackground(0, 0, 0);
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    WaitForVBlankIfNeeded(g_pBlbHeapBase);
    delete e;
}

/* The level's flags say what sort of player it has. */
void GameState::MakePlayer() {
    bonusLevel = (level.Flags() & LEVEL_BONUS) != 0;
    bonusTarget = level.BonusTarget();
    canPause = 1;
    if (level.Level() == 0) canPause = 0;
    if (level.Flags() & LEVEL_TINY) worldScale = 0x8000;
    else if (level.Flags() & LEVEL_SMALL) worldScale = 0xC000;
    else worldScale = 0x10000;
    u8 tile = TileAt(spawnPoint.x, spawnPoint.y + 1);
    if (tile != 0x65 && tile && tile < 0x3C)
        spawnPoint.y = ((spawnPoint.y + 1) & ~0xF) - (SlopeHeight(tile, spawnPoint.x) - 15);
    bool needsPool = (level.Flags() & LEVEL_POLYGONS) || (level.Flags() & LEVEL_GLIDE);
    if (needsPool) {
        if (!polygons) polygons = (PolyGT4 **)AllocateFromHeap(g_pBlbHeapBase, 4, 0x100, 0);
        ClearPolygons();
    }
    Entity *e;
    if (level.Flags() & LEVEL_FINN) {
        look.x = 0;
        look.y = -80;
        e = new Finn(player1Pad, spawnPoint.x, spawnPoint.y);
        ((Finn *)e)->input = pad;
        lead.x = 0;
        lead.y = 0;
        lookAhead = 0;
        player = e;
        PlaceCamera(0, 0);
    } else if (level.Flags() & LEVEL_MENU) {
        look.x = 0;
        look.y = 0;
        e = new OptionsMenu(player1Pad, password, menuStage);
        ((OptionsMenu *)e)->pad = pad;
        player = e;
        PlaceCamera(0, 0);
    } else if (level.Flags() & LEVEL_RESULTS) {
        look.x = 0;
        look.y = 0;
        e = new ResultsScreen(player1Pad, bossPlayer);
        ((ResultsScreen *)e)->pad = pad;
        lead.x = 0;
        lead.y = 0;
        lookAhead = 0;
        player = e;
        PlaceCamera(0, 0);
    } else if (level.Flags() & LEVEL_RUNN) {
        look.x = 40;
        look.y = -48;
        e = new Runn(player1Pad, spawnPoint.x, spawnPoint.y);
        ((Runn *)e)->input = pad;
        player = e;
        PlaceCamera(0, 0);
    } else if (level.Flags() & LEVEL_SOAR) {
        look.x = 40;
        look.y = -96;
        e = new Soar(player1Pad, spawnPoint.x, spawnPoint.y - 0x80);
        ((Soar *)e)->input = pad;
        player = e;
        Add(new TeleporterOut(spawnPoint.x, spawnPoint.y - 0x80, 0xA000));
        PlaceCamera(0, 0x80);
    } else if (level.Flags() & LEVEL_GLIDE) {
        look.x = 0;
        look.y = 0;
        e = new Glide(player1Pad, spawnPoint.x, spawnPoint.y);
        ((Glide *)e)->input = pad;
        lead.x = 0;
        lead.y = 0;
        lookAhead = 0;
        player = e;
        PlaceCamera(0, 0);
    } else {
        look.x = 40;
        look.y = -48;
        e = new Player(player1Pad, spawnPoint.x, spawnPoint.y, (level.Flags() & LEVEL_NO_TELEPORTER) == 0);
        ((Player *)e)->pInput = pad;
        player = e;
        if (!resumed && !(level.Flags() & LEVEL_NO_TELEPORTER)) {
            Add(new TeleporterOut(spawnPoint.x, spawnPoint.y, 0));
            PlaceCamera(0, 0x60);
        } else {
            PlaceCamera(0, 0);
        }
    }
    Add(e);
    subject = e;
    LoadSprites();
    if (level.Flags() & LEVEL_FRAME_DRIFT) {
        FrameDrift *m = new FrameDrift;
        AddTicking(m);
        AddDrawing(m->effect);
    }
    hud = new Hud(pad);
    AddTicking(hud);
    if (level.Level()) hud->Send(EV_COUNTER, HUD_LIVES, 0);
}
GameState::~GameState() { if (polygons) FreeFromHeap(g_pBlbHeapBase, polygons, 0, 0); }

static inline void BackToTitle(GameState *gs) {
    if (!gs->StartLevel(99)) g_pPlayerState->Reset();
}

/* The tick of the game itself: pausing, the codes, and leaving the level. */
void GameState::Tick() {
    if (pauseTimer) {
        if (--pauseTimer == 0 && unpauseAtZero) Unpause();
    } else if (pad->pressed & PADstart) {
        if (paused) {
            u8 choice = hud->Choose();
            if (choice == 1) StartUnpause();
            else if (choice == 2) QuitLevel();
        } else if (frameStep) {
            frozen = !frozen;
        } else if (canPause) {
            Pause();
        }
    } else if (paused) {
        if ((pad->pressed & PADLup) || (pad->pressed & PADLdown)) {
            hud->MoveChoice();
        } else if (pad->pressed & PADRdown) {
            u8 choice = hud->Choose();
            if (choice == 1) StartUnpause();
            else if (choice == 2) QuitLevel();
        }
        if (!(pad->pressed & PADRdown) && CheckCodes()) StartUnpause();
    }
    if (frozen && !(pad->pressed & PADstart) && CheckCodes()) {
        if (frozen) frozen = 0;
        else StartUnpause();
    }
    if (!paused) {
        if (levelOver) {
            if (bonusLevel) {
                StartLevel(bonusTarget);
            } else if (!g_pPlayerState->lives) {
                level.SeekLast();
                BackToTitle(this);
            } else {
                Respawn();
            }
        } else if (quit) {
            level.SeekLevel(0, 1, 0);
            BackToTitle(this);
        }
        if (nextLevel) StartLevel(nextLevel);
        if (freezeWorld && !worldFrozen) Freeze();
        if (!freezeWorld && worldFrozen) Unfreeze();
        if (playerDead && !deathShown) Clear();
    }
    if (demo && !pad->playing) {
        demo = 0;
        level.SeekLevel(0, 1, 0);
        BackToTitle(this);
    }
    if (!paused && !worldFrozen) {
        MakePathEntities();
        MakeNearObjects();
    }
    if (!frozen) TickAll();
    if (!paused && playerDead && !deathShown) Clear();
}
void GameState::Freeze() {
    savedFrame = frame;
    savedTicking = ticking;
    worldFrozen = 1;
    camFrozen = 1;
    ticking = 0;
    AddTicking(subject);
}
void GameState::Unfreeze() {
    worldFrozen = 0;
    camFrozen = 0;
    frame = savedFrame;
    RemoveTicking(subject);
    TickNode *l = ticking;
    ticking = savedTicking;
    savedTicking = 0;
    while (l) {
        TickNode *done = l;
        AddTicking(l->item);
        l = l->next;
        FreeFromHeap(g_pBlbHeapBase, done, sizeof *done, 0);
    }
}
u8 GameState::KeepTicking(EntityBase *e) {
    TickNode *prev = 0;
    for (TickNode *l = savedTicking; l; l = l->next) {
        if (l->item == e) {
            if (!prev) savedTicking = l->next;
            else prev->next = l->next;
            FreeFromHeap(g_pBlbHeapBase, l, sizeof *l, 0);
            return 1;
        }
        prev = l;
    }
    return 0;
}

/* Only the pause menu and what must keep running stay on the tick list. */
void GameState::Pause() {
    SaveAndMuteAllVoicePitches();
    PlaySoundEffect(FX_BUTTON_PAUSE, 0xA0, 1);
    TickNode *before;
    pauseTimer = 22;
    unpauseAtZero = 0;
    paused = 1;
    pausedFrame = frame;
    pausedFrozen = camFrozen;
    camFrozen = 1;
    pausedTicking = ticking;
    ticking = 0;
    AddTicking(hud);
    before = 0;
    hud->PauseOn();
    TickNode *gone = 0;
    TickNode *n = pausedTicking;
    while (1) {
        if (n == 0) return;
        if (n->item->mask == 0x10) {
            AddTicking((Entity *)n->item);
            if (!before) pausedTicking = n->next;
            else before->next = n->next;
            gone = n;
        } else {
            before = n;
        }
        n = n->next;
        if (gone) {
            FreeFromHeap(g_pBlbHeapBase, gone, 8, 0);
            gone = 0;
        }
    }
}
void GameState::StartUnpause() {
    PlaySoundEffect(FX_BUTTON_UNPAUSE, 0xA0, 1);
    unpauseAtZero = 1;
    hud->PauseOff();
    pauseTimer = 22;
}
void GameState::QuitLevel() {
    unpauseAtZero = 1;
    pauseTimer = 22;
    quit = 1;
}
void GameState::Unpause() {
    ResumeAllVoicePitches();
    frame = pausedFrame;
    camFrozen = pausedFrozen;
    unpauseAtZero = 0;
    paused = 0;
    ClearTicking();
    ticking = pausedTicking;
    pausedTicking = 0;
    if (addPlayer) {
        AddTicking(subject);
        addPlayer = 0;
    }
}
void GameState::Clear() {
    deathShown = 1;
    newBackground = 1;
    back[0] = 0;
    back[1] = 0;
    back[2] = 0;
    RemoveTicking(subject);
    FreeLists();
    Add(subject);
    savedDefs = defs;
    defs = 0;
}
u8 GameState::ZoneTint(u8 zone, u8 *r, u8 *g, u8 *b) {
    if ((u8)(zone - 0x15) < 20) {
        u8 i = zone - 0x15;
        *r = zoneTints[i].r;
        *g = zoneTints[i].g;
        *b = zoneTints[i].b;
        return 1;
    }
    return 0;
}
void GameState::RemoveHeadThings() {
    TickNode *n = ticking;
again:
    if (n) {
        Entity *e = (Entity *)n->item;
        Entity *gone = 0;
        if (e->mask == 8) gone = (u16)e->goesWithHead == 1 ? e : 0;
        if (e->mask == 0x20 && (u16)e->goesWithHead == 1) gone = e;
        n = n->next;
        Remove((Placed *)gone);
        goto again;
    }
    DefNode *d = defs;
    if (d) {
        do {
            SpawnDef *s = d->item;
            if (s->type == 0x39 || s->type == 0x3A || s->type == 0x3B || s->type == 0x1C || s->type == 0x1D) s->flags = 0;
            d = d->next;
        } while (d);
    }
}

void GameState::MakeSkullmonkey(SpawnDef *s) {
    Walker *e = new Walker(s, skullmonkeySprites, 0, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakeYntMonkey(SpawnDef *s) {
    Walker *e = new Walker(s, yntMonkeySprites, 0, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakeEatMonkey(SpawnDef *s) {
    EatMonkey *e = new EatMonkey(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeHotMonkey(SpawnDef *s) {
    Walker *e = new Walker(s, skullmonkeySprites, 1, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakeFastMonkey(SpawnDef *s) {
    Walker *e = new Walker(s, fastMonkeySprites, 0, 1);
    Add(e);
    AddSolid(e);
}
void GameState::MakeFlyingMonkey(SpawnDef *s) {
    PathEnemy *e = new PathEnemy(s, flyingMonkeySprites, 0, 0, 1);
    Add(e);
    AddSolid(e);
}
void GameState::MakeStrongFlyer(SpawnDef *s) {
    PathEnemy *e = new PathEnemy(s, strongFlyerSprites, 1, 0, 1);
    Add(e);
    AddSolid(e);
}
void GameState::MakeRegrowingFlyer(SpawnDef *s) {
    PathEnemy *e = new PathEnemy(s, regrowingFlyerSprites, 0, 1, 1);
    Add(e);
    AddSolid(e);
}
void GameState::MakeMine(SpawnDef *s) {
    PathEnemy *e = new PathEnemy(s, mineSprites, 1, 0, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakeJumpMonkey(SpawnDef *s) {
    JumpMonkey *e = new JumpMonkey(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakePokeMonkey(SpawnDef *s) {
    PokeMonkey *e = new PokeMonkey(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeTimedMine(SpawnDef *s) {
    TimedMine *e = new TimedMine(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeFlyingYnt(SpawnDef *s) {
    PathEnemy *e = new PathEnemy(s, flyingYntSprites, 0, 0, 1);
    Add(e);
    AddSolid(e);
}
void GameState::MakeStrongYntFlyer(SpawnDef *s) {
    PathEnemy *e = new PathEnemy(s, strongYntFlyerSprites, 1, 0, 1);
    Add(e);
    AddSolid(e);
}
void GameState::MakeHoverRobot(SpawnDef *s) {
    HoverRobot *e = new HoverRobot(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakePlatformA(SpawnDef *s) {
    Platform *e = new Platform(s, SPR_PLATFORM_BALL_A, 0, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakePlatformB(SpawnDef *s) {
    Platform *e = new Platform(s, SPR_PLATFORM_BALL_B, 0, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakePlatformC(SpawnDef *s) {
    Platform *e = new Platform(s, SPR_PLATFORM_BALL_C, 0, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakePushingPlatformA(SpawnDef *s) {
    Platform *e = new Platform(s, SPR_PLATFORM_VARIANT_D, 1, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakePushingPlatformB(SpawnDef *s) {
    Platform *e = new Platform(s, SPR_ENEMY_CLUSTER_A, 1, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakePushingPlatformC(SpawnDef *s) {
    Platform *e = new Platform(s, SPR_ENEMY_CLUSTER_B, 1, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakeClockPlatformA(SpawnDef *s) {
    ClockPlatform *e = new ClockPlatform(s, SPR_CLOCK_PLATFORM_A, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakeClockPlatformB(SpawnDef *s) {
    ClockPlatform *e = new ClockPlatform(s, SPR_CLOCK_PLATFORM_B, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakeClockPlatformC(SpawnDef *s) {
    ClockPlatform *e = new ClockPlatform(s, SPR_CLOCK_PLATFORM_C, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakePathPlatformA(SpawnDef *s) {
    PathPlatform *e = new PathPlatform(s, SPR_PLATFORM_BALL_A, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakePathPlatformB(SpawnDef *s) {
    PathPlatform *e = new PathPlatform(s, SPR_PLATFORM_BALL_B, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakePathPlatformC(SpawnDef *s) {
    PathPlatform *e = new PathPlatform(s, SPR_PLATFORM_BALL_C, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakeStepPlatformA(SpawnDef *s) {
    StepPlatform *e = new StepPlatform(s, SPR_PLATFORM_BALL_A, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakeStepPlatformB(SpawnDef *s) {
    StepPlatform *e = new StepPlatform(s, SPR_PLATFORM_BALL_B, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakeStepPlatformC(SpawnDef *s) {
    StepPlatform *e = new StepPlatform(s, SPR_PLATFORM_BALL_C, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakePlatformD(SpawnDef *s) { Add(new Platform(s, SPR_CLAYBALL_DECOR_A, 0, 0)); }
void GameState::MakePlatformE(SpawnDef *s) { Add(new Platform(s, SPR_CLAYBALL_DECOR_B, 0, 0)); }
void GameState::MakePlatformF(SpawnDef *s) { Add(new Platform(s, SPR_PARTICLE_DECOR, 0, 0)); }
void GameState::MakeHarmfulPlatformA(SpawnDef *s) { Add(new Platform(s, SPR_CLAYBALL_PARALLAX_A, 0, 1)); }
void GameState::MakeHarmfulPlatformB(SpawnDef *s) { Add(new Platform(s, SPR_CLAYBALL_PARALLAX_B, 0, 1)); }
void GameState::MakeHarmfulPlatformC(SpawnDef *s) { Add(new Platform(s, SPR_CLAYBALL_PARALLAX_C, 0, 1)); }
void GameState::MakeSwitchedPlatformA(SpawnDef *s) {
    SwitchedPlatform *e = new SwitchedPlatform(s, SPR_SWITCH_CLAYBALL_A, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakeSwitchedPlatformB(SpawnDef *s) {
    SwitchedPlatform *e = new SwitchedPlatform(s, SPR_SWITCH_CLAYBALL_B, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakeSwitchedPlatformC(SpawnDef *s) {
    SwitchedPlatform *e = new SwitchedPlatform(s, SPR_SWITCH_CLAYBALL_C, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakeTimedSwitch(SpawnDef *s) {
    TimedSwitch *e = new TimedSwitch(s, SPR_BONUS_CLAYBALL, 0);
    Add(e);
    AddSolid(e);
}
void GameState::MakeGreenBullet(SpawnDef *s) {
    GreenBullet *e = new GreenBullet(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeHaloPickup(SpawnDef *s) {
    HaloPickup *e = new HaloPickup(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeClayPickup(SpawnDef *s) {
    ClayPickup *e = new ClayPickup(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeExtraLife(SpawnDef *s) {
    ExtraLife *e = new ExtraLife(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeCheckpointFlag(SpawnDef *s) {
    CheckpointFlag *e = new CheckpointFlag(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakePhoenixHand(SpawnDef *s) {
    PhoenixHand *e = new PhoenixHand(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakePhartHead(SpawnDef *s) {
    PhartHead *e = new PhartHead(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeShrink(SpawnDef *s) {
    Shrink *e = new Shrink(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeGrow(SpawnDef *s) {
    Grow *e = new Grow(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeUniverseEnema(SpawnDef *s) {
    UniverseEnema *e = new UniverseEnema(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeIcon1970(SpawnDef *s) {
    Icon1970 *e = new Icon1970(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeSwirlyQ(SpawnDef *s) {
    SwirlyQ *e = new SwirlyQ(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeSuperWillie(SpawnDef *s) {
    SuperWillie *e = new SuperWillie(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeYellowBird(SpawnDef *s) {
    YellowBird *e = new YellowBird(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeHamster(SpawnDef *s) {
    Hamster *e = new Hamster(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakePresentBall(SpawnDef *s) {
    PresentBall *e = new PresentBall(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeTextBox(SpawnDef *s) {
    TextBox *e = new TextBox(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeFireBall(SpawnDef *s) { Add(new FireBall(s)); }
void GameState::MakeFireVentA(SpawnDef *s) { Add(new FireVent(s, firePlatformSprites)); }
void GameState::MakeFireVentB(SpawnDef *s) { Add(new FireVent(s, fireWallSprites)); }
void GameState::MakeSideBlast(SpawnDef *s) { Add(new SideBlast(s, 0)); }
void GameState::MakeFireWall(SpawnDef *s) { Add(new FireWall(s)); }
void GameState::MakeSmallBird(SpawnDef *s) {
    SmallBird *e = new SmallBird(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeFlyingBird(SpawnDef *s) {
    FlyingBird *e = new FlyingBird(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeHoleMonkey(SpawnDef *s) {
    HoleMonkey *e = new HoleMonkey(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeSnoBlo(SpawnDef *s) {
    SnoBlo *e = new SnoBlo(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeHeadShooter(SpawnDef *s) {
    HeadShooter *e = new HeadShooter(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeEnemySpawner(SpawnDef *s) { AddTicking(new EnemySpawner(s)); }
void GameState::MakeBubble(SpawnDef *s) {
    Bubble *e = new Bubble(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakePasswordSign(SpawnDef *s) { Add(new PasswordSign(s)); }
void GameState::MakeMonkeyMage(SpawnDef *s) {
    MonkeyMage *e = new MonkeyMage(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeGlennYntis(SpawnDef *s) {
    GlennYntis *e = new GlennYntis(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeShrineyGuard(SpawnDef *s) {
    ShrineyGuard *e = new ShrineyGuard(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeJoeHeadJoe(SpawnDef *s) {
    JoeHeadJoe *e = new JoeHeadJoe(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeKlogg(SpawnDef *s) {
    Klogg *e = new Klogg(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeDriftSource(SpawnDef *s) { AddTicking(new DriftSource(s)); }
void GameState::MakePathHazard(SpawnDef *s) {
    PathHazard *e = new PathHazard(s);
    Add(e);
    AddSolid(e);
}
void GameState::MakeTeleporterIn(SpawnDef *s) { Add(new TeleporterIn(s)); }
void GameState::MakeGridLine(SpawnDef *s) {
    s32 length = 1200;
    u8 vertical = 0;
    s32 parallax = 0x10000;
    if (s->type == 98) {
        vertical = 1;
    } else if (s->type == 97) {
        length = 900;
    } else if (s->type == 110) {
        length = 1400;
        parallax = 0x20000;
    } else if (s->type == 111) {
        length = 1600;
        parallax = 0x40000;
    }
    Add(new GridLine(s, length, vertical, parallax));
}
void GameState::MakeDecoration(SpawnDef *s) {
    if (s->group < 181 || s->group > 220) s->group = 181;
    Add(new Decoration(s));
}
void GameState::MakeSoundSpot(SpawnDef *s) { AddTicking(new SoundSpot(s)); }
void GameState::MakeCatchableBall(SpawnDef *s) { }

void GameState::RenumberObjects() {
    DefNode *n = defs;
    bossPlayer = 0;
    if (n) do {
        SpawnDef *def = n->item;
        switch (def->layer) {
        case 1:
            switch (def->type) {
            case 5: def->type = 112; break;
            case 6: def->type = 113; break;
            case 7: def->type = 114; break;
            case 8: def->type = 115; break;
            case 9: def->type = 116; break;
            case 10: def->type = 117; break;
            case 21: def->type = 118; break;
            case 22: def->type = 27; break;
            case 23: def->type = 10; break;
            case 24: def->type = 26; break;
            case 45: def->type = 24; break;
            case 25: def->type = 0; break;
            case 26: def->type = 3; break;
            case 27: def->type = 4; break;
            case 28: def->type = 41; break;
            case 29: def->type = 99; break;
            case 30: def->type = 109; break;
            case 33: def->type = 84; break;
            case 34: def->type = 96; break;
            case 35: def->type = 86; break;
            case 36: def->type = 87; break;
            case 37: def->type = 88; break;
            case 48: def->type = 106; break;
            case 49: def->type = 107; break;
            case 50: def->type = 108; break;
            case 64: def->type = 45; break;
            case 65: def->type = 42; break;
            case 66: def->type = 43; break;
            case 67: def->type = 44; break;
            case 68: def->type = 47; break;
            case 69: def->type = 48; break;
            case 70: def->type = 80; break;
            case 81: def->type = 30; break;
            case 82: def->type = 31; break;
            case 83: def->type = 32; break;
            case 84: def->type = 33; break;
            case 85: def->type = 34; break;
            case 86: def->type = 35; break;
            case 87: def->type = 36; break;
            case 88: def->type = 37; break;
            case 89: def->type = 38; break;
            case 90: def->type = 46; break;
            case 101: def->type = 39; break;
            case 102: def->type = 40; break;
            case 103: def->type = 52; break;
            case 105: def->type = 53; break;
            case 106: def->type = 54; break;
            case 107: def->type = 55; break;
            case 109: def->type = 120; break;
            case 127: def->type = 60; break;
            case 141: def->type = 71; break;
            case 142: def->type = 101; break;
            case 143: def->type = 100; break;
            case 144: def->type = 102; break;
            case 145: def->type = 103; break;
            default: def->type = 8; break;
            }
            break;
        case 2:
            if (def->type >= 201 && def->type <= 228) {
                def->group = def->type;
                def->type = 95;
                break;
            }
            switch (def->type) {
            case 2: def->type = 7; break;
            case 3: def->type = 2; break;
            case 8: def->type = 22; break;
            case 9: def->type = 11; break;
            case 10: def->type = 9; break;
            case 11: def->type = 75; break;
            case 12: def->type = 61; break;
            case 13: def->type = 25; break;
            case 14: def->type = 72; break;
            case 16: def->type = 23; break;
            case 21: def->type = 28; break;
            case 22: def->type = 29; break;
            case 23: def->type = 69; break;
            case 24: def->type = 70; break;
            case 25: def->type = 79; break;
            case 26: def->type = 81; break;
            case 27: def->type = 97; break;
            case 28: def->type = 89; break;
            case 29: def->type = 98; break;
            case 30: def->type = 110; break;
            case 31: def->type = 111; break;
            case 41: def->type = 83; break;
            case 42: def->type = 85; break;
            case 43: def->type = 104; break;
            case 44: def->type = 105; break;
            case 45: def->type = 119; break;
            case 61: def->type = 94; break;
            case 62: def->group = 201; def->type = 95; break;
            case 81: def->type = 65; break;
            case 167: if (level.Flags() & LEVEL_RESULTS) bossPlayer = 1; break;
            default: def->type = 8; break;
            }
            break;
        case 3:
            switch (def->type) {
            case 43: def->type = 82; break;
            case 4: def->type = 92; break;
            case 24: def->type = 91; break;
            case 44: def->type = 90; break;
            case 5: def->type = 93; break;
            case 25: def->type = 76; break;
            case 6: def->type = 68; break;
            case 26: def->type = 67; break;
            case 46: def->type = 66; break;
            case 8: def->type = 6; break;
            case 28: def->type = 5; break;
            case 48: def->type = 1; break;
            case 14: def->type = 18; break;
            case 34: def->type = 17; break;
            case 54: def->type = 12; break;
            case 11: def->type = 21; break;
            case 31: def->type = 20; break;
            case 51: def->type = 19; break;
            case 7: def->type = 51; break;
            case 27: def->type = 50; break;
            case 47: def->type = 49; break;
            case 15: def->type = 59; break;
            case 35: def->type = 58; break;
            case 55: def->type = 57; break;
            case 16: def->type = 64; break;
            case 36: def->type = 63; break;
            case 56: def->type = 62; break;
            default: def->type = 8; break;
            }
            break;
        default:
            def->type = 8;
            break;
        }
        n = n->next;
    } while (n);
}

void GameState::LoadSprites() {
    LoadSpriteHashArrayToVRAM(textures, everyLevelSprites);
    if (level.Flags() & LEVEL_GLIDE) LoadSpriteFramesToVRAM(textures, SPR_LEVEL_FLAG2_EXTRA);
}
/* How high the ground is within a sloping tile. */
u8 GameState::SlopeHeight(u32 tile, u32 x) { return slopes[(tile & 0xFF) - 1][x & 15]; }
void GameState::SetPad(Pad *pad) {
    this->pad = pad;
    if (subject) {
        LevelData *level = &this->level;
        /* A class of player for each; all have the pad in the same place. */
        if (level->Flags() & LEVEL_FINN) ((Player *)subject)->pInput = this->pad;
        else if (level->Flags() & LEVEL_MENU) ((Player *)subject)->pInput = this->pad;
        else if (level->Flags() & LEVEL_RESULTS) ((Player *)subject)->pInput = this->pad;
        else if (level->Flags() & LEVEL_RUNN) ((Player *)subject)->pInput = this->pad;
        else if (level->Flags() & LEVEL_SOAR) ((Player *)subject)->pInput = this->pad;
        else if (level->Flags() & LEVEL_GLIDE) ((Player *)subject)->pInput = this->pad;
        else ((Player *)subject)->pInput = this->pad;
    }
    if (hud) hud->pad = this->pad;
}
void GameState::MakePathEntities() {
    u32 odd = frame & 1;
    PathDef *d = paths + odd;
    for (u16 i = odd; i < pathCount; d += 2, i += 2) {
    u32 sx = (u32)(camX * d->parallaxX) >> 16;
    u32 sy = (u32)(camY * d->parallaxY) >> 16;
    s16 w = SCREEN->w, h = SCREEN->h;
    Rect r;
        Rect spare;
    r.l = sx - 16;
    r.t = sy - 16;
    r.r = w + sx + 16;
    r.b = h + sy + 16;
        if (d->area.l < r.r && r.l < d->area.r && !d->shown && d->area.t < r.b && r.t < d->area.b) {
            Add(new PathEntity(d));
            d->shown = 1;
        }
    }
}
void GameState::ForgetShownPaths() {
    PathDef *p = paths;
    for (s16 i = 0; i < pathCount; i++) {
        p->shown = 0;
        p++;
    }
}
/* Polygons are sorted into 256 lists by depth, then drawn. */
void GameState::AddPolygon(PolyGT4 *p) {
    s32 half = p->pad2 >> 1;              /* a field that the hardware ignores holds the depth */
    u16 n = half;
    if (half >= 256) n = 255;
    if (polygons[n]) p->tag = (u32)polygons[n];
    else p->tag = 0;
    polygons[n] = p;
}
void GameState::DrawPolygons() {
    PolyGT4 **list = polygons;
    for (s16 i = 0; i < 256; i++) {
        PolyGT4 *first = *list;
        if (first) {
            PolyGT4 *p = first;
            while (p) {
                PolyGT4 *next = (PolyGT4 *)p->tag;
                SetPolyGT4(p);
                ADD(p);
                p = next;
            }
            *list = 0;
        }
        list++;
    }
}
void GameState::ClearPolygons() { for (s16 i = 0; i < 256; i++) polygons[i] = 0; }
/* Not a menu, results, underwater, running, flying or gliding level. */
static inline u8 IsPlatformLevel(LevelData *level) {
    return !(level->Flags() & LEVEL_FINN) && !(level->Flags() & LEVEL_MENU) && !(level->Flags() & LEVEL_RESULTS)
        && !(level->Flags() & LEVEL_RUNN) && !(level->Flags() & LEVEL_SOAR) && !(level->Flags() & LEVEL_GLIDE);
}
s32 GameState::IsPlatformLevel() {
    LevelData *level = &this->level;
    return !(level->Flags() & LEVEL_FINN) && !(level->Flags() & LEVEL_MENU) && !(level->Flags() & LEVEL_RESULTS)
        && !(level->Flags() & LEVEL_RUNN) && !(level->Flags() & LEVEL_SOAR) && !(level->Flags() & LEVEL_GLIDE);
}

u8 GameState::CheckCodes() {
    if (!pad->pressed) return 0;
    keys[keyPos] = pad->pressed;
    keyPos++;
    if (keyPos >= 8) keyPos = 0;
    u8 code;
    for (code = 0; code < 22; code++) {
        u8 k = keyPos;
        s16 i;
        for (i = 0; i < 8; i++) {
            if (keys[k] != cheatCodes[code][i]) break;
            k++;
            if (k >= 8) k = 0;
        }
        if (i >= 8) break;
    }
    if (code < 22) {
        PlaySoundEffect(FX_MENU_SELECT, 0xA0, 1);
        switch (code) {
        case 0:
            g_GameFlags ^= 0x80;
            if (g_GameFlags & 0x80) g_GameFlags &= ~0x40;
            return 1;
        case 1:
        case 2:
            g_pPlayerState->lives = 99;
            g_pPlayerState->bullets = 20;
            g_pPlayerState->powerups |= HAS_HALO;
            g_pPlayerState->phoenixHands = 7;
            g_pPlayerState->phartHeads = 7;
            g_pPlayerState->universeEnemas = 7;
            g_pPlayerState->superWillies = 7;
            if (code == 2) {
                g_pPlayerState->icons1970 = 3;
                g_pPlayerState->swirlyQs = 3;
                g_pPlayerState->swirlyQTotal = 48;
            }
            g_pPlayerState->LimitToLevel(g_pGameState->level.Level());
            break;
        case 3: g_pPlayerState->bullets = 20; break;
        case 4: g_pPlayerState->powerups |= HAS_HALO; break;
        case 5: g_pPlayerState->lives = 99; break;
        case 6:
            g_pPlayerState->universeEnemas = 7;
            g_pPlayerState->LimitToLevel(g_pGameState->level.Level());
            break;
        case 7:
            g_pPlayerState->phoenixHands = 7;
            g_pPlayerState->LimitToLevel(g_pGameState->level.Level());
            break;
        case 8:
            g_pPlayerState->superWillies = 7;
            g_pPlayerState->LimitToLevel(g_pGameState->level.Level());
            break;
        case 9:
            g_pPlayerState->phartHeads = 7;
            g_pPlayerState->LimitToLevel(g_pGameState->level.Level());
            break;
        case 10: g_pPlayerState->swirlyQs = 3; break;
        case 11: g_pPlayerState->icons1970 = 3; break;
        case 12: nextLevel = level.Stage() + 1; return 1;
        case 13: nextLevel = 99; return 1;
        case 14: g_GameFlags ^= 1; return 1;
        case 15: frameStep = !frameStep; return 1;
        case 16:
            if (::IsPlatformLevel(&level)) (((Player *)subject))->RandomTint();
            return 1;
        case 17:
            if (::IsPlatformLevel(&level)) ((Player *)subject)->afterimages = 1;
            return 1;
        case 18:
            g_GameFlags ^= 2;
            g_GameFlags &= ~4;
            return 1;
        case 19: addPlayer = 1; return 1;
        case 20:
            if (::IsPlatformLevel(&level)) ((Player *)subject)->tiny = 1;
            return 1;
        case 21:
            if (::IsPlatformLevel(&level)) ((Player *)subject)->fireHeads = 1;
            return 1;
        }
    }
    return 0;
}
