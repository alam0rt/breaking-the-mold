/* The game's own memmove. Returns where it stopped, not where it began. */
typedef unsigned char u8; typedef int s32;
extern "C" u8 *memmove(u8 *to, u8 *from, s32 size) {
    if (to >= from) {
        while (size-- > 0) to[size] = from[size];
    } else {
        while (size-- > 0) *to++ = *from++;
    }
    return to;
}
