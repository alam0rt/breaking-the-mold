/*
 * Everything that is thrown or shot, by the player, the enemies and the
 * bosses, and the tables for aiming it.
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "shot.hh"
#include "cues.hh"
#include "player.hh"
#include "screen.hh"
#include "enemy.hh"
#include "boss.hh"

extern "C" s32 csqrt(s32 x);
extern "C" {
s32 csqrt(s32 v);
}
#define Abs __builtin_abs
u32 badDogSprites[] asm("D_8009BBC8") = {
    SPR_BAD_DOG_SHOT, SPR_BAD_DOG_BITE, SPR_BAD_DOG_IDLE, SPR_BAD_DOG_SHOT_2, SPR_BAD_DOG_SHOT_3,
    0
};
u32 phoenixSprites[] asm("D_8009BBE0") = { SPR_PROJECTILE_PHOENIX_FLY, SPR_PROJECTILE_PHOENIX_TURN, 0 };
u32 roundBallSprites[] asm("D_8009BBEC") = {
    SPR_BOSS_JOEHEAD_EYEBALLS, SPR_BOSS_JOEHEAD_EYE_ROLL, SPR_BOSS_JOEHEAD_EYEBALLS_FALL, 0
};
u32 timedShotSprites[] asm("D_8009BBFC") = { 0x987140d0u, SPR_UNNAMED_SHOT_END, 0 };
Point shotArc[] asm("D_8009BC08") = {
    {1, 0}, {1, -6}, {2, -11}, {1, -17}, {1, -22}, {-1, -24}, {-3, -26}, {-6, -27}, {-8, -28},
    {-10, -28}, {-12, -27}, {-14, -26}, {-17, -25}, {-18, -23}, {-19, -20}, {-20, -18}, {-21, -16},
    {-21, -13}, {-21, -10}, {-20, -7}, {-20, -4}, {-19, -2}, {-18, 1}, {-17, 3}, {-16, 6},
    {-15, 8}, {-14, 11}, {-12, 13}, {-11, 16}, {-9, 19}, {-7, 22}, {-3, 23}, {1, 25}, {4, 23},
    {7, 22}, {10, 19}, {12, 16}, {14, 13}, {16, 9}, {17, 5}, {17, 1}, {17, -3}, {17, -7},
    {16, -11}, {16, -15}, {15, -19}, {13, -24}, {12, -27}, {9, -32}, {6, -34}, {2, -37}, {-3, -39},
    {-8, -40}, {-13, -39}, {-18, -38}, {-22, -37}, {-28, -33}, {-32, -29}, {-34, -24}, {-36, -18},
    {-37, -12}, {-37, -5}, {-37, 0}, {-37, 5}, {-36, 11}, {-33, 16}, {-31, 22}, {-27, 26},
    {-23, 31}, {-17, 35}, {-10, 38}, {-3, 39}, {5, 38}, {13, 36}, {20, 33}, {27, 27}, {33, 21},
    {37, 13}, {40, 5}, {41, -4}, {41, -13}, {40, -21}, {38, -29}, {34, -37}, {29, -44}, {22, -49},
    {14, -54}, {6, -56}, {-2, -58}, {-10, -59}, {-19, -59}, {-27, -58}, {-34, -56}, {-41, -52},
    {-48, -47}, {-53, -42}, {-60, -36}, {-64, -29}, {-69, -20}, {-71, -11}, {-71, 0}, {-71, 9},
    {-69, 17}, {-67, 25}, {-63, 34}, {-57, 42}, {-50, 49}, {-43, 55}, {-34, 60}, {-23, 64},
    {-13, 66}, {-2, 67}, {9, 66}, {20, 64}, {30, 60}, {40, 56}, {47, 51}, {56, 43}, {62, 36},
    {70, 27}, {75, 18}, {79, 6}, {82, -4}, {82, -16}, {80, -27}, {77, -39}, {72, -51}, {66, -62},
    {56, -72}, {43, -82}, {29, -91}, {13, -98}, {-2, -102}, {-18, -104}, {-34, -104}, {-49, -100},
    {-65, -95}, {-78, -87}, {-89, -77}, {-99, -64}, {-108, -49}, {-116, -34}, {-121, -17},
    {-123, 2}, {-121, 23}, {-117, 42}, {-109, 62}, {-100, 78}, {-86, 96}, {-64, 110}, {-39, 123},
    {-14, 127}, {11, 128}, {33, 124}, {53, 118}, {72, 111}, {86, 101}, {105, 89}, {119, 74},
    {133, 57}, {142, 40}, {151, 13}, {156, -10}, {154, -34}, {149, -57}, {139, -80}, {124, -104},
    {105, -123}, {84, -138}, {65, -152}, {43, -163}, {16, -171}, {-11, -176}, {-37, -174},
    {-63, -168}, {-93, -154}, {-121, -136}, {-144, -115}, {-162, -93}, {-178, -68}, {-191, -38},
    {-197, -9}, {-201, 25}, {-194, 57}, {-183, 91}, {-157, 119}, {-129, 144}, {-99, 157},
    {-70, 168}, {-36, 173}, {-1, 176}, {34, 175}, {67, 170}, {97, 159}, {125, 145}, {148, 128},
    {170, 108}, {192, 73}, {208, 38}, {216, 2}
};
Point pathShotPoints[] asm("D_8009BF28") = {
    {1, 0}, {-2, -3}, {-5, -6}, {-8, -9}, {-11, -12}, {-15, -14}, {-18, -17}, {-22, -19},
    {-25, -22}, {-29, -24}, {-32, -26}, {-36, -28}, {-40, -30}, {-43, -32}, {-47, -34}, {-51, -35},
    {-55, -37}, {-59, -38}, {-63, -40}, {-67, -41}, {-71, -42}, {-75, -43}, {-79, -44}, {-83, -45},
    {-87, -45}, {-92, -46}, {-96, -47}, {-100, -47}, {-104, -47}, {-108, -47}, {-113, -47},
    {-117, -47}, {-121, -47}, {-125, -47}, {-129, -47}, {-134, -46}, {-138, -45}, {-142, -45},
    {-146, -44}, {-150, -43}, {-154, -42}, {-158, -41}, {-162, -40}, {-166, -38}, {-170, -37},
    {-174, -35}, {-178, -34}, {-182, -32}, {-186, -30}, {-189, -28}, {-193, -26}, {-197, -24},
    {-200, -22}, {-204, -19}, {-207, -17}, {-210, -14}, {-214, -12}, {-217, -9}, {-220, -6},
    {-223, -3}, {-226, 0}
};
u8 atanTable[] asm("D_8009C01C") = {
    0, 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 8, 8, 8, 9, 9, 9,
    9, 10, 10, 10, 11, 11, 11, 12, 12, 12, 12, 13, 13, 13, 14, 14, 14, 14, 15, 15, 15, 15, 16, 16,
    16, 17, 17, 17, 17, 18, 18, 18, 18, 19, 19, 19, 19, 20, 20, 20, 20, 21, 21, 21, 21, 22, 22, 22,
    22, 22, 23, 23, 23, 23, 24, 24, 24, 24, 24, 25, 25, 25, 25, 26, 26, 26, 26, 26, 27, 27, 27, 27,
    27, 27, 28, 28, 28, 28, 28, 29, 29, 29, 29, 29, 29, 30, 30, 30, 30, 30, 31, 31, 31, 31, 31, 31
};
u8 quarterSine[] asm("D_8009C09C") = {
    0, 6, 12, 18, 25, 31, 37, 43, 49, 56, 62, 68, 74, 80, 86, 92, 97, 103, 109, 115, 120, 126, 131,
    136, 142, 147, 152, 157, 162, 167, 171, 176, 181, 185, 189, 193, 197, 201, 205, 209, 212, 216,
    219, 222, 225, 228, 231, 234, 236, 238, 241, 243, 244, 246, 248, 249, 251, 252, 253, 254, 254,
    255, 255, 255
};
u32 fallShotSprites[] asm("D_8009C0DC") = { SPR_SKULL_DRIVEY_RUN_PROJECTILE, SPR_SKULL_DRIVEY_RUN_PROJECTILE_2, 0 };
u32 specialBallSprites[] asm("D_8009C0E8") = { SPR_OBJECT_BUBBLE_BOUNCE_RISE, SPR_OBJECT_BUBBLE_BOUNCE_BURST, 0 };

static inline s16 Sin(u8 a) {
    s16 r;
    u8 neg = 0;
    if (a >= 0x80) { a -= 0x80; neg = 1; }
    if (a == 0x40) r = 0x100;
    else if (a < 0x40) r = quarterSine[a];
    else r = quarterSine[0x80 - a];
    if (neg) r = -r;
    return r;
}
static inline void Turn(u8 *a, s16 d, s16 m) { if (d > 0) { if (d < m) m = d; *a += m; } else if (d < 0) { m = -m; if (d > m) m = d; *a += m; } }
static inline void UnscaleBounds(Entity *e, Rect *b) {
    b->l = Unscale(b->l, e->scaleX);
    b->r = Unscale(b->r, e->scaleX);
    b->t = Unscale(b->t, e->scaleY);
    b->b = Unscale(b->b, e->scaleY);
}
extern "C" {
}
struct DeathTrail : EntityBase { u8 p1C[0x6C]; DeathTrail(Entity *of); };
struct BouncyBall : Entity {
    s32 vy, vx; u8 left;                    /* 100, 104, 108 */
    void Move() asm("JoeHeadJoeApplyPhysicsWithBounce");
};

