/*
 * More memory for the game's heap, see include/memory.h. The heap is a list of free pieces, in
 * the order of their addresses, and takes the first that is large enough. So the one lent lies
 * above the console's two megabytes, in what the port keeps free there (port_heap.c): nothing
 * is any different until the game's own is full. It is lent once the level is loaded:
 * before that, the first piece has to be the one that lies behind the level's data. Loading
 * a level makes a new list.
 */
#include "game.hh"
#include "screen.hh"
#include "memory.h"

extern "C" {
void *port_psx2host(unsigned psx_addr);
int g_evilLent;                      /* in the heap's units of 16 bytes */
}
extern "C" void evil_lend_memory() {
    enum { SIZE = 512 * 1024 };
    u8 *more = (u8 *)port_psx2host(0x80800000);
    s32 size = SIZE - 32, most = (0xFFF0 - SCREEN->unitsLeft) * 16;     /* it counts in 16 bits */
    g_evilLent = 0;
    if (!evil_more_memory()) return;
    if (size > most) size = most;
    if (size <= 0) return;
    g_evilLent = SCREEN->unitsLeft;
    FreeFromHeap(g_pScreen, more + 4, size, 1);
    g_evilLent = SCREEN->unitsLeft - g_evilLent;
}
