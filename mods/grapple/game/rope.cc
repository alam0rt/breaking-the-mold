/*
 * A rope with a hook, and Klaymen swinging on it. See include/rope.h.
 *
 * He holds it with his hands; everything here is about that point ("grip"), in
 * pixels of the level. While he swings, the original's movement is not used at
 * all. When he lets go it is, but he may tumble, bounce and roll.
 *
 * It catches only on the hooks in the scenery of SCIE (include/hooks.inc).
 * What keeps the rope from going through is the wall tile; floors that can be
 * jumped through from below let it through as well.
 */
#include "player.hh"
#include "player_parts.hh"
#include "asset_names.hh"
#include "resident_seqs.hh"
#include "screen.hh"
#include "rope.h"

extern "C" void *malloc(u32 size);
extern "C" void free(void *p);
extern "C" void *memcpy(void *to, const void *from, u32 size);
extern "C" float sinf(float v);
extern "C" float cosf(float v);
extern "C" float sqrtf(float v);
extern "C" float atan2f(float y, float x);
extern "C" char *getenv(const char *name);
extern "C" void port_log(const char *format, ...);

#define PI 3.14159265f
#define GRAVITY 0.42f           /* a little more than when he falls: 0.31 */
#define PUMP 0.085f             /* left and right */
#define AIR 0.9985f             /* what is left of the speed after a quarter of a frame */
#define FASTEST 11.0f
#define REEL 2.6f               /* pixels a frame */
#define SHORTEST 34.0f
#define SHOT 24.0f              /* pixels a frame */
#define TUMBLES 6.5f            /* letting go faster than this */
#define KICKS 4.0f              /* faster than this he knocks enemies down */

enum {
    WALL = 0x65,
    IS_ROPE = 0xC3,                     /* in SpriteContext::ghost */
    ROPE_Z = 0x400,                     /* between him and his hands on the rope */
    GRIP = 44, MIDDLE = 30, CURLED = 11, /* pixels above his feet */
    MOST_BENDS = 12, MOST_QUADS = 512,
    GRACE = 14                          /* frames until he can land again */
};
enum { NO_ROPE, FLIES, HOLDS, COMES_BACK };

static float Abs(float v) { return v < 0 ? -v : v; }
static s16 Round(float v) { return (s16)(v < 0 ? v - 0.5f : v + 0.5f); }
static float Length(float x, float y) { return sqrtf(x * x + y * y); }

struct Spot { float x, y; };
static struct HookPlace { s16 stage, x, y; } hooks[] = {
#include "hooks.inc"
};
#define HOOKS ((s32)(sizeof hooks / sizeof *hooks))

static struct {
    Player *who;
    u8 ready;                           /* he was made with room for the climbing pictures */
    u8 mode, righting, bounces;
    s32 catches, aimed;                 /* hooks; -1 = none */
    Spot tip, dir;                      /* the hook while it flies */
    float out;                          /* how far it flew */
    Spot bend[MOST_BENDS]; s8 side[MOST_BENDS]; s32 bends;  /* the first is the hook */
    float length;                       /* from the last bend to his hands */
    float reelIn;                       /* so much shorter by itself: off the ground */
    Spot grip, v, last, moved;
    float turn, spin;                   /* radians, clockwise */
    float roll;                         /* speed on the ground */
    s32 grace, bumped;                  /* frames */
} rope;

/* ---- the pictures that only one level has --------------------------------- */

static struct Loan { u32 id; u8 *file; } loans[] = {
    { SPR_KLAY_CLIMB_POLE_IDLE }, { SPR_KLAY_CLIMB_POLE_UP }, { SPR_KLAY_CLIMB_POLE_DOWN },
    { SPR_KLAY_CLIMB_POLE_IDLE_TACK_ON }, { SPR_KLAY_CLIMB_POLE_UP_TACK_ON }, { SPR_KLAY_CLIMB_POLE_DOWN_TACK_ON },
    { SPR_KLAY_RUN_TRIP_STUNNED }, { SPR_KLAY_RUN_TRIP_GET_UP },
};
#define LOANS ((s32)(sizeof loans / sizeof *loans))

struct Part { u32 number, size, offset; };
struct PartList { u32 count; Part parts[1]; };

