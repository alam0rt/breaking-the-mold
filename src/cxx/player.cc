/*
 * Klaymen on foot: his states, his input, what he collides with and what he
 * carries.
 */
#include "player.hh"
#include "player_parts.hh"
#include "asset_names.hh"
#include "cues.hh"
#include "shot.hh"
#include "gpu.hh"

/* Every sprite the player can turn into. */
extern "C" u32 playerSprites[] asm("D_8009C174") = {
    SPR_KLAY_ENTER_LEVEL, SPR_KLAY_IDLE_NORMAL, SPR_KLAY_CLIMB_POLE_DOWN, SPR_KLAY_CLIMB_POLE_IDLE,
    SPR_KLAY_CLIMB_POLE_UP, SPR_KLAY_HURT_NORMAL, SPR_KLAY_BUTT_BOUNCE, SPR_KLAY_FALL,
    SPR_KLAY_JUMP_NORMAL, SPR_KLAY_LAND_FROM_FALL, SPR_KLAY_LAND_NORMAL, SPR_KLAY_PU_BIRD_THING,
    SPR_KLAY_RUN_FAST, SPR_KLAY_RUN_NORMAL, SPR_KLAY_RUN_START, SPR_KLAY_RUN_STOP,
    SPR_KLAY_SHOOT_DUCKING, SPR_KLAY_SHOOT_JUMPING, SPR_KLAY_SHOOT_RUNNING, SPR_KLAY_SHOOT_STANDING,
    SPR_KLAY_DUCK_DOWN, SPR_KLAY_DUCK_GET_UP, SPR_KLAY_DUCK_IDLE, SPR_KLAY_CLIMB_POLE_BLINK,
    SPR_KLAY_CLIMB_POLE_LAND, SPR_KLAY_PU_BIRD_THING, SPR_KLAY_TURN, SPR_KLAY_PU_FARTHEAD,
    SPR_KLAY_PU_FARTHEAD_SMOKE, SPR_KLAY_WAKE_UP, SPR_KLAY_DUCK_TURN, SPR_KLAY_CLIMB_POLE_FALL,
    SPR_KLAY_DIE_FALL, SPR_KLAY_PUSH_WALL, SPR_UNNAMED_CROUCH_SLIDE, SPR_KLAY_RUN_TRIP_GET_UP,
    SPR_KLAY_RUN_TRIP_STUNNED, SPR_KLAYMEN_IDLEBLINK_ANIM, SPR_KLAY_BUTT_BOUNCE_2,
    SPR_KLAY_BUTT_BOUNCE_3, SPR_KLAY_IDLE_LOOK_BACK, SPR_KLAY_PU_UNIVERSE_ENEMA,
    SPR_KLAY_FLIGHTY_CHUTE_CLOSE, SPR_KLAY_FLIGHTY_CHUTE_OPEN, SPR_KLAY_FLIGHTY_FLOAT,
    SPR_KLAY_FLIGHTY_TURN, SPR_KLAY_DIE_EXPLODE, SPR_KLAY_PU_SUPERWILLIE, SPR_KLAY_IDLE_TOSS_HEAD,
    SPR_KLAY_IDLE_JUGGLE_NIPPLES, SPR_KLAY_IDLE_SWITCH_HEAD_ARM, SPR_KLAY_IDLE_DROP_PANTS,
    SPR_KLAY_IDLE_FLOWER_HEAD, SPR_OBJECT_CURLY_BONUS_EXIT, SPR_KLAY_IDLE_EXPLODE_BODY, 0
};
/* What is drawn over the pole while the player climbs it. */
u32 tackOnSprites[] asm("D_8009C254") = {
    SPR_KLAY_CLIMB_POLE_BLINK_TACK_ON, SPR_KLAY_CLIMB_POLE_DOWN_TACK_ON,
    SPR_KLAY_CLIMB_POLE_IDLE_TACK_ON, SPR_KLAY_CLIMB_POLE_LAND_TACK_ON,
    SPR_KLAY_CLIMB_POLE_UP_TACK_ON, SPR_KLAY_CLIMB_POLE_FALL_TACK_ON, 0
};

/* The whole screen in white, and in black. */
static PolyF4 whiteScreen = { 0x05000000, 255, 255, 255, 0x28, 0, 0, 320, 0, 0, 256, 320, 256 };
static void *whiteShapes[] = { &whiteScreen, 0 };
StripFrame whiteFlash[] asm("D_8009C288") = { { whiteShapes, 2, 0, { 0, 0, 320, 256 } }, { 0 } };
static PolyF4 blackScreen = { 0x05000000, 0, 0, 0, 0x28, 0, 0, 320, 0, 0, 256, 320, 256 };
static void *blackShapes[] = { &blackScreen, 0 };
StripFrame blackFlash[] asm("D_8009C2C0") = { { blackShapes, 2, 0, { 0, 0, 320, 256 } }, { 0 } };

/* Where the universe enema glows, one place for each of its steps. */
extern "C" Point glowPlaces[] asm("D_8009C2E0") = {
    { 29, -28 }, { 36, -4 }, { 20, -4 }, { 44, -21 }, { 41, -2 }, { 26, -36 }, { 23, -27 },
    { 25, -18 }, { 29, -11 }, { 36, -9 }, { 44, -9 }, { 52, -11 }, { 58, -16 }, { 63, -22 },
    { 63, -31 }, { 60, -39 }, { 54, -44 }, { 48, -47 }, { 41, -47 }, { 33, -45 }, { 27, -41 },
    { 24, -34 }, { 23, -27 }, { 25, -18 }, { 29, -11 }, { 36, -9 }, { 44, -9 }, { 52, -11 },
    { 58, -16 }, { 63, -22 }, { 68, -31 }, { 73, -43 }, { 77, -62 }, { 79, -85 }, { 66, -127 },
    { 32, -158 }, { -22, -128 }, { 31, -130 }, { -11, -155 }
};
/* The colours the trail goes through. */
struct TrailTint { s16 r, g, b; };
TrailTint trailTints[] asm("D_8009C37C") = {
    { 375, 34, 168 }, { 2560, 91, 77 }, { 1536, 57, 74 }, { 3709, -57, 71 }, { 3868, -125, 63 },
    { 512, 284, 29 }, { 887, 91, 8 }
};
extern "C" u32 allIdleSprites[] asm("D_8009C3A8") = {
    SPR_KLAY_IDLE_TOSS_HEAD, SPR_KLAY_IDLE_JUGGLE_NIPPLES, SPR_KLAY_IDLE_LOOK_BACK,
    SPR_KLAY_IDLE_SWITCH_HEAD_ARM, SPR_KLAY_IDLE_DROP_PANTS, SPR_KLAY_IDLE_FLOWER_HEAD,
    SPR_KLAY_IDLE_EXPLODE_BODY
};
extern "C" u32 yellowBirdSprites[] asm("D_8009C3C4") = {
    SPR_OBJECT_FLIGHTY_BIRD_FLY, SPR_OBJECT_FLIGHTY_BIRD_TURN, SPR_OBJECT_FLIGHTY_BIRD_LET_GO, 0
};

/* The explosion when the player dies: six pictures made of see-through shapes. */
static PolyF3 blast1[] = {
    { 0x04000000, 255, 255, 85, 0x20, 138, 90, 143, 96, 139, 103 },
    { 0x04000000, 255, 255, 85, 0x20, 135, 95, 143, 88, 149, 93 },
    { 0x04000000, 255, 255, 85, 0x20, 140, 98, 145, 93, 149, 102 },
};
static PolyF4 blast2[] = {
    { 0x05000000, 255, 255, 85, 0x2A, 115, 58, 136, 75, 123, 72, 142, 88 },
    { 0x05000000, 255, 255, 85, 0x2A, 136, 75, 155, 46, 142, 88, 154, 57 },
    { 0x05000000, 255, 255, 85, 0x2A, 155, 46, 161, 72, 154, 57, 154, 77 },
    { 0x05000000, 255, 255, 85, 0x2A, 161, 72, 191, 72, 154, 77, 179, 76 },
    { 0x05000000, 255, 255, 85, 0x2A, 179, 76, 191, 72, 172, 85, 183, 82 },
    { 0x05000000, 255, 255, 85, 0x2A, 172, 85, 183, 82, 178, 87, 190, 87 },
    { 0x05000000, 255, 255, 85, 0x2A, 178, 87, 190, 87, 162, 96, 173, 96 },
    { 0x05000000, 255, 255, 85, 0x2A, 162, 96, 173, 96, 158, 100, 167, 100 },
    { 0x05000000, 255, 255, 85, 0x2A, 158, 100, 167, 100, 173, 122, 189, 133 },
    { 0x05000000, 255, 255, 85, 0x2A, 142, 105, 173, 122, 143, 115, 189, 133 },
    { 0x05000000, 255, 255, 85, 0x2A, 112, 123, 142, 105, 101, 136, 143, 115 },
    { 0x05000000, 255, 255, 85, 0x2A, 113, 98, 128, 99, 101, 136, 112, 123 },
    { 0x05000000, 255, 255, 85, 0x2A, 94, 93, 108, 93, 113, 98, 128, 99 },
    { 0x05000000, 255, 255, 85, 0x2A, 115, 87, 123, 89, 94, 93, 108, 93 },
    { 0x05000000, 255, 255, 85, 0x2A, 115, 58, 123, 72, 115, 87, 123, 89 },
};
static PolyF3 blast3Triangles[] = {
    { 0x04000000, 255, 255, 85, 0x22, 121, 97, 138, 87, 137, 99 },
    { 0x04000000, 255, 255, 85, 0x22, 138, 80, 152, 94, 138, 87 },
    { 0x04000000, 255, 255, 85, 0x22, 145, 87, 161, 92, 152, 94 },
    { 0x04000000, 255, 255, 85, 0x22, 152, 94, 162, 102, 149, 104 },
    { 0x04000000, 255, 255, 85, 0x22, 137, 99, 149, 104, 135, 112 },
};
static PolyF4 blast3Quads[] = {
    { 0x05000000, 255, 255, 85, 0x2A, 138, 87, 152, 94, 137, 99, 149, 104 },
};
static PolyF3 blast4[] = {
    { 0x04000000, 255, 255, 85, 0x22, 113, 75, 140, 80, 126, 86 },
    { 0x04000000, 255, 255, 85, 0x22, 140, 80, 160, 62, 157, 84 },
    { 0x04000000, 255, 255, 85, 0x22, 157, 84, 186, 90, 159, 102 },
    { 0x04000000, 255, 255, 85, 0x22, 159, 102, 173, 116, 151, 109 },
    { 0x04000000, 255, 255, 85, 0x22, 128, 101, 151, 109, 128, 131 },
    { 0x04000000, 255, 255, 85, 0x22, 126, 86, 128, 101, 109, 101 },
    { 0x04000000, 255, 255, 85, 0x22, 126, 86, 140, 80, 128, 101 },
    { 0x04000000, 255, 255, 85, 0x22, 128, 101, 140, 80, 157, 84 },
    { 0x04000000, 255, 255, 85, 0x22, 128, 101, 157, 84, 159, 102 },
    { 0x04000000, 255, 255, 85, 0x22, 128, 101, 159, 102, 151, 109 },
};
static PolyF4 blast5[] = {
    { 0x05000000, 255, 255, 85, 0x2A, 63, 60, 121, 53, 82, 65, 126, 65 },
    { 0x05000000, 255, 255, 85, 0x2A, 121, 53, 161, 35, 126, 65, 157, 45 },
    { 0x05000000, 255, 255, 85, 0x2A, 161, 35, 182, 64, 157, 45, 168, 72 },
    { 0x05000000, 255, 255, 85, 0x2A, 182, 64, 224, 82, 168, 72, 214, 84 },
    { 0x05000000, 255, 255, 85, 0x2A, 214, 84, 224, 82, 173, 111, 196, 106 },
    { 0x05000000, 255, 255, 85, 0x2A, 173, 111, 195, 106, 174, 148, 180, 153 },
    { 0x05000000, 255, 255, 85, 0x2A, 128, 128, 174, 148, 131, 142, 180, 153 },
    { 0x05000000, 255, 255, 85, 0x2A, 103, 138, 128, 128, 82, 148, 131, 142 },
    { 0x05000000, 255, 255, 85, 0x2A, 99, 112, 112, 99, 82, 148, 103, 138 },
    { 0x05000000, 255, 255, 85, 0x2A, 63, 60, 82, 65, 99, 112, 112, 99 },
};
static PolyF4 blast6[] = {
    { 0x05000000, 255, 255, 85, 0x2A, 45, 55, 117, 32, 56, 58, 127, 37 },
    { 0x05000000, 255, 255, 85, 0x2A, 117, 32, 183, 1, 127, 37, 178, 9 },
    { 0x05000000, 255, 255, 85, 0x2A, 178, 9, 183, 1, 205, 63, 217, 55 },
    { 0x05000000, 255, 255, 85, 0x2A, 205, 63, 217, 55, 265, 93, 278, 94 },
    { 0x05000000, 255, 255, 85, 0x2A, 198, 131, 265, 93, 210, 128, 278, 94 },
    { 0x05000000, 255, 255, 85, 0x2A, 198, 131, 210, 128, 203, 189, 208, 195 },
    { 0x05000000, 255, 255, 85, 0x2A, 148, 185, 203, 189, 148, 189, 208, 195 },
    { 0x05000000, 255, 255, 85, 0x2A, 84, 180, 148, 185, 77, 198, 148, 189 },
    { 0x05000000, 255, 255, 85, 0x2A, 66, 133, 84, 180, 66, 145, 77, 198 },
    { 0x05000000, 255, 255, 85, 0x2A, 32, 134, 66, 133, 24, 142, 66, 145 },
    { 0x05000000, 255, 255, 85, 0x2A, 51, 71, 64, 71, 24, 142, 32, 134 },
    { 0x05000000, 255, 255, 85, 0x2A, 45, 55, 56, 58, 51, 71, 64, 71 },
};
static void *blast1Shapes[] = {
    &blast1[0], &blast1[1], &blast1[2], 0
};
static void *blast2Shapes[] = {
    &blast2[0], &blast2[1], &blast2[2], &blast2[3], &blast2[4], &blast2[5], &blast2[6], &blast2[7],
    &blast2[8], &blast2[9], &blast2[10], &blast2[11], &blast2[12], &blast2[13], &blast2[14], 0
};
static void *blast3Shapes[] = {
    &blast3Triangles[0], &blast3Triangles[1], &blast3Triangles[2], &blast3Triangles[3],
    &blast3Triangles[4], &blast3Quads[0], 0
};
static void *blast4Shapes[] = {
    &blast4[0], &blast4[1], &blast4[2], &blast4[3], &blast4[4], &blast4[5], &blast4[6], &blast4[7],
    &blast4[8], &blast4[9], 0
};
static void *blast5Shapes[] = {
    &blast5[0], &blast5[1], &blast5[2], &blast5[3], &blast5[4], &blast5[5], &blast5[6], &blast5[7],
    &blast5[8], &blast5[9], 0
};
static void *blast6Shapes[] = {
    &blast6[0], &blast6[1], &blast6[2], &blast6[3], &blast6[4], &blast6[5], &blast6[6], &blast6[7],
    &blast6[8], &blast6[9], &blast6[10], &blast6[11], 0
};
StripFrame blastFlash[] asm("D_8009C9C4") = {
    { blast1Shapes, 1, 0, { -142, -95, 320, 200 } },
    { blast2Shapes, 1, 0, { -142, -95, 320, 200 } },
    { blast3Shapes, 1, 0, { -142, -95, 320, 200 } },
    { blast4Shapes, 1, 0, { -142, -95, 320, 200 } },
    { blast5Shapes, 1, 0, { -142, -95, 320, 200 } },
    { blast6Shapes, 1, 0, { -142, -95, 320, 200 } },
    { 0 }
};