/* A full turn is 256; the result is in 1/256. */
extern "C" s16 Sine(u8 a) {
    u8 neg = 0;
    if (a >= 0x80) { a -= 0x80; neg = 1; }
    s16 r;
    if (a == 0x40) r = 0x100;
    else if (a < 0x40) r = quarterSine[a];
    else r = quarterSine[0x80 - a];
    if (neg) r = -r;
    return r;
}
extern "C" s16 Cosine(u8 a) { return Sine(a + 0x40); }
extern "C" u8 VectorToAngle(s16 dx, s16 dy) {
    u8 r;
    s32 ax = Abs(dx), ay = Abs(dy);
    if (ax >= ay) {
        if (ax == 0) r = 0;
        else r = atanTable[ay * 0x7F / ax];
    } else r = 0x3F - atanTable[ax * 0x7F / ay];
    if (dx < 0) {
        if (dy < 0) r += 0x80;
        else r = 0x7F - r;
    } else if (dy < 0) r = ~r;
    return r;
}
extern "C" s32 ScaleByCosine(u8 a, s16 v) { return (v * Sin(a + 0x40)) << 8; }
extern "C" s32 ScaleBySine(u8 a, s16 v) { return (v * Sin(a)) << 8; }
/* The same again; the original has both. */
extern "C" u8 VectorToAngle2(s16 dx, s16 dy) { return VectorToAngle(dx, dy); }
extern "C" s32 CalculateVectorMagnitude(s16 x, s16 y) { return (csqrt((x * x + y * y) << 12) << 4) >> 16; }
PlainShot::PlainShot(s16 px, s16 py, u8 left, s32 scale, u32 image) : Entity(image, 0x406, px, py, 0) {
    allocSize = 100;
    SetRender((TickFn)&PlainShot::Move);
    SetTick((TickFn)&PlainShot::Tick);
    SetFlipX(left);
    Resize(this, scale);
    ctx->SetBlend(1);
    if (tick) (this->*tick)();
}
void PlainShot::Tick() {
    Entity::Update();
    u8 tile = TileAt(x, y);
    if (IsOffScreen() || tile == 0x65) Remove(this);
    if (HitBox(4, EV_SHOT, 0)) Remove(this);
}
void PlainShot::Move() { if (flipX) x -= 10; else x += 10; }
Phoenix::Phoenix(s16 px, s16 py, u8 left, s32 scale) : Entity(phoenixSprites, 0x4B0, px, py) {
    allocSize = 300;
    flipX = left;
    SetRender((TickFn)&Phoenix::Move);
    SetTick((TickFn)&Phoenix::Tick);
    SetEvent((EventFn)&Phoenix::OnEvent);
    Resize(this, scale);
    target = 0;
    xf = 0;
    yf = 0;
    if (!left) {
        angle = 0x20;
        speed = 4;
    } else {
        angle = 0x60;
        speed = 4;
    }
    turning = 2;
    wander = 10;
    SetState((TickFn)&Phoenix::Fly);
    if (tick) (this->*tick)();
}
Phoenix::~Phoenix() { }
void Phoenix::Tick() {
    if (--wander == 0) {
        turning = rand() & 7;
        wander = (rand() & 0x1F) + 0x20;
    }
    Entity::Update();
    if (!target && IsOffScreen()) g_pGameState->Send(EV_REMOVE, 0, this);
    Entity *hit = (Entity *)HitBox(4, EV_SHOT, 0);
    if (hit && hit == target) g_pGameState->Send(EV_REMOVE, 0, this);
}

