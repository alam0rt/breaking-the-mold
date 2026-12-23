/*
 * Finding the point a given distance along a path. "Distance" is measured on the
 * longer axis of each leg, so diagonal legs are travelled faster.
 */
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32;
struct Point { s16 x, y; };
struct Rect { s16 l, t, r, b; };
static inline s16 Apart(s16 b, s16 a) { if (a >= b) return a - b; return b - a; }

/* When the walk passes the end it starts again, and the caller's distance is
   cut to what was left. `open` paths have no leg from the last point back. */
extern "C" void UpdateEntityAlongPath(s16 *distance, Point *pos, Point *points, s16 count, u8 open) {
    s16 left = *distance;
    s16 i = 0;
    pos->x = points[0].x;
    pos->y = points[0].y;
    if (left > 0) do {
        if (open && i == count - 1) {
            i = 0;
            *distance = left;
        }
        Point from = points[i];
        Point to;
        if (i + 1 >= count) to = points[0];
        else to = points[i + 1];
        s16 dx, dy;
        { s16 a = to.x; s16 b = from.x; if (b <= a) dx = a - b; else dx = b - a; }
        { s16 a = to.y; s16 b = from.y; if (b <= a) dy = a - b; else dy = b - a; }
        if (dx >= dy) {
            if (left >= dx) {
                left -= dx;
                i++;
                if (i >= count) {
                    i = 0;
                    *distance = left;
                }
                pos->x = points[i].x;
                pos->y = points[i].y;
            } else {
                if (from.x <= to.x) pos->x += left;
                else pos->x -= left;
                if (from.y <= to.y) pos->y = points[i].y + left * dy / dx;
                else pos->y = points[i].y - left * dy / dx;
                left = 0;
            }
        } else {
            if (left >= dy) {
                left -= dy;
                i++;
                if (i >= count) {
                    i = 0;
                    *distance = left;
                }
                pos->x = points[i].x;
                pos->y = points[i].y;
            } else {
                if (from.x <= to.x) pos->x = points[i].x + left * dx / dy;
                else pos->x = points[i].x - left * dx / dy;
                if (from.y <= to.y) pos->y += left;
                else pos->y -= left;
                left = 0;
            }
        }
    } while (left > 0);
}