extern "C" {
 extern u32 playerSprites[] asm("D_8009C174"); 
void SetGameMode(u8 m); 
}
/* Names for the callbacks the constructor installs. */
struct NewPlayer : Entity {
    void Draw() asm("ApplyEntityPositionUpdate");
    void Tick() asm("PlayerTickCallback");
    void Idle() asm("PlayerStateInit_Idle");
    void Hide() asm("PlayerState_HideAndClearBounce");
    void Fall() asm("PlayerStateInit_Fall");
};
extern "C" {
 extern u32 allIdleSprites[] asm("D_8009C3A8"); 
extern "C" u16 g_GameFlags;
}

#define P(f) ((TickFn)&Player::f)
#define EV(f) ((EventFn)&Player::f)
#define STAND(p) ((TickFn)((p)->plat ? &Player::RidePlatform : &Player::WallMove))
#define WALK(p) ((TickFn)((p)->plat ? &Player::WalkOnPlatform : &Player::GroundMove))
#define KNEEL(p) ((TickFn)((p)->plat ? &Player::FollowPlatform : &Player::StickToGround))
extern "C" {
void SetGameMode(u8 mode);
}

extern "C" void StopCDStreaming();
extern "C" {
extern u16 g_GameFlags;
}

struct PhartBody : Entity { PhartBody(s16 x, s16 y, u8 flip, s32 scale); };
struct WillieBlast : Entity { u8 p100[8]; WillieBlast(s16 x, s16 y, u8 flip); };

struct EnemaRing : Entity { s16 life; u8 p102[0xE]; EnemaRing(Point pos, s32 scale, u8 high); };

#define FLASH(image) { \
    Point pos; \
    pos.x = 0; \
    pos.y = 0; \
    g_pGameState->AddSprite(new LayerSprite(image, pos, 9000, 1)); \
}

/* A piece in the player's own colour. */
/* Throws off a piece of the body. */
#define SHED(debris) \
    piece = new debris; \
    piece->ctx->SetColour(savedR, savedG, savedB); \
    g_pGameState->Add(piece)
extern "C" {
void FntPrint(char *fmt, ...);
}
/* Something that can be stood on. */
struct Lift : Entity { u8 p100[0x14]; s32 speed; };
extern "C" {
 extern u32 yellowBirdSprites[] asm("D_8009C3C4"); 
}

Player::Player(Pad *p, s16 px, s16 py, u8 hidden) : Entity(playerSprites, 0x3E8, px, py) {
    allocSize = 0x3E8;
    pInput = p;
    soundHandle = -1;
    SetRender((TickFn)&NewPlayer::Draw);
    SetTick((TickFn)&NewPlayer::Tick);
    SetXform(&Entity::ScaleX);
    SetYform(&Entity::ScaleY);
    if (g_pPlayerState->small) scaleX = 0x8000; else scaleX = g_pGameState->worldScale;
    x = Unscale(x, scaleX);
    scaleY = scaleX;
    s16 ny = Unscale(y, scaleY);
    y = ny;
    s32 b1 = scaleX, b0 = scaleX;
    baseScaleX = b0; baseScaleY = b1;
    if (scaleX == 0xC000 && ((ny & 3) == 1 || (ny & 3) == 2)) y = ny + 1;
    FindIdleSprites();
    gameMode = 0xFF; keepTint = 0; afterimages = 0; tiny = 0; fireHeads = 0; dying = 0; levelExit = 0;
    invuln = 0; timer13C = 0; shotQueued = 0; isShooting = 0;
    leadX = 0; leadY = 0; carryX = 0; velY = 0; velX = 0; cushion = 0;
    push = 0; driftY = 0; plat = 0; shotY = 0; stepX = 0; stepY = 0;
    savedR = g_pGameState->tint[0]; savedG = g_pGameState->tint[1]; savedB = g_pGameState->tint[2];
    tintHold = 0; poleFront = 0; mustDie = 0; bounces = 0; phartHeadTimer = 0; headBody = 0; runTicks = 0;
    if (g_pGameState->resumed) {
        gameMode = g_pGameState->resumeMode;
        SetGameMode(gameMode);
        GameState *gs = g_pGameState;
        savedR = gs->resumeTint[0]; savedG = gs->resumeTint[1]; savedB = gs->resumeTint[2];
        SetState((TickFn)&NewPlayer::Idle);
    } else if (hidden) SetState((TickFn)&NewPlayer::Hide);
    else SetState((TickFn)&NewPlayer::Fall);
    halo = 0;
    if (g_pPlayerState->powerups & HAS_HALO) {
        halo = new Halo(this);
        g_pGameState->AddTicking(halo);
        g_pGameState->AddDrawing(halo->star);
    }
    bird = 0; drifting = 0; attached = 0;
}

static inline s32 NumSprites() { return 7; }

/* Which of the idle animations this level has. */
void Player::FindIdleSprites() {
    lastIdle = 0xFF;
    idleCount = 0;
    u32 *id = allIdleSprites;
    for (s16 i = 0; i < NumSprites(); id++, i++) {
        SpriteRef s(*id);
        if (s.Size().x && s.Size().y) {
            idleSprites[idleCount] = *id;
            idleCount++;
        }
    }
}

Player::~Player() { StopSPUVoice(soundHandle); }

u8 Player::CanMove(u8 left) {
    s32 d = 2;
    if (left) d = -2;
    u8 t0, t1, t2, t3;
    t0 = TileAt(x + d, y - 0xF);
    t1 = TileAt(x + d, y - 0x10);
    t2 = TileAt(x + d, y - 0x20);
    t3 = TileAt(x + d, y - 0x30);
    IsLethal(&t0);
    IsLethal(&t1);
    IsLethal(&t2);
    IsLethal(&t3);
    return t0 != 0x65 && t1 != 0x65 && t2 != 0x65 && t3 != 0x65;
}

s32 Player::Headroom40() {
    u8 t = TileAt(x, y - 0x40);
    IsLethal(&t);
    return t != 0x65;
}
s32 Player::Headroom41() {
    u8 t = TileAt(x, y - 0x41);
    IsLethal(&t);
    return t == 0x7D;
}
s32 Player::OnPoleTile() {
    u8 t = TileAt(x, y + 1);
    IsLethal(&t);
    return t == 0x7D;
}
static inline s32 Divide(s32 v, s32 scale) { return (v << 16) / scale; }

static inline s16 TileStart(s16 v) { return v & ~0xF; }
/* At 3/4 size a tile edge does not divide exactly: go up to the next pixel. */
static inline s16 Snap(s32 v, s32 scale) {
    if (scale == 0xC000 && (u32)((v & 3) - 1) < 2) v++;
    return v;
}
s16 Player::SnapY(s16 v) { return Snap(Divide(TileStart(TransformY(v)), scaleY), scaleX); }
s16 Player::SnapDownX(s16 v) { return Unscale(TransformX(v) & ~0xF, scaleX); }

static inline s32 Quotient(s16 v, s32 scale) { return (v << 16) / scale; }
s16 Player::SnapUpX(s16 v) {
    s16 to = TileStart(TransformX(v)) + 0x10;
    s32 scale = scaleX;
    return Snap(Quotient(to, scale), scale);
}
s16 Player::SnapDownY(s16 v) { return Unscale(TransformY(v) | 0xF, scaleY); }

s16 Player::GroundY(u8 tile, s16 px, s16 py) {
    s16 wy = TransformY(py);
    s16 gy = (wy | 0xF) - g_pGameState->SlopeHeight(tile, TransformX(px));
    gy = Unscale(gy, scaleY);
    if (scaleX == 0xC000 && ((gy & 3) == 1 || (gy & 3) == 2)) gy++;
    return gy;
}
u8 Player::NearGround(u8 tile, s16 px, s16 py, s16 at) {
    s16 wy = TransformY(py);
    s16 gy = (wy | 0xF) - g_pGameState->SlopeHeight(tile, TransformX(px));
    gy = Unscale(gy, scaleY);
    return (u16)(at - gy) < 10;
}

s32 Player::IsLethal(u8 *t) { return Lethal(this, t); }
void Player::HitTile(u8 tile) {
    if (tile == 0xDE && g_pGameState->level.Splashes()) {
        Point pos;
        pos.x = x;
        pos.y = y;
        g_pGameState->Add(new Particle(SPR_FX_SPLASH, pos, flipX, scaleX, 0x3E9, 0));
    }
    if (g_pPlayerState->powerups & HAS_HALO) {
        switch (tile) {
        case 0xB5: SetState((TickFn)&Player::BlownDownRight); break;
        case 0xB6: SetState((TickFn)&Player::BlownDown); break;
        case 0xB7: SetState((TickFn)&Player::BlownDownLeft); break;
        case 0xC9: SetState((TickFn)&Player::KnockedRight); break;
        case 0xCB: SetState((TickFn)&Player::KnockedLeft); break;
        case 0xDD: SetState((TickFn)&Player::BlownUpRight); break;
        case 0xDE: SetState((TickFn)&Player::KnockedUp); break;
        case 0xDF: SetState((TickFn)&Player::BlownUpLeft); break;
        }
    } else if (phartHeadTimer) {
        SetState((TickFn)&Player::BackToBody);
    } else {
        SetState((TickFn)&Player::Die);
    }
}

void Player::DropPoleFront() {
    g_pGameState->lookBehind = 0;
    if (poleFront) {
        g_pGameState->Remove(poleFront);
        poleFront = 0;
    }
}
void Player::LetGoOfPlatform() {
    if (plat) {
        s16 speed = velY;
        if (scaleX == 0x8000) speed = speed >> 1;
        plat->Send(EV_RIDER_OFF, speed, this);
        plat = 0;
    }
}

static inline void SetStage(u8 v) { g_pGameState->nextLevel = v; }
static inline bool IsRunning(Player *const player) {
    return (TickFn)&Player::Run == player->state || (TickFn)&Player::RunFast == player->state;
}
static inline bool IsDying(Player *const player) { return player->state == (TickFn)&Player::StartDying; }
void Player::CheckTiles() {
    if (IsDying(this)) return;
    u32 zone;
    s32 value;
    if (!g_pGameState->FindZone(WorldX(), WorldY(), &zone, &value)) return;
    switch (zone) {
    case 0:
        SetStage(value);
        break;
    case 42:
        if (IsRunning(this)) SetState((TickFn)&Player::CrouchSlide);
        break;
    case 61: push = -1; break;
    case 62: push = 1; break;
    case 63:
        push = -2;
        if (drifting) driftY = -1;
        break;
    case 64:
        push = 2;
        if (drifting) driftY = -1;
        break;
    case 65: driftY = -4; break;
    case 81:
        g_pGameState->SetLeadX(1);
        leadX = 1;
        break;
    case 101:
        g_pGameState->SetLeadX(0);
        leadX = 0;
        break;
    case 121:
        g_pGameState->SetLeadX(2);
        leadX = 2;
        break;
    case 82:
        g_pGameState->SetLeadY(1);
        leadY = 1;
        break;
    case 102:
        g_pGameState->SetLeadY(0);
        leadY = 0;
        break;
    case 122:
        g_pGameState->SetLeadY(2);
        leadY = 2;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7: {
        u8 mode = zone - 2;
        if (mode == gameMode) break;
        SetGameMode(mode);
        gameMode = mode;
        if (soundHandle >= 0 && state == (TickFn)&Player::RunFast && spriteId == SPR_KLAY_RUN_FAST) {
            s32 voice = PlaySoundEffect(FX_KLAY_RUN_FAST, 0xA0, 0);
            StopSPUVoice(soundHandle);
            soundHandle = voice;
        }
        break;
    }
    default:
        if (zone - 50 < 10) {
            u8 secret = zone - 50;
            if (!g_pPlayerState->secretSeen[secret]) {
                g_pPlayerState->secretSeen[secret] = 1;
                Play(FX_PICKUP_SECRET_AREA);
            }
        } else if (!keepTint) {
            g_pGameState->ZoneTint(zone, &savedR, &savedG, &savedB);
        }
        break;
    }
}

void Player::Shoot() {
    Point pos;
    pos.x = x + 0x14;
    if (flipX) pos.x = x - 0x14;
    pos.y = y + shotY;
    if (fireHeads) g_pGameState->Add(new Shot(pos.x, pos.y, flipX, scaleX, SPR_KLAY_EXPLODE_HEAD));
    else g_pGameState->Add(new Shot(pos.x, pos.y, flipX, scaleX, SPR_PROJECTILE_NORMAL_BALL));
    g_pPlayerState->bullets--;
}

static inline void MuzzleFlash(Player *const player) {
    Point pos;
    pos.x = player->x + 0x14;
    if (player->flipX) pos.x = player->x - 0x14;
    pos.y = player->y + player->shotY;
    g_pGameState->Add(new Particle(SPR_FX_SHOOT_NORMAL, pos, player->flipX, player->scaleX, 0x3D4, 0));
}

void Player::ShowMuzzleFlash() {
    MuzzleFlash(this);
}
/* Loses the Halo, then the Phart Head body, then the life. */
static inline void HitBy(Player *const player, Entity *from) {
    if (g_pPlayerState->powerups & HAS_HALO) {
        if (from->x > player->x) player->SetState((TickFn)&Player::KnockedLeft);
        else player->SetState((TickFn)&Player::KnockedRight);
    } else if (player->phartHeadTimer) player->SetState((TickFn)&Player::BackToBody);
    else player->SetState((TickFn)&Player::Die);
}
s32 Player::HurtBy(Entity *enemy) {
    if (invuln) return 0;
    HitBy(this, enemy);
    return 1;
}
void Player::PushedBy(Entity *enemy, s32 speed) {
    Rect theirs, ours;
    enemy->GetScreenBox(&theirs);
    GetScreenBox(&ours);
    if (scaleX == 0x8000) speed *= 2;
    s32 reach = (speed >> 16) - 13;
    if (theirs.t - reach < ours.b && x >= theirs.l && x <= theirs.r) HurtBy(enemy);
}
void Player::Setup(TickFn t, EventFn e, TickFn i, TickFn r, u32 image) {
    SetTick(t);
    SetEvent(e);
    SetInput(i);
    SetRender(r);
    SetSprite(image, 1);
}

void Player::ShowAttached(u32 sprite) {
    Point pos; pos.x = x; pos.y = y + attachedYOff;
    attached = new Particle(sprite, pos, flipX, scaleX, 0x3E9, 0);
    ((Particle *)attached)->owner = this;
    attached->ctx->SetColour(rgb[0], rgb[1], rgb[2]);
    if (phartHeadTimer) attached->ctx->ghost = 1; else attached->ctx->ghost = 0;
    g_pGameState->Add(attached);
}

void Player::ShowDust(u8 sound) {
    if (sound) Play(FX_KLAY_LAND);
    if (g_pGameState->level.Dust()) {
        Point pos; pos.x = x; pos.y = y;
        Particle *q = new Particle(SPR_FX_CLOUD_PUFF, pos, flipX, scaleX, 0x3D4, 0);
        q->ctx->SetBlend(1);
        g_pGameState->Add(q);
    }
}

void Player::RandomTint() {
    savedR = rand();
    savedG = rand();
    savedB = rand();
    keepTint = 1;
}