s32 Phoenix::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_GONE && from == target) target = 0;
    return 0;
}
s32 Phoenix::OnTurnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_GONE && from == target) target = 0;
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}
void Phoenix::Move() {
    s32 nx = (x << 16) + xf, ny = (y << 16) + yf;
    if (!target) FindTarget();
    if (target) {
        s16 d;
        if (turning == 0) d = -4;
        else if (turning == 1) d = 4;
        else {
            Rect b;
            target->GetScreenBox(&b);
            UnscaleBounds(this, &b);
            s16 cx = b.l + ((b.r - b.l) >> 1);
            s16 cy = b.t + ((b.b - b.t) >> 1);
            s16 at = VectorToAngle(cx - x, y - cy); u8 a = at;
            u8 cur = angle; d = a - cur; s16 o; if (a < cur) o = a + 0x100 - cur; else o = a - 0x100 - cur; if (Abs(o) < Abs(d)) d = o;
        }
        ::Turn(&angle, d, 4);
    }
    s32 vx = ScaleByCosine(angle, speed);
    if (vx < 0) { if (flipX != 1) SetState((TickFn)&Phoenix::Turn); }
    else if (flipX) SetState((TickFn)&Phoenix::Turn);
    nx += vx;
    ny -= ScaleBySine(angle, (s16)(speed) >> 1);
    x = nx >> 16;
    xf = nx;
    y = ny >> 16;
    yf = ny;
}
void Phoenix::FindTarget() {
    s16 best = 10000;
    target = 0;
    for (SolidNode *n = g_pGameState->solids; n; n = n->next) {
        Entity *t = n->item;
        if (t->mask & 4) {
            Rect b;
            t->GetScreenBox(&b);
            UnscaleBounds(this, &b);
            s16 dx = b.l + ((b.r - b.l) >> 1) - x;
            s16 dy = b.t + ((b.b - b.t) >> 1) - y;
            s16 d = (csqrt((dx * dx + dy * dy) << 12) << 4) >> 16;
            if (target == 0 || d < best) {
                target = t;
                best = d;
            }
        }
    }
    if (target && !target->Send(EV_CLAIM, 0, this)) target = 0;
}
void Phoenix::Fly() {
    SetSprite(SPR_PROJECTILE_PHOENIX_FLY, 1);
    SetEvent((EventFn)&Phoenix::OnEvent);
}
void Phoenix::Turn() {
    SetFlipX(2);
    SetSprite(SPR_PROJECTILE_PHOENIX_TURN, 1);
    SetEvent((EventFn)&Phoenix::OnTurnEvent);
    QueueState((TickFn)&Phoenix::Fly);
}
DartShot::DartShot(s16 px, s16 py, u8 left, s32 scale) : Entity(SPR_UNNAMED_DART, 0x3C8, px, py, 0) {
    SetRender((TickFn)&DartShot::Move);
    SetTick((TickFn)&DartShot::Tick);
    SetFlipX(left);
    Resize(this, scale);
}
void DartShot::Tick() {
    Entity::Update();
    if (IsOffScreen()) Remove(this);
    if (HitBox(2, EV_HURT, 1)) Remove(this);
}
void DartShot::Move() { if (flipX) x -= 5; else x += 5; }

