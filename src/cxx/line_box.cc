/*
 * Does a line cross a box?
 */
typedef unsigned char u8; typedef short s16; typedef int s32;
struct Point { s16 x, y; };
extern "C" u8 LineSegmentIntersectsRect(Point a, Point b, Point from, Point to) {
    if (a.x > b.x) {
        Point t = a;
        a = b;
        b = t;
    }
    if (to.x < a.x || b.x < from.x) return 0;
    if (a.x < from.x) {
        a.y += (b.y - a.y) * (from.x - a.x) / (b.x - a.x);
        a.x = from.x;
    }
    if (to.x < b.x) {
        b.y -= (b.y - a.y) * (b.x - to.x) / (b.x - a.x);
        b.x = to.x;
    }
    if (a.y > b.y) {
        Point t = a;
        a = b;
        b = t;
    }
    if (a.y > to.y || b.y < from.y) return 0;
    return 1;
}