void Player::Tick() {
    if ((g_GameFlags & 1) && spriteId != SPR_KLAY_DIE_FALL) SetState((TickFn)&Player::DebugCamera);
    if (input) (this->*(input))();
    Update();
    if (tiny) {
        bx0 = -5;
        by0 = -10;
        bx1 = 10;
        by1 = 10;
    }
    push = 0;
    driftY = 0;
    if (!g_pGameState->worldFrozen) {
        CheckTiles();
        if (invuln) invuln--;
        if (phartHeadTimer && --phartHeadTimer == 0) {
            Play(FX_KLAY_BOINK);
            ctx->seeThrough = 0;
            ctx->ghost = 0;
            paletteChanged = 1;
            SetTint(savedR, savedG, savedB);
            if (headBody) {
                headBody->ctx->visible = 0;
                g_pGameState->Remove(headBody);
                headBody = 0;
            }
        }
        if (mustDie) {
            mustDie = 0;
            SetState((TickFn)&Player::StartDying);
        }
        if (!halo) {
            if (g_pPlayerState->powerups & HAS_HALO) {
                halo = new Halo(this);
                Play(FX_PICKUP_SHIELD);
                halo->star->size = 32;
                g_pGameState->AddTicking(halo);
                g_pGameState->AddDrawing(halo->star);
            }
        } else if (!(g_pPlayerState->powerups & HAS_HALO)) {
            halo->done = 1;
            halo = 0;
        }
        if (!bird) {
            if (g_pPlayerState->powerups & HAS_BIRD) {
                bird = new PlayerBird(this);
                g_pGameState->AddTicking(bird);
                g_pGameState->AddDrawing(bird->ctx);
            }
        } else if (!(g_pPlayerState->powerups & HAS_BIRD)) {
            g_pGameState->RemoveTicking(bird);
            g_pGameState->RemoveDrawing(bird->ctx);
            delete bird;
            bird = 0;
        }
    }
    /* Grow or shrink towards the size the level asks for. */
    if (!dying) {
        if (tiny) {
            if (baseScaleX > 0x4000) SetBaseScale(baseScaleX - 0x1000);
        } else if (g_pPlayerState->small) {
            if (baseScaleX > 0x8000) SetBaseScale(baseScaleX - 0x1000);
        } else if (g_pGameState->worldScale == 0x10000) {
            if (baseScaleX < 0x10000) SetBaseScale(baseScaleX + 0x1000);
        }
    }
    /* Flash while invulnerable; stay green without a body. */
    if (tintHold) tintHold--;
    else if (invuln) {
        s16 r, g, b;
        s16 pulse = ((g_pGameState->frame & 3) << 5) - 0x30;
        if (phartHeadTimer) {
            ctx->ghost = 1;
            r = pulse + 0x20;
            g = pulse + 0x60;
            b = pulse + 0x30;
        } else {
            ctx->ghost = 0;
            r = savedR + pulse;
            g = savedG + pulse;
            b = savedB + pulse;
        }
        if (r > 0xFF) r = 0xFF; else if (r < 0) r = 0;
        if (g > 0xFF) g = 0xFF; else if (g < 0) g = 0;
        if (b > 0xFF) b = 0xFF; else if (b < 0) b = 0;
        SetTint(r, g, b);
    } else if (phartHeadTimer) {
        ctx->ghost = 1;
        SetTint(0x20, 0x60, 0x30);
    } else {
        ctx->ghost = 0;
        SetTint(savedR, savedG, savedB);
    }
    if (afterimages && !(g_pGameState->frame & 7)) {
        Afterimage *copy = new Afterimage(this);
        g_pGameState->AddTicking(copy);
        g_pGameState->AddDrawing(copy->ctx);
    }
}

void Player::IdleTick() {
    if (--fidgetLong == 0) {
        fidgetLong = (rand() & 0x100) + 0x200;
        SetState((TickFn)&Player::RandomIdle);
    } else if (--fidgetShort == 0) {
        fidgetShort = (rand() & 0x7F) + 0x30;
        SetState((TickFn)&Player::IdleLookAround);
    }
    Tick();
}
void Player::CountTick() {
    runTicks++;
    Tick();
}
void Player::CooldownTick() {
    if (timer13C) timer13C--;
    Tick();
}
void Player::SpinTick() {
    if (baseScaleX) SetBaseScale(baseScaleX - 0xC00);
    rotation += 0x20;
    if ((u16)rotation >= 0x1000) rotation -= 0x1000;
    Tick();
}
void Player::DebugTick() {
    if (!(g_GameFlags & 1)) {
        if (spriteId == SPR_KLAY_DIE_FALL) {
            ctx->visible = 1;
            SetState(P(StartDying));
        } else {
            dying = 0;
            ctx->visible = 1;
            SetState(P(Jump));
        }
        g_pGameState->canPause = 1;
    }
    HandleInput();
    Update();
    if (invuln) invuln--;
}
void Player::WaitTick() {
    if (wakeTimer && --wakeTimer == 0) ProcessQueue();
    Tick();
}
void Player::AttachedTick() {
    Tick();
    if (attached) {
        attached->x = x;
        attached->y = y + attachedYOff;
        attached->ctx->SetColour(rgb[0], rgb[1], rgb[2]);
        if (phartHeadTimer) attached->ctx->ghost = 1;
        else attached->ctx->ghost = 0;
    }
}
s32 Player::OnZoneTrigger(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHRINK:
        Shrink();
        break;
    case EV_UNSHRINK:
        Unshrink();
        break;
    case EV_DISAPPEAR:
        if (!dying && !levelExit) SetState(P(LeaveLevel));
        break;
    case EV_APPEAR:
        x = from->x;
        y = from->Y() + 0x20;
        SetState(P(EnterLevel));
        break;
    case EV_CAN_LEAVE:
        result = !dying && !levelExit;
        break;
    }
    return result;
}
/* The events that zones send. */
static inline s32 OnZone(Player *const player, u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHRINK: player->Shrink(); break;
    case EV_UNSHRINK: player->Unshrink(); break;
    case EV_DISAPPEAR:
        if (!player->dying && !player->levelExit) player->SetState((TickFn)&Player::LeaveLevel);
        break;
    case EV_APPEAR:
        player->x = from->x;
        player->y = from->Y() + 0x20;
        player->SetState((TickFn)&Player::EnterLevel);
        break;
    case EV_CAN_LEAVE:
        result = !player->dying && !player->levelExit;
        break;
    }
    return result;
}

/* The clip has ended; go on once it has played often enough. */
s32 Player::OnStunned(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(this, ev, arg, from);
    if (ev == EV_ANIM_END && (!loops || --loops == 0)) ProcessQueue();
    return result;
}

s32 Player::OnClipEnd(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(this, ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
static inline u8 TakeHit(Player *const player, Entity *from) {
    if (player->invuln) return 0;
    HitBy(player, from);
    return 1;
}

s32 Player::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(this, ev, arg, from);
    switch (ev) {
    case EV_CARRIER_GONE:
        velY += arg;
        SetState((TickFn)&Player::Fall);
        break;
    case EV_HURT:
        if (arg != 2) result = TakeHit(this, from);
        break;
    case EV_PUSHED:
        PushedBy(from, arg);
        break;
    }
    return result;
}
static inline void BounceAgain(Player *const player) {
    if (player->state == (TickFn)&Player::ButtBounce || player->state == (TickFn)&Player::BounceJump) player->bounces++;
    else player->bounces = 0;
    player->SetState((TickFn)&Player::ButtBounce);
}

s32 Player::OnAirEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(this, ev, arg, from);
    switch (ev) {
    case EV_HURT: {
        Rect theirs, mine;
        u8 harmful = arg == 1;
        u8 always = arg == 2;
        from->GetScreenBox(&theirs);
        GetScreenBox(&mine);
        if (always || (!harmful && theirs.b - mine.b >= 2)) {
            if (velY > 0) g_pGameState->shake = 0x14;
            if (!always || velY > 0) {
                from->Send(EV_STOMPED, 0, this);
                BounceAgain(this);
            }
        } else {
            result = TakeHit(this, from);
        }
        break;
    }
    case EV_PUSHED:
        PushedBy(from, arg);
        break;
    case EV_CHECKPOINT:
        if (velY > 0) {
            BounceAgain(this);
            if (phartHeadTimer) {
                headPos.x = Unscale(from->WorldX(), scaleX);
                headPos.y = Unscale(from->WorldY(), scaleY);
                headR = savedR; headG = savedG; headB = savedB;
                headMode = gameMode;
                headLeadX = leadX;
                headLeadY = leadY;
                headSmall = g_pPlayerState->small;
            }
            g_pGameState->resumeSmall = g_pPlayerState->small;
            g_pGameState->resumeMode = gameMode;
            g_pGameState->SetResumeTint(savedR, savedG, savedB);
            result = 1;
        }
        break;
    }
    return result;
}

s32 Player::OnPoleEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(this, ev, arg, from);
    if (ev == EV_HURT && arg != 2 && !invuln) {
        g_pGameState->lookBehind = 0;
        if (poleFront) {
            g_pGameState->Remove(poleFront);
            poleFront = 0;
        }
        result = TakeHit(this, from);
    }
    return result;
}
s32 Player::OnEventClip(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
s32 Player::OnFrame(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    switch (ev) {
    case EV_GONE:
        if (from == attached) attached = 0;
        return result;
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case CUE_NIPPLES:
            attachedYOff = 0;
            Attach(this, SPR_KLAY_IDLE_NIPPLES);
            return result;
        case CUE_HEAD_BOUNCE:
            attachedYOff = 0;
            Attach(this, SPR_KLAY_IDLE_HEAD_BOUNCE);
            return result;
        case CUE_ARM_WAVE:
            attachedYOff = 0;
            if (PlainScaleY(this) != 0x10000) {
                attachedYOff = 2;
                if (scaleX == 0xC000) {
                    s32 step = ((u16)y + 2) & 3;
                    if (step == 1 || step == 2) attachedYOff = 3;
                }
            }
            Attach(this, SPR_KLAY_IDLE_ARM_WAVE);
            return result;
        case CUE_HEAD_EXPLODES:
            attachedYOff = 0;
            Attach(this, SPR_KLAY_IDLE_EXPLODE_HEAD);
            attached->ctx->SetBlend(1);
            return result;
        case CUE_HEAD_SMOKES:
            attachedYOff = 0;
            Attach(this, SPR_KLAY_IDLE_EXPLODE_SMOKE);
            attached->ctx->SetBlend(1);
            return result;
        }
        break;
    }
    return result;
}
s32 Player::OnAirEventClip(u16 ev, s32 arg, Entity *from) {
    s32 result = OnAirEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
s32 Player::OnBounce(u16 ev, s32 arg, Entity *from) {
    s32 result = OnAirEventClip(ev, arg, from);
    if (ev == EV_ANIM_CUE && arg == CUE_TAKE_OFF) {
        landingTimer = 5;
        cushion = -0x1200;
        bounceLock = 0;
        jumpHold = 0;
        altSpeed = 0;
        velY -= 0x60000;
        if (velY < -0x90000) velY = -0x90000;
        SetRender(P(AirMove));
        LetGoOfPlatform();
    }
    return result;
}

s32 Player::OnShoot(u16 ev, s32 arg, Entity *from) {
    s32 r = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    if (ev == EV_ANIM_CUE) switch ((u32)arg) {
        case CUE_SHOOT:
            Shoot();
            break;
        case CUE_MUZZLE_FLASH:
            MuzzleFlash(this);
            break;
        case CUE_NEXT_SHOT:
            if (shotQueued) {
            SetFrameByCue(CUE_SHOOT);
            shotQueued = 0;
        } else isShooting = 0;
            break;
    }
    return r;
}
s32 Player::OnShootJumping(u16 ev, s32 arg, Entity *from) {
    s32 result = OnBounce(ev, arg, from);
    switch (ev) {
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case CUE_SHOOT:
            Shoot();
            break;
        case CUE_MUZZLE_FLASH: {
            Point pos;
            pos.x = x + 0x14;
            if (flipX) pos.x = x - 0x14;
            pos.y = y + shotY;
            g_pGameState->Add(new Particle(SPR_FX_SHOOT_NORMAL, pos, flipX, scaleX, 0x3D4, 0));
            break;
        }
        case CUE_NEXT_SHOT:
            if (shotQueued) {
                SetFrameByCue(CUE_SHOOT);
                shotQueued = 0;
            } else {
                isShooting = 0;
                SetInput((TickFn)&Player::AirInput);
            }
            break;
        }
        break;
    }
    return result;
}

/* Klaymen dies: he bursts into pieces on cue. */
s32 Player::OnDead(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    Debris *piece;
    switch (ev) {
    case EV_ANIM_END:
        if (--deathLoops == 0) g_pGameState->levelOver = 1;
        break;
    case EV_ANIM_CUE:
        if (arg == FX_KLAY_DIE_EXPLODE) {
            g_pGameState->shake = 29;
            for (s16 i = 0; i < 2; i++) {
                SHED(Debris(SPR_KLAY_EXPLODE_PIECE_01, x, y - 0x32, scaleX));
                SHED(Debris(SPR_KLAY_EXPLODE_PIECE_02, x, y - 0x32, scaleX));
                SHED(Debris(SPR_KLAY_EXPLODE_PIECE_03, x, y - 0x32, scaleX));
            }
            SHED(Debris(SPR_KLAY_EXPLODE_HEAD, x, y - 0x32, scaleX, 0x8000, -0xD0000, 0x400));
        } else if (arg == CUE_EXPLODE) {
            SHED(Debris(SPR_KLAY_EXPLODE_PIECE_01, x, y - 0x32, scaleX));
            SHED(Debris(SPR_KLAY_EXPLODE_PIECE_02, x, y - 0x32, scaleX));
            SHED(Debris(SPR_KLAY_EXPLODE_PIECE_03, x, y - 0x32, scaleX));
            Point pos;
            pos.x = 0;
            pos.y = 0;
            g_pGameState->AddSprite(new LayerSprite(whiteFlash, pos, 9000, 1));
            pos.x = WorldX();
            pos.y = TransformY(y - 0x32);
            LayerSprite *flash = new LayerSprite(blastFlash, pos, 0x3D6, 0);
            flash->ctx->blend = 3;
            g_pGameState->AddSprite(flash);
        }
        break;
    case EV_CAN_LEAVE:
        result = !dying && !levelExit;
        break;
    }
    return result;
}

s32 Player::OnPhoenix(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(this, ev, arg, from);
    switch (ev) {
    case EV_CARRIER_GONE:
        LeavePlatform(this);
        velY += arg;
        SetRender((TickFn)&Player::WallMove);
        QueueState((TickFn)&Player::Fall);
        break;
    case EV_ANIM_CUE:
        if (arg == CUE_SHOOT) {
            Point pos;
            pos.x = x + 0x2A;
            if (flipX) pos.x = x - 0x2A;
            pos.y = y - 0x47;
            g_pGameState->Add(new Phoenix(pos.x, pos.y, flipX, scaleX));
            g_pPlayerState->phoenixHands--;
            SetInput((TickFn)&Player::IdleInput);
            SetEvent((EventFn)&Player::OnEventClip);
        }
        break;
    }
    return result;
}

/* The head comes off: the body stays behind and the head can walk for 0x4B0 frames. */
s32 Player::OnHead(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(this, ev, arg, from);
    switch (ev) {
    case EV_ANIM_CUE:
        if (arg == CUE_HEAD_BACK) {
            if (headBody) {
                headBody->ctx->visible = 0;
                g_pGameState->Remove(headBody);
                g_pGameState->KeepTicking(headBody);
                headBody = 0;
            }
            headPos.x = x;
            headPos.y = y;
            headR = savedR; headG = savedG; headB = savedB;
            headMode = gameMode;
            headLeadX = leadX;
            headLeadY = leadY;
            headSmall = g_pPlayerState->small;
            Point pos;
            if (!flipX) x = x + 0x3E; else x = x - 0x3E;
            y -= 0x11;
            g_pPlayerState->phartHeads--;
            SetSprite(SPR_KLAY_PU_FARTHEAD_SMOKE, 1);
            LeavePlatform(this);
            ctx->ghost = 1;
            SetTint(0x20, 0x60, 0x30);
            phartHeadTimer = 0x4B0;
            headBody = new PhartBody(headPos.x, headPos.y, flipX, scaleX);
            g_pGameState->Add(headBody);
        }
        break;
    case EV_ANIM_END:
        ProcessQueue();
        break;
    }
    return result;
}

s32 Player::OnWillie(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(this, ev, arg, from);
    switch (ev) {
    case EV_ANIM_CUE:
        if (arg == CUE_LET_GO) {
            Point pos;
            pos.x = WorldX();
            pos.y = TransformY(y - 0x46);
            g_pGameState->Add(new WillieBlast(pos.x, pos.y, flipX));
            g_pPlayerState->superWillies--;
        }
        break;
    case EV_ANIM_END:
        ProcessQueue();
        break;
    }
    return result;
}

s32 Player::OnWillieRecover(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(this, ev, arg, from);
    if (ev == EV_GONE) ProcessQueue();
    return result;
}

