/* =============================================================================
 * memory.h  --  more memory than the console has, for mods that ask for it
 * =============================================================================
 * A mod whose EvilMod.more_memory says so gets:
 *   - as much texture memory again as the console's 1024x512, for sprites and their
 *     palettes. The game's own allocator goes first, only what it refuses comes here;
 *   - half a megabyte more for the game's heap;
 *   - with EVIL_MORE_EFFECTS, no small effects left out because the console's was full.
 * If nobody asks, a sprite that does not fit is left out, as in the original.
 * ========================================================================== */
#ifndef EVIL_MEMORY_H
#define EVIL_MEMORY_H
#ifdef __cplusplus
extern "C" {
#endif

enum { EVIL_MORE_MEMORY = 1, EVIL_MORE_EFFECTS = 2 };
int  evil_more_memory(void);                /* the most that any mod asks for */

/* For patches.py. Places are in VRAM pixels; the free functions return 0 for the original's. */
void port_more_reset(void);
int  port_more_take(short *x, short *y, int w, int h, int depth);
int  port_more_free(int x, int y);
int  port_more_take_palette(short *x, short *y, int deep);
int  port_more_free_palette(int x, int y);
int  port_more_has_room(int original, int unitsLeft);   /* for another small effect? */
void port_more_used(int *now, int *most, int *all);
extern int g_evilLent;                      /* what the heap was lent, in 16 bytes */
void evil_lend_memory(void);                /* game/lend.cc: once a level is loaded */

#ifdef __cplusplus
}
#endif
#endif
