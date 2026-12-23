/*
 * Lists of plain shapes, which a ScreenSprite (entity.hh) shows one after another.
 */
#ifndef SHAPES_HH
#define SHAPES_HH
#include "drawable.hh"

/* Any packet for the drawing chip. */
struct Packet { u32 tag; u8 r, g, b, code; };
/* A list of plain shapes: triangles and four-sided ones, with flat or shaded colours. */
struct ShapeList : Drawable {
    void **shapes; DrOffset after[2], before[2]; DrMode mode[2]; u8 blend; /* 10, 14, 2C, 44, 54 */
    ShapeList(s16 z);
    void Draw() asm("SubmitPrimitiveBufferToGPU");
    void SetShapes(void **list) { shapes = list; }
    void SetBlend(u8 mode) { blend = mode; }
};

#endif