/* The frames of the animation carry cues: each sets off part of the effect. */
s32 Player::OnEnema(u16 ev, s32 arg, Entity *from) {
    s32 result = OnClipEnd(ev, arg, from);
    if (ev == EV_ANIM_CUE) {
        switch ((u32)arg) {
        case CUE_ENEMA_BLACK:
            SetTint(0, 0, 0);
            tintHold = 2;
            break;
        case CUE_ENEMA_GREY:
            SetTint(0xC0, 0xC0, 0xC0);
            tintHold = 2;
            break;
        case CUE_ENEMA_FADE:
            g_pGameState->AddTicking(new EnemaFade);
            break;
        case CUE_ENEMA_RING: {
            ShowGlow();
            Point pos;
            EnemaRing *ring;
            if (!blastStep) {
                pos.x = 0x2A;
                if (flipX) pos.x = -0x2A;
                pos.x += x;
                pos.y = y - 0x1C;
                ring = new EnemaRing(pos, scaleX, 0);
                ring->ctx->SetBlend(1);
                ring->life = 50;
                ring->SetLoops(1);
            } else {
                pos.x = 0x10;
                if (flipX) pos.x = -0x10;
                pos.x += x;
                pos.y = y - 0x97;
                ring = new EnemaRing(pos, scaleX, 1);
                ring->ctx->SetBlend(1);
                ring->life = 202;
                ring->SetLoops(1);
            }
            g_pGameState->Add(ring);
            blastStep++;
            break;
        }
        case CUE_ENEMA_TRAIL_FRONT:
        case CUE_ENEMA_TRAIL_1:
        case CUE_ENEMA_TRAIL_2:
        case CUE_ENEMA_TRAIL_3:
        case CUE_ENEMA_TRAIL_BLACK:
        case CUE_ENEMA_TRAIL_4:
        case CUE_ENEMA_TRAIL_5:
            if (arg == CUE_ENEMA_TRAIL_BLACK) {
                SetTint(0, 0, 0);
                tintHold = 2;
            } else if (arg == CUE_ENEMA_TRAIL_FRONT) g_pGameState->ChangeDepth(ctx, 1000);
            if (SCREEN->HasRoom()) {
                s16 side = 0x10;
                if (flipX) side = -0x10;
                g_pGameState->AddTicking(new EnemaTrail(TransformX(x + side), TransformY(y - 0x97),
                    trailTints[trailStep].r, trailTints[trailStep].g, trailTints[trailStep].b));
            }
            trailStep++;
            break;
        case CUE_ENEMA_SHOCK:
            if (SCREEN->HasRoom()) {
                Point pos;
                pos.x = 0x10;
                if (flipX) pos.x = -0x10;
                pos.x += x;
                pos.y = y - 0x97;
                g_pGameState->Add(new EnemaShock(pos, scaleX));
            }
            break;
        case CUE_ENEMA_BOLT_UP:
        case CUE_ENEMA_BOLT_DOWN:
            if (SCREEN->HasRoom()) {
                Point pos;
                pos.x = 0x10;
                if (flipX) pos.x = -0x10;
                pos.x += x;
                pos.y = y - 0x97;
                Particle *puff = new Particle(SPR_FX_UNIVERSE_ENEMA_BOLT, pos, flipX, scaleX, 2000, 0);
                puff->ctx->SetBlend(1);
                puff->SetBaseScale(0x20000);
                if (arg == CUE_ENEMA_BOLT_DOWN) puff->rotation = flipX ? 0xE00 : 0x200;
                g_pGameState->Add(puff);
            }
            FLASH(blackFlash);
            break;
        case CUE_EXPLODE:
        case CUE_ENEMA_FLASH:
            FLASH(whiteFlash);
            break;
        case CUE_ENEMA_WHITE:
            FLASH(blackFlash);
            SetTint(0xFF, 0xFF, 0xFF);
            tintHold = 2;
            g_pGameState->ChangeDepth(ctx, 9002);
            break;
        case CUE_ENEMA_FLASH_FRONT:
            FLASH(whiteFlash);
            g_pGameState->ChangeDepth(ctx, 1000);
            break;
        case CUE_ENEMA_FLASH_2:
            FLASH(blackFlash);
            break;
        case CUE_ENEMA_BURST: {
            Point pos;
            pos.x = x;
            pos.y = y;
            Particle *puff = new Particle(SPR_FX_UNIVERSE_ENEMA_BURST, pos, flipX, scaleX, 2000, 0);
            puff->ctx->SetBlend(1);
            g_pGameState->Add(puff);
            break;
        }
        case CUE_ENEMA_WIPE:
            if (SCREEN->HasRoom()) {
                Point pos;
                pos.x = x;
                pos.y = y;
                Particle *puff = new Particle(SPR_FX_UNIVERSE_ENEMA_WIPE, pos, flipX, scaleX, 2000, 0);
                puff->ctx->SetBlend(1);
                g_pGameState->Add(puff);
            }
        case CUE_LET_GO:
        case CUE_ENEMA_GLOW:
            ShowGlow();
            break;
        }
    }
    return result;
}
void Player::ShowGlow() {
    Point pos;
    pos.x = glowPlaces[glowStep].x;
    if (flipX) pos.x = -pos.x;
    pos.x += x;
    pos.y = y + glowPlaces[glowStep].y;
    Particle *glow = new Particle(SPR_FX_UNIVERSE_ENEMA_GLOW, pos, flipX, scaleX, 0x3D4, 0);
    glow->ctx->SetBlend(1);
    g_pGameState->Add(glow);
    glowStep++;
}
s32 Player::OnPoleEventClip(u16 ev, s32 arg, Entity *from) {
    s32 result = OnPoleEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
s32 Player::OnPoleFall(u16 ev, s32 arg, Entity *from) {
    s32 result = OnAirEvent(ev, arg, from);
    switch (ev) {
    case EV_ANIM_CUE:
        if (arg == CUE_OFF_POLE) DropPoleFront();
        break;
    case EV_ANIM_END:
        SetEvent(EV(OnAirEvent));
        SetSprite(SPR_KLAY_FALL, 1);
        SetLoopByCue(CUE_LOOP_START);
        SetFrameByCue(CUE_LOOP_START);
        break;
    }
    return result;
}
s32 Player::OnRunStart(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEventClip(ev, arg, from);
    if (ev == EV_ANIM_CUE && arg == CUE_TURNED) {
        u16 ahead = PADLright;
        if (flipX) ahead = PADLleft;
        if (pInput->held & ahead) SetState(P(RunOutOfTurn));
    }
    return result;
}
s32 Player::OnChuteClose(u16 ev, s32 arg, Entity *from) {
    s32 result = OnAirEventClip(ev, arg, from);
    if (ev == EV_ANIM_CUE && arg == CUE_LET_GO) bird->Come(1);
    return result;
}

/* L1, L2, R1 and R2 each use a powerup; a sound says there is none left. */
u8 Player::UsePowerup() {
    u8 none = 0;
    if (pInput->pressed & PADL1) {
        if (g_pPlayerState->phoenixHands) {
            SetState(P(PhoenixHand));
            return 1;
        }
        none = 1;
    } else if (pInput->pressed & PADL2) {
        if (!plat && g_pPlayerState->phartHeads) {
            SetState(P(PhartHead));
            return 1;
        }
        none = 1;
    } else if (pInput->pressed & PADR1) {
        if (g_pPlayerState->universeEnemas) {
            SetState(P(UniverseEnema));
            return 1;
        }
        none = 1;
    } else if (pInput->pressed & PADR2) {
        if (g_pPlayerState->superWillies) {
            SetState(P(SuperWillie));
            return 1;
        }
        none = 1;
    }
    if (none) Play(FX_BUTTON_BUZZER);
    return 0;
}
void Player::NoPowerup() {
    u8 none = 0;
    if (pInput->pressed & PADL1) none = 1;
    else if (pInput->pressed & PADL2) none = 1;
    else if (pInput->pressed & PADR1) none = 1;
    else if (pInput->pressed & PADR2) none = 1;
    if (none) Play(FX_BUTTON_BUZZER);
}

void Player::IdleInput() {
    if (g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootStanding);
    } else if (pInput->pressed & jumpButton) {
        if (HasHeadroom(this)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootJumping);
            else SetState((TickFn)&Player::Jump);
        }
    } else if (!UsePowerup()) {
        if (pInput->held & PADLright) {
            if (CanMove(0)) {
                if (isShooting) {
                    flipX = 0;
                    SetState((TickFn)&Player::ContinueShootRunning);
                } else if (flipX == 0) SetState((TickFn)&Player::RunStart);
                else {
                    flipX = 0;
                    SetState((TickFn)&Player::Turn);
                }
            } else if (!isShooting && state != (TickFn)&Player::PushWall) {
                flipX = 0;
                SetState((TickFn)&Player::PushWall);
            }
        } else if (pInput->held & PADLleft) {
            if (CanMove(1)) {
                if (isShooting) {
                    flipX = 1;
                    SetState((TickFn)&Player::ContinueShootRunning);
                } else if (flipX == 1) SetState((TickFn)&Player::RunStart);
                else {
                    flipX = 1;
                    SetState((TickFn)&Player::Turn);
                }
            } else if (!isShooting && state != (TickFn)&Player::PushWall) {
                flipX = 1;
                SetState((TickFn)&Player::PushWall);
            }
        } else if (pInput->held & PADLdown) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootDucking);
            else SetState((TickFn)&Player::DuckDown);
        }
    }
}
void Player::RunStartInput() {
    s32 forward = 0x2000;
    if (flipX) forward = 0x8000;
    if (g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootRunning);
    } else if (pInput->pressed & jumpButton) {
        if (HasHeadroom(this)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootJumping);
            else SetState((TickFn)&Player::Jump);
        }
    } else if (!UsePowerup() && !(forward & pInput->held)) {
        if (isShooting) SetState((TickFn)&Player::ContinueShootStandingFromRun);
        else if (state == (TickFn)&Player::RunStart) SetState((TickFn)&Player::Idle);
        else if (state != (TickFn)&Player::Turn && (u16)runTicks < 12) SetState((TickFn)&Player::Idle);
        else if (state != (TickFn)&Player::Turn) SetState((TickFn)&Player::RunStop);
    }
}

void Player::RunInput() {
    s32 forward = 0x2000;
    if (flipX) forward = 0x8000;
    if (g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootRunning);
    } else if (pInput->pressed & jumpButton) {
        if (HasHeadroom(this)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootJumping);
            else SetState((TickFn)&Player::Jump);
        }
    } else if (!UsePowerup()) {
        s32 held = pInput->held;
        if (!(forward & held)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootStandingFromRun);
            if ((u16)runTicks < 12) SetState((TickFn)&Player::Idle);
            else SetState((TickFn)&Player::RunStop);
        } else if (runButton & held) SetState((TickFn)&Player::RunFast);
    }
}

void Player::RunFastInput() {
    u16 fwd = 0x2000;
    if (flipX) fwd = 0x8000;
    if (g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootRunning);
    } else if (pInput->pressed & jumpButton) {
        if (HasHeadroom(this)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootJumping);
            else SetState((TickFn)&Player::Jump);
        }
    } else if (!UsePowerup()) {
        if (!(pInput->held & fwd)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootStandingFromRun);
            else SetState((TickFn)&Player::RunStop);
        } else if (!(pInput->held & runButton)) SetState((TickFn)&Player::Run);
    }
}

void Player::PushInput() {
    u16 fwd = 0x2000, back = 0x8000;
    if (flipX) {
        fwd = 0x8000;
        back = 0x2000;
    }
    if (g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootRunning);
    } else if (pInput->pressed & jumpButton) {
        if (HasHeadroom(this)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootJumping);
            else SetState((TickFn)&Player::Jump);
        }
    } else if (!UsePowerup()) {
        if (pInput->held & back) {
            if (CanMove(!flipX)) {
                flipX = !flipX;
                if (isShooting) SetState((TickFn)&Player::ContinueShootRunning);
                else SetState((TickFn)&Player::Turn);
            }
        } else if (!(pInput->held & fwd)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootStandingFromRun);
            else SetState((TickFn)&Player::PushWallRelease);
        }
    }
}

void Player::AirInput() {
    if (PressedShoulder(this)) Play(FX_BUTTON_BUZZER);
    if (!drifting && g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootJumping);
    } else if (pInput->pressed & jumpButton) timer13C = 10;
    if (pInput->held & jumpButton) {
        if (bird && velY > 0 && !drifting) SetState((TickFn)&Player::ChuteOpen);
    } else if (drifting) SetState((TickFn)&Player::ChuteClose);
    if (jumpHold) {
        jumpHold--;
        velX = altSpeed;
    } else if (pInput->held & PADLright) {
        velX = maxVel;
        if (drifting && flipX) {
            flipX = 0;
            SetState((TickFn)&Player::ChuteTurn);
        } else flipX = 0;
    } else if (pInput->held & PADLleft) {
        velX = -maxVel;
        if (drifting && !flipX) {
            flipX = 1;
            SetState((TickFn)&Player::ChuteTurn);
        } else flipX = 1;
    }
    if (bounceLock) {
        bounceLock--;
        landingTimer--;
        cushion = -0x1200;
    } else if (landingTimer) {
        landingTimer--;
        if (pInput->held & jumpButton) cushion = -0x1200;
        else if (velY < -0x48000) velY = -0x48000;
    }
}

void Player::JumpInput() {
    if (PressedShoulder(this)) Play(FX_BUTTON_BUZZER);
    if (g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootJumping);
    } else if (pInput->pressed & jumpButton) timer13C = 10;
    if (pInput->held & jumpButton) {
        if (bird && velY > 0 && !drifting) SetState((TickFn)&Player::ChuteOpen);
    } else if (drifting) SetState((TickFn)&Player::ChuteClose);
    if (jumpHold) {
        jumpHold--;
        velX = altSpeed;
    } else if (pInput->held & PADLright) {
        flipX = 0;
        velX = maxVel;
    } else if (pInput->held & PADLleft) {
        flipX = 1;
        velX = -maxVel;
    }
    if (bounceLock) {
        bounceLock--;
        landingTimer--;
        cushion = -0x1200;
    } else if (landingTimer) {
        landingTimer--;
        if (pInput->held & jumpButton) cushion = -0x1200;
    } else if (jumpBuf) {
        jumpBuf--;
        if (pInput->pressed & jumpButton) {
            if (bounces == 2) landingTimer = jumpBuf + 5;
            else landingTimer = jumpBuf;
            cushion = -0x1200;
            jumpBuf = 0;
        }
    }
}

void Player::DuckInput() {
    if (g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootDucking);
    } else if (pInput->pressed & jumpButton) {
        if (HasHeadroom(this)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootJumping);
            else SetState((TickFn)&Player::Jump);
        }
    } else if (pInput->pressed & PADLleft) {
        if (!flipX) {
            flipX = 1;
            SetState((TickFn)&Player::DuckTurn);
        }
    } else if (pInput->pressed & PADLright) {
        if (flipX) {
            flipX = 0;
            SetState((TickFn)&Player::DuckTurn);
        }
    } else if (!UsePowerup()) {
        if (!(pInput->held & PADLdown)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootStandingFromDuck);
            else SetState((TickFn)&Player::DuckGetUp);
        }
    }
}

