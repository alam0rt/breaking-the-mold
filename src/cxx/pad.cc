/*
 * The two controllers, and recordings of them. Both pads are constructed before
 * main, by the function gcc makes for a file with such variables,
 * _GLOBAL_.I.<first symbol of the file>.
 */
#include "pad.hh"

Pad::Pad() {
    held = 0;
    pressed = 0;
    recording = 0;
    playing = 0;
    SetRecording((void *)0x80780000);
}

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

/* A recording: how many steps, then the steps. */
void Pad::SetRecording(void *where) {
    count = (u16 *)where;
    steps = (PadStep *)((u8 *)where + 4);
}
void Pad::Record(u8 on) {
    if (!playing) {
        recording = on;
        if (on) {
            playing = 0;
            *count = 0;
            index = 0;
            timer = 0;
        }
    }
}
void Pad::Play(u8 on) {
    if (!playing || !on) {
        playing = on;
        if (on) {
            recording = 0;
            index = 0;
            timer = steps->frames;
        }
    }
}

Pad firstPad asm("D_8009B14C"), secondPad asm("D_8009B160");
Pad *pad1 asm("D_800A5964") = &firstPad, *pad2 asm("D_800A5968") = &secondPad;
/* What each button does, until the player chooses another layout. */
extern "C" u16 jumpButton asm("D_800A596C") = PADRdown;
extern "C" u16 shootButton asm("D_800A596E") = PADRright;
extern "C" u16 runButton asm("D_800A5970") = PADRleft;
