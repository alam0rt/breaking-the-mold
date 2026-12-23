/*
 * Sending an event to whatever a box touches.
 */
#include "game.hh"
extern "C" u8 CheckBoxOverlap(Entity *e, Point from, Point to);
extern "C" u8 CheckPointInBox(Entity *e, s16 x, s16 y);

/* The first one touched answers. Mask 2 means the player alone. */
s32 GameState::SendInBox(Point a, Point b, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && subject) {
        if (CheckBoxOverlap(subject, a, b)) return subject->Send(ev, arg, from);
        return 0;
    }
    for (SolidNode *n = solids; n; n = n->next) {
        Entity *e = n->item;
        s32 hit = 0;
        if (e != from && (e->mask & mask)) hit = CheckBoxOverlap(e, a, b) != 0;
        if (hit) return e->Send(ev, arg, from);
    }
    return 0;
}
/* Everything touched is told. */
void GameState::SendToAllInBox(Point a, Point b, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && subject) {
        if (CheckBoxOverlap(subject, a, b)) subject->Send(ev, arg, from);
        return;
    }
    for (SolidNode *n = solids; n; n = n->next) {
        Entity *e = n->item;
        s32 hit = 0;
        if (e != from && (e->mask & mask)) hit = CheckBoxOverlap(e, a, b) != 0;
        if (hit) e->Send(ev, arg, from);
    }
}
/* The same for a point. Mask 2 means the player alone. */
s32 GameState::SendAt(s16 x, s16 y, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && subject) {
        if (CheckPointInBox(subject, x, y)) return subject->Send(ev, arg, from);
        return 0;
    }
    for (SolidNode *n = solids; n; n = n->next) {
        Entity *e = n->item;
        s32 hit = 0;
        if (e != from && (e->mask & mask)) hit = CheckPointInBox(e, x, y) != 0;
        if (hit) return e->Send(ev, arg, from);
    }
    return 0;
}
void GameState::SendToAllAt(s16 x, s16 y, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && subject) {
        if (CheckPointInBox(subject, x, y)) subject->Send(ev, arg, from);
        return;
    }
    for (SolidNode *n = solids; n; n = n->next) {
        Entity *e = n->item;
        s32 hit = 0;
        if (e != from && (e->mask & mask)) hit = CheckPointInBox(e, x, y) != 0;
        if (hit) e->Send(ev, arg, from);
    }
}
u8 GameState::AnyInBox(Point a, Point b, u16 mask) {
    if (mask == 2 && subject) {
        if (CheckBoxOverlap(subject, a, b)) return 1;
    } else {
        for (SolidNode *n = solids; n; n = n->next) {
            Entity *e = n->item;
            s32 hit = 0;
            if (e->mask & mask) hit = CheckBoxOverlap(e, a, b) != 0;
            if (hit) return 1;
        }
    }
    return 0;
}