static s32 Missing() {
    s32 n = 0;
    for (s32 i = 0; i < LOANS; i++) if (!loans[i].file) n++;
    return n;
}
/* Keeps copies of the sprites that are in this piece of a level's file. */
static void Borrow(u16 sector, u16 sectors) {
    if (!sectors || !Missing()) return;
    u8 *data = (u8 *)malloc(sectors * 2048);
    if (!data) return;
    if (g_pGameState->level.read(sector, sectors, data)) {
        PartList *all = (PartList *)data;
        for (u32 i = 0; i < (all->count & 0xFFFF); i++) {
            if (all->parts[i].number != 600) continue;
            PartList *sprites = (PartList *)(data + all->parts[i].offset);
            for (u32 k = 0; k < sprites->count; k++) for (s32 n = 0; n < LOANS; n++) {
                Part *p = &sprites->parts[k];
                if (loans[n].id != p->number || loans[n].file) continue;
                loans[n].file = (u8 *)malloc(p->size);
                if (loans[n].file) memcpy(loans[n].file, (u8 *)sprites + p->offset, p->size);
            }
        }
    }
    free(data);
}
/* From the disc of the player: climbing is only in the file of EGGS. */
static u8 Borrowed() {
    static u8 tried;
    if (!tried) {
        tried = 1;
        Header *h = g_pGameState->level.header;
        for (s32 i = 0; i < 26; i++) {
            LevelEntry *l = &h->levels[i];
            if (l->id[0] != 'E' || l->id[1] != 'G' || l->id[2] != 'G' || l->id[3] != 'S') continue;
            Borrow(l->sector, l->sectors);
            for (s32 k = 0; k < l->stages && k < 7; k++) {
                Borrow(l->secondSector[k], l->secondSectors[k]);
                Borrow(l->stageSector[k], l->stageSectors[k]);
            }
        }
        port_log("rope: %d of %d pictures found", LOANS - Missing(), LOANS);
    }
    return !Missing();
}

static u8 Here() {
    if (!rope_wanted() || !g_pGameState || g_pGameState->demo) return 0;
    char *id = g_pGameState->level.header ? g_pGameState->level.Id() : 0;
    return id && id[0] == 'S' && id[1] == 'C' && id[2] == 'I' && id[3] == 'E';
}

/* He is made with room for the biggest picture there is; served tells whether these were among them. */
static u8 served;
extern "C" void *rope_sprite(unsigned id, void *file) {
    if (file) return file;
    for (s32 i = 0; i < LOANS; i++) if (loans[i].id == id) {
        if (!Here() || !Borrowed()) return 0;
        if (id == SPR_KLAY_CLIMB_POLE_UP) served = 1;
        return loans[i].file;
    }
    return 0;
}

/* ---- what is in the way --------------------------------------------------- */

static float Scale() { return rope.who->scaleX / 65536.0f; }
static u8 IsWall(float x, float y) { return g_pGameState->TileAt((s16)x, (s16)y) == WALL; }

/* Can the rope be there? Not looked at close to either end. */
static u8 Free(Spot a, Spot b, float skipA, float skipB) {
    float dx = b.x - a.x, dy = b.y - a.y, far = Length(dx, dy);
    for (float d = skipA; d < far - skipB; d += 3) if (IsWall(a.x + dx * d / far, a.y + dy * d / far)) return 0;
    return 1;
}
/* Is there room for him? */
static u8 Fits(Spot g) {
    float s = Scale();
    for (s32 up = -14; up <= 42; up += 14) if (IsWall(g.x - 9 * s, g.y + up * s) || IsWall(g.x + 9 * s, g.y + up * s)) return 0;
    return 1;
}
static float Cross(Spot a, Spot b, Spot c) { return (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x); }

/* The rope goes round corners, and comes off them again. */
static void Bend() {
    if (rope.bends > 1) {
        Spot *b = &rope.bend[rope.bends - 1];
        float side = Cross(b[-1], b[0], rope.grip);
        if (side * rope.side[rope.bends - 1] < 0) {
            rope.length += Length(b[0].x - b[-1].x, b[0].y - b[-1].y);
            rope.bends--;
        }
    }
    Spot from = rope.bend[rope.bends - 1];
    float skip = rope.bends > 1 ? 3 : 24;
    if (rope.bends == MOST_BENDS || Free(from, rope.grip, skip, 4)) return;
    float dx = rope.grip.x - from.x, dy = rope.grip.y - from.y, far = Length(dx, dy), best = 1e9f;
    Spot corner = from;
    for (float d = skip; d < far; d += 3) {
        float x = from.x + dx * d / far, y = from.y + dy * d / far;
        if (!IsWall(x, y)) continue;
        for (s32 k = 0; k < 4; k++) {
            Spot c;
            c.x = ((s32)x & ~15) + (k & 1 ? 17 : -2);
            c.y = ((s32)y & ~15) + (k & 2 ? 17 : -2);
            float way = Length(c.x - from.x, c.y - from.y) + Length(rope.grip.x - c.x, rope.grip.y - c.y);
            if (way < best && !IsWall(c.x, c.y) && Free(from, c, skip, 2)) { best = way; corner = c; }
        }
        break;
    }
    if (best > 1e8f) return;
    float piece = Length(corner.x - from.x, corner.y - from.y);
    if (piece < 4 || rope.length - piece < 12) return;
    rope.length -= piece;
    rope.bend[rope.bends] = corner;
    rope.side[rope.bends] = Cross(from, corner, rope.grip) < 0 ? -1 : 1;
    rope.bends++;
}

