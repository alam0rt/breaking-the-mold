/*
 * "Super Clay Boy": how Klaymen moves on foot in the port's own mode. See
 * port/include/super.h. The heights of a jump that is held are the original's, so
 * every place can still be reached; the rest is faster and turns at once.
 *
 * Speeds are 16.16 pixels a frame, of which there are 50 a second.
 */
#include "player.hh"
#include "asset_names.hh"
#include "super.h"

extern "C" char *getenv(const char *name);
extern "C" void port_log(const char *format, ...);

enum {
    WALK = 0x30000, RUN = 0x58000,          /* the original: 3 and 4, in the air 2.5 and 3.5 */
    SPEED_UP = 0xC000, SLOW_DOWN = 0xE000, TURN_ROUND = 0x18000,
    AIR_SPEED_UP = 0x8000, AIR_SLOW_DOWN = 0x5000, AIR_TURN = 0x10000,
    LOW_JUMP = 0x2C000,                     /* rising no faster once the button is let go */
    SLIDE = 0x18000,                        /* down a wall */
    WALL_JUMP = 0x4C000,                    /* away from it; up is an ordinary jump */
    LATE_FRAMES = 6,                        /* to jump after running off an edge, or leaving a wall */
    LOCK_FRAMES = 9,                        /* no steering back to the wall */
    DEAD_FRAMES = 24
};

/* There is one player at a time; a new one starts afresh. */
static struct {
    Player *who;
    s32 now, onGround, atWall;              /* frames */
    s32 speed;                              /* on the ground */
    s16 wall, away;                         /* the side of the wall; the way a wall jump goes */
    s16 lock, dead;
    u8 rising;                              /* in a jump of his own that can be cut short */
} s;

extern "C" int super_on() { return super_wanted() && g_pGameState && !g_pGameState->demo; }