void Player::PoleInput() {
    if (PressedShoulder(this)) Play(FX_BUTTON_BUZZER);
    if (pInput->pressed & jumpButton) {
        if (HasHeadroom(this)) {
            if (pInput->held & PADLleft) SetFlipX(1);
            else if (pInput->held & PADLright) SetFlipX(0);
            SetState((TickFn)&Player::JumpOffPole);
        }
    } else if ((pInput->held & PADLup) && IsPole(this, -0x41)) SetState((TickFn)&Player::PoleUp);
    else if ((pInput->held & PADLdown) && IsPole(this, 1)) SetState((TickFn)&Player::PoleDown);
    else if (pInput->pressed & PADLleft) g_pGameState->lookBehind = !flipX;
    else if (pInput->pressed & PADLright) g_pGameState->lookBehind = flipX;
}
static inline u8 Wall(u8 tile) { return tile == 0x65; }
void Player::PoleMoveInput() {
    u8 moved = 0;
    u16 keys = pInput->pressed;
    if (keys & 4) moved = 1;
    else if (keys & 1) moved = 1;
    else if (keys & 8) moved = 1;
    else if (keys & 2) moved = 1;
    if (moved) Play(FX_BUTTON_BUZZER);
    if (pInput->pressed & jumpButton) {
        u8 tile = TileFrom(this, -0x40);
        if (!Wall(tile)) {
            if (pInput->held & PADLleft) SetFlipX(1);
            else if (pInput->held & PADLright) SetFlipX(0);
            SetState((TickFn)&Player::JumpOffPole);
        }
    } else if (!(pInput->held & (PADLup | PADLdown))) {
        SetState((TickFn)&Player::PoleStop);
    } else if (pInput->pressed & PADLleft) {
        g_pGameState->lookBehind = !flipX;
    } else if (pInput->pressed & PADLright) {
        g_pGameState->lookBehind = flipX;
    }
}

char debugId[] = "%s";
#ifdef TARGET_PC
#define debugIdCell debugId
#else
extern char debugIdCell[];                  /* debugId, by its full address */
#endif
void Player::DebugInput() {
    s32 step = 4;
    if (pInput->held & runButton) step = 0x10;
    else if (pInput->held & jumpButton) step = 1;
    if (pInput->held & PADLleft) x -= Unscale(step, PlainScaleX(this));
    else if (pInput->held & PADLright) x += Unscale(step, PlainScaleX(this));
    if (pInput->held & PADLup) y -= Unscale(step, PlainScaleY(this));
    else if (pInput->held & PADLdown) y += Unscale(step, PlainScaleY(this));
    g_pGameState->PlaceCamera(0, 0);
    FntPrint(debugIdCell, g_pGameState->level.Id());
    FntPrint("%d:(%d,%d)\n", StageIndex(g_pGameState), WorldX() >> 4, WorldY() >> 4);
}

void Entity::MoveByStep() {
    s32 fx = (x << 16) + xf;
    s32 fy = (y << 16) + yf;
    if (flipX) fx -= stepX; else fx += stepX;
    if (flipY) fy -= stepY; else fy += stepY;
    x = fx >> 16;
    y = fy >> 16;
    xf = fx;
    yf = fy;
}
void Player::WallMove() {
    u8 t0, t1, t2, t3, t4;
    s16 step = 1;
    x += push;
    if (push < 0) step = -1;
    t0 = TileAt(x + step, y - 0xF);
    t1 = TileAt(x + step, y - 0x10);
    t2 = TileAt(x + step, y - 0x20);
    t3 = TileAt(x + step, y - 0x30);
    if (Lethal(this, &t0)) { HitTile(t0); return; }
    if (Lethal(this, &t1)) { HitTile(t1); return; }
    if (Lethal(this, &t2)) { HitTile(t2); return; }
    if (Lethal(this, &t3)) { HitTile(t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (push < 0) x = SnapUpX(x + step);
        else x = SnapLeft(this, x + step) - 1;
        xf = 0;
        if (TileAt(x, y) == 0x53) { SetState((TickFn)&Player::Elevator); return; }
    } else carryX = push << 16;
    t4 = TileAt(x, y - 7);
    if (t4 == 0x53) { SetState((TickFn)&Player::Elevator); return; }
    if (IsSolid(t4)) { y = GroundY(t4, x, y - 7); return; }
    t4 = TileAt(x, y + 2);
    if (Lethal(this, &t4)) { HitTile(t4); return; }
    if (IsSolid(t4)) { y = GroundY(t4, x, y + 2); return; }
    if (t4 == 0) {
        t4 = TileAt(x, y + 0x10);
        if (IsSolid(t4)) { y = GroundY(t4, x, y + 0x10); return; }
        s16 d = 0xC;
        if (flipX) d = -0xC;
        t4 = TileAt(x + d, y + 2);
        if (t4 == 0) SetState((TickFn)&Player::Fall);
    }
}

void Player::StickToGround() {
    u8 tile = TileAt(x, y - 7);
    if (IsSolid(tile)) {
        y = GroundY(tile, x, y - 7);
    } else {
        tile = TileAt(x, y + 2);
        if (IsSolid(tile)) y = GroundY(tile, x, y + 2);
    }
}

void Player::RidePlatform() {
    u8 t0, t1, t2, t3, t4;
    s16 dx, dy;
    if (scaleX != 0xC000) {
        dx = Unscale(plat->TransformX(plat->x), scaleX) + offX - x;
        dy = Unscale(plat->TransformY(plat->y), scaleY) + offY - y;
    } else {
        s16 ax = plat->WorldX();
        s16 px = Unscale(ax + TransformX(offX), scaleX);
        if ((px & 3) == 1 || (px & 3) == 2) px++;
        s16 ay = plat->WorldY();
        s16 py = Unscale(ay + TransformY(offY), scaleY);
        if ((py & 3) == 1 || (py & 3) == 2) py++;
        dx = px - x;
        dy = py - y;
    }
    velY = dy << 16;
    carryX = dx << 16;
    x += dx;
    t0 = TileAt(x, y);
    if (Lethal(this, &t0)) { HitTile(t0); return; }
    t1 = TileAt(x, y - 0x10);
    if (Lethal(this, &t1)) { HitTile(t1); return; }
    if (by1 < 0x18) {
        t2 = 0;
        t3 = 0;
    } else {
        t2 = TileAt(x, y - 0x20);
        if (Lethal(this, &t2)) { HitTile(t2); return; }
        t3 = TileAt(x, y - 0x30);
        if (Lethal(this, &t3)) { HitTile(t3); return; }
    }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (dx > 0) {
            x = SnapLeft(this, x) - 1;
            xf = 0;
            offX = x - (plat->TransformX(plat->x) << 16) / scaleX;
        } else if (dx < 0) {
            x = SnapUpX(x);
            xf = 0;
            offX = x - (plat->TransformX(plat->x) << 16) / scaleX;
        }
    }
    y += dy;
    if (dy < 0) {
        if (by1 < 0x18) t4 = TileAt(x, y + 0x18);
        else t4 = TileAt(x, y - 0x40);
        if (Lethal(this, &t4)) {
            y += 0xE;
            HitTile(t4);
            return;
        }
    }
    Rect rc;
    plat->GetScreenBox(&rc);
    rc.l = (rc.l << 16) / scaleX;
    rc.r = (rc.r << 16) / scaleX;
    rc.t = (rc.t << 16) / scaleY;
    rc.b = (rc.b << 16) / scaleY;
    if (x < rc.l || x > rc.r) {
        s16 d = 0xC;
        if (flipX) d = -0xC;
        if (x + d < rc.l || x + d > rc.r) SetState((TickFn)&Player::Fall);
    }
}
void Player::FollowPlatform() {
    s16 dx, dy;
    if (scaleX != 0xC000) {
        dx = Unscale(plat->WorldX(), scaleX) + offX - x;
        dy = Unscale(plat->WorldY(), scaleY) + offY - y;
    } else {
        s16 ax = plat->WorldX();
        s16 px = Unscale(ax + TransformX(offX), scaleX);
        if ((px & 3) == 1 || (px & 3) == 2) px++;
        s16 ay = plat->WorldY();
        s16 py = Unscale(ay + TransformY(offY), scaleY);
        if ((py & 3) == 1 || (py & 3) == 2) py++;
        dx = px - x;
        dy = py - y;
    }
    velY = dy << 16;
    carryX = dx << 16;
    x += dx;
    y += dy;
}