/* ---- his states ----------------------------------------------------------- */

struct RopePlayer : Player {
    void Swing();
    void SwingInput();
    void SwingMove();
    void SwingDone();
    void Tumble();
    void TumbleInput();
    void TumbleMove();
    void Roll();
    void RollInput();
    void RollMove();
    s32 OnSwing(u16 ev, s32 arg, Entity *from);
    void Upright() { rotation = 0; }
};
#define ROPE(f) ((TickFn)&RopePlayer::f)

static u8 Tracing() {
    static s32 on = -1;
    if (on < 0) on = getenv("PORT_TRACE_PLAYER") != 0;
    return on;
}
static void Note(const char *what) {
    if (Tracing()) port_log("rope %s at %d,%d speed %d turn %d length %d bends %d frame %d", what, (s32)rope.grip.x, (s32)rope.grip.y,
        (s32)(Length(rope.v.x, rope.v.y) * 100), (s32)(rope.turn * 100), (s32)rope.length, rope.bends, g_pGameState->frame);
}
static void SetTurn(Player *p) {
    s32 a = (s32)(rope.turn * 4096 / (2 * PI)) & 0xFFF;
    p->rotation = a ? a : 1;
}
/* -PI .. PI */
static float Wrap(float a) {
    while (a > PI) a -= 2 * PI;
    while (a < -PI) a += 2 * PI;
    return a;
}
static Spot GripOf(Player *p) {
    Spot g;
    g.x = p->WorldX();
    g.y = p->WorldY() - GRIP * Scale();
    return g;
}
static void Show(Player *p, u32 image) { if (p->spriteId != image) p->SetSprite(image, 1); }

/* Off the rope, with the speed that he has. */
static void LetGo(Player *p, float up) {
    float s = Scale(), fast = Length(rope.v.x, rope.v.y);
    rope.tip = rope.bend[0];
    rope.mode = COMES_BACK;
    rope.turn = Wrap(rope.turn);
    Note("let go");
    u8 tumbles = fast > TUMBLES;
    if (tumbles) {
        /* He keeps turning the way the rope turned him, only faster: he is shorter than it is. */
        rope.spin = rope.spin * 2.2f;
        if (rope.spin > 0.34f) rope.spin = 0.34f;
        if (rope.spin < -0.34f) rope.spin = -0.34f;
        rope.bounces = 0;
        p->SetState(ROPE(Tumble));
    } else {
        rope.righting = 1;
        p->SetState((TickFn)&Player::Fall);
    }
    float vy = rope.v.y - up;
    if (vy < -9) vy = -9;
    p->carryX = (s32)(rope.v.x / s * 65536);
    p->velY = (s32)(vy / s * 65536);
    p->velX = 0;
}

static void Catch(Player *p) {
    rope.bend[0].x = hooks[rope.catches].x;
    rope.bend[0].y = hooks[rope.catches].y;
    rope.bends = 1;
    rope.grip = GripOf(p);
    rope.length = Length(rope.bend[0].x - rope.grip.x, rope.bend[0].y - rope.grip.y);
    u8 stood = p->input != (TickFn)&Player::AirInput && p->input != (TickFn)&Player::JumpInput && p->state != ROPE(Tumble);
    rope.v = rope.moved;
    if (rope.v.y > 6) rope.v.y = 6;
    rope.reelIn = stood ? 40 : 8;
    if (rope.reelIn > rope.length * 0.3f) rope.reelIn = rope.length * 0.3f;
    if (rope.reelIn > rope.length - SHORTEST) rope.reelIn = rope.length > SHORTEST ? rope.length - SHORTEST : 0;
    rope.grace = stood ? GRACE + 10 : GRACE;
    rope.mode = HOLDS;
    if (p->plat) LeavePlatform(p);
    if (stood) p->y -= 3;
    p->Play(FX_KLAY_LAND);
    rope.turn = p->state == ROPE(Tumble) ? Wrap(rope.turn) : 0;
    Note("catches");
    p->SetState(ROPE(Swing));
}

void RopePlayer::Swing() {
    isShooting = 0;
    shotQueued = 0;
    carryX = velX = velY = cushion = 0;
    g_pGameState->bouncing = 1;
    rope.righting = 0;
    SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&RopePlayer::OnSwing, ROPE(SwingInput), ROPE(SwingMove));
    SetSprite(SPR_KLAY_CLIMB_POLE_IDLE, 1);
    if (!poleFront) {
        poleFront = new PoleFront(this);
        g_pGameState->Add(poleFront);
    }
    SetOnExit(ROPE(SwingDone));
}
void RopePlayer::SwingDone() {
    DropPoleFront();
    ClearBounceFlag();
    rotation = 0;
}
/* His feet go first. */
s32 RopePlayer::OnSwing(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_HURT && arg != 1 && arg != 2 && Length(rope.v.x, rope.v.y) > KICKS) {
        from->Send(EV_SHOT, 0, this);
        rope.v.x *= 0.6f;
        rope.v.y *= 0.6f;
        Note("kick");
        return 0;
    }
    if (ev == EV_STOMPED) return 0;
    return OnAirEvent(ev, arg, from);
}

