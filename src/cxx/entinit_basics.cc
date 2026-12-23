/*
 * Making the objects of a level. The level file numbers the kinds of object;
 * entity_types.cc turns those numbers into an index of the table of these
 * makers. The numbers in the function names are those indexes.
 *
 * @symbol __11SkullmonkeyP8SpawnDefPUiUcUc CreateCollectibleWithFlags
 * @symbol __8Icon1970P8SpawnDef            Init1970IconEntity
 * @symbol __11TimedPickupP8SpawnDef        InitAnimatedTimedCollectible
 * @symbol __9BonusBallP8SpawnDefUiUc       InitBonusClayballEntity
 * @symbol __10BounceClayP8SpawnDef         InitBounceableClayEntity
 * @symbol __11SoundSourceP8SpawnDef        InitCameraTrackingEntity
 * @symbol __14CheckpointFlagP8SpawnDef     InitCheckpointFlag
 * @symbol __12WaypointBallP8SpawnDefUiUc   InitClayballAtWaypoint
 * @symbol __8PathBallP8SpawnDefUiUc        InitClayballOnPath
 * @symbol __10ClayPickupP8SpawnDef         InitClayballWithRandomColor
 * @symbol __10SwitchBallP8SpawnDefUiUc     InitClayballWithSwitchBlock
 * @symbol __13ClockPlatformP8SpawnDefUiUc  InitClockPlatformWithTimer
 * @symbol __7ItemBoxP8SpawnDef             InitDecorEntityWithHUDIcon
 * @symbol __13TimedPlatformP8SpawnDefUc    InitDirectionalScaledEntity
 * @symbol __9EatMonkeyP8SpawnDef           InitEatMonkey
 * @symbol __7SpawnerP8SpawnDef             InitEnemySpawnerEntity
 * @symbol __9ExtraLifeP8SpawnDef           InitExtraLifeCollectible
 * @symbol __8FireBallP8SpawnDef            InitFireBall
 * @symbol __8FireWallP8SpawnDef            InitFireWall
 * @symbol __7FloaterP8SpawnDef             InitFloatingPlatformEntity
 * @symbol __10FlyingBirdP8SpawnDef         InitFlyingBird
 * @symbol __12BallPlatformP8SpawnDefUiUcUc InitGenericSpriteEntity
 * @symbol __10GlennYntisP8SpawnDef         InitGlennYntisBoss
 * @symbol __11GreenBulletP8SpawnDef        InitGreenBulletsCollectible
 * @symbol __8GridLineP8SpawnDefiUci        InitGridLineEntity
 * @symbol __4GrowP8SpawnDef                InitGrowCollectible
 * @symbol __7HamsterP8SpawnDef             InitHamsterCollectible
 * @symbol __11HeadShooterP8SpawnDef        InitHeadShooterMonkey
 * @symbol __10HoverRobotP8SpawnDef         InitHoverRobot
 * @symbol __14NumberedSpriteP8SpawnDef     InitIndexedSpriteEntity
 * @symbol __11ActiveDecorP8SpawnDef        InitInteractiveDecorEntity
 * @symbol __10JoeHeadJoeP8SpawnDef         InitJoeHeadJoeBoss
 * @symbol __10JumpMonkeyP8SpawnDef         InitJumpMonkey
 * @symbol __10HoleMonkeyP8SpawnDef         InitJumpMonkey2
 * @symbol __5KloggP8SpawnDef               InitKloggBoss
 * @symbol __10MonkeyMageP8SpawnDef         InitMonkeyMageBoss
 * @symbol __12PasswordSignP8SpawnDef       InitPasswordEntity
 * @symbol __9PathEnemyP8SpawnDefPUiUcUcUc  InitPathFollowingEnemy
 * @symbol __10PathHazardP8SpawnDef         InitPathFollowingHazard
 * @symbol __9PhartHeadP8SpawnDef           InitPhartHeadCollectible
 * @symbol __11PhoenixHandP8SpawnDef        InitPhoenixHandCollectible
 * @symbol __10PokeMonkeyP8SpawnDef         InitPokeMonkey
 * @symbol __14ScaledPlatformP8SpawnDefPUi  InitScaledPlatformEntity
 * @symbol __12ShrineyGuardP8SpawnDef       InitShrineyGuardBoss
 * @symbol __6ShrinkP8SpawnDef              InitShrinkCollectible
 * @symbol __6SnoBloP8SpawnDef              InitSnoBloEnemy
 * @symbol __11SuperWillieP8SpawnDef        InitSuperWillieCollectible
 * @symbol __7SwirlyQP8SpawnDef             InitSwirlyQCollectible
 * @symbol __7TextBoxP8SpawnDef             InitTextBoxEntity
 * @symbol __10MakerTimerP8SpawnDef         InitTimerBasedMenuEntity
 * @symbol __10TeleporterP8SpawnDef         InitTriggerZoneEntity
 * @symbol __13UniverseEnemaP8SpawnDef      InitUniverseEnemaCollectible
 * @symbol __10YellowBirdP8SpawnDef         InitYellowBirdCollectible
 */
