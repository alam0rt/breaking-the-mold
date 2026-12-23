/*
 * This frame's drawing commands. Each kind has its own array, which is emptied
 * at the start of a frame; a full one gives 0 and the thing is not drawn.
 */
#include "screen.hh"
#define TAKE(T, pool, size) \
    FrameBuffer *f = frame; \
    s16 n = f->pool.used; \
    if (n == size) return 0; \
    f->pool.used = n + 1; \
    u8 *items = (u8 *)f->pool.items; \
    return (T *)(items + n * sizeof(T));
Sprt *Screen::NewSprite() { TAKE(Sprt, sprites, 200) }
DrMode *Screen::NewMode() { TAKE(DrMode, modes, 200) }
PolyFT4 *Screen::NewTexturedQuad() { TAKE(PolyFT4, quadsTextured, 100) }
PolyF3 *Screen::NewTriangle() { TAKE(PolyF3, triangles, 100) }
PolyF4 *Screen::NewQuad() { TAKE(PolyF4, quads, 100) }
PolyG3 *Screen::NewShadedTriangle() { TAKE(PolyG3, trianglesShaded, 100) }
PolyG4 *Screen::NewShadedQuad() { TAKE(PolyG4, quadsShaded, 100) }