void RopePlayer::SwingInput() {
    if (PressedShoulder(this)) Play(FX_BUTTON_BUZZER);
    if (pInput->pressed & jumpButton) LetGo(this, rope.v.y > -3 ? 3.0f : 1.5f);
}
void RopePlayer::SwingMove() {
    float s = Scale(), quarter = 0.25f, before = rope.turn;
    s32 way = pInput->held & PADLright ? 1 : pInput->held & PADLleft ? -1 : 0;
    float reel = pInput->held & PADLup ? -REEL : pInput->held & PADLdown ? REEL : 0;
    if (rope.reelIn > 0) { reel = -4; rope.reelIn -= 4; }
    float all = rope.length, most = rope_reach();
    for (s32 i = 1; i < rope.bends; i++) all += Length(rope.bend[i].x - rope.bend[i - 1].x, rope.bend[i].y - rope.bend[i - 1].y);
    if (reel < 0 && rope.length <= SHORTEST) reel = 0;
    if (reel > 0 && all >= most) reel = 0;
    for (s32 step = 0; step < 4; step++) {
        Spot b = rope.bend[rope.bends - 1], old = rope.grip, g;
        float dx = rope.grip.x - b.x, dy = rope.grip.y - b.y, far = Length(dx, dy) + 0.01f;
        dx /= far;
        dy /= far;
        /* Along the way he goes, and only below the hook: he cannot wind himself up. */
        if (way && dy > 0.1f) { rope.v.x += PUMP * quarter * way * dy; rope.v.y -= PUMP * quarter * way * dx; }
        rope.v.y += GRAVITY * quarter;
        rope.v.x *= AIR;
        rope.v.y *= AIR;
        float shorter = rope.length;
        rope.length += reel * quarter;
        /* A shorter rope swings faster. */
        float along = rope.v.x * dx + rope.v.y * dy, sx = rope.v.x - along * dx, sy = rope.v.y - along * dy;
        if (reel < 0) { sx *= shorter / rope.length; sy *= shorter / rope.length; }
        rope.v.x = sx + along * dx;
        rope.v.y = sy + along * dy;
        g.x = old.x + rope.v.x * quarter;
        g.y = old.y + rope.v.y * quarter;
        dx = g.x - b.x;
        dy = g.y - b.y;
        far = Length(dx, dy) + 0.01f;
        if (far > rope.length) {
            dx /= far;
            dy /= far;
            g.x = b.x + dx * rope.length;
            g.y = b.y + dy * rope.length;
            along = rope.v.x * dx + rope.v.y * dy;
            if (along > reel) { rope.v.x -= (along - reel) * dx; rope.v.y -= (along - reel) * dy; }
        }
        far = Length(rope.v.x, rope.v.y);
        if (far > FASTEST) { rope.v.x *= FASTEST / far; rope.v.y *= FASTEST / far; }
        if (Fits(g) || !Fits(old)) rope.grip = g;
        else {
            /* Off the wall with his feet. */
            if (far > 3 && !rope.bumped) { Play(FX_KLAY_LAND); Note("wall"); rope.bumped = 15; }
            rope.length = shorter;
            rope.reelIn = 0;
            Spot side = old, high = old;
            side.x = g.x;
            high.y = g.y;
            if (!Fits(side)) rope.v.x *= -0.55f;
            if (!Fits(high)) rope.v.y *= -0.4f;
            if (Fits(side) && Fits(high)) { rope.v.x *= -0.5f; rope.v.y *= -0.5f; }
        }
        Bend();
    }
    Spot b = rope.bend[rope.bends - 1];
    float to = atan2f(b.x - rope.grip.x, rope.grip.y - b.y);
    rope.turn += Wrap(to - rope.turn) * (rope.grace > 0 ? 0.3f : 0.8f);
    rope.turn = Wrap(rope.turn);
    rope.spin = rope.spin * 0.6f + Wrap(rope.turn - before) * 0.4f;
    SetTurn(this);
    if (way) flipX = way < 0;
    Show(this, reel < 0 ? SPR_KLAY_CLIMB_POLE_UP : reel > 0 ? SPR_KLAY_CLIMB_POLE_DOWN : SPR_KLAY_CLIMB_POLE_IDLE);
    x = Round(rope.grip.x / s);
    y = Round(rope.grip.y / s + GRIP);
    xf = yf = 0;
    /* Enemies ask for these. */
    velY = (s32)(rope.v.y / s * 65536);
    if (rope.grace) rope.grace--;
    if (rope.bumped) rope.bumped--;
    if (g_pGameState->frame % 10 == 0) Note("swings");
    u8 tile = TileAt(x, y);
    if (Lethal(this, &tile)) {
        rope.tip = rope.bend[0];
        rope.mode = COMES_BACK;
        HitTile(tile);
        return;
    }
    if (y > Unscale(g_pGameState->levelBottom, scaleY)) { LetGo(this, 0); return; }
    /* His feet reach the ground: he stands or runs on. */
    if (!rope.grace && rope.v.y >= 0 && ((IsSolid(tile) && y >= GroundY(tile, x, y) && y < GroundY(tile, x, y) + 10) || (tile == WALL && Fits(rope.grip)))) {
        rope.tip = rope.bend[0];
        rope.mode = COMES_BACK;
        Note("feet on the ground");
        s32 along = (s32)(rope.v.x / s * 65536);
        if (IsSolid(tile)) y = GroundY(tile, x, y) - 2;
        SetState((TickFn)&Player::Fall);
        carryX = along;
        velY = 0x10000;
    }
}