#include "world.hh"
#include "Game/asset_ids.h"

/* The sprites each kind is shown with; 0 ends a list. */
extern "C" {
extern u32 skullmonkey[] asm("D_8009D9FC");
extern u32 skullmonkeyB[] asm("D_8009DA18");
extern u32 skullmonkeyFar[] asm("D_8009DA34");
extern u32 eggBeater[] asm("D_8009DA50");
extern u32 flyer[] asm("D_8009DA5C");
extern u32 flyerB[] asm("D_8009DA68");
extern u32 walker[] asm("D_8009DA78");
extern u32 walkerB[] asm("D_8009DA84");
extern u32 walkerC[] asm("D_8009DA90");
extern u32 movingPlatform[] asm("D_8009DA9C");
extern u32 triggerPlatform[] asm("D_8009DAA8");
}

/* Only the sizes matter here. The classes themselves are in the files of the
 * objects. */
struct ActiveDecor : Entity { u8 more[0x20]; ActiveDecor(SpawnDef *s); ~ActiveDecor(); };
struct BallPlatform : Entity { u8 more[0x24]; BallPlatform(SpawnDef *s, u32 sprite, u8 a, u8 b); ~BallPlatform(); };
struct BonusBall : Entity { u8 more[0x30]; BonusBall(SpawnDef *s, u32 sprite, u8 a); ~BonusBall(); };
struct BounceClay : Entity { u8 more[0x14]; BounceClay(SpawnDef *s); ~BounceClay(); };
struct CheckpointFlag : Entity { u8 more[0x24]; CheckpointFlag(SpawnDef *s); ~CheckpointFlag(); };
struct ClayPickup : Entity { u8 more[0x20]; ClayPickup(SpawnDef *s); ~ClayPickup(); };
struct ClockPlatform : Entity { u8 more[0x3C]; ClockPlatform(SpawnDef *s, u32 sprite, u8 a); ~ClockPlatform(); };
struct EatMonkey : Entity { u8 more[0x14]; EatMonkey(SpawnDef *s); ~EatMonkey(); };
struct ExtraLife : Entity { u8 more[0x20]; ExtraLife(SpawnDef *s); ~ExtraLife(); };
struct FireBall : Entity { u8 more[0x4]; FireBall(SpawnDef *s); ~FireBall(); };
struct FireWall : Entity { u8 more[0x8]; FireWall(SpawnDef *s); ~FireWall(); };
struct Floater : Entity { u8 more[0x14]; Floater(SpawnDef *s); ~Floater(); };
struct FlyingBird : Entity { u8 more[0x20]; FlyingBird(SpawnDef *s); ~FlyingBird(); };
struct GlennYntis : Entity { u8 more[0x1C]; GlennYntis(SpawnDef *s); ~GlennYntis(); };
struct GreenBullet : Entity { u8 more[0x20]; GreenBullet(SpawnDef *s); ~GreenBullet(); };
struct GridLine : Placed { u8 more[0x8]; GridLine(SpawnDef *s, s32 length, u8 vertical, s32 parallax); ~GridLine(); };
struct Grow : Entity { u8 more[0x20]; Grow(SpawnDef *s); ~Grow(); };
struct Hamster : Entity { u8 more[0x24]; Hamster(SpawnDef *s); ~Hamster(); };
struct HeadShooter : Entity { u8 more[0x14]; HeadShooter(SpawnDef *s); ~HeadShooter(); };
struct HoleMonkey : Entity { u8 more[0x1C]; HoleMonkey(SpawnDef *s); ~HoleMonkey(); };
struct HoverRobot : Entity { u8 more[0x1C]; HoverRobot(SpawnDef *s); ~HoverRobot(); };
struct Icon1970 : Entity { u8 more[0x20]; Icon1970(SpawnDef *s); ~Icon1970(); };
struct ItemBox : Entity { u8 more[0x28]; ItemBox(SpawnDef *s); ~ItemBox(); };
struct JoeHeadJoe : Entity { u8 more[0x1C]; JoeHeadJoe(SpawnDef *s); ~JoeHeadJoe(); };
struct JumpMonkey : Entity { u8 more[0x14]; JumpMonkey(SpawnDef *s); ~JumpMonkey(); };
struct Klogg : Entity { u8 more[0x18]; Klogg(SpawnDef *s); ~Klogg(); };
struct MakerTimer : EntityBase { u8 more[0x10]; MakerTimer(SpawnDef *s); ~MakerTimer(); };
struct MonkeyMage : Entity { u8 more[0x48]; MonkeyMage(SpawnDef *s); ~MonkeyMage(); };
struct NumberedSprite : Entity { u8 more[0x4]; NumberedSprite(SpawnDef *s); ~NumberedSprite(); };
struct PasswordSign : Entity { u8 more[0x20]; PasswordSign(SpawnDef *s); ~PasswordSign(); };
struct PathBall : Entity { u8 more[0x28]; PathBall(SpawnDef *s, u32 sprite, u8 a); ~PathBall(); };
struct PathEnemy : Entity { u8 more[0x30]; PathEnemy(SpawnDef *s, u32 *sprites, u8 a, u8 b, u8 c); ~PathEnemy(); };
struct PathHazard : Entity { u8 more[0x14]; PathHazard(SpawnDef *s); ~PathHazard(); };
struct PhartHead : Entity { u8 more[0x24]; PhartHead(SpawnDef *s); ~PhartHead(); };
struct PhoenixHand : Entity { u8 more[0x20]; PhoenixHand(SpawnDef *s); ~PhoenixHand(); };
struct PokeMonkey : Entity { u8 more[0x14]; PokeMonkey(SpawnDef *s); ~PokeMonkey(); };
struct ScaledPlatform : Entity { u8 more[0x10]; ScaledPlatform(SpawnDef *s, u32 *sprites); ~ScaledPlatform(); };
struct ShrineyGuard : Entity { u8 more[0x20]; ShrineyGuard(SpawnDef *s); ~ShrineyGuard(); };
struct Shrink : Entity { u8 more[0x20]; Shrink(SpawnDef *s); ~Shrink(); };
struct Skullmonkey : Entity { u8 more[0x20]; Skullmonkey(SpawnDef *s, u32 *sprites, u8 a, u8 b); ~Skullmonkey(); };
struct SnoBlo : Entity { u8 more[0x14]; SnoBlo(SpawnDef *s); ~SnoBlo(); };
struct SoundSource : EntityBase { u8 more[0xC]; SoundSource(SpawnDef *s); ~SoundSource(); };
struct Spawner : EntityBase { u8 more[0x14]; Spawner(SpawnDef *s); ~Spawner(); };
struct SuperWillie : Entity { u8 more[0x20]; SuperWillie(SpawnDef *s); ~SuperWillie(); };
struct SwirlyQ : Entity { u8 more[0x20]; SwirlyQ(SpawnDef *s); ~SwirlyQ(); };
struct SwitchBall : Entity { u8 more[0x2C]; SwitchBall(SpawnDef *s, u32 sprite, u8 a); ~SwitchBall(); };
struct Teleporter : Entity { u8 more[0x10]; Teleporter(SpawnDef *s); ~Teleporter(); };
struct TextBox : Entity { u8 more[0xC]; TextBox(SpawnDef *s); ~TextBox(); };
struct TimedPickup : Entity { u8 more[0x14]; TimedPickup(SpawnDef *s); ~TimedPickup(); };
struct TimedPlatform : Entity { u8 more[0x8]; TimedPlatform(SpawnDef *s, u8 a); ~TimedPlatform(); };
struct UniverseEnema : Entity { u8 more[0x20]; UniverseEnema(SpawnDef *s); ~UniverseEnema(); };
struct WaypointBall : Entity { u8 more[0x2C]; WaypointBall(SpawnDef *s, u32 sprite, u8 a); ~WaypointBall(); };
struct YellowBird : Entity { u8 more[0x20]; YellowBird(SpawnDef *s); ~YellowBird(); };

