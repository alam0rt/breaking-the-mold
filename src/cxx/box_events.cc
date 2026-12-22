/*
 * Sending an event to whatever a box touches.
 */
#include "game.hh"
extern "C" u8 CheckBoxOverlap(Entity *e, Point from, Point to);
extern "C" {

/* The first one touched answers. Mask 2 means the player alone. */
s32 DispatchEventToCollidingEntity(GameState *gs, Point a, Point b, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && gs->subject) {
        if (CheckBoxOverlap(gs->subject, a, b)) return gs->subject->Send(ev, arg, from);
        return 0;
    }
    for (ListNode *n = gs->updateList; n; n = n->next) {
        Entity *e = n->entity;
        s32 hit = 0;
        if (e != from && (e->mask & mask)) hit = CheckBoxOverlap(e, a, b) != 0;
        if (hit) return e->Send(ev, arg, from);
    }
    return 0;
}
/* Everything touched is told. */
void BroadcastBoxCollision(GameState *gs, Point a, Point b, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && gs->subject) {
        if (CheckBoxOverlap(gs->subject, a, b)) gs->subject->Send(ev, arg, from);
        return;
    }
    for (ListNode *n = gs->updateList; n; n = n->next) {
        Entity *e = n->entity;
        s32 hit = 0;
        if (e != from && (e->mask & mask)) hit = CheckBoxOverlap(e, a, b) != 0;
        if (hit) e->Send(ev, arg, from);
    }
}
}
