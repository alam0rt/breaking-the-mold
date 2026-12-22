# LoadSpriteFramesToVRAM: draft that does not match yet

This is `SlotTable::Load`, the only function of `src/layer.c` still in assembly. Add the code to
`src/cxx/layer.cc` and check it with `python3 tools/cxx_check.py src/cxx/layer.cc -v LoadSpriteFramesToVRAM`.

What is left, apart from register names:

- The ROM computes `(s16)w` once, then shifts that value right by 2 or 1. Our compiler folds the two
  shifts into one (`sra` by 18 or 17) and keeps the intermediate value alive.
- In the 16-bit case the ROM adds 1 to the unextended width; ours uses the sign-extended one.

Tried without success: `s16`, `u16` and `s32` widths, a separate sign-extended copy, `do { } while (0)`
around each step, and a dead conditional before the word count.

```cpp
static inline s16 Words(u8 depth, s16 w) {
    if (depth == 0) return (w >> 2) + 1 & ~1;
    if (depth == 1) return (w >> 1) + 1 & ~1;
    return w + 1 & ~1;
}

void SlotTable::Load(u32 id) {
    s16 i;
    for (i = 0; i < 20; i++) if (slots[i].id == id) return;
    for (i = 0; i < 20; i++) if (!slots[i].id) break;
    if (i < 20) {
        Slot *s = &slots[i];
        s->id = id;
        SpriteRef r(id);
        s->count = r.count;
        s->size = r.Size();
        s->blend = r.blend;
        u8 depth = 1;
        if (AllocateCLUTSlot(g_pBlbHeapBase, &s->clut, 1)) s->clutId = GetClut(s->clut.x, s->clut.y);
        else s->clutId = 0;
        VramRect to;
        if (depth == 0) {
            to.x = s->clut.x;
            to.y = s->clut.y;
            to.w = 16;
            to.h = 1;
            LoadImage(&to, *(void **)r.p04);
        } else if (depth == 1) {
            LoadClut(*(void **)r.p04, s->clut.x, s->clut.y);
        }
        DrawSync(0);
        SlotFrame *p = (SlotFrame *)AllocateFromHeap(g_pBlbHeapBase, sizeof(SlotFrame), s->count, 0);
        s->frames = p;
        for (s16 n = 0; n < s->count; p++, n++) {
            Frame *f = (Frame *)r.header + (u16)n;
            p->frame = f;
            s16 w = (u16)(f->box.r + 3) & 0xFFFC;
            p->owned = AllocateVRAMSlot(g_pBlbHeapBase, &p->vram, depth, w, f->box.b);
            if (p->owned) {
                p->tpage = GetTPage(depth, 0, p->VramX() & ~0x3F, p->VramY() & ~0xFF);
                if (depth == 0) p->u = (p->vram.x & 0x3F) << 2;
                else if (depth == 1) p->u = (p->vram.x & 0x3F) << 1;
                else p->u = p->vram.x & 0x3F;
                p->v = p->vram.y;
                s16 wide = w;
                u8 *buf = (u8 *)AllocateFromHeap(g_pBlbHeapBase, 1, wide * f->box.b, 0);
                memset_entrypoint(buf, (u16)(w * f->box.b) & 0xFFFC, 0);
                RenderSprite(&r, n, buf, wide, 0, 0);
                to.x = p->vram.x;
                to.y = p->vram.y;
                to.w = Words(depth, w);
                to.h = f->box.b;
                LoadImage(&to, buf);
                FreeFromHeap(g_pBlbHeapBase, buf, 0, 0);
                DrawSync(0);
            }
        }
    }
}
```
