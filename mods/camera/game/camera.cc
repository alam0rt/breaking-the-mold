/*
 * The camera on foot. Where it looks is the original's: 80 pixels ahead of
 * Klaymen when he faces right and level with him when he faces left, or what the
 * level asks for. How it gets there differs:
 *
 * - The side it looks to changes once he has really gone the other way, and slides over.
 * - Up and down it follows the ground that he stands on, not his jumps.
 * - It is pulled by a spring that does not swing, instead of speeds from a table.
 *
 * Places and speeds are 16.16 pixels a step, of which there are 50 a second.
 */
#include "player.hh"
#include "view.h"
#include "camera.h"

extern s16 shakeOffsets[];
/* From modern-feel, if it is there: a hard landing pushes the camera down. How far since the last call. */
extern "C" int feel_camera() __attribute__((weak));

enum {
    TURN_AFTER = 40,            /* pixels the other way before it looks there ... */
    TURN_WAIT = 30,             /* ... or steps of facing there */
    TOP_ROOM = 72,              /* his feet are never higher than this in the picture, nor ... */
    BOTTOM_ROOM = 208,          /* ... lower than this, or a little below where the level wants them */
    SIDE_ROOM = 48,             /* and he is never nearer than this to its sides */
    LOOK_DOWN = 48,             /* the most when he falls */
    FAR = 400,
    /* How stiff the springs are, in 1/64: 16 gets most of the way in a quarter of a second. */
    SIDE = 16, LEAD = 4, LEVEL = 9, FALLING = 16
};

struct Follow {
    s32 at, speed;
    /* Critically damped. `with` is the speed of the target: half of it is made up
       for, which is as much as there can be without swinging past when he stops. */
    void Step(s32 to, s32 with, s32 stiff) {
        s32 far = to - at;
        if (far > FAR << 16) far = FAR << 16;
        if (far < -(FAR << 16)) far = -(FAR << 16);
        speed += (far >> 6) * (stiff * stiff) >> 6;
        speed += ((with >> 1) - speed) / 64 * (2 * stiff);
        at += speed;
        /* There: without this it would creep about the place, a pixel to and fro. */
        far = to - at;
        if (!with && far < 0x4000 && far > -0x4000 && speed < 0x1000 && speed > -0x1000) Put(to);
    }
    void Put(s32 to) { at = to; speed = 0; }
    void Keep(s32 least, s32 most) {
        if (at > most) { at = most; if (speed > 0) speed = 0; }
        if (at < least) { at = least; if (speed < 0) speed = 0; }
    }
};

static struct {
    Entity *who;
    s16 leftX, leftY;           /* where the camera was left: if it is elsewhere, something put it there */
    Follow x, y, lead;
    s16 side, turnedAt, waited; /* 1 = right */
    s32 ground, look, lastX;    /* the height it follows; how far down when he falls */
    s32 alongX, alongY;         /* how fast he and the ground go, evened out */
} s;

static s16 Limit(s16 v, s16 least, s16 most) { return v < least ? least : v > most ? most : v; }

static u8 OnFoot(World *w) {
    return !(w->level.Flags() & (LEVEL_FINN | LEVEL_MENU | LEVEL_RESULTS | LEVEL_RUNN | LEVEL_SOAR | LEVEL_GLIDE));
}

