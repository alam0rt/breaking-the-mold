/*
 * How Klaymen moves on foot with the modern feel. See include/feel.h.
 *
 * The top speeds on the ground and the height of a jump that is held are the
 * original's, because the levels were made for them. What differs is how he
 * gets there. Only a jump of his own is shaped: bouncing off enemies, poles,
 * the parachute and being thrown about stay as they were.
 *
 * Speeds are 16.16 pixels a frame, of which there are 50 a second.
 */
#include "player.hh"
#include "asset_names.hh"
#include "effects.hh"
#include "screen.hh"
#include "feel.h"

extern "C" char *getenv(const char *name);
extern "C" void port_log(const char *format, ...);

enum {
    WALK = 0x30000, RUN = 0x40000,          /* in the air the original has 2.5 and 3.5 */
    SPEED_UP = 0xC000, SLOW_DOWN = 0xE000, TURN_ROUND = 0x18000,
    AIR_SPEED_UP = 0x8000, AIR_SLOW_DOWN = 0x3000, AIR_TURN = 0xC000,
    SHORT_JUMP = 0x34000,                   /* rising no faster once the button is let go */
    GRAVITY = 0x5000,                       /* the original's */
    FALL_GRAVITY = 0x6800,                  /* coming down */
    TOP_GRAVITY = 0x2800, TOP = 0x10000,    /* slower than this, with the button held: he hangs a little */
    LATE_FRAMES = 6,                        /* to jump after running off an edge */
    EARLY_FRAMES = 6,                       /* before landing; the original has 10, but only for a held button */
    DOUBLE_JUMP = 0x58000, DOUBLE_JUMP_FRAMES = 3,     /* a little lower than from the ground: 6 and 5 */
    CORNER = 6                              /* pixels to move aside instead of hitting his head */
};

/* There is one player at a time; a new one starts afresh. */
static struct {
    Player *who;
    s32 now, stepped, onGround;             /* frames */
    s32 speed;                              /* on the ground */
    u8 own;                                 /* in a jump of his own ... */
    u8 rising;                              /* ... that can be cut short */
    u8 used;                                /* the jump in the air */
} s;

extern "C" int feel_on() { return feel_wanted() && g_pGameState && !g_pGameState->demo; }

/* For PORT_TRACE_PLAYER. */
static void Note(const char *what) {
    static int on = -1;
    if (on < 0) on = getenv("PORT_TRACE_PLAYER") != 0;
    if (on) port_log("feel %s at %d,%d frame %d", what, s.who->x, s.who->y, g_pGameState->frame);
}

static s32 Towards(s32 v, s32 to, s32 by) {
    if (v < to) return v + by > to ? to : v + by;
    return v - by < to ? to : v - by;
}
static s16 Held(Player *p) {
    if (p->pInput->held & PADLright) return 1;
    if (p->pInput->held & PADLleft) return -1;
    return 0;
}
static u8 Steered(Player *p) {
    return p->input == (TickFn)&Player::AirInput || p->input == (TickFn)&Player::JumpInput;
}
/* Just thrown up by an enemy or a checkpoint. */
static u8 Bouncing(Player *p) { return p->input == (TickFn)&Player::JumpInput; }
static u8 Running(Player *p) {
    return p->state == (TickFn)&Player::Run || p->state == (TickFn)&Player::RunFast
        || p->state == (TickFn)&Player::RunStart || p->state == (TickFn)&Player::RunStop
        || p->state == (TickFn)&Player::Turn || p->state == (TickFn)&Player::RunOutOfTurn
        || p->state == (TickFn)&Player::ShootRunning || p->state == (TickFn)&Player::ContinueShootRunning;
}
/* The speed to go for: in the air one that is higher already is kept while he steers that way. */
static s32 Wanted(Player *p, s32 now, s16 way) {
    s32 top = p->pInput->held & runButton ? RUN : WALK;
    if (now * way > top) top = now * way > RUN ? RUN : now * way;
    return top * way;
}

extern "C" void feel_tick(void *player) {
    Player *p = (Player *)player;
    if (s.who != p) {
        s.speed = 0;
        s.own = s.rising = s.used = 0;
        s.who = p;
        s.stepped = s.onGround = -100;
        if (feel_on()) feel_dust();         /* read now, not in the middle of a jump */
    }
    s.now++;
    if (p->plat) s.onGround = s.now;
    /* On the ground, on a pole, or bouncing off something. */
    if (!Steered(p) || Bouncing(p) || p->plat) s.used = 0;
    if (Bouncing(p)) s.onGround = -100;     /* a jump now is the one in the air */
}

extern "C" void feel_turn(void *player) {
    Player *p = (Player *)player;
    if (!feel_on()) return;
    s16 held = Held(p);
    if (held && held != (p->flipX ? -1 : 1) && p->CanMove(!p->flipX)) p->flipX = !p->flipX;
}

extern "C" int feel_ground_step(void *player) {
    Player *p = (Player *)player;
    s32 own = p->flipX ? -p->stepX : p->stepX;
    s16 held = Held(p);
    if (!feel_on()) return own;
    u8 landed = s.now - s.stepped > 1;
    s.stepped = s.onGround = s.now;
    s.own = s.rising = 0;
    if (!Running(p)) {
        s.speed = own;
        return own;
    }
    if (landed) s.speed = p->carryX;
    if (!held) s.speed = Towards(s.speed, 0, SLOW_DOWN);
    else if (s.speed * held < 0) s.speed = Towards(s.speed, 0, TURN_ROUND);
    else {
        s32 to = Wanted(p, 0, held);
        s.speed = Towards(s.speed, to, s.speed * held > to * held ? SLOW_DOWN : SPEED_UP);
    }
    /* Against a wall: enough for the game to see that he pushes. */
    if (s.speed > 0x10000 && !p->CanMove(0)) s.speed = 0x10000;
    if (s.speed < -0x10000 && !p->CanMove(1)) s.speed = -0x10000;
    return s.speed;
}

