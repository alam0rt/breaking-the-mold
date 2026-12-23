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
    void AddBullets(u8 n);
    void AddLives(u8 n);
    void AddOrbs(u8 n);
    void AddPhoenixHands(u8 n);
    void AddPhartHeads(u8 n);
    void AddUniverseEnemas(u8 n);
    void Add1970Icons(u8 n);
    void AddSwirlyQs(u8 n);
    void AddSuperWillies(u8 n);
    void Reset();
    void LeaveLevel();
    void LimitToLevel(u8 level);
    void MakePassword(u8 *letters, u8 *count);
    u8 ReadPassword(u8 *buttons, u8 n);
    void NoSwirlyQs();
    void Init();
    void LevelDone();
    void LoseLife();
};
extern "C" {
extern u16 g_GameFlags;                     /* debugging: what the debug menu turned on */
extern GameState *g_pGameState; extern PlayerState *g_pPlayerState asm("D_800A597C");
s16 CalculateVectorMagnitude(s16 x, s16 y);     /* shots.cc */
void InterpolateTimedPathPosition(s16 *time, Point *out, Point *path, s16 count, s16 ticks);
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
    void Start(Pad *p);
    void Tick();
    u8 CheckCodes();
    void SetPad(Pad *pad);
    void ForgetShownPaths();
    void AddPolygon(PolyGT4 *p);
    void DrawPolygons();
    void ClearPolygons();
    void Respawn();
    void StartOver(u8 next);
    void MakePathEntities();
    u8 LoadLevel(u8 stage);
    u8 StartLevel(u8 stage);
    void MakePlayer();
    void Freeze();
    void Unfreeze();
    u8 KeepTicking(EntityBase *e);
    void StartUnpause();
    void QuitLevel();
    void Unpause();
    void Clear();
    u8 ZoneTint(u8 zone, u8 *r, u8 *g, u8 *b);
    void Pause();
    void ShowLoadingPicture();
    void RemoveHeadThings();
    void RenumberObjects();
    void LoadSprites();
    u8 SlopeHeight(u32 tile, u32 x);
    s32 IsPlatformLevel();
    /* One for each type of object that a level can hold, in makers[] by its number. */
    void MakeSkullmonkey(SpawnDef *s);
    void MakeYntMonkey(SpawnDef *s);
    void MakeEatMonkey(SpawnDef *s);
    void MakeHotMonkey(SpawnDef *s);
    void MakeFastMonkey(SpawnDef *s);
    void MakeFlyingMonkey(SpawnDef *s);
    void MakeStrongFlyer(SpawnDef *s);
    void MakeRegrowingFlyer(SpawnDef *s);
    void MakeMine(SpawnDef *s);
    void MakeJumpMonkey(SpawnDef *s);
    void MakePokeMonkey(SpawnDef *s);
    void MakeTimedMine(SpawnDef *s);
    void MakeFlyingYnt(SpawnDef *s);
    void MakeStrongYntFlyer(SpawnDef *s);
    void MakeHoverRobot(SpawnDef *s);
    void MakePlatformA(SpawnDef *s);
    void MakePlatformB(SpawnDef *s);
    void MakePlatformC(SpawnDef *s);
    void MakePushingPlatformA(SpawnDef *s);
    void MakePushingPlatformB(SpawnDef *s);
    void MakePushingPlatformC(SpawnDef *s);
    void MakeClockPlatformA(SpawnDef *s);
    void MakeClockPlatformB(SpawnDef *s);
    void MakeClockPlatformC(SpawnDef *s);
    void MakePathPlatformA(SpawnDef *s);
    void MakePathPlatformB(SpawnDef *s);
    void MakePathPlatformC(SpawnDef *s);
    void MakeStepPlatformA(SpawnDef *s);
    void MakeStepPlatformB(SpawnDef *s);
    void MakeStepPlatformC(SpawnDef *s);
    void MakePlatformD(SpawnDef *s);
    void MakePlatformE(SpawnDef *s);
    void MakePlatformF(SpawnDef *s);
    void MakeHarmfulPlatformA(SpawnDef *s);
    void MakeHarmfulPlatformB(SpawnDef *s);
    void MakeHarmfulPlatformC(SpawnDef *s);
    void MakeSwitchedPlatformA(SpawnDef *s);
    void MakeSwitchedPlatformB(SpawnDef *s);
    void MakeSwitchedPlatformC(SpawnDef *s);
    void MakeTimedSwitch(SpawnDef *s);
    void MakeGreenBullet(SpawnDef *s);
    void MakeHaloPickup(SpawnDef *s);
    void MakeClayPickup(SpawnDef *s);
    void MakeExtraLife(SpawnDef *s);
    void MakeCheckpointFlag(SpawnDef *s);
    void MakePhoenixHand(SpawnDef *s);
    void MakePhartHead(SpawnDef *s);
    void MakeShrink(SpawnDef *s);
    void MakeGrow(SpawnDef *s);
    void MakeUniverseEnema(SpawnDef *s);
    void MakeIcon1970(SpawnDef *s);
    void MakeSwirlyQ(SpawnDef *s);
    void MakeSuperWillie(SpawnDef *s);
    void MakeYellowBird(SpawnDef *s);
    void MakeHamster(SpawnDef *s);
    void MakePresentBall(SpawnDef *s);
    void MakeTextBox(SpawnDef *s);
    void MakeFireBall(SpawnDef *s);
    void MakeFireVentA(SpawnDef *s);
    void MakeFireVentB(SpawnDef *s);
    void MakeSideBlast(SpawnDef *s);
    void MakeFireWall(SpawnDef *s);
    void MakeSmallBird(SpawnDef *s);
    void MakeFlyingBird(SpawnDef *s);
    void MakeHoleMonkey(SpawnDef *s);
    void MakeSnoBlo(SpawnDef *s);
    void MakeHeadShooter(SpawnDef *s);
    void MakeEnemySpawner(SpawnDef *s);
    void MakeBubble(SpawnDef *s);
    void MakePasswordSign(SpawnDef *s);
    void MakeMonkeyMage(SpawnDef *s);
    void MakeGlennYntis(SpawnDef *s);
    void MakeShrineyGuard(SpawnDef *s);
    void MakeJoeHeadJoe(SpawnDef *s);
    void MakeKlogg(SpawnDef *s);
    void MakeDriftSource(SpawnDef *s);
    void MakePathHazard(SpawnDef *s);
    void MakeTeleporterIn(SpawnDef *s);
    void MakeTileSet(SpawnDef *s);
    void MakeDecoration(SpawnDef *s);
    void MakeSoundSpot(SpawnDef *s);
    void MakeCatchableBall(SpawnDef *s);
};
#endif