extern "C" void camera_forget() { s.who = 0; }
extern "C" int camera_move(void *world) {
    World *w = (World *)world;
    if (!camera_wanted() || g_pGameState->demo || w->player != w->subject || !OnFoot(w)) {
        s.who = 0;
        return 0;
    }
    Player *p = (Player *)w->player;
    /* He dies: he is held in the middle of the picture, so there is nothing to follow. */
    if (p->xform == (CoordFn)&Placed::FixedX) {
        s.who = 0;
        return 0;
    }
    s16 px = p->WorldX(), py = p->WorldY();
    s16 side = (p->flipX == 1) != (w->lookBehind != 0) ? -1 : 1;
    u8 air = p->render == (TickFn)&Player::AirMove && !p->plat;

    if (s.who != p || w->camX != s.leftX || w->camY != s.leftY) {
        s.who = p;
        s.x.Put(w->camX << 16);
        s.y.Put(w->camY << 16);
        s.lead.Put(side * w->lookAhead << 16);
        s.side = side;
        s.turnedAt = px;
        s.waited = 0;
        s.ground = py;
        s.look = s.alongX = s.alongY = 0;
        s.lastX = px;
    }

    /* Which side to look to. */
    if (side == s.side) {
        s.turnedAt = px;
        s.waited = 0;
    } else if (++s.waited > TURN_WAIT || (px - s.turnedAt) * side > TURN_AFTER) {
        s.side = side;
    }
    s.lead.Step(s.side * w->lookAhead << 16, 0, LEAD);

    /* The height: of the ground, unless he gets too near the edge of the picture. */
    s32 rest = w->look.y + w->lead.y + (w->camLow ? 0x60 : 0) - 0x78;      /* from his feet to the top of the picture */
    s32 before = s.ground;
    u8 falling = 0;
    if (!air) s.ground = py;
    else if (py > s.ground) {
        s.ground = py;
        falling = 1;
    } else if (py - TOP_ROOM < s.ground + rest) s.ground = py - TOP_ROOM - rest;
    s32 look = 0;
    if (falling) look = Limit((p->velY >> 16) * 8, 0, LOOK_DOWN);
    s.look += ((look << 16) - s.look) / (falling ? 16 : 4);                  /* gone soon after he lands */
    s32 grounds = s.ground - before;
    if (grounds > 12 || grounds < -12) grounds = 0;                        /* a landing, not a movement */

    s32 moved = px - s.lastX;
    if (moved > 16 || moved < -16) moved = 0;
    s.lastX = px;
    s.alongX += ((moved << 16) - s.alongX) / 4;
    s.alongY += ((grounds << 16) - s.alongY) / 4;
    if (!moved && s.alongX < 0x100 && s.alongX > -0x100) s.alongX = 0;
    if (!grounds && s.alongY < 0x100 && s.alongY > -0x100) s.alongY = 0;

    s32 toX = (px + w->look.x + w->lead.x - 0xA0 << 16) + s.lead.at;
    s32 toY = (s.ground + rest << 16) + s.look;
    s32 leastX = -0x7000 << 16, mostX = 0x7000 << 16, leastY = leastX, mostY = mostX;
    if (w->limitRight) {
        mostX = w->levelRight - SCREEN->w - g_playEdge << 16;
        if (mostX < g_playEdge << 16) leastX = mostX = g_playEdge << 16;
    }
    if (w->limitLeft) leastX = g_playEdge << 16;
    if (w->limitBottom) {
        mostY = w->levelBottom - SCREEN->h - 5 - g_playMarginY << 16;
        if (mostY < g_playMarginY << 16) mostY = g_playMarginY << 16;
    }
    if (w->limitTop) leastY = 5 + g_playMarginY << 16;
    if (mostX < leastX) mostX = leastX;
    if (mostY < leastY) mostY = leastY;
    toX = toX < leastX ? leastX : toX > mostX ? mostX : toX;
    toY = toY < leastY ? leastY : toY > mostY ? mostY : toY;

    s.x.Step(toX, s.alongX, SIDE);
    s.y.Step(toY, s.alongY, falling ? FALLING : LEVEL);
    s.x.Keep(px - (VIEW_W - SIDE_ROOM) << 16, px - SIDE_ROOM << 16);
    s16 low = Limit(16 - rest, BOTTOM_ROOM, 236);
    s.y.Keep(py - low << 16, py - 16 << 16);
    s.x.Keep(leastX, mostX);
    if (feel_camera) s.y.at += feel_camera() << 16;
    s.y.Keep(leastY, mostY);

    w->camVelX = s.x.speed;
    w->camVelY = s.y.speed;
    w->camX = s.x.at + 0x8000 >> 16;
    w->camY = (s.y.at + 0x8000 >> 16) + shakeOffsets[w->shake];                     /* not part of where it is */
    w->camSubX = s.x.at;
    w->camSubY = s.y.at;
    w->lastSeen.x = px;
    w->lastSeen.y = py;
    s.leftX = w->camX;
    s.leftY = w->camY;
    return 1;
}
