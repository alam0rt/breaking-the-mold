/*
 * Shots that steer towards a target. Angles are bytes: 256 to a full turn.
 *
 * @const PhoenixHandState_Turn D_800A5C80
 */
#include "game.hh"
#include "events.hh"
extern "C" {
s32 csqrt(s32 v);
s32 catan(s32 v);
extern u8 atanTable[] asm("D_8009C01C"), sinTable[] asm("D_8009C09C");
s32 CalculateVectorMagnitude(s16 x, s16 y);
}
#define Abs __builtin_abs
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
static inline s16 Sin(u8 a) {
    s16 r;
    u8 neg = 0;
    if (a >= 0x80) { a -= 0x80; neg = 1; }
    if (a == 0x40) r = 0x100;
    else if (a < 0x40) r = sinTable[a];
    else r = sinTable[0x80 - a];
    if (neg) r = -r;
    return r;
}
extern "C" s32 ScaleByCosine(u8 a, s16 v) { return (v * Sin(a + 0x40)) << 8; }
extern "C" s32 ScaleBySine(u8 a, s16 v) { return (v * Sin(a)) << 8; }
/* The same again; the original has both. */
extern "C" u8 VectorToAngle2(s16 dx, s16 dy) { return VectorToAngle(dx, dy); }

struct Homing : Entity {
    u8 angle, p101; s16 speed; u8 passed;
};
struct Phoenix : Entity {
    u8 turning, p101, angle, p103; s16 speed, p106; Entity *target;
    void Turn() asm("PhoenixHandState_Turn");
};
struct Missile : Entity { u8 p100[0x10]; u8 angle, p111; s16 speed; };
static inline s16 ClampTurn(s16 d) {
    s16 r;
    if (d > 0) { r = 4; if (d < 4) r = d; }
    else if (d < 0) { r = -4; if (d > -4) r = d; }
    else r = 0;
    return r;
}
static inline s16 Diff(u8 a, u8 b) { s16 d = a - b, o; if (a < b) o = a + 0x100 - b; else o = a - 0x100 - b; if (Abs(o) < Abs(d)) d = o; return d; }
static inline s16 DiffAway(u8 a, u8 b) { s16 d = a - b, o; if (a < b) o = a + 0x100 - b; else o = a - 0x100 - b; if (Abs(o) < Abs(d)) d = -o; return d; }
static inline void Turn(u8 *a, s16 d, s16 m) { if (d > 0) { if (d < m) m = d; *a += m; } else if (d < 0) { m = -m; if (d > m) m = d; *a += m; } }
static inline void UnscaleBounds(Entity *e, Rect *b) {
    b->l = Unscale(b->l, e->scaleX);
    b->r = Unscale(b->r, e->scaleX);
    b->t = Unscale(b->t, e->scaleY);
    b->b = Unscale(b->b, e->scaleY);
}
extern "C" {
void FindNearestTargetEntity(Phoenix *e) {
    s16 best = 10000;
    e->target = 0;
    for (ListNode *n = g_pGameState->updateList; n; n = n->next) {
        Entity *t = n->entity;
        if (t->mask & 4) {
            Rect b;
            GetEntityScreenBounds(t, &b);
            UnscaleBounds(e, &b);
            s16 dx = b.l + ((b.r - b.l) >> 1) - e->x;
            s16 dy = b.t + ((b.b - b.t) >> 1) - e->y;
            s16 d = (csqrt((dx * dx + dy * dy) << 12) << 4) >> 16;
            if (e->target == 0 || d < best) {
                e->target = t;
                best = d;
            }
        }
    }
    if (e->target && !e->target->Send(EV_CLAIM, 0, e)) e->target = 0;
}
void HomingProjectileTick(Homing *e) {
    s32 nx = (e->x << 16) + e->xf, ny = (e->y << 16) + e->yf;
    Entity *t = g_pGameState->subject;
    if (!e->passed && t) {
        Rect b;
        GetEntityScreenBounds(t, &b);
        UnscaleBounds(e, &b);
        s16 cx = b.l + ((b.r - b.l) >> 1);
        s16 cy = b.t + ((b.b - b.t) >> 1) + 0x10;
        s16 at = VectorToAngle(cx - e->x, e->y - cy); u8 a = at;
        u8 cur = e->angle; s16 d = a - cur; s16 o; if (a < cur) o = a + 0x100 - cur; else o = a - 0x100 - cur; if (Abs(o) < Abs(d)) d = -o;
        Turn(&e->angle, d, 4);
    }
    nx += ScaleByCosine(e->angle, e->speed);
    ny -= ScaleBySine(e->angle, e->speed);
    e->x = nx >> 16;
    e->xf = nx;
    e->y = ny >> 16;
    e->yf = ny;
}
void HomingMissileTrackTarget(Missile *e) {
    s32 nx = (e->x << 16) + e->xf, ny = (e->y << 16) + e->yf;
    Entity *t = g_pGameState->subject;
    if (t) {
        Rect b;
        GetEntityScreenBounds(t, &b);
        UnscaleBounds(e, &b);
        s16 cx = b.l + ((b.r - b.l) >> 1);
        s16 cy = b.t + ((b.b - b.t) >> 1) + 0x10;
        s16 at = VectorToAngle(cx - e->x, e->y - cy); u8 a = at;
        u8 cur = e->angle; s16 d = a - cur; s16 o; if (a < cur) o = a + 0x100 - cur; else o = a - 0x100 - cur; if (Abs(o) < Abs(d)) d = -o;
        Turn(&e->angle, d, 4);
    }
    s32 vx = ScaleByCosine(e->angle, e->speed);
    if (vx < 0) e->flipX = 0;
    else e->flipX = 1;
    nx += vx;
    ny -= ScaleBySine(e->angle, e->speed);
    e->x = nx >> 16;
    e->xf = nx;
    e->y = ny >> 16;
    e->yf = ny;
}
void HomingProjectile_TrackTarget(Phoenix *e) {
    s32 nx = (e->x << 16) + e->xf, ny = (e->y << 16) + e->yf;
    if (!e->target) FindNearestTargetEntity(e);
    if (e->target) {
        s16 d;
        if (e->turning == 0) d = -4;
        else if (e->turning == 1) d = 4;
        else {
            Rect b;
            GetEntityScreenBounds(e->target, &b);
            UnscaleBounds(e, &b);
            s16 cx = b.l + ((b.r - b.l) >> 1);
            s16 cy = b.t + ((b.b - b.t) >> 1);
            s16 at = VectorToAngle(cx - e->x, e->y - cy); u8 a = at;
            u8 cur = e->angle; d = a - cur; s16 o; if (a < cur) o = a + 0x100 - cur; else o = a - 0x100 - cur; if (Abs(o) < Abs(d)) d = o;
        }
        Turn(&e->angle, d, 4);
    }
    s32 vx = ScaleByCosine(e->angle, e->speed);
    if (vx < 0) { if (e->flipX != 1) EntitySetState(e, (TickFn)&Phoenix::Turn); }
    else if (e->flipX) EntitySetState(e, (TickFn)&Phoenix::Turn);
    nx += vx;
    ny -= ScaleBySine(e->angle, (s16)(e->speed) >> 1);
    e->x = nx >> 16;
    e->xf = nx;
    e->y = ny >> 16;
    e->yf = ny;
}
}
