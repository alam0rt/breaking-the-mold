/*
 * Walking along a list of points at so many ticks a leg.
 */
#include "game.hh"

#define DISTANCE(a, b) ((a) <= (b) ? (b) - (a) : (a) - (b))

/* The longer side of the leg sets the pace; the shorter side follows. */
extern "C" void InterpolateTimedPathPosition(s16 *time, Point *out, Point *path, s16 count, s16 ticks) {
    s16 leg = *time / ticks;
    s32 rest = *time % ticks;
    if (leg >= count) {
        leg = 0;
        *time = rest;
    }
    s16 step = *time % ticks;
    out->x = path[leg].x;
    out->y = path[leg].y;
    Point from = path[leg];
    Point to;
    if (leg + 1 >= count) to = path[0];
    else to = path[leg + 1];
    s16 dx = DISTANCE(from.x, to.x);
    s16 dy = DISTANCE(from.y, to.y);
    if (dx >= dy) {
        if (dx == 0) return;
        s16 done = dx * step / ticks;
        if (from.x <= to.x) out->x += done;
        else out->x -= done;
        if (from.y <= to.y) out->y = path[leg].y + done * dy / dx;
        else out->y = path[leg].y - done * dy / dx;
    } else {
        s16 done = dy * step / ticks;
        if (from.x <= to.x) out->x = path[leg].x + done * dx / dy;
        else out->x = path[leg].x - done * dx / dy;
        if (from.y <= to.y) out->y += done;
        else out->y -= done;
    }
}