TimedShot::TimedShot(s16 px, s16 py, u8 a, s32 s) : Entity(timedShotSprites, 0x3C8, px, py) {
    SetRender((TickFn)&TimedShot::Move);
    SetTick((TickFn)&TimedShot::Tick);
    if (s != 0x10000) {
        baseScaleX = s; baseScaleY = s;
        scaleX = s; scaleY = s;
        SetXform(&Entity::ScaleX);
        SetYform(&Entity::ScaleY);
    }
    ctx->SetBlend(1);
    speed = 2;
    angle = a;
    straight = 20;
    life = (rand() & 7) + 300;
    gone = 0;
}
void TimedShot::Tick() {
    Entity::Update();
    if (straight == 0 || --straight == 0) {
        if (HitBox(2, EV_HURT, 1)) g_pGameState->Send(EV_REMOVE, 0, this);
    }
    if (gone) g_pGameState->Send(EV_REMOVE, 0, this);
    else if (life && --life == 0) SetState((TickFn)&TimedShot::GoOut);
}
s32 TimedShot::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}
void TimedShot::Move() {
    s32 nx = (x << 16) + xf, ny = (y << 16) + yf;
    Entity *t = g_pGameState->subject;
    if (!straight && t) {
        Rect b;
        t->GetScreenBox(&b);
        UnscaleBounds(this, &b);
        s16 cx = b.l + ((b.r - b.l) >> 1);
        s16 cy = b.t + ((b.b - b.t) >> 1) + 0x10;
        s16 at = VectorToAngle(cx - x, y - cy); u8 a = at;
        u8 cur = angle; s16 d = a - cur; s16 o; if (a < cur) o = a + 0x100 - cur; else o = a - 0x100 - cur; if (Abs(o) < Abs(d)) d = -o;
        Turn(&angle, d, 4);
    }
    nx += ScaleByCosine(angle, speed);
    ny -= ScaleBySine(angle, speed);
    x = nx >> 16;
    xf = nx;
    y = ny >> 16;
    yf = ny;
}
void TimedShot::GoOut() {
    straight = 0xFF;
    SetSprite(SPR_UNNAMED_SHOT_END, 1);
    SetEvent((EventFn)&TimedShot::OnEndEvent);
    QueueState((TickFn)&TimedShot::Vanish);
}
void TimedShot::Vanish() {
    ctx->visible = 0;
    loops = 0;
    gone = 1;
}
Snowball::Snowball(s16 px, s16 py, u8 left, s32 scale) : Entity(SPR_PROJECTILE_SNOWBALL_01, 0x3CB, px, py, 0) {
    SetRender((TickFn)&Snowball::Move);
    SetTick((TickFn)&Snowball::Tick);
    SetFlipX(left);
    Resize(this, scale);
    SetLoopByCue(CUE_LOOP_START);
    SetLastByCue(CUE_LOOP_END);
    SetFrame(0);
}
void Snowball::Tick() {
    Update();
    if (IsOffScreen()) g_pGameState->Send(EV_REMOVE, 0, this);
    HitBox(2, EV_HURT, 1);
}
void Snowball::Move() { if (flipX) x -= 5; else x += 5; }
BadDog::BadDog(s16 px, s16 py, u8 left, u8 kind, s32 scale) : Enemy(badDogSprites, px, py) {
    allocSize = 0x38E;
    g_pGameState->AddSolid(this);
    SetTick((TickFn)&BadDog::Tick);
    SetFlipX(!left);
    Resize(this, scale);
    speed = 1;
    angle = !left ? 0x20 : 0x60;
    nextWait = 20;
    wait = 0;
    if (kind == 0) SetState((TickFn)&BadDog::ShotA);
    else if (kind == 1) SetState((TickFn)&BadDog::ShotB);
    else SetState((TickFn)&BadDog::ShotC);
}
void BadDog::Tick() {
    if (wait && --wait == 0) SetState((TickFn)&BadDog::Bite);
    Entity::Update();
    HitBox(2, EV_HURT, 0);
    if (hit) {
        LetGo();
        Remove();
        Puff(SPR_FX_EXPLODE_NORMAL, 20);
    }
}
void BadDog::Chase() {
    s32 nx = (x << 16) + xf, ny = (y << 16) + yf;
    Entity *t = g_pGameState->subject;
    if (t) {
        Rect b;
        t->GetScreenBox(&b);
        UnscaleBounds(this, &b);
        s16 cx = b.l + ((b.r - b.l) >> 1);
        s16 cy = b.t + ((b.b - b.t) >> 1) + 0x10;
        s16 at = VectorToAngle(cx - x, y - cy); u8 a = at;
        u8 cur = angle; s16 d = a - cur; s16 o; if (a < cur) o = a + 0x100 - cur; else o = a - 0x100 - cur; if (Abs(o) < Abs(d)) d = -o;
        Turn(&angle, d, 4);
    }
    s32 vx = ScaleByCosine(angle, speed);
    if (vx < 0) flipX = 0;
    else flipX = 1;
    nx += vx;
    ny -= ScaleBySine(angle, speed);
    x = nx >> 16;
    xf = nx;
    y = ny >> 16;
    yf = ny;
}