void Player::WalkOnPlatform() {
    u8 t0, t1, t2, t3, t4;
    s16 dx, dy, step;
    s16 oldX = x;
    s32 fx = (x << 16) + xf;
    s32 fy = (y << 16) + yf;
    if (flipX) fx -= stepX; else fx += stepX;
    if (flipY) fy -= stepY; else fy += stepY;
    x = fx >> 16;
    xf = fx;
    y = fy >> 16;
    yf = fy;
    if (scaleX != 0xC000) {
        dx = Unscale(plat->TransformX(plat->x), scaleX) + offX - x;
        dy = Unscale(plat->TransformY(plat->y), scaleY) + offY - y;
    } else {
        s16 ax = plat->WorldX();
        s16 px = Unscale(ax + TransformX(offX), scaleX);
        if ((px & 3) == 1 || (px & 3) == 2) px++;
        s16 ay = plat->WorldY();
        s16 py = Unscale(ay + TransformY(offY), scaleY);
        if ((py & 3) == 1 || (py & 3) == 2) py++;
        dx = px - x;
        dy = py - y;
    }
    velY = dy << 16;
    offX += x - oldX;
    x += dx;
    if (flipX) carryX = (dx << 16) - stepX; else carryX = stepX + (dx << 16);
    step = 1;
    if (flipX) step = -1;
    t0 = TileAt(x + step, y);
    if (Lethal(this, &t0)) { HitTile(t0); return; }
    t1 = TileAt(x + step, y - 0x10);
    if (Lethal(this, &t1)) { HitTile(t1); return; }
    t2 = TileAt(x + step, y - 0x20);
    if (Lethal(this, &t2)) { HitTile(t2); return; }
    t3 = TileAt(x + step, y - 0x30);
    if (Lethal(this, &t3)) { HitTile(t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (flipX) {
            x = SnapUpX(x + step);
            xf = 0;
            offX = x - (plat->TransformX(plat->x) << 16) / scaleX;
            if (dx < 0) {
                if (!isShooting && state != (TickFn)&Player::PushWall) SetState((TickFn)&Player::PushWall);
            }
            carryX = 0;
        } else {
            x = SnapLeft(this, x + step) - 1;
            xf = 0;
            offX = x - (plat->TransformX(plat->x) << 16) / scaleX;
            if (dx > 0) {
                if (!isShooting && state != (TickFn)&Player::PushWall) SetState((TickFn)&Player::PushWall);
            }
            carryX = 0;
        }
    }
    y += dy;
    if (dy < 0) {
        t4 = TileAt(x, y - 0x40);
        if (Lethal(this, &t4)) {
            y += 0xE;
            HitTile(t4);
            return;
        }
    }
    Rect rc;
    plat->GetScreenBox(&rc);
    rc.l = (rc.l << 16) / scaleX;
    rc.r = (rc.r << 16) / scaleX;
    rc.t = (rc.t << 16) / scaleY;
    rc.b = (rc.b << 16) / scaleY;
    if (x < rc.l || x > rc.r) {
        y += 0xE;
        SetState((TickFn)&Player::Fall);
    }
}
void Player::GroundMove() {
    u8 t0, t1, t2, t3, t4;
    s16 oldX = x;
    s32 fx = (x << 16) + xf, fy = (y << 16) + yf;
    if (flipX) fx -= stepX; else fx += stepX;
    if (flipY) fy -= stepY; else fy += stepY;
    x = fx >> 16;
    y = fy >> 16;
    xf = fx;
    yf = fy;
    x += push;
    s16 dx = x - oldX;
    s16 step;
    step = 2; if (dx == 0) step = 0;
    else if (dx < 0) step = -2;
    t0 = TileAt(x + step, y - 0xF);
    t1 = TileAt(x + step, y - 0x10);
    t2 = TileAt(x + step, y - 0x20);
    t3 = TileAt(x + step, y - 0x30);
    if (Lethal(this, &t0)) { HitTile(t0); return; }
    if (Lethal(this, &t1)) { HitTile(t1); return; }
    if (Lethal(this, &t2)) { HitTile(t2); return; }
    if (Lethal(this, &t3)) { HitTile(t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (dx < 0) x = SnapUpX(x + step);
        else if (dx > 0) x = SnapLeft(this, x + step) - 1;
        xf = 0;
        if (!isShooting && state != (TickFn)&Player::PushWall && state != (TickFn)&Player::PushWallRelease && !(u8)CanMove(flipX)) {
            SetState((TickFn)&Player::PushWall);
            return;
        }
    } else if (dx < 0) carryX = (push << 16) - stepX;
    else carryX = stepX + (push << 16);
    t4 = TileAt(x, y - 7);
    if (t4 == 0x53) { SetState((TickFn)&Player::Elevator); return; }
    if (IsSolid(t4)) { y = GroundY(t4, x, y - 7); return; }
    t4 = TileAt(x, y + 2);
    if (Lethal(this, &t4)) { HitTile(t4); return; }
    if (IsSolid(t4)) { y = GroundY(t4, x, y + 2); return; }
    if (t4 == 0) {
        t4 = TileAt(x, y + 0x10);
        if (IsSolid(t4)) y = GroundY(t4, x, y + 0x10);
        else SetState((TickFn)&Player::Fall);
    }
}

void Player::StandOnPlatform() {
    u8 t0, t1, t2, t3, t4;
    s16 dx, dy;
    s16 oldX = x;
    s32 fx = (x << 16) + xf + carryX;
    x = fx >> 16;
    xf = fx;
    if (scaleX != 0xC000) {
        dx = Unscale(plat->TransformX(plat->x), scaleX) + offX - x;
        dy = Unscale(plat->TransformY(plat->y), scaleY) + offY - y;
    } else {
        s16 ax = plat->WorldX();
        s16 px = Unscale(ax + TransformX(offX), scaleX);
        if ((px & 3) == 1 || (px & 3) == 2) px++;
        s16 ay = plat->WorldY();
        s16 py = Unscale(ay + TransformY(offY), scaleY);
        if ((py & 3) == 1 || (py & 3) == 2) py++;
        dx = px - x;
        dy = py - y;
    }
    velY = dy << 16;
    offX += x - oldX;
    x += dx;
    t0 = TileAt(x, y);
    if (Lethal(this, &t0)) { HitTile(t0); return; }
    t1 = TileAt(x, y - 0x10);
    if (Lethal(this, &t1)) { HitTile(t1); return; }
    if (by1 < 0x18) {
        t2 = 0;
        t3 = 0;
    } else {
        t2 = TileAt(x, y - 0x20);
        if (Lethal(this, &t2)) { HitTile(t2); return; }
        t3 = TileAt(x, y - 0x30);
        if (Lethal(this, &t3)) { HitTile(t3); return; }
    }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (dx > 0) {
            x = SnapLeft(this, x) - 1;
            xf = 0;
            offX = x - (plat->TransformX(plat->x) << 16) / scaleX;
        } else if (dx < 0) {
            x = SnapUpX(x);
            xf = 0;
            offX = x - (plat->TransformX(plat->x) << 16) / scaleX;
        }
    }
    y += dy;
    if (dy < 0) {
        if (by1 < 0x18) t4 = TileAt(x, y + 0x18);
        else t4 = TileAt(x, y - 0x40);
        if (Lethal(this, &t4)) {
            y += 0xE;
            HitTile(t4);
        }
    }
}
void Player::WalkMove() {
    u8 t0, t1, t2, t3, t4;
    s16 step = 1;
    s32 fx = (x << 16) + xf + carryX;
    x = fx >> 16;
    xf = fx;
    if (carryX < 0) step = -1;
    t0 = TileAt(x + step, y - 0xF);
    t1 = TileAt(x + step, y - 0x10);
    t2 = TileAt(x + step, y - 0x20);
    t3 = TileAt(x + step, y - 0x30);
    if (Lethal(this, &t0)) { HitTile(t0); return; }
    if (Lethal(this, &t1)) { HitTile(t1); return; }
    if (Lethal(this, &t2)) { HitTile(t2); return; }
    if (Lethal(this, &t3)) { HitTile(t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (carryX < 0) x = SnapUpX(x + step);
        else x = SnapLeft(this, x + step) - 1;
        xf = 0;
        return;
    }
    t4 = TileAt(x, y - 7);
    if (IsSolid(t4)) { y = GroundY(t4, x, y - 7); return; }
    t4 = TileAt(x, y + 2);
    if (Lethal(this, &t4)) { HitTile(t4); return; }
    if (IsSolid(t4)) y = GroundY(t4, x, y + 2);
}

void Player::AirMove() {
    u8 t0, t1, t2, t3;
    u8 landed = 0;
    s32 fy = (y << 16) + yf;
    s32 fx = (x << 16) + xf;
    if (carryX > 0) {
        carryX -= 0x4000;
        if (carryX < 0) carryX = 0;
    } else if (carryX < 0) {
        carryX += 0x4000;
        if (carryX > 0) carryX = 0;
    }
    if (velX > 0) {
        if (carryX < velX) carryX = velX;
    } else if (velX < 0) {
        if (carryX > velX) carryX = velX;
    }
    fx += carryX;
    velX = 0;
    if (drifting) fx += push << 16;
    x = fx >> 16;
    xf = fx;
    t0 = TileAt(x, y);
    if (Lethal(this, &t0)) { HitTile(t0); return; }
    t1 = TileAt(x, y - 0x10);
    if (Lethal(this, &t1)) { HitTile(t1); return; }
    t2 = TileAt(x, y - 0x20);
    if (Lethal(this, &t2)) { HitTile(t2); return; }
    t3 = TileAt(x, y - 0x30);
    if (Lethal(this, &t3)) { HitTile(t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (carryX > 0) {
            carryX = 0;
            x = SnapLeft(this, x) - 1;
            xf = 0;
        } else if (carryX < 0) {
            carryX = 0;
            x = SnapUpX(x);
            xf = 0;
        }
    }
    if (cushion) {
        velY += cushion;
        fy += velY;
        cushion = 0;
    } else if (!drifting) {
        velY += 0x5000;
        if (velY > 0x80000) velY = 0x80000;
        fy += velY;
    } else {
        fy += driftY << 16;
        if (velY > 0) fy += 0xC000;
        else fy += velY;
    }
    y = fy >> 16;
    yf = fy;
    if (velY < 0) {
        u8 head = TileAt(x, y - 0x40);
        if (Lethal(this, &head)) {
            y = SnapUp(this, y - 0x40) + 0x40;
            HitTile(head);
        } else if (head == 0x65) {
            velY = 0;
            landingTimer = 0;
            bounceLock = 0;
            jumpHold = 0;
            altSpeed = 0;
            Play(FX_KLAY_HIT_HEAD);
            y = SnapUp(this, y - 0x40) + 0x40;
            SetState((TickFn)&Player::Fall);
        }
    } else if (velY > 0) {
        s16 d = 0xC;
        if (flipX) d = -0xC;
        u8 t = TileAt(x, y);
        u8 lethal = Lethal(this, &t);
        if (t == 0x5B || y > Unscale(g_pGameState->levelBottom, scaleY)) {
            if (!phartHeadTimer) SetState((TickFn)&Player::StartDying);
            else SetState((TickFn)&Player::BackToBody);
            return;
        }
        if (lethal) {
            y = SnapY(y) - 1;
            HitTile(t);
        } else if (t == 0x7D) {
            t = TileAt(x, y - 0x40);
            if (t == 0x7D) {
                x = SnapLeft(this, x) + 8;
                SetState((TickFn)&Player::GrabPole);
            }
        } else {
            u8 caught = 0;
            if (t == 0x65) {
                y = SnapY(y) - 1;
                landed = 1;
            } else {
                s32 on = IsSolid(t) && NearGround(t, x, y, y);
                if (on) {
                    landed = 1;
                    y = GroundY(t, x, y);
                } else {
                    u8 above = TileAt(x, y - 8);
                    s32 on = IsSolid(above) && NearGround(above, x, y - 8, y);
                    if (on) {
                        y = GroundY(above, x, y - 8);
                        landed = 1;
                    }
                }
            }
            if (!landed) {
                t = TileAt(x + d, SnapY(y) - 1);
                Lethal(this, &t);
                if (t != 0x65) {
                    t = TileAt(x + d, y);
                    lethal = Lethal(this, &t);
                    if (lethal) {
                        y = SnapY(y) - 1;
                        HitTile(t);
                    } else if (t == 0x65) {
                        x += d;
                        y = SnapY(y) - 1;
                        landed = 1;
                    } else {
                        s32 on = IsSolid(t) && NearGround(t, x + d, y, y);
                        if (on) {
                            x += d;
                            y = GroundY(t, x + d, y);
                            landed = 1;
                        } else {
                            s32 above = TileAt(x + d, y - 8);
                            s32 on = IsSolid(above) && NearGround(above, x + d, y - 8, y);
                            if (on) {
                                x += d;
                                y = GroundY(above, x + d, y - 8);
                                landed = 1;
                            }
                        }
                    }
                }
            }
            if (!landed && !caught) {
                t = TileAt(x + 0x10, y);
                if (t == 0x7D) {
                    t = TileAt(x + 0x10, y - 0x40);
                    if (t == 0x7D) {
                        x = SnapLeft(this, x + 0x10) + 8;
                        SetState((TickFn)&Player::GrabPole);
                    }
                } else {
                    t = TileAt(x - 0x10, y);
                    if (t == 0x7D) {
                        t = TileAt(x - 0x10, y - 0x40);
                        if (t == 0x7D) {
                            x = SnapLeft(this, x - 0x10) + 8;
                            SetState((TickFn)&Player::GrabPole);
                        }
                    }
                }
            }
        }
    }
    if (!landed) {
        s16 d = 0xC;
        if (flipX) d = -0xC;
        Lift *on = (Lift *)HitAtPoint(8, EV_FIND_PLATFORM, 0);
        if (!on) {
            s32 px = TransformX(x + d);
            on = (Lift *)g_pGameState->SendAt(px, WorldY(), 8, EV_FIND_PLATFORM, 0, this);
        }
        if (on) {
            s32 speed = on->speed;
            if (scaleX == 0x8000) speed <<= 1;
            Rect b;
            on->GetScreenBox(&b);
            b.l = Unscale(b.l, scaleX);
            b.r = Unscale(b.r, scaleX);
            b.t = Unscale(b.t, scaleY);
            b.b = Unscale(b.b, scaleY);
            if (velY - speed > 0 && y - b.t < 0xD - (speed >> 16)
                && ((x >= b.l && x <= b.r) || (x + d >= b.l && x + d <= b.r))) {
                if (x < b.l || x > b.r) x += d;
                y = b.t - 1;
                plat = on;
                s32 v = velY;
                if (scaleX == 0x8000) v >>= 1;
                plat->Send(EV_RIDER_ON, v, this);
                offX = x - Unscale(plat->WorldX(), scaleX);
                offY = y - Unscale(plat->WorldY(), scaleY);
                landed = 1;
            }
        }
    }
    if (landed) {
        if (timer13C && (pInput->held & jumpButton)) {
            ShowDust(1);
            if (isShooting) SetState((TickFn)&Player::ContinueShootJumping);
            else SetState((TickFn)&Player::LandFromRide);
        } else if (pInput->held & PADLright) {
            ShowDust(1);
            flipX = 0;
            if (isShooting) SetState((TickFn)&Player::ContinueShootRunning);
            else SetState((TickFn)&Player::Run);
        } else if (pInput->held & PADLleft) {
            ShowDust(1);
            flipX = 1;
            if (isShooting) SetState((TickFn)&Player::ContinueShootRunning);
            else SetState((TickFn)&Player::Run);
        } else if (isShooting) {
            ShowDust(1);
            SetState((TickFn)&Player::ContinueShootStandingFromAir);
        } else {
            ShowDust(0);
            SetState((TickFn)&Player::Land);
        }
    } else if (velY > 0) {
        s16 d = 0x10;
        if (flipX) d = -0x10;
        u8 mid = TileAt(x + d, y);
        u8 low = TileAt(x + d, y + 0x10);
        u8 high = TileAt(x + d, y - 0xF);
        s32 edge = ((IsSolid(low) || low == 0x65) && !(IsSolid(mid) || mid == 0x65)) || ((IsSolid(mid) || mid == 0x65) && !(IsSolid(high) || high == 0x65));
        if (edge) g_pGameState->bouncing = 0;
    }
}
void Player::PoleMove() {
    MoveByStep();
    if (stepY < 0) {
        u8 tile = TileAt(x, y - 0x40);
        if (Lethal(this, &tile)) {
            DropPoleFront();
            HitTile(tile);
        } else if (tile != 0x7D) {
            y = SnapY(y - 0x30) + 0x40;
            yf = 0;
            SetState(P(PoleStop));
        }
    } else {
        u8 tile = TileAt(x, y);
        if (Lethal(this, &tile)) {
            DropPoleFront();
            HitTile(tile);
        } else if (tile != 0x7D) SetState(P(PoleFall));
    }
}
void Player::ElevatorMove() {
    s32 fy = (y << 16) + yf;
    if (TileAt(x, y) == 0x53) {
        velY -= 0x5000;
        if (velY < -0x80000) velY = -0x80000;
    } else SetState(P(Fall));
    fy += velY;
    y = fy >> 16;
    yf = fy;
}

void Player::Idle() {
    fidgetShort = (rand() & 0x7F) + 0x30;
    fidgetLong = (rand() & 0xFF) + 0x100;
    velY = 0;
    carryX = 0;
    Setup(P(IdleTick), EV(OnEvent), P(IdleInput), STAND(this), SPR_KLAY_IDLE_NORMAL);
}
void Player::IdleHandlers() {
    SetHandlers(this, (TickFn)&Player::IdleTick, (EventFn)&Player::OnEvent, (TickFn)&Player::IdleInput, (TickFn)(plat ? &Player::RidePlatform : &Player::WallMove));
    SetSprite(SPR_KLAY_IDLE_NORMAL, 1);
}
void Player::IdleLookAround() {
    Setup(P(Tick), EV(OnEventClip), P(IdleInput), STAND(this), SPR_KLAYMEN_IDLEBLINK_ANIM);
    QueueState(P(IdleHandlers));
}

void Player::RandomIdle() {
    u32 id = SPR_KLAYMEN_IDLEBLINK_ANIM;
    if (idleCount) {
        u8 n = rand() % idleCount;
        if (n == lastIdle) {
            n++;
            if (n >= idleCount) n = 0;
        }
        id = idleSprites[n];
        lastIdle = n;
    }
    if (id == SPR_KLAY_IDLE_EXPLODE_BODY) ctx->SetBlend(1);
    SetHandlers(this, (TickFn)&Player::AttachedTick, (EventFn)&Player::OnFrame, (TickFn)&Player::IdleInput, (TickFn)(plat ? &Player::RidePlatform : &Player::WallMove));
    SetSprite(id, 1);
    QueueState((TickFn)&Player::IdleHandlers);
    SetOnExit((TickFn)&Player::HideGlow);
}
void Player::HideGlow() {
    ctx->SetBlend(0);
    Particle *glow = (Particle *)attached;
    if (glow) {
        glow->left = 1;
        glow->SetLoops(1);
        attached = 0;
    }
}
void Player::RunStart() {
    runTicks = 0;
    Setup(P(Tick), EV(OnEventClip), P(RunStartInput), WALK(this), SPR_KLAY_RUN_START);
    QueueState(P(Run));
}
void Player::Turn() {
    runTicks = 0;
    Setup(P(Tick), EV(OnRunStart), P(RunStartInput), WALK(this), SPR_KLAY_TURN);
    QueueState(P(Idle));
}
void Player::RunOutOfTurn() {
    runTicks = 0;
    Setup(P(Tick), EV(OnRunStart), P(RunStartInput), WALK(this), SPR_KLAY_RUN_START);
    SetFrame(1);
    QueueState(P(Run));
}
void Player::ContinueShootRunning() {
    shotY = -0x28;
    velY = 0;
    runTicks = 0;
    isShooting = 1;
    SetTick(P(Tick));
    SetEvent(EV(OnShoot));
    SetInput(P(RunStartInput));
    if (plat) SetRender(P(WalkOnPlatform));
    else SetRender(P(GroundMove));
    SwapSprite(SPR_KLAY_SHOOT_RUNNING, 1);
    QueueState(P(Run));
    SetOnExit(P(StopShooting));
}
void Player::Run() {
    velY = 0;
    if (spriteId == SPR_KLAY_RUN_FAST || spriteId == SPR_KLAY_SHOOT_RUNNING) runTicks = 12;
    else runTicks = 0;
    velY = 0;
    Setup(P(CountTick), EV(OnEvent), P(RunInput), WALK(this), SPR_KLAY_RUN_NORMAL);
}

void Player::RunStop() {
    SetHandlers(this, (TickFn)&Player::Tick, (EventFn)&Player::OnEventClip, (TickFn)&Player::IdleInput, (TickFn)(plat ? &Player::WalkOnPlatform : &Player::GroundMove));
    SetSprite(SPR_KLAY_RUN_STOP, 1);
    QueueState((TickFn)&Player::Idle);
}
void Player::RunStopUnused() {
    carryX = 0;
    SetHandlers(this, (TickFn)&Player::Tick, (EventFn)&Player::OnEventClip, (TickFn)&Player::IdleInput, (TickFn)(plat ? &Player::RidePlatform : &Player::WallMove));
    SetSprite(SPR_KLAY_RUN_STOP, 1);
    QueueState((TickFn)&Player::Idle);
}
void Player::ContinueShootStandingFromRun() {
    shotY = -0x28;
    isShooting = 1;
    carryX = 0;
    SetTick(P(Tick));
    SetEvent(EV(OnShoot));
    SetInput(P(IdleInput));
    if (plat) SetRender(P(RidePlatform));
    else SetRender(P(WallMove));
    SwapSprite(SPR_KLAY_SHOOT_STANDING, 1);
    QueueState(P(Idle));
    SetOnExit(P(StopShooting));
}
void Player::RunFast() {
    StopSPUVoice(soundHandle);
    soundHandle = Play(FX_KLAY_RUN_FAST);
    runTicks = 12;
    Setup(P(Tick), EV(OnEvent), P(RunFastInput), WALK(this), SPR_KLAY_RUN_FAST);
    SetOnExit(P(StopRunSound));
}
void Player::StopRunSound() {
    StopSPUVoice(soundHandle);
    soundHandle = -1;
}
void Player::PushWall() {
    runTicks = 12;
    velY = 0;
    Setup(P(Tick), EV(OnEvent), P(PushInput), WALK(this), SPR_KLAY_PUSH_WALL);
    SetLastByCue(CUE_LOOP_END);
    SetLoopByCue(FX_KLAY_FOOTSTEP_LEFT_NORMAL);
    SetFrame(0);
}
void Player::PushWallRelease() {
    runTicks = 12;
    velY = 0;
    Setup(P(Tick), EV(OnEventClip), P(IdleInput), STAND(this), SPR_KLAY_PUSH_WALL);
    SetFrame(14);
    QueueState(P(Idle));
}
void Player::CrouchSlide() {
    Setup(P(Tick), EV(OnEventClip), 0, P(GroundMove), SPR_UNNAMED_CROUCH_SLIDE);
    QueueState(P(GetUp));
}
void Player::Stunned() {
    loops = 3;
    Setup(P(Tick), EV(OnStunned), P(IdleInput), P(GroundMove), SPR_KLAY_RUN_TRIP_STUNNED);
    QueueState(P(GetUp));
}
void Player::GetUp() {
    Setup(P(Tick), EV(OnEventClip), P(IdleInput), P(GroundMove), SPR_KLAY_RUN_TRIP_GET_UP);
    QueueState(P(Idle));
}
void Player::Fall() {
    SetTopSpeed(this);
    landingTimer = 0;
    bounceLock = 0;
    jumpHold = 0;
    altSpeed = 0;
    cushion = 0;
    velX = 0;
    timer13C = 0;
    if (velY < -0x90000) velY = -0x90000;
    SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEvent, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_FALL, 1);
    SetLoopByCue(CUE_LOOP_START);
    SetFrame(0);
    LeavePlatform(this);
}
void Player::Land() {
    velY = 0;
    carryX = 0;
    u32 image = spriteId == SPR_KLAY_FALL ? SPR_KLAY_LAND_FROM_FALL : SPR_KLAY_LAND_NORMAL;
    Setup(P(Tick), EV(OnEventClip), P(IdleInput), STAND(this), image);
    QueueState(P(Idle));
}
void Player::ContinueShootStandingFromAir() {
    shotY = -0x28;
    isShooting = 1;
    carryX = 0;
    velY = 0;
    SetTick(P(Tick));
    SetEvent(EV(OnShoot));
    SetInput(P(IdleInput));
    if (plat) SetRender(P(RidePlatform));
    else SetRender(P(WallMove));
    SwapSprite(SPR_KLAY_SHOOT_STANDING, 1);
    QueueState(P(Idle));
    SetOnExit(P(StopShooting));
}

void Player::Jump() {
    g_pGameState->bouncing = 1;
    if (*(u16 *)pInput & runButton) maxVel = 0x38000; else maxVel = 0x28000;
    landingTimer = 0; bounceLock = 0; jumpHold = 0; altSpeed = 0; velX = 0; cushion = 0; timer13C = 0;
    SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnBounce, (TickFn)&Player::AirInput, (TickFn)(plat ? &Player::StandOnPlatform : &Player::WalkMove));
    SetSprite(SPR_KLAY_JUMP_NORMAL, 1);
    if (spriteId == SPR_KLAY_LAND_FROM_FALL || spriteId == SPR_KLAY_LAND_NORMAL) SetFrame(1);
    QueueState((TickFn)&Player::Bounce);
    SetOnExit((TickFn)&Player::ClearBounceFlag);
}
void Player::LandFromRide() {
    g_pGameState->bouncing = 1;
    SetTopSpeed(this);
    landingTimer = 5;
    cushion = -0x1200;
    velX = 0;
    bounceLock = 0;
    jumpHold = 0;
    altSpeed = 0;
    velY = -0x60000;
    LeavePlatformUnscaled(this);
    timer13C = 0;
    SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEventClip, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_JUMP_NORMAL, 1);
    SetFrame(1);
    QueueState((TickFn)&Player::Bounce);
    SetOnExit((TickFn)&Player::ClearBounceFlag);
}
void Player::ContinueShootJumping() {
    g_pGameState->bouncing = 1;
    shotY = -0x27;
    SetTopSpeed(this);
    velY += -0x60000;
    landingTimer = 5;
    cushion = -0x1200;
    velX = 0;
    bounceLock = 0;
    jumpHold = 0;
    altSpeed = 0;
    timer13C = 0;
    if (velY < -0x90000) velY = -0x90000;
    SetTick((TickFn)&Player::CooldownTick);
    SetEvent((EventFn)&Player::OnShootJumping);
    SetInput((TickFn)&Player::AirInput);
    isShooting = 1;
    SetRender((TickFn)&Player::AirMove);
    SwapSprite(SPR_KLAY_SHOOT_JUMPING, 1);
    QueueState((TickFn)&Player::Bounce);
    SetOnExit((TickFn)&Player::StopBouncingAndShooting);
    LeavePlatform(this);
}
void Player::ClearBounceFlag() { g_pGameState->bouncing = 0; }
void Player::StopBouncingAndShooting() {
    g_pGameState->bouncing = 0;
    isShooting = 0;
}
void Player::ButtBounce() {
    LeavePlatform(this);
    g_pGameState->bouncing = 1;
    bounces %= 3;
    u32 image;
    if (bounces == 0) image = SPR_KLAY_BUTT_BOUNCE;
    else if (bounces == 1) image = SPR_KLAY_BUTT_BOUNCE_2;
    else image = SPR_KLAY_BUTT_BOUNCE_3;
    if (timer13C) {
        if (bounces == 2) landingTimer = 10;
        else landingTimer = 5;
        jumpBuf = 0;
    } else {
        landingTimer = 0;
        jumpBuf = 5;
    }
    cushion = -0x1200;
    bounceLock = 0;
    jumpHold = 0;
    altSpeed = 0;
    velX = 0;
    velY = -0x60000;
    timer13C = 0;
    SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEventClip, (TickFn)&Player::JumpInput, (TickFn)&Player::AirMove);
    SetSprite(image, 1);
    QueueState((TickFn)&Player::BounceJump);
    SetOnExit((TickFn)&Player::ClearBounceFlag);
}

