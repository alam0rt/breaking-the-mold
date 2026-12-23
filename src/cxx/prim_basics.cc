/*
 * This frame's drawing commands. Each kind has its own array, which is emptied
 * at the start of a frame; a full one gives 0 and the thing is not drawn.
 */
typedef unsigned char u8; typedef short s16; typedef int s32; typedef unsigned int u32;
template <class T, int N> struct Pool { T items[N]; s16 used, p; };
#define TAKE(T, pool, size) \
    Frame *f = s->frame; \
    s16 n = f->pool.used; \
    if (n == size) return 0; \
    f->pool.used = n + 1; \
    u8 *items = (u8 *)f->pool.items; \
    return (T *)(items + n * sizeof(T));
struct Words2 { u32 w[2]; }; struct Words5 { u32 w[5]; }; struct Words6 { u32 w[6]; };
struct Words7 { u32 w[7]; }; struct Words9 { u32 w[9]; }; struct Words10 { u32 w[10]; };
struct Frame {
    u8 p00[0x74];                           /* drawing and display areas */
    Pool<Words5, 200> sprites;              /* 74 */
    Pool<Words2, 200> modes;                /* 1018 */
    Pool<Words10, 100> quadsTextured;       /* 165C */
    Pool<Words5, 100> triangles;            /* 2600 */
    Pool<Words6, 100> quads;                /* 2DD4 */
    Pool<Words7, 100> trianglesShaded;      /* 3738 */
    Pool<Words9, 100> quadsShaded;          /* 422C */
};
struct Screen { u8 p00[0xA084]; Frame *frame; };
extern "C" {
Words5 *AllocPrim20(Screen *s) { TAKE(Words5, sprites, 200) }
Words2 *AllocPrim8(Screen *s) { TAKE(Words2, modes, 200) }
Words10 *AllocPrim40(Screen *s) { TAKE(Words10, quadsTextured, 100) }
Words5 *AllocPrim20_Pool3(Screen *s) { TAKE(Words5, triangles, 100) }
Words6 *AllocPrim24(Screen *s) { TAKE(Words6, quads, 100) }
Words7 *AllocPrim28(Screen *s) { TAKE(Words7, trianglesShaded, 100) }
Words9 *AllocPrim36(Screen *s) { TAKE(Words9, quadsShaded, 100) }
}
