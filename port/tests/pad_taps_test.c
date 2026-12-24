/* cc -Iport/include port/tests/pad_taps_test.c -o /tmp/t && /tmp/t */
#include <stdio.h>
#include "pad_taps.h"

#define JUMP 0x40u
#define LEFT 0x8000u
#define RIGHT 0x2000u

static int failed;
static void is(const char *what, unsigned got, unsigned want) {
    if (got == want) return;
    failed = 1;
    printf("%s: %04x instead of %04x\n", what, got, want);
}

int main(void) {
    PadTaps t = { 0 };
    is("nothing", pad_taps_step(&t, 0), 0);

    pad_taps_change(&t, JUMP); pad_taps_change(&t, 0);
    is("a tap", pad_taps_step(&t, 0), JUMP);
    is("after a tap", pad_taps_step(&t, 0), 0);

    pad_taps_change(&t, JUMP);
    is("down", pad_taps_step(&t, JUMP), JUMP);
    is("held", pad_taps_step(&t, JUMP), JUMP);
    pad_taps_change(&t, 0); pad_taps_change(&t, JUMP);
    is("again: up first", pad_taps_step(&t, JUMP), 0);
    is("again: then down", pad_taps_step(&t, JUMP), JUMP);
    is("again: held", pad_taps_step(&t, JUMP), JUMP);
    pad_taps_change(&t, 0); pad_taps_change(&t, JUMP); pad_taps_change(&t, 0);
    is("let go, a tap: up first", pad_taps_step(&t, 0), 0);
    is("let go, a tap: then down", pad_taps_step(&t, 0), JUMP);
    is("let go, a tap: over", pad_taps_step(&t, 0), 0);

    pad_taps_change(&t, RIGHT); pad_taps_change(&t, 0); pad_taps_change(&t, LEFT);
    is("the way that is held wins", pad_taps_step(&t, LEFT), LEFT);
    is("no event, only the state", pad_taps_step(&t, LEFT | JUMP), LEFT | JUMP);
    pad_taps_change(&t, LEFT); pad_taps_change(&t, LEFT | JUMP);
    pad_taps_forget(&t);
    is("forgotten", pad_taps_step(&t, 0), 0);
    is("still forgotten", pad_taps_step(&t, 0), 0);
    if (!failed) puts("pad_taps: ok");
    return failed;
}