void BadDog::ShotA() {
    SetRender((TickFn)&BadDog::MovePath);
    SetEvent((EventFn)&BadDog::OnEndEvent);
    SetSprite(SPR_BAD_DOG_SHOT_3, 1);
    QueueState((TickFn)&BadDog::Idle);
}
void BadDog::ShotB() {
    SetRender((TickFn)&BadDog::MovePath);
    SetEvent((EventFn)&BadDog::OnEndEvent);
    SetSprite(SPR_BAD_DOG_SHOT, 1);
    QueueState((TickFn)&BadDog::Idle);
}
void BadDog::ShotC() {
    SetRender((TickFn)&BadDog::MovePath);
    SetEvent((EventFn)&BadDog::OnEndEvent);
    SetSprite(SPR_BAD_DOG_SHOT_2, 1);
    QueueState((TickFn)&BadDog::Idle);
}
void BadDog::Idle() {
    SetRender((TickFn)&BadDog::Chase);
    wait = nextWait;
    nextWait -= 4;
    if (nextWait) {
        SetEvent((EventFn)&BadDog::OnEvent);
        SetSprite(SPR_BAD_DOG_IDLE, 1);
    } else {
        LetGo();
        Remove();
        Puff(SPR_FX_EXPLODE_NORMAL, 5);
    }
}
void BadDog::Bite() {
    SetRender((TickFn)&BadDog::Chase);
    SetEvent((EventFn)&BadDog::OnEndEvent);
    SetSprite(SPR_BAD_DOG_BITE, 1);
    QueueState((TickFn)&BadDog::Idle);
}
AimedShot::AimedShot(s16 px, s16 py, s32 speedX, s32 speedY, s32 turn) : Entity(SPR_PROJECTILE_NORMAL_BALL, 0x3DE, px, py, 0) {
    allocSize = 100;
    vx = speedX;
    vy = speedY;
    SetRender((TickFn)&AimedShot::Move);
    SetTick((TickFn)&AimedShot::Tick);
    rotation = turn - 0x400;
    if (tick) (this->*tick)();
}
void AimedShot::Tick() {
    Entity::Update();
    if (IsOffScreen()) Remove(this);
    if (HitBox(4, EV_SHOT, 0)) Remove(this);
}

