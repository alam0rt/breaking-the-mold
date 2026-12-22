/*
 * Moving through a menu with the controller.
 */
#include "game.hh"

/* What a menu can do with one of its entries. */
struct MenuItem : EntityBase {
    virtual ~MenuItem();
    virtual void Slot2();
    virtual void Slot3();
    virtual void Select();                  /* 20 */
    virtual void Deselect();
    virtual void Confirm(u8 start);         /* 30 */
    virtual void Cancel();
    virtual void Right();                   /* 40 */
    virtual void Left();
    virtual void Press(s32 button);         /* 50 */
};
extern "C" void PlaySoundEffect(u32 id, s32 pan, s32 flag);

struct MenuScreen : Entity {
    Pad *pad;                               /* 100 */
    MenuItem *items[10]; u8 count, current, p12E[3], heldFor; /* 104, 12C, 131 */
};

extern "C" void MenuInputHandler(MenuScreen *m) {
    if (!m->count) return;
    if (m->pad->pressed & 0x4000) {
        if (m->current == m->count - 1) {
            m->items[m->current]->Deselect();
            m->current = 0;
            m->items[0]->Select();
        } else {
            m->items[m->current]->Deselect();
            m->current++;
            m->items[m->current]->Select();
        }
        PlaySoundEffect(0x646C2CC0, 0xA0, 0);
    } else if (m->pad->pressed & 0x1000) {
        if (m->current == 0) {
            m->items[0]->Deselect();
            m->current = m->count - 1;
            m->items[m->current]->Select();
        } else {
            m->items[m->current]->Deselect();
            m->current--;
            m->items[m->current]->Select();
        }
        PlaySoundEffect(0x646C2CC0, 0xA0, 0);
    }
    if (m->pad->pressed & 0x8000) {
        m->items[m->current]->Left();
        m->heldFor = 0;
    } else if (m->pad->held & 0x8000) {
        if (++m->heldFor > 10) {
            m->items[m->current]->Left();
            m->heldFor = 0;
        }
    } else if (m->pad->pressed & 0x2000) {
        m->items[m->current]->Right();
        m->heldFor = 0;
    } else if (m->pad->held & 0x2000) {
        if (++m->heldFor > 10) {
            m->items[m->current]->Right();
            m->heldFor = 0;
        }
    }
    if ((m->pad->pressed & 0x40) || (m->pad->pressed & 0x800)) m->items[m->current]->Confirm((m->pad->pressed >> 11) & 1);
    else if (m->pad->pressed & 0x10) m->items[m->current]->Cancel();
    if (m->pad->pressed & 0x10) m->items[m->current]->Press(2);
    else if (m->pad->pressed & 0x80) m->items[m->current]->Press(1);
    else if (m->pad->pressed & 0x20) m->items[m->current]->Press(3);
    else if (m->pad->pressed & 0x40) m->items[m->current]->Press(0);
    else if (m->pad->pressed & 0x4) m->items[m->current]->Press(4);
    else if (m->pad->pressed & 0x1) m->items[m->current]->Press(5);
    else if (m->pad->pressed & 0x8) m->items[m->current]->Press(6);
    else if (m->pad->pressed & 0x2) m->items[m->current]->Press(7);
}
