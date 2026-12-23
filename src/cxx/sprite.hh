/*
 * Sprites as a level file holds them: pictures packed as runs of pixels.
 */
#ifndef SPRITE_HH
#define SPRITE_HH
#include "heap.hh"

/* One picture of an animation. */
struct Frame { s32 event; u16 duration; Rect box; s16 dx, dy; Rect hit; u8 p1A[2]; u32 flags; u32 pixels;
    s16 Stride() { return (u16)(box.r + 3) & 0xFFFC; } };
/* Unpacking: runs of clear and solid pixels, then the solid ones. */
struct Unpacker {
    u32 runs; s32 stride; u8 *to; u16 *run; u8 *pixels; u16 flipX;
    void *operator new(u32 size);
};
/* A sprite in a level file: its pictures and the colours of its first animation. */
struct SpriteRef {
    Frame *frames; void *palette; u8 *pixels; /* 00 .. 08 */
    Point size; u16 count; u8 blend, found; /* 0C .. 13 */
    SpriteRef();
    SpriteRef(u32 id);
    s32 Load(u32 id) asm("InitSpriteContext");
    void Draw(u16 frame, u8 *to, s32 stride, u8 flipX, u8 flipY) asm("RenderSprite");
    Point Size() { return size; }
    u8 Blend() { return blend; }
    void Clear() asm("ClearSpriteContext");
    void StartUnpacking(Unpacker *u, u16 frame, u8 *to, s32 stride, u8 flipX, u8 flipY) asm("GetFrameMetadata");
    u8 Unpack(Unpacker *u, u16 rows) asm("DecodeRLESpriteChecked");
};

#endif
