/*
 * This frame's drawing commands. Each kind has its own array, which is emptied
 * at the start of a frame; a full one gives 0 and the thing is not drawn.
 */
#include "screen.hh"
#define TAKE(T, pool, size) \
    FrameBuffer *f = s->frame; \
    s16 n = f->pool.used; \
    if (n == size) return 0; \
    f->pool.used = n + 1; \
    u8 *items = (u8 *)f->pool.items; \
    return (T *)(items + n * sizeof(T));
extern "C" {
Sprt *AllocPrim20(Screen *s) { TAKE(Sprt, sprites, 200) }
DrMode *AllocPrim8(Screen *s) { TAKE(DrMode, modes, 200) }
PolyFT4 *AllocPrim40(Screen *s) { TAKE(PolyFT4, quadsTextured, 100) }
PolyF3 *AllocPrim20_Pool3(Screen *s) { TAKE(PolyF3, triangles, 100) }
PolyF4 *AllocPrim24(Screen *s) { TAKE(PolyF4, quads, 100) }
PolyG3 *AllocPrim28(Screen *s) { TAKE(PolyG3, trianglesShaded, 100) }
PolyG4 *AllocPrim36(Screen *s) { TAKE(PolyG4, quadsShaded, 100) }
}