void AimedShot::Move() {
    s32 nx = (x << 16) + xf, ny = (y << 16) + yf;
    nx += vx;
    ny += vy;
    x = nx >> 16;
    y = ny >> 16;
    if (TileAt(x, y)) g_pGameState->Send(EV_REMOVE, 0, this);
    xf = nx;
    yf = ny;
}
HamsterShield::HamsterShield(u8 n) : Entity(SPR_PROJECTILE_HAMSTER, 0x3E9, 0xA0, 0x78, 0) {
    allocSize = 0x64;
    dead = 0;
    linger = n;
    life = 0x4B0;
    SetRender((TickFn)&HamsterShield::Follow);
    SetTick((TickFn)&HamsterShield::Tick);
    if (linger) SetEvent((EventFn)&HamsterShield::OnMakeEvent);
    else SetEvent((EventFn)&HamsterShield::OnEvent);
    offX = 0;
    offY = 0;
    Entity *p = g_pGameState->subject;
    if (p->scaleX == 0xC000) UseWorldScale();
    x = Unscale(p->WorldX(), scaleX);
    y = Unscale(p->WorldY(), scaleY) - 0x20;
}

void HamsterShield::Tick() {
    Update();
    if (HitBox(4, EV_SHOT, 0)) dead = 1;
    if (--life == 0) dead = 1;
    if (dead && !linger) g_pGameState->Send(EV_REMOVE, 0, this);
}

s32 HamsterShield::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    if (ev == EV_ANIM_CUE) switch (arg) {
        case CUE_LOWER:
            g_pGameState->ChangeDepth(ctx, 0x3E7);
            break;
        case CUE_RAISE:
            g_pGameState->ChangeDepth(ctx, 0x3E9);
            break;
    }
    return result;
}

/* The three shields are made one after another, on cue. */
s32 HamsterShield::OnMakeEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_CUE) switch (arg) {
        case CUE_SHIELD_ON:
            g_pGameState->Add(new HamsterShield(0));
            break;
        case CUE_SHIELD_AGAIN:
            g_pGameState->Add(new HamsterShield(0));
            SetEvent((EventFn)&HamsterShield::OnEvent);
            linger = 0;
            break;
    }
    return result;
}
void HamsterShield::Follow() {
    offX += stepDX;
    offY += stepDY;
    stepDX = 0;
    stepDY = 0;
    Entity *p = g_pGameState->subject;
    if (p->flipX) x = Unscale(p->WorldX(), scaleX) - offX;
    else x = Unscale(p->WorldX(), scaleX) + offX;
    y = Unscale(p->WorldY(), scaleY) + offY - 0x20;
}
FallShot::FallShot(s16 px, s16 py, s16 speed) : Entity(fallShotSprites, 0x3C8, px, py) {
    allocSize = 0x38E;
    vx = speed;
    vy = 0;
    SetRender((TickFn)&FallShot::Move);
    SetTick((TickFn)&FallShot::Tick);
}
void FallShot::Tick() {
    Entity::Update();
    if (IsOffScreen()) Remove(this);
    if (HitBox(2, EV_HURT, 1)) Remove(this);
}
void FallShot::Move() {
    vy += 0x5000;
    if (vy > 0x80000) vy = 0x80000;
    s32 fy = (y << 16) + yf;
    s32 nx = (u16)x + (u16)vx;
    fy += vy;
    x = nx;
    y = fy >> 16;
    yf = fy;
    u8 tile = TileAt(x, y);
    if (IsSolid(tile)) {
        y = (y & 0xFFF0) - (g_pGameState->SlopeHeight(tile, x) - 15);
        SetRender(0);
        Play(FX_SKULL_BOMBER_STICK);
        SetSprite(SPR_SKULL_DRIVEY_RUN_PROJECTILE_2, 1);
    }
}
WillieShot::WillieShot(s16 px, s16 py, u8 left) : Entity(SPR_PROJECTILE_SUPER_WILLIE, 9000, px, py, 0) {
    SetFlipX(left);
    SetRender((TickFn)&WillieShot::Move);
    SetTick((TickFn)&WillieShot::Tick);
    wait = 0;
    step = 0;
    useBlend = 0;
    homeX = x;
    homeY = y;
    ctx->seeThrough = 0;
}
void WillieShot::Tick() {
    SetBaseScale(baseScaleX + 0x270);
    Entity::Update();
    bx0 = (box.l * baseScaleX) >> 16;
    by0 = (box.t * baseScaleY) >> 16;
    bx1 = (box.r * baseScaleX) >> 16;
    by1 = (box.b * baseScaleY) >> 16;
    Entity *hit = (Entity *)HitBox(0x20, EV_TAKE, 0);
    if (hit && g_pGameState->KeepTicking(hit)) g_pGameState->AddTicking(hit);
    if (!(g_pGameState->frame & 3) && spriteId && SCREEN->HasRoom()) g_pGameState->Add((Entity *)new DeathTrail(this));
}
void WillieShot::WaitTick() {
    Entity::Update();
    if (--wait == 0) {
        g_pGameState->subject->Send(EV_GONE, 0, this);
        Remove(this);
    }
}
void WillieShot::Move() {
    if (flipX) x = homeX - shotArc[step].x;
    else x = homeX + shotArc[step].x;
    y = homeY + shotArc[step].y;
    if (++step >= 200) {
        SetRender(0);
        SetTick((TickFn)&WillieShot::WaitTick);
        wait = 40;
        ctx->visible = 0;
    }
}
SlideShot::SlideShot(s16 px, s16 py, u8 left) : Entity(SPR_BOSS_MEGA_PROJECTILE, 0x3CA, px, py, 0) {
    allocSize = 0x38E;
    SetTick((TickFn)&SlideShot::Tick);
    SetRender((TickFn)&SlideShot::Move);
    SetFlipX(!left);
    SetSprite(SPR_BOSS_MEGA_PROJECTILE, 1);
    homeX = x;
    homeY = y;
    step = 0;
}
void SlideShot::Tick() {
    Update();
    if (HitBox(2, EV_HURT, 1)) g_pGameState->Send(EV_REMOVE, 0, this);
}
void SlideShot::Move() {
    Point at;
    InterpolateTimedPathPosition(&step, &at, pathShotPoints, 0x3D, 2);
    if (flipX) x = homeX - at.x;
    else x = homeX + at.x;
    y = homeY + at.y;
    step++;
    if (step >> 1 == 60) {
        g_pGameState->Send(EV_REMOVE, 0, this);
        g_pGameState->subject->Send(EV_GONE, 0, this);
    }
}
RoundBall::RoundBall(s16 px, s16 py, u8 left) : Entity(roundBallSprites, 0x3CA, px, py) {
    allocSize = 0x38E;
    SetTick((TickFn)&RoundBall::Tick);
    SetRender((TickFn)&RoundBall::MovePath);
    SetFlipX(left);
    SetState((TickFn)&RoundBall::Start);
    voice = -1;
}