/* ---- tumbling ------------------------------------------------------------- */

void RopePlayer::Tumble() {
    if (plat) LeavePlatform(this);
    velX = cushion = 0;
    jumpBuffer = jumpHold = landingTimer = bounceLock = 0;
    rope.righting = 0;
    g_pGameState->bouncing = 1;
    SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEvent, ROPE(TumbleInput), ROPE(TumbleMove));
    SetSprite(SPR_KLAY_HURT_NORMAL, 1);
    SetAnimating(0);
    SetFrame(3);
    SetTurn(this);
    SetOnExit(ROPE(Upright));
}
/* Jump, in time, and he lands on his feet. */
void RopePlayer::TumbleInput() {
    if (PressedShoulder(this)) Play(FX_BUTTON_BUZZER);
    if (pInput->held & PADLright) carryX += 0x1800;
    else if (pInput->held & PADLleft) carryX -= 0x1800;
    if (pInput->pressed & jumpButton) {
        s32 along = carryX, down = velY;
        Note("rights himself");
        SetState((TickFn)&Player::Fall);
        carryX = along;
        velY = down;
        rope.righting = 1;
        rope.turn = Wrap(rope.turn);
    }
}
static u8 Landed(Player *p) {
    return p->state == (TickFn)&Player::Land || p->state == (TickFn)&Player::Run || p->state == (TickFn)&Player::LandFromRide;
}
void RopePlayer::TumbleMove() {
    s32 along = carryX, down = velY;
    rope.turn = Wrap(rope.turn + rope.spin);
    rope.spin *= 0.997f;
    SetTurn(this);
    /* AirMove slows him down more than suits a flight like this. */
    if (carryX > 0x8000) carryX += 0x3000;
    else if (carryX < -0x8000) carryX -= 0x3000;
    AirMove();
    if (state == ROPE(Tumble)) {
        if (!carryX && (along > 0x10000 || along < -0x10000)) {
            carryX = -along / 2;
            rope.spin *= -0.8f;
            Play(FX_KLAY_LAND);
        }
        return;
    }
    /* His head hit something: that only stops him rising. */
    if (state == (TickFn)&Player::Fall) {
        SetState(ROPE(Tumble));
        carryX = along;
        velY = 0;
        rope.spin *= -0.6f;
        return;
    }
    if (!Landed(this)) return;
    float lies = Abs(rope.turn);
    if (plat || (lies < 0.6f && down < 0x78000)) {
        Note("lands on his feet");
        return;
    }
    if (down > 0x44000 && rope.bounces < 3) {
        rope.bounces++;
        Note("bounces");
        y -= 2;
        SetState(ROPE(Tumble));
        velY = -(down / 256 * 105);
        carryX = along / 4 * 3;
        rope.spin = (along < 0 ? -0.10f : 0.10f) + carryX / 65536.0f * 0.03f;
        Play(FX_KLAY_BOINK);
        ShowDust(0);
        return;
    }
    rope.roll = along / 65536.0f;
    SetState(ROPE(Roll));
}
/* Curled up, over the ground. */
void RopePlayer::Roll() {
    Note("rolls");
    velX = velY = cushion = 0;
    SetHandlers(this, (TickFn)&Player::Tick, (EventFn)&Player::OnEvent, ROPE(RollInput), ROPE(RollMove));
    SetSprite(SPR_KLAY_DUCK_IDLE, 1);
    SetAnimating(0);
    SetTurn(this);
    SetOnExit(ROPE(Upright));
}
void RopePlayer::RollInput() {
    if ((pInput->pressed & jumpButton) && HasHeadroom(this)) SetState((TickFn)&Player::Jump);
}
void RopePlayer::RollMove() {
    float was = rope.roll;
    rope.roll *= 0.985f;
    rope.roll += rope.roll < 0 ? 0.05f : -0.05f;
    if (Abs(rope.roll) < 0.6f) {
        Note("lies on his head");
        SetState((TickFn)&Player::Stunned);
        loops = 1;
        return;
    }
    flipX = rope.roll < 0;
    stepX = (s32)(Abs(rope.roll) * 65536);
    stepY = 0;
    rope.turn = Wrap(rope.turn + rope.roll / 16);
    SetTurn(this);
    if ((g_pGameState->frame & 7) == 0) ShowDust(0);
    GroundMove();
    if (state == (TickFn)&Player::PushWall) {
        rope.roll = -was / 2;
        Play(FX_KLAY_LAND);
        SetState(ROPE(Roll));
    } else if (state == (TickFn)&Player::Fall) {
        SetState(ROPE(Tumble));
        carryX = (s32)(was * 65536);
        velY = 0;
        rope.spin = was / 20;
    }
}