void Player::BounceJump() {
    g_pGameState->bouncing = 1;
    SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEvent, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_JUMP_NORMAL, 1); SetLoops(1);
    SetLoopByCue(CUE_LOOP_START); SetLastByCue(CUE_LOOP_END);
    SetOnExit((TickFn)&Player::ClearBounceFlag);
}
void Player::Bounce() {
    g_pGameState->bouncing = 1;
    SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEvent, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_JUMP_NORMAL, 1);
    SetLoops(1);
    SetLoopByCue(CUE_LOOP_START);
    SetLastByCue(CUE_LOOP_END);
    SetOnExit((TickFn)&Player::ClearBounceFlag);
}

void Player::ShootJumping() {
    g_pGameState->bouncing = 1; shotY = -0x27; isShooting = 1; shotQueued = 0;
    SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnShootJumping, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_SHOOT_JUMPING, 1);
    QueueState((TickFn)&Player::Bounce);
    SetOnExit((TickFn)&Player::StopBouncingAndShooting);
}
void Player::ShootStanding() {
    shotY = -0x28;
    isShooting = 1;
    shotQueued = 0;
    carryX = 0;
    Setup(P(Tick), EV(OnShoot), P(IdleInput), STAND(this), SPR_KLAY_SHOOT_STANDING);
    QueueState(P(Idle));
    SetOnExit(P(StopShooting));
}
void Player::ShootRunning() {
    shotY = -0x28;
    isShooting = 1;
    shotQueued = 0;
    Setup(P(Tick), EV(OnShoot), P(RunStartInput), WALK(this), SPR_KLAY_SHOOT_RUNNING);
    QueueState(P(Run));
    SetOnExit(P(StopShooting));
}
void Player::ShootDucking() {
    shotY = -0x17;
    isShooting = 1;
    shotQueued = 0;
    Setup(P(Tick), EV(OnShoot), P(DuckInput), STAND(this), SPR_KLAY_SHOOT_DUCKING);
    QueueState(P(DuckIdle));
    SetOnExit(P(StopShooting));
}
void Player::StopShooting() { isShooting = 0; }
void Player::HurtStanding() {
    carryX = 0;
    invuln = 0x78;
    SetHandlers(this, (TickFn)&Player::Tick, (EventFn)&Player::OnEventClip, 0, (TickFn)(plat ? &Player::RidePlatform : &Player::WallMove));
    SetSprite(SPR_KLAY_HURT_NORMAL, 1);
    QueueState((TickFn)&Player::Idle);
}
void Player::ExitDone() {
    SetLastFrame(frame);
    SetLoops(0);
    g_pGameState->playerDead = 1;
    mustDie = 1;
}
void Player::StartDying() {
    g_pGameState->canPause = 0;
    dying = 1;
    StopSPUVoice(soundHandle);
    soundHandle = PlaySoundEffect(FX_UNNAMED_DYING, 0xA0, 0);
    SetBaseScale(0x30000);
    scaleX = 0x10000;
    scaleY = 0x10000;
    g_pGameState->playerDead = 1;
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    x = 160;
    y = 120;
    invuln = 0;
    carryX = 0;
    velY = 0;
    SetHandlers(this, (TickFn)&Player::SpinTick, (EventFn)&Player::OnDead, 0, 0);
    SetSprite(SPR_KLAY_DIE_FALL, 1);
    deathLoops = 1;
}
void Player::Die() {
    g_pGameState->canPause = 0;
    dying = 1;
    ctx->SetBlend(1);
    SetHandlers(this, (TickFn)&Player::Tick, (EventFn)&Player::OnDead, 0, (TickFn)&Player::MoveByStep);
    SetSprite(SPR_KLAY_DIE_EXPLODE, 1);
    invuln = 0;
    deathLoops = 1;
}

void Player::LeaveLevel() {
    levelExit = 1;
    StopCDStreaming();
    if (halo) {
        halo->done = 1;
        halo = 0;
    }
    invuln = 0;
    carryX = 0;
    velY = 0;
    SetTick((TickFn)&Player::Update);
    SetEvent(0);
    SetInput(0);
    SetRender(0);
    SetLastFrame(frame);
    SetLoops(0);
    ctx->visible = 0;
}

void Player::HideAndBounce() {
    g_pGameState->bouncing = 1;
    SetTick((TickFn)&Player::Update);
    SetEvent((EventFn)&Player::OnZoneTrigger);
    SetInput(0);
    SetRender(0);
    SetLastFrame(frame);
    SetLoops(0);
    ctx->visible = 0;
    SetOnExit((TickFn)&Player::ClearBounceFlag);
}
void Player::EnterLevel() {
    StopMoving(this);
    ctx->visible = 1;
    g_pGameState->bouncing = 1;
    SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEventClip, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_ENTER_LEVEL, 1);
    QueueState((TickFn)&Player::Bounce);
    SetOnExit((TickFn)&Player::ClearBounceFlag);
}
void Player::DuckDown() {
    carryX = 0;
    Setup(P(Tick), EV(OnEventClip), P(DuckInput), STAND(this), SPR_KLAY_DUCK_DOWN);
    QueueState(P(DuckIdle));
}
void Player::ContinueShootDucking() {
    shotY = -0x17;
    isShooting = 1;
    SetTick((TickFn)&Player::Tick);
    SetEvent((EventFn)&Player::OnShoot);
    SetInput((TickFn)&Player::DuckInput);
    if (plat) SetRender((TickFn)&Player::RidePlatform);
    else SetRender((TickFn)&Player::WallMove);
    SwapSprite(SPR_KLAY_SHOOT_DUCKING, 1);
    QueueState((TickFn)&Player::DuckIdle);
    SetOnExit((TickFn)&Player::StopShooting);
}
void Player::DuckIdle() { Setup(P(Tick), EV(OnEvent), P(DuckInput), STAND(this), SPR_KLAY_DUCK_IDLE); }
void Player::DuckTurn() {
    Setup(P(Tick), EV(OnEventClip), P(DuckInput), STAND(this), SPR_KLAY_DUCK_TURN);
    QueueState(P(DuckIdle));
}
void Player::DuckGetUp() {
    Setup(P(Tick), EV(OnEventClip), P(IdleInput), STAND(this), SPR_KLAY_DUCK_GET_UP);
    QueueState(P(Idle));
}
void Player::ContinueShootStandingFromDuck() {
    shotY = -0x28;
    isShooting = 1;
    carryX = 0;
    velY = 0;
    SetTick((TickFn)&Player::Tick);
    SetEvent((EventFn)&Player::OnShoot);
    SetInput((TickFn)&Player::IdleInput);
    if (plat) SetRender((TickFn)&Player::RidePlatform);
    else SetRender((TickFn)&Player::WallMove);
    SwapSprite(SPR_KLAY_SHOOT_STANDING, 1);
    QueueState((TickFn)&Player::Idle);
    SetOnExit((TickFn)&Player::StopShooting);
}

/* Thrown one way or another by what hurt the player. */
void Player::KnockedUp() {
    landingTimer = 8;
    bounceLock = 8;
    altSpeed = 0;
    velY = -0x24000;
    jumpHold = 8;
    HurtState();
}
void Player::BlownUpRight() {
    landingTimer = 8;
    bounceLock = 8;
    flipX = 1;
    altSpeed = 0x28000;
    velY = -0x24000;
    jumpHold = 8;
    HurtState();
}
void Player::KnockedRight() {
    landingTimer = 4;
    bounceLock = 4;
    flipX = 1;
    altSpeed = 0x28000;
    velY = -0x24000;
    jumpHold = 10;
    HurtState();
}
void Player::BlownDownRight() {
    landingTimer = 0;
    bounceLock = 0;
    flipX = 1;
    altSpeed = 0x28000;
    velY = 0x24000;
    jumpHold = 8;
    HurtState();
}
void Player::BlownDown() {
    landingTimer = 0;
    bounceLock = 0;
    altSpeed = 0;
    velY = 0x24000;
    jumpHold = 8;
    HurtState();
}
void Player::BlownDownLeft() {
    landingTimer = 0;
    bounceLock = 0;
    flipX = 0;
    altSpeed = -0x28000;
    velY = 0x24000;
    jumpHold = 8;
    HurtState();
}
void Player::KnockedLeft() {
    landingTimer = 4;
    bounceLock = 4;
    flipX = 0;
    altSpeed = -0x28000;
    velY = -0x24000;
    jumpHold = 10;
    HurtState();
}
void Player::BlownUpLeft() {
    landingTimer = 8;
    bounceLock = 8;
    flipX = 0;
    altSpeed = -0x28000;
    velY = -0x24000;
    jumpHold = 8;
    HurtState();
}
void Player::HurtState() {
    invuln = 0x78;
    carryX = 0;
    g_pGameState->bouncing = 1;
    maxVel = 0x28000;
    velX = 0;
    cushion = 0;
    timer13C = 0;
    LeavePlatform(this);
    if (g_pPlayerState->powerups & HAS_HALO) {
        g_pPlayerState->powerups &= ~HAS_HALO;
        SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEventClip, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
        SetSprite(SPR_KLAY_HURT_NORMAL, 1);
        QueueState((TickFn)&Player::Bounce);
        SetOnExit((TickFn)&Player::ClearBounceFlag);
    } else {
        dying = 1;
        SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnClipEnd, 0, (TickFn)&Player::AirMove);
        SetSprite(SPR_KLAY_HURT_NORMAL, 1);
        SetOnExit((TickFn)&Player::ToExit);
        QueueState((TickFn)&Player::ExitDone);
    }
}
void Player::ToExit() { SetState(P(ExitDone)); }

void Player::PoleIdle() { Setup(P(Tick), EV(OnPoleEvent), P(PoleInput), 0, SPR_KLAY_CLIMB_POLE_IDLE); }
void Player::PoleUp() { Setup(P(Tick), EV(OnPoleEvent), P(PoleMoveInput), P(PoleMove), SPR_KLAY_CLIMB_POLE_UP); }
void Player::PoleDown() {
    StopSPUVoice(soundHandle);
    soundHandle = PlaySoundEffect(FX_KLAY_CLIMB_POLE_DOWN, 0xA0, 0);
    Setup(P(Tick), EV(OnPoleEvent), P(PoleMoveInput), P(PoleMove), SPR_KLAY_CLIMB_POLE_DOWN);
    SetOnExit(P(StopPoleSound));
}
void Player::StopPoleSound() { StopSPUVoice(soundHandle); }
void Player::PoleStop() {
    if (spriteId == SPR_KLAY_CLIMB_POLE_DOWN) {
        SetHandlers(this, (TickFn)&Player::Tick, (EventFn)&Player::OnPoleEvent, (TickFn)&Player::PoleInput, 0);
        SetSprite(SPR_KLAY_CLIMB_POLE_IDLE, 1);
    } else {
        SetRender(0);
        SetEvent((EventFn)&Player::OnPoleEventClip);
        SetInput((TickFn)&Player::PoleInput);
        QueueState((TickFn)&Player::PoleIdle);
    }
}
void Player::GrabPole() {
    if (!poleFront) {
        poleFront = new PoleFront(this);
        g_pGameState->Add(poleFront);
    }
    SetHandlers(this, (TickFn)&Player::Tick, (EventFn)&Player::OnPoleEventClip, (TickFn)&Player::PoleInput, (TickFn)&Player::PoleMove);
    SetSprite(SPR_KLAY_CLIMB_POLE_LAND, 1);
    QueueState((TickFn)&Player::PoleIdle);
}
void Player::JumpOffPole() {
    g_pGameState->lookBehind = 0;
    if (poleFront) {
        g_pGameState->Remove(poleFront);
        poleFront = 0;
    }
    g_pGameState->bouncing = 1;
    landingTimer = 10;
    bounceLock = 3;
    maxVel = 0x28000;
    velX = 0;
    jumpHold = 0;
    altSpeed = 0;
    cushion = -0x4C00;
    velY = -0x24000;
    timer13C = 0;
    SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEventClip, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_JUMP_NORMAL, 1);
    SetFrameByCue(CUE_TAKE_OFF);
    QueueState((TickFn)&Player::Bounce);
    SetOnExit((TickFn)&Player::ClearBounceFlag);
    LeavePlatform(this);
}
void Player::PoleFall() {
    if (pInput->held & runButton) maxVel = 0x38000;
    else maxVel = 0x28000;
    landingTimer = 0;
    bounceLock = 0;
    jumpHold = 0;
    altSpeed = 0;
    cushion = 0;
    velX = 0;
    timer13C = 0;
    if (velY < -0x90000) velY = -0x90000;
    Setup(P(CooldownTick), EV(OnPoleFall), P(AirInput), P(AirMove), SPR_KLAY_CLIMB_POLE_FALL);
    SetOnExit(P(LetGoOfPole));
}
void Player::LetGoOfPole() { DropPoleFront(); }