/* For PORT_TRACE_PLAYER. */
static void Note(const char *what) {
    static int on = -1;
    if (on < 0) on = getenv("PORT_TRACE_PLAYER") != 0;
    if (on) port_log("super %s at %d,%d frame %d", what, s.who->x, s.who->y, g_pGameState->frame);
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
static u8 Running(Player *p) {
    return p->state == (TickFn)&Player::Run || p->state == (TickFn)&Player::RunFast
        || p->state == (TickFn)&Player::RunStart || p->state == (TickFn)&Player::RunStop
        || p->state == (TickFn)&Player::Turn || p->state == (TickFn)&Player::RunOutOfTurn
        || p->state == (TickFn)&Player::ShootRunning || p->state == (TickFn)&Player::ContinueShootRunning;
}
/* The speed to go for: one that is higher already is kept while he steers that way. */
static s32 Wanted(Player *p, s32 now, s16 way) {
    s32 top = p->pInput->held & runButton ? RUN : WALK;
    if (now * way > top) top = now * way > RUN ? RUN : now * way;
    return top * way;
}

struct SuperPlayer : Player {
    /* Down a wall with his hands on it. */
    void WallSlide() {
        SetHandlers(this, (TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEvent, (TickFn)&Player::AirInput,
            (TickFn)&Player::AirMove);
        SetSprite(SPR_KLAY_PUSH_WALL, 1);
        SetFrame(SLIDE_FRAME);
        SetAnimating(0);
        SetOnExit((TickFn)&SuperPlayer::Animate);
    }
    void Animate() { SetAnimating(1); }
    enum { SLIDE_FRAME = 6 };
};

extern "C" void super_tick(void *player) {
    Player *p = (Player *)player;
    if (s.who != p || (s.dead && !p->dying)) {
        s.speed = 0;
        s.lock = s.dead = 0;
        s.rising = 0;
        s.who = p;
        s.onGround = s.atWall = -100;
    }
    s.now++;
    if (!super_on()) return;
    if (s.lock) s.lock--;
    /* Straight on to the next try. */
    if (p->dying && ++s.dead == DEAD_FRAMES) {
        Note("next try");
        g_pGameState->levelOver = 1;
    }
}

extern "C" void super_turn(void *player) {
    Player *p = (Player *)player;
    if (!super_on()) return;
    s16 held = Held(p);
    if (held && held != (p->flipX ? -1 : 1) && p->CanMove(!p->flipX)) p->flipX = !p->flipX;
}

extern "C" int super_ground_step(void *player) {
    Player *p = (Player *)player;
    s32 own = p->flipX ? -p->stepX : p->stepX;
    s16 held = Held(p);
    if (!super_on()) return own;
    if (!Running(p)) {
        s.speed = own;
        s.onGround = s.now;
        return own;
    }
    if (s.now - s.onGround > 1) s.speed = p->carryX;        /* he has just landed */
    s.onGround = s.now;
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

extern "C" void super_jumped(void *) {
    s.rising = 1;
    s.onGround = s.atWall = -100;
}

/* Which side has a wall within reach; 0 = neither. */
static s16 WallBeside(Player *p) {
    s16 first = p->flipX ? -1 : 1;
    for (s16 i = 0; i < 2; i++, first = -first) {
        if (p->TileAt(p->x + first * 4, p->y - 0x10) == 0x65 && p->TileAt(p->x + first * 4, p->y - 0x20) == 0x65) return first;
    }
    return 0;
}

extern "C" int super_air_input(void *player) {
    Player *p = (Player *)player;
    if (!super_on()) return 0;
    if (p->jumpHold || p->drifting) return 0;
    s16 wall = WallBeside(p);
    if (wall) {
        s.wall = wall;
        s.atWall = s.now;
    }
    if (!(p->pInput->pressed & jumpButton)) return 0;
    if (s.now - s.onGround <= LATE_FRAMES) {
        Note("late jump");
        p->SetState((TickFn)&Player::LandFromRide);
        return 1;
    }
    if (s.now - s.atWall <= LATE_FRAMES) {
        Note("wall jump");
        s.away = -s.wall;
        p->flipX = s.away < 0;
        p->SetState((TickFn)&Player::LandFromRide);
        p->carryX = WALL_JUMP * s.away;
        p->ShowDust(1);
        s.lock = LOCK_FRAMES;
        return 1;
    }
    return 0;
}

extern "C" void super_air_speed(void *player) {
    Player *p = (Player *)player;
    if (!super_on() || !Steered(p) || p->drifting || p->jumpHold) return;
    s16 way = Held(p);
    if (s.lock) {
        if (way != s.away) way = 0;
        p->flipX = s.away < 0;
    }
    if (way) {
        s32 to = Wanted(p, p->carryX, way);
        p->carryX = Towards(p->carryX, to, p->carryX * way < 0 ? AIR_TURN : AIR_SPEED_UP);
    } else if (!s.lock) p->carryX = Towards(p->carryX, 0, AIR_SLOW_DOWN);
    /* The original's lines that follow would steer once more. */
    p->velX = p->carryX;
}

extern "C" void super_rise(void *player) {
    Player *p = (Player *)player;
    if (!super_on() || !s.rising) return;
    if (p->velY >= 0 || !Steered(p)) s.rising = 0;
    else if (!(p->pInput->held & jumpButton)) {
        s.rising = 0;
        p->cushion = 0;
        p->landingTimer = 0;
        if (p->velY < -LOW_JUMP) p->velY = -LOW_JUMP;
    }
}

extern "C" void super_fall(void *player) {
    Player *p = (Player *)player;
    u8 sliding = p->state == (TickFn)&SuperPlayer::WallSlide;
    s16 held = Held(p);
    u8 slide = super_on() && Steered(p) && held && !s.lock && p->velY > 0 && !p->drifting && !p->isShooting
        && WallBeside(p) == held && p->flipX == (held < 0);
    if (slide) {
        if (p->velY > SLIDE) p->velY = SLIDE;
        if (!sliding) {
            Note("slide");
            p->SetState((TickFn)&SuperPlayer::WallSlide);
        }
    } else if (sliding) {
        p->SetState((TickFn)&Player::Fall);
    }
}