extern "C" void feel_jumped(void *) {
    s.own = s.rising = 1;
    s.stepped = s.onGround = -100;
}

/* Will he be on the ground in a moment? Then a jump waits for that. */
static u8 Landing(Player *p) {
    if (p->velY <= 0) return 0;
    s16 far = (p->velY >> 16) * EARLY_FRAMES;
    for (s16 down = 0; down <= far; down += 8) {
        u8 tile = p->TileAt(p->x, p->y + down);
        if (tile == 0x65 || IsSolid(tile)) return 1;
    }
    return 0;
}
static void JumpNow(Player *p) {
    p->velY = 0;
    p->SetState(p->isShooting ? (TickFn)&Player::ContinueShootJumping : (TickFn)&Player::LandFromRide);
}
/* The roll of the second bounce in a row. Its first frame, on the ground and with a sound
 * of its own, is left out. */
struct FeelPlayer : Player {
    void DoubleJump() {
        LandFromRide();
        SetSprite(SPR_KLAY_BUTT_BOUNCE_2, 1);
        SetFrame(1);
        QueueState((TickFn)&Player::Bounce);
    }
};

/* As Player::ShowDust, but in every level. */
static void Dust(Player *p) {
    if (!feel_dust() || !SCREEN->HasRoom()) return;
    Point pos;
    pos.x = p->x;
    pos.y = p->y;
    Particle *puff = new Particle(FEEL_DUST, pos, p->flipX, p->scaleX, 0x3D4, 0);
    puff->ctx->SetBlend(1);
    g_pGameState->Add(puff);
}

extern "C" int feel_air_jump(void *player) {
    Player *p = (Player *)player;
    if (!feel_on() || p->jumpHold || p->drifting || !(p->pInput->pressed & jumpButton)) return 0;
    /* Right after a bounce jump makes that one higher, as in the original. */
    if (Bouncing(p) && (p->lateJump || p->bounceLock)) return 0;
    if (s.now - s.onGround <= LATE_FRAMES) {
        Note("late jump");
        JumpNow(p);
        return 1;
    }
    if (s.used || !feel_double_jump() || Landing(p)) return 0;
    Note(Bouncing(p) ? "double jump from a bounce" : "double jump");
    if (p->isShooting) JumpNow(p);
    else p->SetState((TickFn)&FeelPlayer::DoubleJump);
    p->Play(FX_KLAY_BUTT_BOUNCE_03);        /* the shout of the third bounce */
    s.used = 1;
    p->velY = -DOUBLE_JUMP;
    p->landingTimer = DOUBLE_JUMP_FRAMES;
    s16 way = Held(p);
    if (p->carryX * way < 0) p->carryX = 0;     /* the other way at once */
    Dust(p);
    return 1;
}

extern "C" int feel_early_jump(void *player) {
    Player *p = (Player *)player;
    if (p->pInput->held & jumpButton) return 1;
    if (!feel_on() || p->jumpBuffer <= 10 - EARLY_FRAMES) return 0;
    Note("early jump");
    return 1;
}

extern "C" void feel_air_speed(void *player) {
    Player *p = (Player *)player;
    if (!feel_on() || !Steered(p) || p->drifting || p->jumpHold) return;
    s16 way = Held(p);
    if (way) {
        s32 to = Wanted(p, p->carryX, way);
        p->carryX = Towards(p->carryX, to, p->carryX * way < 0 ? AIR_TURN : AIR_SPEED_UP);
    } else p->carryX = Towards(p->carryX, 0, AIR_SLOW_DOWN);
    /* The original's lines that follow would steer once more. */
    p->velX = p->carryX;
}

/* Could he be here without touching a wall, and with nothing over his head? */
static u8 Fits(Player *p, s16 x, s16 head) {
    for (s16 up = 0; up <= 0x30; up += 0x10) if (p->TileAt(x, p->y - up) != 0) return 0;
    return p->TileAt(x, head) == 0;
}

extern "C" void feel_rise(void *player) {
    Player *p = (Player *)player;
    if (!feel_on() || !s.own) return;
    if (!Steered(p) || p->drifting) {
        s.own = s.rising = 0;
        return;
    }
    if (p->velY >= 0) {
        s.rising = 0;
        return;
    }
    /* Up again without a new jump: something threw him. */
    if (!s.rising && p->velY < -SHORT_JUMP) {
        s.own = 0;
        return;
    }
    if (s.rising && !(p->pInput->held & jumpButton)) {
        s.rising = 0;
        p->cushion = 0;
        p->landingTimer = 0;
        if (p->velY < -SHORT_JUMP) p->velY = -SHORT_JUMP;
    }
    s16 head = p->y - 0x40 + (p->velY >> 16);
    if (p->TileAt(p->x, head) != 0x65) return;
    for (s16 by = 1; by <= CORNER; by++) {
        s16 to = 0;
        if (p->carryX >= 0 && Fits(p, p->x + by, head)) to = by;
        else if (p->carryX <= 0 && Fits(p, p->x - by, head)) to = -by;
        if (!to) continue;
        Note("corner");
        p->x += to;
        return;
    }
}

extern "C" int feel_gravity(void *player) {
    Player *p = (Player *)player;
    if (!feel_on() || !s.own) return GRAVITY;
    if ((p->pInput->held & jumpButton) && p->velY > -TOP && p->velY < TOP) return TOP_GRAVITY;
    return p->velY > 0 ? FALL_GRAVITY : GRAVITY;
}