RoundBall::~RoundBall() { StopSPUVoice(voice); voice = -1; }
void RoundBall::Tick() {
    Update();
    if (HitBox(2, EV_HURT, 1)) SetState((TickFn)&RoundBall::Hide);
}
void RoundBall::RollTick() {
    PanVoice(voice);
    if (TileAt(x, y + 8) != 0x65) SetState((TickFn)&RoundBall::Burst);
    Entity::Update();
    if (HitBox(2, EV_HURT, 1)) SetState((TickFn)&RoundBall::Hide);
}
s32 RoundBall::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}
void RoundBall::Start() {
    SetSprite(SPR_BOSS_JOEHEAD_EYEBALLS, 1);
    SetEvent((EventFn)&RoundBall::OnEndEvent);
    SetTick((TickFn)&RoundBall::Tick);
    QueueState((TickFn)&RoundBall::Roll);
}
void RoundBall::Roll() {
    voice = Play(FX_BOSS_HEAD_EYE_ROLL);
    SetSprite(SPR_BOSS_JOEHEAD_EYE_ROLL, 1);
    SetEvent((EventFn)&RoundBall::OnNothing);
    SetTick((TickFn)&RoundBall::RollTick);
    QueueState((TickFn)&RoundBall::Burst);
    SetOnExit((TickFn)&RoundBall::StopSound);
}
void RoundBall::StopSound() {
    StopSPUVoice(voice);
    voice = -1;
}
void RoundBall::Burst() {
    SetSprite(SPR_BOSS_JOEHEAD_EYEBALLS_FALL, 1);
    SetEvent((EventFn)&RoundBall::OnEndEvent);
    SetTick((TickFn)&RoundBall::Tick);
    QueueState((TickFn)&RoundBall::Hide);
}
void RoundBall::Hide() {
    ctx->visible = 0;
    g_pGameState->Send(EV_REMOVE, 0, this);
}
SpikyBall::SpikyBall(s16 px, s16 py, u8 left, u8 n) : Entity(SPR_PROJECTILE_FIRE_SHOT_1, 0x3CA, px, py, 0) {
    voice = Play(FX_AMBIENT_TORCH);
    ctx->SetBlend(1);
    speed = n;
    allocSize = 0x38E;
    SetRender((TickFn)&SpikyBall::Move);
    SetTick((TickFn)&SpikyBall::Tick);
    SetFlipX(left);
}

SpikyBall::~SpikyBall() { StopSPUVoice(voice); voice = -1; }
void SpikyBall::Tick() {
    PanVoice(voice);
    Entity::Update();
    if (IsOffScreen()) Remove(this);
    if (HitBox(2, EV_HURT, 1)) Remove(this);
}