/* ---- throwing it ---------------------------------------------------------- */

/* The one of the four that does not jump, shoot or run. */
static u16 HookButton() {
    u16 left = PADRany & ~(jumpButton | shootButton | runButton);
    return left & -left;
}
static u8 CanThrow(Player *p) {
    return p->input && !p->dying && !p->drifting && !p->headBody && !p->levelExit && g_pGameState->subject == p
        && (!p->poleFront || rope.mode == HOLDS);
}
/* Where he wants it to go: the way that is held, else the way he looks; always rather up. */
static Spot Aim(Player *p) {
    Spot d;
    d.x = p->flipX ? -0.6f : 0.6f;
    d.y = -0.8f;
    u16 held = p->pInput->held;
    if (held & PADLright) d.x = 0.8f;
    else if (held & PADLleft) d.x = -0.8f;
    else if (held & PADLup) d.x = 0;
    if (held & (PADLright | PADLleft)) d.y = held & PADLup ? -0.8f : -0.6f;
    float n = Length(d.x, d.y);
    d.x /= n;
    d.y /= n;
    return d;
}
static s32 Find(Player *p) {
    Spot g = rope.grip, d = Aim(p);
    s32 best = -1, stage = StageIndex(g_pGameState), reach = rope_reach();
    float least = 1e9f;
    for (s32 i = 0; i < HOOKS; i++) {
        HookPlace *h = &hooks[i];
        if (h->stage != stage) continue;
        float dx = h->x - g.x, dy = h->y - g.y;
        if (dx > reach || dx < -reach || dy > -10 || dy < -reach) continue;
        /* Not the ornament that he hangs from already. */
        if (rope.mode == HOLDS && Length(h->x - rope.bend[0].x, h->y - rope.bend[0].y) < 40) continue;
        float far = Length(dx, dy);
        if (far > reach || far < SHORTEST) continue;
        float fits = (dx * d.x + dy * d.y) / far;
        if (fits < 0.25f) continue;
        Spot at;
        at.x = h->x;
        at.y = h->y;
        float cost = (far + 60) * (1.7f - fits);
        if (cost < least && Free(g, at, 4, 24)) { least = cost; best = i; }
    }
    return best;
}
static void Throw(Player *p) {
    rope.catches = rope.aimed;
    rope.dir = Aim(p);
    rope.tip = rope.grip;
    rope.out = 0;
    rope.mode = FLIES;
    p->Play(FX_SKULL_SHOOT_COCKING_01);
    Note(rope.catches < 0 ? "thrown at nothing" : "thrown");
}

