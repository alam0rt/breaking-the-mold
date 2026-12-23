/* =============================================================================
 * xa.c  --  CD-XA sound: the films and the music
 * =============================================================================
 * All of it is stereo, 4 bits, 37800 Hz: 18 groups of 128 bytes in a sector,
 * each with four blocks of 28 samples for either side.
 *
 * A plain .iso has only 16 of the 18 groups. The missing 224 samples (6 ms in
 * every 53) are made up: the sound before the hole is continued with its own
 * last period, the sound after it backwards in the same way, and one is faded
 * into the other.
 * ========================================================================== */
#include <string.h>

#include "disc.h"

enum { GROUP = 128, GROUPS = 18, PER_GROUP = 112, LAG_MIN = 40, LAG_MAX = 560, MATCH = 160, SETTLE = 48 };

static int   s_prev[2][2];                      /* the decoder's memory, by side */
static short s_last[XA_FRAMES * 2];             /* the sector before, not yet queued */
static int   s_have, s_kept;                    /* s_have: how much of it; s_kept: of a whole one */

void xa_begin(void) {
    memset(s_prev, 0, sizeof(s_prev));
    s_have = 0;
    port_spu_stream_clear();
}

static short clip(int v) { return (short)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }

static void decode_group(const unsigned char *g, short *out) {
    static const int f0[4] = { 0, 60, 115, 98 }, f1[4] = { 0, 0, -52, -55 };
    int unit, i;
    for (unit = 0; unit < 8; unit++) {
        int shift = g[4 + unit] & 15, filter = g[4 + unit] >> 4 & 3, side = unit & 1;
        int *prev = s_prev[side];
        if (shift > 12) shift = 9;
        for (i = 0; i < 28; i++) {
            int nibble = g[16 + i * 4 + unit / 2] >> (side ? 4 : 0) & 15;
            int v = (short)(nibble << 12) >> shift;
            v = clip(v + ((f0[filter] * prev[0] + f1[filter] * prev[1] + 32) >> 6));
            prev[1] = prev[0];
            prev[0] = v;
            out[(unit / 2 * 28 + i) * 2 + side] = (short)v;
        }
    }
}

/* The period that the sound at p repeats with. dir -1 looks back from p. */
static int period(const short *p, int dir) {
    int lag, i, best = LAG_MIN;
    double most = -1;
    for (lag = LAG_MIN; lag <= LAG_MAX; lag++) {
        double both = 0, size = 1;
        for (i = 1; i <= MATCH; i += 2) {
            const short *a = p + dir * i * 2, *b = a + dir * lag * 2;
            double va = a[0] + a[1], vb = b[0] + b[1];
            both += va * vb;
            size += vb * vb;
        }
        if (both > 0 && both * both / size > most) {
            most = both * both / size;
            best = lag;
        }
    }
    return best;
}

/* Fills the end of s_last, from kept on, so that it leads into next. */
static void fill_hole(int kept, short *next) {
    int hole = XA_FRAMES - kept, before, after, i, side;
    short lead[(XA_FRAMES / 4 + SETTLE) * 2];
    before = period(s_last + kept * 2, -1);
    for (i = 0; i < hole + SETTLE; i++) {
        for (side = 0; side < 2; side++) lead[i * 2 + side] = s_last[(kept - before + i % before) * 2 + side];
    }
    /* The decoder starts anew after the hole; let it settle under the sound before. */
    for (i = 0; i < SETTLE; i++) {
        for (side = 0; side < 2; side++) {
            short *v = &next[i * 2 + side];
            *v = clip((lead[(hole + i) * 2 + side] * (SETTLE - i) + *v * i) / SETTLE);
        }
    }
    after = period(next - 2, 1);
    for (i = 0; i < hole; i++) {
        int back = (hole - 1 - i) % after;              /* 0 = just before next */
        for (side = 0; side < 2; side++) {
            int b = next[(after - 1 - back) * 2 + side];
            s_last[(kept + i) * 2 + side] = clip((lead[i * 2 + side] * (hole - i) + b * i) / hole);
        }
    }
}

void xa_sector(const DiscSector *sector) {
    static short now[XA_FRAMES * 2];
    int groups = sector->bytes / GROUP, g;
    if (groups > GROUPS) groups = GROUPS;
    for (g = 0; g < groups; g++) decode_group(sector->data + g * GROUP, now + g * PER_GROUP * 2);
    if (s_have) {
        if (s_kept < XA_FRAMES) fill_hole(s_kept, now);
        port_spu_stream_push(s_last, XA_FRAMES);
    }
    memcpy(s_last, now, sizeof(now));
    s_have = 1;
    s_kept = groups * PER_GROUP;
}
