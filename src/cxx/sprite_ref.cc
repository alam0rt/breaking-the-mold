/*
 * One sprite of a level file, and unpacking its pictures.
 */
#include "sprite.hh"

/* A sprite file has a list of its animations, then their frames. */
struct Animation { u32 id; u16 frames, firstFrame, flags, p0A; };
struct SpriteFile { u16 count, frames; u32 pixels, palette; Animation list[1]; };
extern "C" u8 DecodeRLESpriteCore(void *unused, Unpacker *u, u16 rows);
extern "C" void *LookupSpriteById(u32 id);

SpriteRef::SpriteRef() { SpriteRef::Clear(); }
SpriteRef::SpriteRef(u32 id) { Load(id); }
void SpriteRef::Clear() {
    frames = 0;
    palette = 0;
    pixels = 0;
    size.x = 0;
    size.y = 0;
    count = 0;
    blend = 0;
    found = 0;
}
s32 SpriteRef::Load(u32 id) {
    Clear();
    u8 *file = (u8 *)LookupSpriteById(id);
    SpriteFile *f;
    Animation *list, *a;
    u32 i, n;
    if (!file) goto missing;
    f = (SpriteFile *)file;
    list = (Animation *)(file + 12);
    for (i = 0; i < f->count; i++) if (list[i].id == id) break;
    if (i >= f->count) goto missing;
    a = (Animation *)(i * sizeof(Animation) + (u32)list);
    count = a->frames;
    frames = (Frame *)(file + f->frames + a->firstFrame);
    pixels = file + f->pixels;
    blend = a->flags;
    if (f->palette) palette = file + f->palette;
    /* As big as its biggest frame. */
    for (n = 0; ; n++) {
        Rect box;
        if (n >= count) goto measured;
        box = frames[n].box;
        if (size.x < box.r) size.x = box.r;
        if (size.y < box.b) size.y = box.b;
    }
measured:
    found = 1;
    return 1;
missing:
    return 0;
}
void SpriteRef::Draw(u16 frame, u8 *to, s32 stride, u8 flipX, u8 flipY) {
    if (found) {
        Unpacker *u = (Unpacker *)AllocateFromHeap(g_pBlbHeapBase, sizeof(Unpacker), 1, 0);
        StartUnpacking(u, frame, to, stride, flipX, flipY);
        Unpack(u, 0xFFFF);
        FreeFromHeap(g_pBlbHeapBase, u, 0, 0);
    }
}
void SpriteRef::StartUnpacking(Unpacker *u, u16 frame, u8 *to, s32 stride, u8 flipX, u8 flipY) {
    if (found) {
        u16 width = frames[frame].box.r;
        u16 height = frames[frame].box.b;
        u->run = (u16 *)(pixels + frames[frame].pixels);
        u->runs = *u->run;
        u->run++;
        u->pixels = (u8 *)(u->run + u->runs);
        u->stride = (u16)stride;
        u->to = to;
        u->flipX = flipX;
        if (flipY) {
            u->stride = -u->stride;
            u->to += stride * (height - 1);
        }
        if (flipX) u->to += width - 1;
    }
}
u8 SpriteRef::Unpack(Unpacker *u, u16 rows) {
    if (!found) return 1;
    return DecodeRLESpriteCore(0, u, rows);
}
