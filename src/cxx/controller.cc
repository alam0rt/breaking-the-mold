/*
 * The controller, and a recording of it.
 */
typedef unsigned char u8; typedef unsigned short u16; typedef int s32;
struct PadStep { u16 buttons, frames; };
struct Pad { u16 held, pressed; u8 recording, playing, p06[2]; u16 *count; PadStep *steps; u16 at, left; };
extern "C" void UpdateInputState(Pad *p, u16 now) {
    if (p->playing && p->at < *p->count && !now) {
        p->pressed = p->steps[p->at].buttons & ~p->held;
        p->held = p->steps[p->at].buttons;
        if (--p->left == 0) {
            p->at++;
            p->left = p->steps[p->at].frames;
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
            p->steps[p->at].frames = 1;
            p->steps[p->at].buttons = now;
            (*p->count)++;
        } else if (p->steps[p->at].buttons == now) {
            p->steps[p->at].frames++;
        } else {
            p->at++;
            p->steps[p->at].frames = 1;
            p->steps[p->at].buttons = now;
            (*p->count)++;
        }
    } else p->recording = 0;
}