void Player::PhoenixHand() {
    carryX = 0;
    Setup(P(Tick), EV(OnPhoenix), 0, STAND(this), SPR_KLAY_PU_BIRD_THING);
    QueueState(P(Idle));
}
void Player::PhartHead() {
    g_pGameState->freezeWorld = 1;
    StopMoving(this);
    carryX = 0;
    SetHandlers(this, (TickFn)&Player::Tick, (EventFn)&Player::OnHead, 0, (TickFn)&Player::MoveByStep);
    SetSprite(SPR_KLAY_PU_FARTHEAD, 1);
    SetOnExit((TickFn)&Player::PhartHeadDone);
    QueueState((TickFn)&Player::Bounce);
}
void Player::PhartHeadDone() {
    g_pGameState->freezeWorld = 0;
    if (!invuln) invuln = 1;
}
void Player::UniverseEnema() {
    g_pGameState->SendToAll(0x40, EV_ENEMA, 0, this);
    g_pGameState->freezeWorld = 1;
    carryX = 0;
    glowStep = 0;
    trailStep = 0;
    blastStep = 0;
    SetHandlers(this, (TickFn)&Player::Tick, (EventFn)&Player::OnEnema, 0, (TickFn)(plat ? &Player::FollowPlatform : &Player::StickToGround));
    SetSprite(SPR_KLAY_PU_UNIVERSE_ENEMA, 1);
    SetOnExit((TickFn)&Player::KillAllEnemies);
    QueueState((TickFn)&Player::Stunned);
}

void Player::KillAllEnemies() {
    for (SolidNode *n = g_pGameState->solids;; n = n->next) {
        if (!n) break;
        if (n->item->mask & 4) n->item->Send(EV_SHOT, 0, this);
    }
    g_pPlayerState->universeEnemas--;
    g_pGameState->freezeWorld = 0;
    if (!invuln) invuln = 1;
}
void Player::SuperWillie() {
    g_pGameState->freezeWorld = 1;
    carryX = 0;
    SetHandlers(this, (TickFn)&Player::Tick, (EventFn)&Player::OnWillie, 0, (TickFn)(plat ? &Player::FollowPlatform : &Player::StickToGround));
    SetSprite(SPR_KLAY_PU_SUPERWILLIE, 1);
    QueueState((TickFn)&Player::SuperWillieLand);
}
void Player::SuperWillieLand() {
    Setup(P(Tick), EV(OnWillie), 0, KNEEL(this), SPR_KLAY_LAND_NORMAL);
    QueueState(P(SuperWillieRecover));
}
void Player::SuperWillieRecover() {
    Setup(P(Tick), EV(OnWillieRecover), 0, KNEEL(this), SPR_KLAY_IDLE_NORMAL);
    SetOnExit(P(SuperWillieDone));
    QueueState(P(Idle));
}
void Player::SuperWillieDone() {
    g_pGameState->freezeWorld = 0;
    if (!invuln) invuln = 1;
}
void Player::WakeUp() {
    velY = 0;
    carryX = 0;
    SetHandlers(this, (TickFn)&Player::Tick, (EventFn)&Player::OnClipEnd, (TickFn)&Player::IdleInput, (TickFn)(plat ? &Player::RidePlatform : &Player::WallMove));
    SetSprite(SPR_KLAY_WAKE_UP, 1);
    QueueState((TickFn)&Player::Idle);
}
void Player::BackToBody() {
    g_pGameState->RemoveHeadThings();
    g_pGameState->Remove(headBody);
    x = headPos.x;
    y = headPos.y;
    invuln = 0x78;
    headBody = 0;
    if (!keepTint) {
        savedR = headR;
        savedG = headG;
        savedB = headB;
    }
    g_pPlayerState->small = headSmall;
    if (g_pPlayerState->small) SetAllScales(this, 0x8000);
    else SetAllScales(this, g_pGameState->worldScale);
    SetGameMode(gameMode = headMode);
    g_pGameState->SetLeadX((u8)headLeadX);
    g_pGameState->SetLeadY((u8)headLeadY);
    leadX = headLeadX;
    leadY = headLeadY;
    g_pGameState->PlaceCamera(0, 0);
    ctx->ghost = 0;
    SetTint(savedR, savedG, savedB);
    phartHeadTimer = 0;
    LeavePlatform(this);
    velY = 0;
    carryX = 0;
    wakeTimer = 60;
    SetHandlers(this, (TickFn)&Player::WaitTick, (EventFn)&Player::OnZoneTrigger, 0, 0);
    SetSprite(SPR_KLAY_PU_FARTHEAD, 1);
    SetFrame(-1);
    SetLoops(0);
    QueueState((TickFn)&Player::WakeUp);
}

void Player::Shrink() {
    x = WorldX();
    y = WorldY();
    RescaleX(this, 0x8000);
    RescaleY(this, 0x8000);
    g_pPlayerState->small = 1;
}
void Player::Unshrink() {
    x = WorldX();
    y = WorldY();
    RescaleX(this, 0x10000);
    RescaleY(this, 0x10000);
    g_pPlayerState->small = 0;
}
void Player::ChuteOpen() {
    LeavePlatform(this);
    bird->Leave();
    drifting = 1;
    g_pGameState->bouncing = 0;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x10;
    SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEventClip, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_FLIGHTY_CHUTE_OPEN, 1);
    QueueState((TickFn)&Player::ChuteFloat);
    SetOnExit((TickFn)&Player::NormalHitbox);
}
void Player::ChuteFloat() {
    bird->Leave();
    drifting = 1;
    g_pGameState->bouncing = 0;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x10;
    Setup(P(CooldownTick), EV(OnAirEvent), P(AirInput), P(AirMove), SPR_KLAY_FLIGHTY_FLOAT);
    SetOnExit(P(NormalHitbox));
}
void Player::ChuteTurn() {
    bird->Leave();
    drifting = 1;
    g_pGameState->bouncing = 0;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x10;
    SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEventClip, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_FLIGHTY_TURN, 1);
    QueueState((TickFn)&Player::ChuteFloat);
    SetOnExit((TickFn)&Player::NormalHitbox);
}
void Player::ChuteClose() {
    bird->Leave();
    drifting = 0;
    g_pGameState->bouncing = 1;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x30;
    SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnChuteClose, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_FLIGHTY_CHUTE_CLOSE, 1);
    QueueState((TickFn)&Player::Bounce);
    SetOnExit((TickFn)&Player::NormalHitbox);
}
void Player::NormalHitbox() {
    bird->Come(0);
    drifting = 0;
    g_pGameState->bouncing = 0;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x30;
}
void Player::Elevator() {
    Play(FX_OBJECT_ELEVATOR);
    velY = 0;
    carryX = 0;
    SetHandlers(this, (TickFn)&Player::Tick, (EventFn)&Player::OnAirEvent, 0, (TickFn)&Player::ElevatorMove);
    SetSprite(SPR_KLAY_FALL, 1);
    SetLoopByCue(CUE_LOOP_START);
    SetFrame(0);
    LeavePlatform(this);
}
void Player::DebugCamera() {
    if (poleFront) {
        g_pGameState->Remove(poleFront);
        poleFront = 0;
    }
    SetHandlers(this, (TickFn)&Player::DebugTick, 0, (TickFn)&Player::DebugInput, 0);
    SetSprite(SPR_OBJECT_CURLY_BONUS_EXIT, 1);
    LeavePlatform(this);
}

PoleFront::PoleFront(Player *p) : Entity(tackOnSprites, 0x424, 0, 0) {
    player = p;
    allocSize = 1001;
    SetTick((TickFn)&PoleFront::Tick);
    SetXform(&Placed::ScaleX);
    SetYform(&Placed::ScaleY);
}
void PoleFront::Tick() {
    flipX = player->flipX;
    x = player->x;
    y = player->y;
    u32 image = spriteId;
    switch (player->spriteId) {
    case SPR_KLAY_CLIMB_POLE_LAND: image = SPR_KLAY_CLIMB_POLE_LAND_TACK_ON; break;
    case SPR_KLAY_CLIMB_POLE_BLINK: image = SPR_KLAY_CLIMB_POLE_BLINK_TACK_ON; break;
    case SPR_KLAY_CLIMB_POLE_DOWN: image = SPR_KLAY_CLIMB_POLE_DOWN_TACK_ON; break;
    case SPR_KLAY_CLIMB_POLE_IDLE: image = SPR_KLAY_CLIMB_POLE_IDLE_TACK_ON; break;
    case SPR_KLAY_CLIMB_POLE_UP: image = SPR_KLAY_CLIMB_POLE_UP_TACK_ON; break;
    case SPR_KLAY_CLIMB_POLE_FALL: image = SPR_KLAY_CLIMB_POLE_FALL_TACK_ON; break;
    }
    if (image != spriteId) SetSprite(image, 1);
    s32 v = player->frame;
    s32 t = v << 16;
    if (frame != v) SetFrame(t >> 16);
    u8 c[3];
    Player *p = player;
    c[0] = p->rgb[0];
    c[1] = p->rgb[1];
    SpriteContext *k = ctx;
    c[2] = p->rgb[2];
    k->SetColour(c[0], c[1], c[2]);
    SetGhost(player->ctx->ghost);
    SetBaseScale(player->baseScaleX);
    s32 s = player->scaleX;
    scaleX = s;
    PlainScaleY(this) = s;
    Update();
}
/* The body, while the player is a Phart Head. */
LeftBody::LeftBody(s16 px, s16 py, u8 left, s32 scale) : Entity(SPR_KLAY_PU_FARTHEAD, 999, px, py, 0) {
    allocSize = 1001;
    flipX = left;
    if (scale != 0x10000) {
        SetBaseScale(scale);
        scaleX = scale;
        scaleY = scale;
        SetXform(&Placed::ScaleX);
        SetYform(&Placed::ScaleY);
    }
    SetFrameByCue(CUE_HEAD_BACK);
    SetLoops(0);
}

Halo::Halo(Entity *o) : EntityBase(1001) {
    owner = o;
    SetTick((TickFn)&Halo::Follow);
    star = new Star(0);
    star->moving = 1;
    x = owner->x;
    Rect box = owner->Box();
    s32 top = owner->y;
    top += (u16)box.t;
    y = top;
    done = 0;
}

Halo::~Halo() { FreeFromHeap(g_pBlbHeapBase, star, 0, 0); }
void Halo::Follow() {
    scale = owner->scaleX;
    x = owner->x;
    Rect box = owner->Box();
    s32 top = (u16)box.t;
    y = owner->Y() + top;
    if (done) star->visible = 0;
}
void Halo::Place() {
    if (scale == 0x10000) {
        star->drawX = x - g_pGameState->CameraX();
        star->drawY = y - g_pGameState->CameraY();
    } else {
        star->drawX = ((x * scale) >> 16) - g_pGameState->CameraX();
        star->drawY = ((y * scale) >> 16) - g_pGameState->CameraY();
    }
    star->moving = 1;
}
void Halo::Flush() { if (done) g_pGameState->Send(EV_REMOVE, (s32)star, (Entity *)this); }
PlayerBird::PlayerBird(Player *p) : Entity(yellowBirdSprites, 0x3E7, 0, 0) {
    show = 1;
    shown = 1;
    owner = p;
    allocSize = 0x3E9;
    SetTick((TickFn)&PlayerBird::Near);
    SetXform(&Entity::ScaleX);
    SetYform(&Entity::ScaleY);
    if (g_pPlayerState->small) scaleX = 0x8000; else scaleX = g_pGameState->worldScale;
    s32 a = scaleX, b = scaleX, c = scaleX;
    scaleY = a;
    baseScaleX = b;
    baseScaleY = c;
    vx = 0;
    vy = 0;
    xf = 0;
    yf = 0;
    still = 0;
    s32 off = owner->flipX ? 0x14 : -0x14;
    x = owner->X() + off;
    Rect box2 = owner->Box();
    s32 ty = owner->Y() + (u16)box2.t;
    ty -= 10;
    y = ty;
    SetState((TickFn)&PlayerBird::Rest);
}
void PlayerBird::Chase() {
    if (show) {
        if (!shown) {
            SetAnimating(1);
            ctx->visible = 1;
            shown = 1;
            if (!quiet) SetState((TickFn)&PlayerBird::Flap);
        }
    } else if (shown) {
        SetAnimating(0);
        ctx->visible = 0;
        shown = 0;
    }
    s32 f = owner->flipX; s32 g = flipX; if (g != f) SetState((TickFn)&PlayerBird::Turn);
    s32 off = owner->flipX ? 0x14 : -0x14;
    s16 tx = owner->X() + off;
    s32 oy = (u16)owner->Box().t; s16 ty = owner->Y() + oy - 10;
    vx = (tx - x) << 13;
    vy = (ty - y) << 13;
    if (tx == x && ty == y && vy == 0 && vx == 0) still++;
    else still = 0;
    if (still >= 6) SetTick((TickFn)&PlayerBird::Near);
    s32 nx = (x << 16) + xf, ny = (y << 16) + yf;
    nx += vx;
    ny += vy;
    x = nx >> 16;
    y = ny >> 16;
    xf = nx;
    yf = ny;
    baseScaleY = baseScaleX = owner->baseScaleX;
    s32 s = owner->scaleX;
    if (s != scaleX) {
        x = Unscale(WorldX(), s);
        y = Unscale(WorldY(), s);
    }
    PlainScaleX(this) = s;
    PlainScaleY(this) = s;
    Update();
}
void PlayerBird::Near() {
    s32 off = owner->flipX ? 0x14 : -0x14;
    s16 px = owner->X() + off;
    s32 oy = (u16)owner->Box().t;
    s16 py = owner->Y() + oy - 10;
    s16 dx, dy;
    if (x < px) dx = px - x; else dx = x - px;
    if (py > y) dy = py - y; else dy = y - py;
    if (dx > 30 || dy > 30) SetTick((TickFn)&PlayerBird::Chase);
    SetBaseScale(owner->baseScaleX);
    s32 s = owner->scaleX;
    PlainScaleX(this) = s;
    PlainScaleY(this) = s;
    Update();
}

s32 PlayerBird::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}
/* Called without a bird too. On the PlayStation that writes to address 0,
 * which is harmless there. */
void PlayerBird::Leave() {
#ifdef TARGET_PC
    if (!this) return;
#endif
    show = 0;
}
void PlayerBird::Come(u8 quiet) {
    this->quiet = quiet;
    show = 1;
}
void PlayerBird::Rest() {
    SetEvent(0);
    SetSprite(SPR_OBJECT_FLIGHTY_BIRD_FLY, 1);
    if (!shown) SetAnimating(0);
}
void PlayerBird::Turn() {
    SetFlipX(2);
    SetEvent((EventFn)&PlayerBird::OnEvent);
    SetSprite(SPR_OBJECT_FLIGHTY_BIRD_TURN, 1);
    if (!shown) SetAnimating(0);
    QueueState((TickFn)&PlayerBird::Rest);
}
void PlayerBird::Flap() {
    SetEvent((EventFn)&PlayerBird::OnEvent);
    SetSprite(SPR_OBJECT_FLIGHTY_BIRD_LET_GO, 1);
    if (!shown) SetAnimating(0);
    QueueState((TickFn)&PlayerBird::Rest);
}