extern "C" void rope_tick(void *player) {
    Player *p = (Player *)player;
    if (p != g_pGameState->player) return;
    if (p != rope.who) {
        rope.who = p;
        rope.ready = served;
        served = 0;
        rope.mode = NO_ROPE;
        rope.righting = 0;
        rope.last = GripOf(p);
        /* For tests: where he starts, "x,y" in pixels of the level. */
        char *at = getenv("PORT_ROPE_AT");
        if (at) port_log("rope: stage %d, %d by %d", StageIndex(g_pGameState), g_pGameState->levelRight, g_pGameState->levelBottom);
        if (at) {
            s32 v[2] = { 0, 0 }, n = 0;
            for (; *at; at++) if (*at == ',') n = 1; else v[n] = v[n] * 10 + *at - '0';
            p->x = Unscale(v[0], p->scaleX);
            p->y = Unscale(v[1], p->scaleY);
            p->SetState((TickFn)&Player::Fall);
            g_pGameState->camX = v[0] - 160;
            g_pGameState->camY = v[1] - 160;
        }
    }
    rope.aimed = -1;
    if (!rope.ready || !Here()) {
        if (rope.mode == HOLDS && p->state == ROPE(Swing)) p->SetState((TickFn)&Player::Fall);
        rope.mode = NO_ROPE;
        return;
    }
    Spot now = GripOf(p);
    if (p->state != ROPE(Swing)) {
        rope.moved.x = now.x - rope.last.x;
        rope.moved.y = now.y - rope.last.y;
        if (Length(rope.moved.x, rope.moved.y) > 16) rope.moved.x = rope.moved.y = 0;
        rope.grip = now;
        /* Something else took him off it. */
        if (rope.mode == HOLDS) { rope.tip = rope.bend[0]; rope.mode = COMES_BACK; }
    }
    rope.last = now;
    if (rope.righting) {
        rope.turn *= 0.72f;
        if (Abs(rope.turn) < 0.05f || (p->state != (TickFn)&Player::Fall && p->input != (TickFn)&Player::AirInput)) {
            rope.righting = 0;
            p->rotation = 0;
        } else SetTurn(p);
    }
    u8 can = CanThrow(p);
    if (can && rope.mode != FLIES) {
        rope.aimed = Find(p);
        if (p->pInput->pressed & HookButton()) {
            /* From one hook to the next: he only lets go if there is one. */
            if (rope.mode == HOLDS) {
                s32 next = rope.aimed;
                LetGo(p, 0);
                rope.aimed = next;
                if (next >= 0) Throw(p);
            } else Throw(p);
        }
    }
    if (rope.mode == FLIES) {
        if (!can) { rope.mode = COMES_BACK; return; }
        Spot to = rope.tip;
        float reach = rope.catches < 0 ? 150 : rope_reach() + 40, far = 1e9f;
        if (rope.catches >= 0) {
            rope.dir.x = hooks[rope.catches].x - rope.tip.x;
            rope.dir.y = hooks[rope.catches].y - rope.tip.y;
            far = Length(rope.dir.x, rope.dir.y);
            if (far <= SHOT) { Catch(p); return; }
            rope.dir.x /= far;
            rope.dir.y /= far;
        }
        to.x += rope.dir.x * SHOT;
        to.y += rope.dir.y * SHOT;
        rope.out += SHOT;
        if (rope.out > reach || (far > 40 && !Free(rope.tip, to, 4, 0))) rope.mode = COMES_BACK;
        rope.tip = to;
    } else if (rope.mode == COMES_BACK) {
        float dx = rope.grip.x - rope.tip.x, dy = rope.grip.y - rope.tip.y, far = Length(dx, dy);
        if (far < 40) rope.mode = NO_ROPE;
        else { rope.tip.x += dx / far * 34; rope.tip.y += dy / far * 34; }
    }
}

/* ---- drawing -------------------------------------------------------------- */

/* The original turns a sprite about its feet. */
static void TurnAbout(Entity *e, float up) {
    if (!e || !e->ctx || !*(u16 *)&rope.who->rotation) return;
    e->ctx->angle = rope.who->rotation;
    e->ctx->pivotX = rope.who->WorldX() - g_pGameState->camX;
    e->ctx->pivotY = Round(rope.who->WorldY() - up * Scale()) - g_pGameState->camY;
}

static SpriteContext *layer;
static void KeepLayer() {
    if (layer) for (DrawNode *n = g_pGameState->drawing; n; n = n->next) if (n->item == layer && layer->ghost == IS_ROPE) return;
    layer = new SpriteContext(ROPE_Z);
    layer->ghost = IS_ROPE;
    g_pGameState->AddDrawing(layer);
}
extern "C" void rope_place() {
    Player *p = rope.who;
    if (!p || !rope.ready || p != g_pGameState->player || !Here()) return;
    if (p->state == ROPE(Swing)) {
        TurnAbout(p, GRIP);
        if (p->poleFront) {
            p->poleFront->x = p->x;
            p->poleFront->y = p->y;
            p->poleFront->Place();
            TurnAbout(p->poleFront, GRIP);
        }
    } else if (p->state == ROPE(Roll)) TurnAbout(p, CURLED);
    else if (p->state == ROPE(Tumble) || rope.righting) TurnAbout(p, MIDDLE);
    if (rope.mode != NO_ROPE || rope.aimed >= 0) KeepLayer();
    if (layer) {
        layer->drawX = -g_pGameState->camX;
        layer->drawY = -g_pGameState->camY;
    }
}

static struct { PolyF4 quads[MOST_QUADS]; s32 used; } shown[2];
static s32 buffer;