extern "C" {
void EntityType000_003_004_PickupVariant_Init(Lists *w, SpawnDef *s) {
    Skullmonkey *e = new Skullmonkey(s, skullmonkey, 0, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType086_087_088_InvisibleHazard_Init(Lists *w, SpawnDef *s) {
    Skullmonkey *e = new Skullmonkey(s, skullmonkeyB, 0, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType106_107_108_EatMonkey_Init(Lists *w, SpawnDef *s) {
    EatMonkey *e = new EatMonkey(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType112_113_114_AnimatedDecor_Init(Lists *w, SpawnDef *s) {
    Skullmonkey *e = new Skullmonkey(s, skullmonkey, 1, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType115_116_117_ParallaxDecor_Init(Lists *w, SpawnDef *s) {
    Skullmonkey *e = new Skullmonkey(s, skullmonkeyFar, 0, 1);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType010_EggBeater_Init(Lists *w, SpawnDef *s) {
    PathEnemy *e = new PathEnemy(s, eggBeater, 0, 0, 1);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType026_FlyingEnemy_Init(Lists *w, SpawnDef *s) {
    PathEnemy *e = new PathEnemy(s, flyer, 1, 0, 1);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType027_FlyingEnemyVariant_Init(Lists *w, SpawnDef *s) {
    PathEnemy *e = new PathEnemy(s, flyerB, 0, 1, 1);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType076_PathEnemy_Init(Lists *w, SpawnDef *s) {
    PathEnemy *e = new PathEnemy(s, walker, 1, 0, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType024_118_JumpMonkey_Init(Lists *w, SpawnDef *s) {
    JumpMonkey *e = new JumpMonkey(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType099_PokeMonkey_Init(Lists *w, SpawnDef *s) {
    PokeMonkey *e = new PokeMonkey(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType109_TimedCollectible_Init(Lists *w, SpawnDef *s) {
    TimedPickup *e = new TimedPickup(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType084_PathEnemyAlt_Init(Lists *w, SpawnDef *s) {
    PathEnemy *e = new PathEnemy(s, walkerB, 0, 0, 1);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType096_PathPlatformEnemy_Init(Lists *w, SpawnDef *s) {
    PathEnemy *e = new PathEnemy(s, walkerC, 1, 0, 1);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType120_HoverRobot_Init(Lists *w, SpawnDef *s) {
    HoverRobot *e = new HoverRobot(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType001_BossEntity_Init(Lists *w, SpawnDef *s) {
    BallPlatform *e = new BallPlatform(s, SPR_PLATFORM_BALL_A, 0, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType005_MovingPlatformA_Init(Lists *w, SpawnDef *s) {
    BallPlatform *e = new BallPlatform(s, SPR_PLATFORM_BALL_B, 0, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType006_MovingPlatformB_Init(Lists *w, SpawnDef *s) {
    BallPlatform *e = new BallPlatform(s, SPR_PLATFORM_BALL_C, 0, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType012_MovingPlatformC_Init(Lists *w, SpawnDef *s) {
    BallPlatform *e = new BallPlatform(s, SPR_PLATFORM_VARIANT_D, 1, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType017_EnemyCluster_Init(Lists *w, SpawnDef *s) {
    BallPlatform *e = new BallPlatform(s, SPR_ENEMY_CLUSTER_A, 1, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType018_EnemyCluster_Init(Lists *w, SpawnDef *s) {
    BallPlatform *e = new BallPlatform(s, SPR_ENEMY_CLUSTER_B, 1, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType019_ClockPlatformA_Init(Lists *w, SpawnDef *s) {
    ClockPlatform *e = new ClockPlatform(s, SPR_CLOCK_PLATFORM_A, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType020_ClockPlatformB_Init(Lists *w, SpawnDef *s) {
    ClockPlatform *e = new ClockPlatform(s, SPR_CLOCK_PLATFORM_B, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType021_ClockPlatformC_Init(Lists *w, SpawnDef *s) {
    ClockPlatform *e = new ClockPlatform(s, SPR_CLOCK_PLATFORM_C, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType049_ClayballOnPathA_Init(Lists *w, SpawnDef *s) {
    PathBall *e = new PathBall(s, SPR_PLATFORM_BALL_A, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType050_ClayballOnPathB_Init(Lists *w, SpawnDef *s) {
    PathBall *e = new PathBall(s, SPR_PLATFORM_BALL_B, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType051_ClayballOnPathC_Init(Lists *w, SpawnDef *s) {
    PathBall *e = new PathBall(s, SPR_PLATFORM_BALL_C, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType057_WaypointClayballA_Init(Lists *w, SpawnDef *s) {
    WaypointBall *e = new WaypointBall(s, SPR_PLATFORM_BALL_A, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType058_WaypointClayballB_Init(Lists *w, SpawnDef *s) {
    WaypointBall *e = new WaypointBall(s, SPR_PLATFORM_BALL_B, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType059_WaypointClayballC_Init(Lists *w, SpawnDef *s) {
    WaypointBall *e = new WaypointBall(s, SPR_PLATFORM_BALL_C, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType062_ClayballVariantA_Init(Lists *w, SpawnDef *s) { w->Add(new BallPlatform(s, SPR_CLAYBALL_DECOR_A, 0, 0)); }
void EntityType063_ClayballVariantB_Init(Lists *w, SpawnDef *s) { w->Add(new BallPlatform(s, SPR_CLAYBALL_DECOR_B, 0, 0)); }
void EntityType064_Particle_Init(Lists *w, SpawnDef *s) { w->Add(new BallPlatform(s, SPR_PARTICLE_DECOR, 0, 0)); }
void EntityType066_ClayballVariantC_Init(Lists *w, SpawnDef *s) { w->Add(new BallPlatform(s, SPR_CLAYBALL_PARALLAX_A, 0, 1)); }
void EntityType067_ClayballVariantD_Init(Lists *w, SpawnDef *s) { w->Add(new BallPlatform(s, SPR_CLAYBALL_PARALLAX_B, 0, 1)); }
void EntityType068_ClayballVariantE_Init(Lists *w, SpawnDef *s) { w->Add(new BallPlatform(s, SPR_CLAYBALL_PARALLAX_C, 0, 1)); }
void EntityType090_SwitchClayballA_Init(Lists *w, SpawnDef *s) {
    SwitchBall *e = new SwitchBall(s, SPR_SWITCH_CLAYBALL_A, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType091_SwitchClayballB_Init(Lists *w, SpawnDef *s) {
    SwitchBall *e = new SwitchBall(s, SPR_SWITCH_CLAYBALL_B, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType092_SwitchClayballC_Init(Lists *w, SpawnDef *s) {
    SwitchBall *e = new SwitchBall(s, SPR_SWITCH_CLAYBALL_C, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType093_BonusClayball_Init(Lists *w, SpawnDef *s) {
    BonusBall *e = new BonusBall(s, SPR_BONUS_CLAYBALL, 0);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType002_GreenBullets_Init(Lists *w, SpawnDef *s) {
    GreenBullet *e = new GreenBullet(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType022_EnemyCluster_Init(Lists *w, SpawnDef *s) {
    ItemBox *e = new ItemBox(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType007_Clayball_Init(Lists *w, SpawnDef *s) {
    ClayPickup *e = new ClayPickup(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType011_ExtraLife_Init(Lists *w, SpawnDef *s) {
    ExtraLife *e = new ExtraLife(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType009_CheckpointFlag_Init(Lists *w, SpawnDef *s) {
    CheckpointFlag *e = new CheckpointFlag(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType023_PhoenixHand_Init(Lists *w, SpawnDef *s) {
    PhoenixHand *e = new PhoenixHand(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType025_PhartHeadCollectible_Init(Lists *w, SpawnDef *s) {
    PhartHead *e = new PhartHead(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType028_ShrinkCollectible_Init(Lists *w, SpawnDef *s) {
    Shrink *e = new Shrink(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType029_GrowCollectible_Init(Lists *w, SpawnDef *s) {
    Grow *e = new Grow(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType061_UniverseEnema_Init(Lists *w, SpawnDef *s) {
    UniverseEnema *e = new UniverseEnema(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType069_1970Icon_Init(Lists *w, SpawnDef *s) {
    Icon1970 *e = new Icon1970(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType070_SwirlyQ_Init(Lists *w, SpawnDef *s) {
    SwirlyQ *e = new SwirlyQ(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType072_SuperWillie_Init(Lists *w, SpawnDef *s) {
    SuperWillie *e = new SuperWillie(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType075_YellowBird_Init(Lists *w, SpawnDef *s) {
    YellowBird *e = new YellowBird(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType081_Hamster_Init(Lists *w, SpawnDef *s) {
    Hamster *e = new Hamster(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType083_InteractiveDecor_Init(Lists *w, SpawnDef *s) {
    ActiveDecor *e = new ActiveDecor(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType119_TextBox_Init(Lists *w, SpawnDef *s) {
    TextBox *e = new TextBox(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType030_FireBall_Init(Lists *w, SpawnDef *s) { w->Add(new FireBall(s)); }
void EntityType031_032_033_ScaledMovingPlatform_Init(Lists *w, SpawnDef *s) { w->Add(new ScaledPlatform(s, movingPlatform)); }
void EntityType034_035_036_TriggerPlatform_Init(Lists *w, SpawnDef *s) { w->Add(new ScaledPlatform(s, triggerPlatform)); }
void EntityType037_038_DirectionalScaled_Init(Lists *w, SpawnDef *s) { w->Add(new TimedPlatform(s, 0)); }
void EntityType046_FireWall_Init(Lists *w, SpawnDef *s) { w->Add(new FireWall(s)); }
void EntityType039_052_FloatingEnemy_Init(Lists *w, SpawnDef *s) {
    Floater *e = new Floater(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType040_FlyingBird_Init(Lists *w, SpawnDef *s) {
    FlyingBird *e = new FlyingBird(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType041_JumpMonkey2_Init(Lists *w, SpawnDef *s) {
    HoleMonkey *e = new HoleMonkey(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType042_thru_060_SnoBlo_Init(Lists *w, SpawnDef *s) {
    SnoBlo *e = new SnoBlo(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType047_048_HeadShooterMonkey_Init(Lists *w, SpawnDef *s) {
    HeadShooter *e = new HeadShooter(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType080_TimerMenu_Init(Lists *w, SpawnDef *s) { w->AddUpdate(new MakerTimer(s)); }
void EntityType045_BounceClay_Init(Lists *w, SpawnDef *s) {
    BounceClay *e = new BounceClay(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType065_Password_Init(Lists *w, SpawnDef *s) { w->Add(new PasswordSign(s)); }
void EntityType071_Boss_MonkeyMage_Init(Lists *w, SpawnDef *s) {
    MonkeyMage *e = new MonkeyMage(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType100_Boss_GlennYntis_Init(Lists *w, SpawnDef *s) {
    GlennYntis *e = new GlennYntis(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType101_Boss_ShrineyGuard_Init(Lists *w, SpawnDef *s) {
    ShrineyGuard *e = new ShrineyGuard(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType102_Boss_JoeHeadJoe_Init(Lists *w, SpawnDef *s) {
    JoeHeadJoe *e = new JoeHeadJoe(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType103_Boss_Klogg_Init(Lists *w, SpawnDef *s) {
    Klogg *e = new Klogg(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType079_EnemySpawner_Init(Lists *w, SpawnDef *s) { w->AddUpdate(new Spawner(s)); }
void EntityType082_PathHazard_Init(Lists *w, SpawnDef *s) {
    PathHazard *e = new PathHazard(s);
    w->Add(e);
    w->AddSolid(e);
}
void EntityType085_104_105_TriggerZone_Init(Lists *w, SpawnDef *s) { w->Add(new Teleporter(s)); }
void EntityType089_097_098_110_111_GridHelper_Init(Lists *w, SpawnDef *s) {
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
    w->Add(new GridLine(s, length, vertical, parallax));
}
void EntityType094_IndexedSprite_Init(Lists *w, SpawnDef *s) {
    if (s->group < 181 || s->group > 220) s->group = 181;
    w->Add(new NumberedSprite(s));
}
void EntityType095_SoundEmitterPanning_Init(Lists *w, SpawnDef *s) { w->AddUpdate(new SoundSource(s)); }
void EntityType008_KloggCatchableBall_Init(Lists *w, SpawnDef *s) { }
}

struct Prim { Prim *next; u8 p04[0x22]; u16 depth; };   /* a polygon; its page field is used for the depth */
struct DrawLists { u8 p00[0x70]; void *layers; };
struct Screen { u8 p00[0xA084]; DrawLists *lists; };
struct Placement { u8 p00[0x3C]; s32 made; };           /* 64 bytes, in vehicle levels */
struct PauseMenu { u8 p00[0x1C]; Pad *pad; };
struct Level4 { u8 p00[0x84]; u8 level[1]; };
extern "C" {
extern u8 *textures asm("D_800A595C");
extern u32 levelSprites[] asm("D_8009DAB4");
extern u8 slopes[][16] asm("D_8009D228");
s32 GetLevelFlags(u8 *level);
void LoadSpriteHashArrayToVRAM(u8 *t, u32 *sprites);
void LoadSpriteFramesToVRAM(u8 *t, u32 sprite);
void SetPolyGT4(Prim *p);
void AddPrim(void *list, Prim *p);

void LoadLevelSpriteAssets(Level4 *w) {
    LoadSpriteHashArrayToVRAM(textures, levelSprites);
    if (GetLevelFlags(w->level) & 4) LoadSpriteFramesToVRAM(textures, SPR_LEVEL_FLAG2_EXTRA);
}
/* How high the ground is within a sloping tile. */
u8 SlopeHeight(Lists *w, u32 tile, u32 x) asm("GetSlopeHeightAtSubpixel");
u8 SlopeHeight(Lists *w, u32 tile, u32 x) { return slopes[tile & 0xFF][x & 15]; }
void SetGameStateInput(GameState *gs, Pad *pad) {
    gs->pad = pad;
    if (gs->subject) {
        u8 *level = gs->level;
        /* A class of player for each; all have the pad in the same place. */
        if (GetLevelFlags(level) & 0x400) ((Player *)gs->subject)->pInput = gs->pad;
        else if (GetLevelFlags(level) & 0x200) ((Player *)gs->subject)->pInput = gs->pad;
        else if (GetLevelFlags(level) & 0x2000) ((Player *)gs->subject)->pInput = gs->pad;
        else if (GetLevelFlags(level) & 0x100) ((Player *)gs->subject)->pInput = gs->pad;
        else if (GetLevelFlags(level) & 0x10) ((Player *)gs->subject)->pInput = gs->pad;
        else if (GetLevelFlags(level) & 4) ((Player *)gs->subject)->pInput = gs->pad;
        else ((Player *)gs->subject)->pInput = gs->pad;
    }
    if (gs->hud) ((struct PauseMenu *)gs->hud)->pad = gs->pad;
}
void ClearAlternateEntitySpawnFlags(GameState *gs) {
    Placement *p = (Placement *)gs->vehicleData;
    for (s16 i = 0; i < gs->pathCount; i++) {
        p->made = 0;
        p++;
    }
}
/* Polygons are sorted into 256 lists by depth, then drawn. */
void AddToDepthBucket(Lists *w, Prim *p) {
    s32 half = p->depth >> 1;
    u16 n = half;
    if (half >= 256) n = 255;
    if (((Prim **)w->pool)[n]) p->next = ((Prim **)w->pool)[n];
    else p->next = 0;
    ((Prim **)w->pool)[n] = p;
}
void FlushDepthBuckets(Lists *w) {
    Prim **list = (Prim **)w->pool;
    for (s16 i = 0; i < 256; i++) {
        Prim *first = *list;
        if (first) {
            Prim *p = first;
            while (p) {
                Prim *next = p->next;
                SetPolyGT4(p);
                AddPrim(((Screen *)g_pBlbHeapBase)->lists->layers, p);
                p = next;
            }
            *list = 0;
        }
        list++;
    }
}
void ClearEntityPoolArray(Lists *w) { for (s16 i = 0; i < 256; i++) ((Prim **)w->pool)[i] = 0; }
s32 IsNormalPlatformLevel(Level4 *w) {
    u8 *level = w->level;
    return !(GetLevelFlags(level) & 0x400) && !(GetLevelFlags(level) & 0x200) && !(GetLevelFlags(level) & 0x2000)
        && !(GetLevelFlags(level) & 0x100) && !(GetLevelFlags(level) & 0x10) && !(GetLevelFlags(level) & 4);
}
}
