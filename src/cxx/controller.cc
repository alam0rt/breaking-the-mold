/*
 * The controller, and a recording of it.
 */
#include "game.hh"
extern "C" void UpdateInputState(Pad *p, u16 now) {
    if (p->playing && p->index < *p->count && !now) {
        p->pressed = p->steps[p->index].buttons & ~p->held;
        p->held = p->steps[p->index].buttons;
        if (--p->timer == 0) {
            p->index++;
            p->timer = p->steps[p->index].frames;
        }
    } else if (p->playing) {
        p->playing = 0;
        p->pressed = 0;
        p->held = 0;
    } else {
        p->pressed = now & ~p->held;
        p->held = now;
    }
    if (p->recording && *p->count < 0x400) {
        if (*p->count == 0) {
            p->steps[p->index].frames = 1;
            p->steps[p->index].buttons = now;
            (*p->count)++;
        } else if (p->steps[p->index].buttons == now) {
            p->steps[p->index].frames++;
        } else {
            p->index++;
            p->steps[p->index].frames = 1;
            p->steps[p->index].buttons = now;
            (*p->count)++;
        }
    } else p->recording = 0;
}
