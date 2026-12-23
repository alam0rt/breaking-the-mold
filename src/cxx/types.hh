#ifndef TYPES_HH
#define TYPES_HH
/* The basic types every file uses. */
typedef signed char s8; typedef short s16; typedef int s32; typedef unsigned short u16; typedef unsigned char u8; typedef unsigned int u32;
struct Rect { s16 l, t, r, b; };
struct Point { s16 x, y; };
struct Color { u8 r, g, b; };
struct VramRect {
    s16 x, y, w, h;
#ifdef __cplusplus
    VramRect() { }
    VramRect(s16 left, s16 top, s16 wide, s16 high) { x = left; y = top; w = wide; h = high; }
    s32 X() { return x; }
    s32 Y() { return y; }
#endif
};

/* Sony's C library, and the fast fill from crt0.s. */
extern "C" {
s32 rand();
void srand(u32 seed);
s32 strcmp(const char *a, const char *b);
void *memcpy(void *to, const void *from, u32 size);
void *memmove(void *to, const void *from, s32 size);
void memset_entrypoint(void *to, s32 size, s32 value);
}
#endif
