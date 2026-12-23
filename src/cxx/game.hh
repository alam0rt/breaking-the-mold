/*
 * The game: what the player has, and the state that levels are played in.
 *
 * Names are guesses; layouts mirror include/Game/, which this must be kept in
 * step with. Inline methods must be defined before the methods that use them,
 * or gcc emits a call.
 */
#ifndef GAME_HH
#define GAME_HH
#include "world.hh"
#include "events.hh"
#include "pad.hh"

struct GameState; struct Player; struct PolyGT4; struct Hud;
/* What the player goes about with. */
enum { HAS_HALO = 1, HAS_BIRD = 2 };
struct PlayerState {
    u8 level, stage; u16 total;
    u8 secrets, secretsFound, secretSeen[10]; /* 04: of this level */
    u8 levelsDone;                          /* 10 */
    u8 lives, orbs, bullets, phoenixHands, phartHeads, universeEnemas; /* 11 */
    u8 powerups;                            /* 17: HAS_... */
    u8 small, icons1970, swirlyQs, swirlyQTotal, superWillies; /* 18 */
    u8 bossHP, p1E[2];
    void StartValues() {
        level = 1;
        stage = 1;
        lives = 5;
        orbs = 0;
        phoenixHands = 0;
        phartHeads = 0;
        universeEnemas = 0;
        superWillies = 0;
        bullets = 0;
        icons1970 = 0;
        swirlyQs = 0;
        swirlyQTotal = 0;
        powerups = 0;
        small = 0;
        bossHP = 0;
        levelsDone = 1;
        total = 0;
        secrets = 0;
        secretsFound = 0;
        for (s16 i = 0; i < 10; i++) secretSeen[i] = 0;
    }
    u8 SwirlyQTotal() { return swirlyQTotal; }
    void AddBullets(u8 n) asm("AddGreenBullets");
    void AddLives(u8 n) asm("AddPlayerLives");
    void AddOrbs(u8 n) asm("AddPlayerOrbs");
    void AddPhoenixHands(u8 n) asm("AddPhoenixHands");
    void AddPhartHeads(u8 n) asm("AddPhartHeads");
    void AddUniverseEnemas(u8 n) asm("AddUniverseEnemas");
    void Add1970Icons(u8 n) asm("Add1970Icons");
    void AddSwirlyQs(u8 n) asm("AddSwirlyQs");
    void AddSuperWillies(u8 n) asm("AddSuperWillies");
    void Reset() asm("initPlayerState");
    void LeaveLevel() asm("ResetPlayerCollectibles");
    void LimitToLevel(u8 level) asm("ResetPlayerUnlocksByLevel");
    void MakePassword(u8 *letters, u8 *count) asm("BuildPasswordFromPlayerState");
    u8 ReadPassword(u8 *buttons, u8 n) asm("DecodePassword");
    void NoSwirlyQs() asm("ClearSwirlyQCount");
    void Init() asm("InitializePlayerState");
    void LevelDone() asm("MarkLevelCompleteAndClearCollectibles");
    void LoseLife() asm("DecrementPlayerLives");
};
extern "C" {
extern GameState *g_pGameState; extern PlayerState *g_pPlayerState asm("D_800A597C");
s32 rand();
s32 PlaySoundEffect(u32 id, s32 pan, s32 force);
void StopSPUVoice(s32 voice);
s16 CalcEntityYFromTileHeight(Entity *e, u8 tile, s16 x, s16 y);
void InterpolateTimedPathPosition(s16 *time, Point *out, Point *path, s16 count, s16 ticks);
s32 DrawSync(s32 mode);
s32 VSync(s32 mode);
s32 csin(s32 a);
s32 ccos(s32 a);
extern StripFrame whiteFlash[] asm("D_8009C288"), blastFlash[] asm("D_8009C9C4");
}
/* What the player does with which button; the options page has five layouts. */
extern "C" { extern u16 jumpButton asm("D_800A596C"), shootButton asm("D_800A596E"), runButton asm("D_800A5970"); }
static inline u8 IsSolid(u8 tile) { return tile != 0 && tile < 0x3C; }

