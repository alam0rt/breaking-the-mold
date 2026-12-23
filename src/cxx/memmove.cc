/* The game's own memmove. Returns where it stopped, not where it began. */
#include "types.hh"
extern "C" void *memmove(void *dest, const void *source, s32 size) {
    u8 *to = (u8 *)dest;
    u8 *from = (u8 *)source;
    if (to >= from) {
        while (size-- > 0) to[size] = from[size];
    } else {
        while (size-- > 0) *to++ = *from++;
    }
    return to;
}
