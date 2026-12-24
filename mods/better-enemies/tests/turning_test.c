/* From every angle to every angle: does a shot that follows him turn the short way?
 *     cc -Imods/better-enemies/include mods/better-enemies/tests/turning_test.c -o t && ./t
 * The sums are those of TimedShot::Move and Turn in src/cxx/shots.cc. */
#include <stdio.h>
#include <stdlib.h>

#include "better_enemies.h"

static int steps(int from, int to, int on) {
    unsigned char cur = from;
    int n = 0;
    while (cur != to && n < 1000) {
        int d = to - cur, o = to < cur ? to + 0x100 - cur : to - 0x100 - cur, m = 4;
        if (abs(o) < abs(d)) d = better_enemies_way(o, on);
        if (d > 0) cur += d < m ? d : m;
        else cur -= -d < m ? -d : m;
        n++;
    }
    return n;
}

int main(void) {
    int from, to, on, wrong[2] = { 0, 0 };
    for (on = 0; on < 2; on++)
        for (from = 0; from < 256; from++)
            for (to = 0; to < 256; to++) {
                int way = abs(to - from);
                if (way > 128) way = 256 - way;
                if (steps(from, to, on) != (way + 3) / 4) wrong[on]++;
            }
    printf("of 65536 turns the long way: %d in the original, %d with the mod\n", wrong[0], wrong[1]);
    return wrong[1] != 0 || wrong[0] == 0;
}