/* A line from a to b that is wide pixels wide; its ends can be moved along it for the look of a twisted rope. */
static void Line(Spot a, Spot b, float wide, float slant, u32 colour) {
    if (shown[buffer].used == MOST_QUADS) return;
    float dx = b.x - a.x, dy = b.y - a.y, far = Length(dx, dy);
    if (far < 0.1f) return;
    dx /= far;
    dy /= far;
    float nx = -dy * wide / 2, ny = dx * wide / 2, cx = g_pGameState->camX, cy = g_pGameState->camY;
    PolyF4 *p = &shown[buffer].quads[shown[buffer].used++];
    p->tag = 0x05000000;
    p->code = 0x28;
    p->r0 = colour >> 16;
    p->g0 = colour >> 8;
    p->b0 = colour;
    p->x0 = Round(a.x + nx + dx * slant - cx); p->y0 = Round(a.y + ny + dy * slant - cy);
    p->x1 = Round(b.x + nx + dx * slant - cx); p->y1 = Round(b.y + ny + dy * slant - cy);
    p->x2 = Round(a.x - nx - dx * slant - cx); p->y2 = Round(a.y - ny - dy * slant - cy);
    p->x3 = Round(b.x - nx - dx * slant - cx); p->y3 = Round(b.y - ny - dy * slant - cy);
    ADD(p);
}
/* What comes first is in front. The pieces are counted from the hook, so that each stays the same one
   from step to step (for the smooth-motion mod) and the stripes stay where they are on the rope. */
static void Cord(Spot a, Spot b, float wave) {
    float dx = b.x - a.x, dy = b.y - a.y, far = Length(dx, dy);
    s32 n = (s32)(far / 5) + 1;
    if (far < 1) return;
    for (s32 i = 0; i < n; i++) {
        float t0 = i * 5 / far, t1 = (i + 1) * 5 / far;
        if (t1 > 1) t1 = 1;
        if (t0 >= t1) break;
        float w0 = sinf(t0 * 9 + rope.out * 0.05f) * wave * sinf(t0 * PI), w1 = sinf(t1 * 9 + rope.out * 0.05f) * wave * sinf(t1 * PI);
        Spot u, v;
        u.x = a.x + dx * t0 - dy / far * w0; u.y = a.y + dy * t0 + dx / far * w0;
        v.x = a.x + dx * t1 - dy / far * w1; v.y = a.y + dy * t1 + dx / far * w1;
        Line(u, v, 2, 1.2f, i & 1 ? 0x8C6038 : 0xB08450);
        Line(u, v, 4, 0, 0x2A1A10);
    }
}
/* The hook: a ring, and two claws that point back along the rope. */
static void Claw(Spot at, float dx, float dy) {
    Spot a, b, c;
    for (s32 i = -1; i <= 1; i += 2) {
        a.x = at.x + dx * 4; a.y = at.y + dy * 4;
        b.x = at.x - dy * 5 * i; b.y = at.y + dx * 5 * i;
        c.x = b.x - dx * 4 + dy * i; c.y = b.y - dy * 4 - dx * i;
        Line(a, b, 2, 0, 0x9098A0);
        Line(b, c, 2, 0, 0xB8C0C8);
        Line(a, b, 4, 1, 0x18181C);
        Line(b, c, 4, 1, 0x18181C);
    }
}
/* Four corners round the hook that it would catch on. */
static void Mark(s32 hook) {
    float out = 9 + 1.5f * sinf(g_pGameState->frame * 0.2f);
    for (s32 i = 0; i < 4; i++) {
        s32 h = i & 1 ? 1 : -1, v = i & 2 ? 1 : -1;
        Spot a, b, c;
        a.x = hooks[hook].x + h * out; a.y = hooks[hook].y + v * out;
        b.x = a.x - h * 4; b.y = a.y;
        c.x = a.x; c.y = a.y - v * 4;
        Line(a, b, 2, 0, 0xE0C060);
        Line(a, c, 2, 0, 0xE0C060);
    }
}

extern "C" int rope_draw(void *context) {
    SpriteContext *c = (SpriteContext *)context;
    if (c->ghost != IS_ROPE) return 0;
    Player *p = rope.who;
    if (c != layer || !p || !rope.ready || p != g_pGameState->player || !Here()) return 1;
    buffer = SCREEN->buffer & 1;
    shown[buffer].used = 0;
    if (rope.mode == HOLDS) {
        float s = Scale();
        Spot feet = rope.grip, end = rope.bend[rope.bends - 1];
        /* It goes on below his hands, past his feet. */
        feet.x -= sinf(rope.turn) * (GRIP + 8) * s;
        feet.y += cosf(rope.turn) * (GRIP + 8) * s;
        Claw(rope.bend[0], 0, -1);
        Cord(rope.grip, feet, 0);
        for (s32 i = 1; i < rope.bends; i++) Cord(rope.bend[i - 1], rope.bend[i], 0);
        Cord(end, rope.grip, 0);
    } else if (rope.mode != NO_ROPE) {
        float dx = rope.tip.x - rope.grip.x, dy = rope.tip.y - rope.grip.y, far = Length(dx, dy) + 0.01f;
        Claw(rope.tip, dx / far, dy / far);
        Cord(rope.tip, rope.grip, rope.mode == FLIES ? 5 : 9);
    }
    if (rope.aimed >= 0) Mark(rope.aimed);
    return 1;
}