void SpikyBall::Move() { if (flipX) x += speed; else x -= speed; }
SpecialBall::SpecialBall(s16 px, s16 py, u8 left) : Entity(specialBallSprites, 0x3CA, px, py) {
    allocSize = 0x38E;
    flipX = left;
    g_pGameState->AddSolid(this);
    UseWorldScale();
    SetRender((TickFn)&RoundBall::MovePath);
    SetState((TickFn)&SpecialBall::Start);
    mask = 0;
    goesWithHead = 0;
}
void SpecialBall::Tick() {
    Update();
    HitBox(2, EV_HURT, 2);
}
s32 SpecialBall::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}
s32 SpecialBall::OnHitEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) ProcessQueue();
    if (ev == EV_STOMPED) SetState((TickFn)&SpecialBall::Burst);
    return 0;
}
void SpecialBall::Start() {
    SetTick((TickFn)&SpecialBall::Tick);
    SetEvent((EventFn)&SpecialBall::OnHitEvent);
    SetSprite(SPR_OBJECT_BUBBLE_BOUNCE_RISE, 1);
    QueueState((TickFn)&SpecialBall::Burst);
}
void SpecialBall::Burst() {
    SetTick((TickFn)&SpecialBall::PlainTick);
    SetEvent((EventFn)&SpecialBall::OnEndEvent);
    SetSprite(SPR_OBJECT_BUBBLE_BOUNCE_BURST, 1);
    QueueState((TickFn)&SpecialBall::Gone);
}

void SpecialBall::Gone() {
    ctx->visible = 0;
    g_pGameState->Send(EV_REMOVE, 0, this);
}
SplitBall::SplitBall(u32 image, s16 px, s16 py, u8 small) : Entity(image, 0x3CC, px, py, 0) {
    damage = 2;
    if (small) damage = 1;
    allocSize = 0x38E;
    vy = 0;
    SetRender((TickFn)&SplitBall::Move);
    SetTick((TickFn)&SplitBall::Tick);
}
void SplitBall::Tick() {
    Entity::Update();
    if (IsOffScreen()) Remove(this);
    if (HitBox(2, EV_HURT, damage)) Remove(this);
}
void SplitBall::Move() {
    vy += 0x2000;
    if (vy > 0x40000) vy = 0x40000;
    s32 at = (y << 16) + yf + vy;
    y = at >> 16;
    yf = at;
}
FallingDrop::FallingDrop(s16 px, s16 py) : Entity(SPR_BOSS_KLOGG_DROP_GOOD, 0x3CC, px, py, 0) {
    allocSize = 0x44C;
    vy = -0x80000;
    SetRender((TickFn)&FallingDrop::Move);
    SetTick((TickFn)&FallingDrop::Tick);
}
void FallingDrop::Tick() {
    Entity::Update();
    if (IsOffScreen()) {
        g_pGameState->SendToSubject(4, 0x1019, 0, this);
        Remove(this);
    }
    if (HitBox(4, EV_SHOT, 0)) Remove(this);
}
void SplitBall::Fall() {
    s32 at = (y << 16) + yf;
    vy += 0x1000;
    at += vy;
    y = at >> 16;
    yf = at;
}
SoftBall::SoftBall(s16 px, s16 py, u8 toLeft) : Entity(SPR_PROJECTILE_ROBOT, 0x3C8, px, py, 0) {
    UseWorldScale();
    x = px;
    y = py;
    left = toLeft;
    vx = 0;
    ctx->SetBlend(1);
    allocSize = 0x38E;
    vy = 0;
    SetRender((TickFn)&SoftBall::Move);
    SetTick((TickFn)&SoftBall::Tick);
    life = 180;
}
void SoftBall::Tick() {
    Entity::Update();
    if (--life == 0) g_pGameState->Send(EV_REMOVE, 0, this);
    else if (IsOffScreen()) g_pGameState->Send(EV_REMOVE, 0, this);
    else if (HitBox(2, EV_HURT, 1)) g_pGameState->Send(EV_REMOVE, 0, this);
}
void BouncyBall::Move() {
    vy += 0x5000;
    if (vy > 0x80000) vy = 0x80000;
    if (left == 1) {
        if (vx > -0x30000) {
            vx -= 0x5000;
            if (vx < -0x30000) vx = -0x30000;
        }
    } else if (vx < 0x30000) {
        vx += 0x5000;
        if (vx > 0x30000) vx = 0x30000;
    }
    u8 landed = 0;
    s32 fy = (y << 16) + yf;
    fy += vy;
    s32 fx = (x << 16) + xf;
    fx += vx;
    x = fx >> 16;
    y = fy >> 16;
    xf = fx;
    yf = fy;
    u8 tile = TileAt(x, y);
    if (IsSolid(tile)) {
        landed = 1;
        y = (y & 0xFFF0) - (g_pGameState->SlopeHeight(tile, x) - 15);
    } else if (tile == 0x65) {
        landed = 1;
        y = (y & 0xFFF0) - 1;
    }
    if (landed) {
        vy -= 0x10000;
        if (vy < 0) vy = 0;
        vy = -vy;
    }
}