/* The game on top of it. */
/* The film shown before the last credits. */
#ifndef ENDING_MOVIE
#define ENDING_MOVIE "END2"
#endif
struct GameState : World {
    /* What the player left behind on turning into a Phart Head. */
    TickNode *savedTicking; u32 savedFrame; DefNode *savedDefs; Pad *pad; /* 134, 138, 13C, 140 */
    u8 playerDead, deathShown, levelOver, quit, nextLevel; /* 144 */
    u8 freezeWorld, worldFrozen;            /* 149: for an Enema, Phart Head or Super Willie */
    u8 resumeSmall; Hud *hud;               /* 14B, 14C */
    u8 paused, unpauseAtZero, demo, p153;   /* 150 */
    u32 pausedFrame; u8 pausedFrozen; TickNode *pausedTicking; u8 pauseTimer, resumed; /* 154 .. 160 */
    PathDef *paths; u16 pathCount; PolyGT4 **polygons; /* 164 .. 16C */
    u8 canPause, password[10], menuStage; u16 keys[8]; u8 keyPos, addPlayer, bossPlayer, frameStep, frozen, p191[7]; /* 170, 17C, 18C */
    u8 resumeMode, resumeTint[3], bonusLevel, bonusTarget; /* 198, 199, 19C */
    GameState();
    ~GameState();
    /* The methods written in the class. The compiler left a copy of each at the end of
       gamestate.cc, so this is all of them, in their order. */
    u8 FullSizeObjects() { return level.FullSizeObjects(); }
    void SetLevelOver(u8 on) { levelOver = on; }
    void SetNextLevel(u8 level) { nextLevel = level; }
    void SetFreezeWorld(u8 on) { freezeWorld = on; }
    u8 FreezeWorld() { return freezeWorld; }
    void SetPlayerDead(u8 on) { playerDead = on; }
    void SetResumeSmall(u8 on) { resumeSmall = on; }
    u8 ResumeSmall() { return resumeSmall; }
    struct Hud *GetHud() { return hud; }
    void SetPaths(void *list, u16 count) {
        paths = (PathDef *)list;
        pathCount = count;
    }
    void SetResumed(u8 on) { resumed = on; }
    u8 Resumed() { return resumed; }
    void SetCanPause(u8 on) { canPause = on; }
    void SetDemo(u8 on) { demo = on; }
    u8 WorldFrozen() { return worldFrozen; }
    u8 HasDust() { return level.Dust(); }
    u8 HasSplashes() { return level.Splashes(); }
    u8 IsBonus() { return bonusLevel; }
    void SetBonus(u8 won, u8 target) {
        bonusLevel = won;
        bonusTarget = target;
    }
    void SeekEnding() { level.SeekMovie(ENDING_MOVIE); }
    void SetResumeMode(u8 mode) { resumeMode = mode; }
    u8 ResumeMode() { return resumeMode; }
    void SetResumeTint(u8 r, u8 g, u8 b) {
        resumeTint[0] = r;
        resumeTint[1] = g;
        resumeTint[2] = b;
    }
    void GetResumeTint(u8 *r, u8 *g, u8 *b) {
        *r = resumeTint[0];
        *g = resumeTint[1];
        *b = resumeTint[2];
    }
    void Start(Pad *p) asm("InitGameState");
    void Tick() asm("GameModeCallback");
    u8 CheckCodes() asm("CheckCheatCodeInput");
    void SetPad(Pad *pad) asm("SetGameStateInput");
    void ForgetShownPaths() asm("ClearAlternateEntitySpawnFlags");
    void AddPolygon(PolyGT4 *p) asm("AddToDepthBucket");
    void DrawPolygons() asm("FlushDepthBuckets");
    void ClearPolygons() asm("ClearEntityPoolArray");
    void Respawn() asm("RespawnAfterDeath");
    void StartOver(u8 next) asm("StartLevelWithResetOrAdvance");
    void MakePathEntities() asm("SpawnEntitiesAlternateSystem");
    u8 LoadLevel(u8 stage) asm("InitializeAndLoadLevel");
    u8 StartLevel(u8 stage) asm("SetupAndStartLevel");
    void MakePlayer() asm("SpawnPlayerAndEntities");
    void Freeze() asm("SaveCheckpointState");
    void Unfreeze() asm("RestoreCheckpointEntities");
    u8 KeepTicking(EntityBase *e) asm("RemoveCheckpointEntityById");
    void StartUnpause() asm("GameState_StartUnpause");
    void QuitLevel() asm("SetNextLevelFlagWithFade");
    void Unpause() asm("UnpauseGameAndRestoreEntities");
    void Clear() asm("ClearEntitiesAndFadeToBlack");
    u8 ZoneTint(u8 zone, u8 *r, u8 *g, u8 *b) asm("HandleGenericTriggerZone");
    void Pause() asm("PauseGameAndShowMenu");
    void ShowLoadingPicture() asm("DisplayTransitionSprite");
    void RemoveHeadThings() asm("GameState_RemoveHeadThings");
    void RenumberObjects() asm("RemapEntityTypesForLevel");
    void LoadSprites() asm("LoadLevelSpriteAssets");
    u8 SlopeHeight(u32 tile, u32 x) asm("GetSlopeHeightAtSubpixel");
    s32 IsPlatformLevel() asm("IsNormalPlatformLevel");
    /* One for each type of object that a level can hold, in makers[] by its number. */
    void MakeSkullmonkey(SpawnDef *s) asm("EntityType000_003_004_PickupVariant_Init");
    void MakeYntMonkey(SpawnDef *s) asm("EntityType086_087_088_InvisibleHazard_Init");
    void MakeEatMonkey(SpawnDef *s) asm("EntityType106_107_108_EatMonkey_Init");
    void MakeHotMonkey(SpawnDef *s) asm("EntityType112_113_114_AnimatedDecor_Init");
    void MakeFastMonkey(SpawnDef *s) asm("EntityType115_116_117_ParallaxDecor_Init");
    void MakeFlyingMonkey(SpawnDef *s) asm("EntityType010_EggBeater_Init");
    void MakeStrongFlyer(SpawnDef *s) asm("EntityType026_FlyingEnemy_Init");
    void MakeRegrowingFlyer(SpawnDef *s) asm("EntityType027_FlyingEnemyVariant_Init");
    void MakeMine(SpawnDef *s) asm("EntityType076_PathEnemy_Init");
    void MakeJumpMonkey(SpawnDef *s) asm("EntityType024_118_JumpMonkey_Init");
    void MakePokeMonkey(SpawnDef *s) asm("EntityType099_PokeMonkey_Init");
    void MakeTimedMine(SpawnDef *s) asm("EntityType109_TimedCollectible_Init");
    void MakeFlyingYnt(SpawnDef *s) asm("EntityType084_PathEnemyAlt_Init");
    void MakeStrongYntFlyer(SpawnDef *s) asm("EntityType096_PathPlatformEnemy_Init");
    void MakeHoverRobot(SpawnDef *s) asm("EntityType120_HoverRobot_Init");
    void MakePlatformA(SpawnDef *s) asm("EntityType001_BossEntity_Init");
    void MakePlatformB(SpawnDef *s) asm("EntityType005_MovingPlatformA_Init");
    void MakePlatformC(SpawnDef *s) asm("EntityType006_MovingPlatformB_Init");
    void MakePushingPlatformA(SpawnDef *s) asm("EntityType012_MovingPlatformC_Init");
    void MakePushingPlatformB(SpawnDef *s) asm("EntityType017_EnemyCluster_Init");
    void MakePushingPlatformC(SpawnDef *s) asm("EntityType018_EnemyCluster_Init");
    void MakeClockPlatformA(SpawnDef *s) asm("EntityType019_ClockPlatformA_Init");
    void MakeClockPlatformB(SpawnDef *s) asm("EntityType020_ClockPlatformB_Init");
    void MakeClockPlatformC(SpawnDef *s) asm("EntityType021_ClockPlatformC_Init");
    void MakePathPlatformA(SpawnDef *s) asm("EntityType049_ClayballOnPathA_Init");
    void MakePathPlatformB(SpawnDef *s) asm("EntityType050_ClayballOnPathB_Init");
    void MakePathPlatformC(SpawnDef *s) asm("EntityType051_ClayballOnPathC_Init");
    void MakeStepPlatformA(SpawnDef *s) asm("EntityType057_WaypointClayballA_Init");
    void MakeStepPlatformB(SpawnDef *s) asm("EntityType058_WaypointClayballB_Init");
    void MakeStepPlatformC(SpawnDef *s) asm("EntityType059_WaypointClayballC_Init");
    void MakePlatformD(SpawnDef *s) asm("EntityType062_ClayballVariantA_Init");
    void MakePlatformE(SpawnDef *s) asm("EntityType063_ClayballVariantB_Init");
    void MakePlatformF(SpawnDef *s) asm("EntityType064_Particle_Init");
    void MakeHarmfulPlatformA(SpawnDef *s) asm("EntityType066_ClayballVariantC_Init");
    void MakeHarmfulPlatformB(SpawnDef *s) asm("EntityType067_ClayballVariantD_Init");
    void MakeHarmfulPlatformC(SpawnDef *s) asm("EntityType068_ClayballVariantE_Init");
    void MakeSwitchedPlatformA(SpawnDef *s) asm("EntityType090_SwitchClayballA_Init");
    void MakeSwitchedPlatformB(SpawnDef *s) asm("EntityType091_SwitchClayballB_Init");
    void MakeSwitchedPlatformC(SpawnDef *s) asm("EntityType092_SwitchClayballC_Init");
    void MakeTimedSwitch(SpawnDef *s) asm("EntityType093_BonusClayball_Init");
    void MakeGreenBullet(SpawnDef *s) asm("EntityType002_GreenBullets_Init");
    void MakeHaloPickup(SpawnDef *s) asm("EntityType022_EnemyCluster_Init");
    void MakeClayPickup(SpawnDef *s) asm("EntityType007_Clayball_Init");
    void MakeExtraLife(SpawnDef *s) asm("EntityType011_ExtraLife_Init");
    void MakeCheckpointFlag(SpawnDef *s) asm("EntityType009_CheckpointFlag_Init");
    void MakePhoenixHand(SpawnDef *s) asm("EntityType023_PhoenixHand_Init");
    void MakePhartHead(SpawnDef *s) asm("EntityType025_PhartHeadCollectible_Init");
    void MakeShrink(SpawnDef *s) asm("EntityType028_ShrinkCollectible_Init");
    void MakeGrow(SpawnDef *s) asm("EntityType029_GrowCollectible_Init");
    void MakeUniverseEnema(SpawnDef *s) asm("EntityType061_UniverseEnema_Init");
    void MakeIcon1970(SpawnDef *s) asm("EntityType069_1970Icon_Init");
    void MakeSwirlyQ(SpawnDef *s) asm("EntityType070_SwirlyQ_Init");
    void MakeSuperWillie(SpawnDef *s) asm("EntityType072_SuperWillie_Init");
    void MakeYellowBird(SpawnDef *s) asm("EntityType075_YellowBird_Init");
    void MakeHamster(SpawnDef *s) asm("EntityType081_Hamster_Init");
    void MakePresentBall(SpawnDef *s) asm("EntityType083_InteractiveDecor_Init");
    void MakeTextBox(SpawnDef *s) asm("EntityType119_TextBox_Init");
    void MakeFireBall(SpawnDef *s) asm("EntityType030_FireBall_Init");
    void MakeFireVentA(SpawnDef *s) asm("EntityType031_032_033_ScaledMovingPlatform_Init");
    void MakeFireVentB(SpawnDef *s) asm("EntityType034_035_036_TriggerPlatform_Init");
    void MakeSideBlast(SpawnDef *s) asm("EntityType037_038_DirectionalScaled_Init");
    void MakeFireWall(SpawnDef *s) asm("EntityType046_FireWall_Init");
    void MakeSmallBird(SpawnDef *s) asm("EntityType039_052_FloatingEnemy_Init");
    void MakeFlyingBird(SpawnDef *s) asm("EntityType040_FlyingBird_Init");
    void MakeHoleMonkey(SpawnDef *s) asm("EntityType041_JumpMonkey2_Init");
    void MakeSnoBlo(SpawnDef *s) asm("EntityType042_thru_060_SnoBlo_Init");
    void MakeHeadShooter(SpawnDef *s) asm("EntityType047_048_HeadShooterMonkey_Init");
    void MakeEnemySpawner(SpawnDef *s) asm("EntityType080_TimerMenu_Init");
    void MakeBubble(SpawnDef *s) asm("EntityType045_BounceClay_Init");
    void MakePasswordSign(SpawnDef *s) asm("EntityType065_Password_Init");
    void MakeMonkeyMage(SpawnDef *s) asm("EntityType071_Boss_MonkeyMage_Init");
    void MakeGlennYntis(SpawnDef *s) asm("EntityType100_Boss_GlennYntis_Init");
    void MakeShrineyGuard(SpawnDef *s) asm("EntityType101_Boss_ShrineyGuard_Init");
    void MakeJoeHeadJoe(SpawnDef *s) asm("EntityType102_Boss_JoeHeadJoe_Init");
    void MakeKlogg(SpawnDef *s) asm("EntityType103_Boss_Klogg_Init");
    void MakeDriftSource(SpawnDef *s) asm("EntityType079_EnemySpawner_Init");
    void MakePathHazard(SpawnDef *s) asm("EntityType082_PathHazard_Init");
    void MakeTeleporterIn(SpawnDef *s) asm("EntityType085_104_105_TriggerZone_Init");
    void MakeGridLine(SpawnDef *s) asm("EntityType089_097_098_110_111_GridHelper_Init");
    void MakeDecoration(SpawnDef *s) asm("EntityType094_IndexedSprite_Init");
    void MakeSoundSpot(SpawnDef *s) asm("EntityType095_SoundEmitterPanning_Init");
    void MakeCatchableBall(SpawnDef *s) asm("EntityType008_KloggCatchableBall_Init");
};
/* Fades the screen out. */
struct FadeOverlay : EntityBase { u8 p1C[8]; FadeOverlay(); };
/* A projectile sprite. */
struct Shot : Entity { Shot(s16 x, s16 y, u8 flip, s32 scale, u32 sprite); };

#endif
