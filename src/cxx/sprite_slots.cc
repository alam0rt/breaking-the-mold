/*
 * Sprites kept decoded in video memory, every picture at once.
 */
#include "screen.hh"
#include "sprite_slots.hh"

extern "C" {
u16 GetClut(s32 x, s32 y);
void LoadImage(void *rect, void *pixels);
u16 LoadClut(void *colours, s32 x, s32 y);
void memset_entrypoint(void *p, s32 size, s32 v);
}

SlotTable slotTable asm("D_8009AE58");
SlotTable *spriteTable = &slotTable;

SlotTable::SlotTable() {
    for (s16 i = 0; i < 20; i++) slots[i].id = 0;
}

SlotTable::~SlotTable() { FreeAll(); }

/* Decodes every frame of a sprite into video memory. */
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
        if (g_pBlbHeapBase->TakePalette(&s->clut, 1)) s->clutId = GetClut(s->clut.x, s->clut.y);
        else s->clutId = 0;
        VramRect to;
        if (depth == 0) {
            to.x = s->clut.x;
            to.y = s->clut.y;
            to.w = 16;
            to.h = 1;
            LoadImage(&to, r.palette);
        } else if (depth == 1) {
            LoadClut(r.palette, s->clut.x, s->clut.y);
        }
        DrawSync(0);
        SlotFrame *p = (SlotFrame *)AllocateFromHeap(g_pBlbHeapBase, sizeof(SlotFrame), s->count, 0);
        s->frames = p;
        s32 even = ~1;
        for (s16 n = 0; n < s->count; p++, n++) {
            Frame *f = r.frames + (u16)n;
            p->frame = f;
            u16 w = f->box.r + 3;
            w &= 0xFFFC;
            s32 all = w;
            p->owned = g_pBlbHeapBase->TakeTexture(&p->vram, depth, w, f->box.b);
            if (p->owned) {
                p->tpage = GetTPage(depth, 0, p->vram.X() & ~0x3F, p->vram.Y() & ~0xFF);
                if (depth == 0) p->u = (p->vram.x & 0x3F) << 2;
                else if (depth == 1) p->u = (p->vram.x & 0x3F) << 1;
                else p->u = p->vram.x & 0x3F;
                p->v = p->vram.y;
                s32 t = all << 16;
                s32 wide = t >> 16;
                u8 *buf = (u8 *)AllocateFromHeap(g_pBlbHeapBase, 1, wide * f->box.b, 0);
                memset_entrypoint(buf, (u16)(all * (u16)f->box.b), 0);
                r.Draw(n, buf, wide, 0, 0);
                to.x = p->vram.x;
                to.y = p->vram.y;
                t = 0; /* no code, but keeps the two shifts apart */
                s32 words;
                if (depth == 0) words = (wide >> 2) + 1;
                else if (depth == 1) words = (wide >> 1) + 1;
                else words = all + 1;
                to.w = words & even;
                /* No code either: these fix the order of the lines around them. */
                if (buf) t = 0;
                if (buf) t = 0;
                to.h = f->box.b;
                LoadImage(&to, buf);
                FreeFromHeap(g_pBlbHeapBase, buf, 0, 0);
                DrawSync(0);
            }
        }
    }
}

void SlotTable::LoadList(u32 *ids) {
    while (*ids) Load(*ids++);
}

void SlotTable::Free(u8 n) {
    if (slots[n].clutId) g_pBlbHeapBase->FreePalette(&slots[n].clut);
    SlotFrame *p = slots[n].frames;
    for (s16 i = 0; i < slots[n].count; i++, p++)
        if (p->owned) g_pBlbHeapBase->FreeTexture(p->vram);
    FreeFromHeap(g_pBlbHeapBase, slots[n].frames, 0, 0);
    slots[n].id = 0;
}

void SlotTable::FreeId(u32 id) {
    for (s16 i = 0; i < 20; i++) {
        if (slots[i].id == id) {
            Free(i);
            return;
        }
    }
}
void SlotTable::FreeList(u32 *ids) {
    while (*ids) {
        FreeId(*ids);
        ids++;
    }
}
void SlotTable::FreeAll() {
    for (s16 i = 0; i < 20; i++) if (slots[i].id) Free(i);
}
Slot *SlotTable::FindSlot(u32 id) { return Find(id); }

FrameRef::FrameRef() { data = 0; }
FrameRef::FrameRef(u32 id) { data = spriteTable->Find(id); }
void FrameRef::Set(u32 id) { data = spriteTable->Find(id); }
u8 FrameRef::IsSet() { return data != 0; }
Point FrameRef::Size() { return ((Slot *)data)->size; }
u16 FrameRef::Count() { return ((Slot *)data)->count; }
Frame *FrameRef::FrameAt(u16 n) { return ((Slot *)data)->frames[n].frame; }
/* Draw a sprite with a frame that is already in video memory. */
void FrameRef::ShowOn(SpriteContext *s, u16 n) {
    SlotFrame *frame = &((Slot *)data)->frames[n];
    u16 page = frame->tpage;
    u8 u = frame->u, v = frame->v;
    s->ownsVram = 1;
    s->tpage = (page & 0xFF9F) | (s->tpage & 0x60);
    s->texU = u;
    s->texV = v;
    s->clutUsed = ((Slot *)data)->clutId;
}
