/*
 * The controller, and a recording of it.
 */
#include "game.hh"
void Pad::Update(u16 now) {
    if (playing && index < *count && !now) {
        pressed = steps[index].buttons & ~held;
        held = steps[index].buttons;
        if (--timer == 0) {
            index++;
            timer = steps[index].frames;
        }
    } else if (playing) {
        playing = 0;
        pressed = 0;
        held = 0;
    } else {
        pressed = now & ~held;
        held = now;
    }
    if (recording && *count < 0x400) {
        if (*count == 0) {
            steps[index].frames = 1;
            steps[index].buttons = now;
            (*count)++;
        } else if (steps[index].buttons == now) {
            steps[index].frames++;
        } else {
            index++;
            steps[index].frames = 1;
            steps[index].buttons = now;
            (*count)++;
        }
    } else recording = 0;
}
