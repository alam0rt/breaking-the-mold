#include "common.h"

/*
 * Sines and square roots, worked out by turning a point through smaller and
 * smaller angles. 4096 is a full turn, and 1.0. The functions around the
 * geometry chip itself are in gte.s.
 */

extern s32 turnAngles[6] asm("D_800A01A8");
extern s32 arctanAngles[12] asm("D_800A01C0");
extern s32 Lzc(s32 x);
void csincos(s32 angle, s32 *sine, s32 *cosine);

s32 ccos(s32 angle) {
    s32 sine, cosine;

    if (angle < 0) angle = -angle;
    angle %= 4096;
    if (angle >= 0 && angle < 0x400) {
        csincos(angle, &sine, &cosine);
        return cosine;
    } else if (angle >= 0x400 && angle < 0x800) {
        csincos(0x7FF - angle, &sine, &cosine);
        return -cosine;
    } else if (angle >= 0x800 && angle < 0xC00) {
        csincos(angle - 0x800, &sine, &cosine);
        return -cosine;
    } else if (angle >= 0xC00 && angle < 0x1000) {
        csincos(0xFFF - angle, &sine, &cosine);
        return cosine;
    }
}

/* For the first quarter of a turn. */
void csincos(s32 angle, s32 *sine, s32 *cosine) {
    s32 x[8], y[8], left[8];
    s32 i;

    x[0] = 0x9B7;
    y[0] = 0;
    left[0] = angle;
    for (i = 0; i < 6; i++) {
        if (left[i] >= 0) {
            x[i + 1] = x[i] - (y[i] >> i);
            y[i + 1] = y[i] + (x[i] >> i);
            left[i + 1] = left[i] - turnAngles[i];
        } else {
            x[i + 1] = x[i] + (y[i] >> i);
            y[i + 1] = y[i] - (x[i] >> i);
            left[i + 1] = left[i] + turnAngles[i];
        }
    }
    *cosine = x[6] - (left[6] * y[6] >> 12);
    *sine = y[6] + (left[6] * x[6] >> 12);
}

inline s32 csin_1(s32 angle) {
    s32 sine, cosine;

    if (angle >= 0 && angle < 0x400) {
        csincos(angle, &sine, &cosine);
        return sine;
    } else if (angle >= 0x400 && angle < 0x800) {
        csincos(0x7FF - angle, &sine, &cosine);
        return sine;
    } else if (angle >= 0x800 && angle < 0xC00) {
        csincos(angle - 0x800, &sine, &cosine);
        return -sine;
    } else if (angle >= 0xC00 && angle < 0x1000) {
        csincos(0xFFF - angle, &sine, &cosine);
        return -sine;
    }
}

s32 csin(s32 angle) {
    if (angle < 0) {
        angle = -angle;
        angle %= 4096;
        return -csin_1(angle);
    }
    angle %= 4096;
    return csin_1(angle);
}

/* The square root of a number between 1/4 and 1, with 24 bits after the point. */

s32 csqrt_1(s32 number) {
    s32 x[8], y[8];
    s32 i, nextX, nextY;

    x[1] = number + 0x5D50AD;
    y[1] = number - 0x5D50AD;
    for (i = 1; i < 7; i++) {
        if (i != 4) {
            if (y[i] >= 0) {
                x[i + 1] = x[i] - (y[i] >> i);
                y[i + 1] = y[i] - (x[i] >> i);
            } else {
                x[i + 1] = x[i] + (y[i] >> i);
                y[i + 1] = y[i] + (x[i] >> i);
            }
        } else {        /* the fourth step is made twice */
            if (y[4] >= 0) {
                nextX = x[4];
                x[4] = x[4] - (y[4] >> 4);
                y[4] = y[4] - (nextX >> 4);
                if (y[4] >= 0) {
                    x[5] = x[4] - (y[4] >> 4);
                    y[5] = y[4] - (x[4] >> 4);
                } else {
                    x[5] = x[4] + (y[4] >> 4);
                    y[5] = y[4] + (x[4] >> 4);
                }
            } else {
                nextX = x[4];
                x[4] = x[4] + (y[4] >> 4);
                y[4] = y[4] + (nextX >> 4);
                if (y[4] >= 0) {
                    x[5] = x[4] - (y[4] >> 4);
                    y[5] = y[4] - (x[4] >> 4);
                } else {
                    x[5] = x[4] + (y[4] >> 4);
                    y[5] = y[4] + (x[4] >> 4);
                }
            }
        }
    }
    return x[7];
}

s32 csqrt(s32 number) {
    s32 room, shift, scaled;

    if (number == 0) return 0;
    room = 8 - Lzc(number);
    if (room >= 0) {
        shift = room >> 1;
        scaled = number >> (shift << 1);
    } else {
        shift = (room >> 1) + 1;
        scaled = number << -(shift << 1);
    }
    shift -= 6;
    return shift < 0 ? csqrt_1(scaled) >> -shift : csqrt_1(scaled) << shift;
}

s32 catan(s32 slope) {
    s32 x[14], y[14], angle[14];
    s32 i;

    x[0] = 0x1000;
    y[0] = slope;
    angle[0] = 0;
    for (i = 0; i < 12; i++) {
        if (y[i] < 0) {
            x[i + 1] = x[i] - (y[i] >> i);
            y[i + 1] = y[i] + (x[i] >> i);
            angle[i + 1] = angle[i] - arctanAngles[i];
        } else {
            x[i + 1] = x[i] + (y[i] >> i);
            y[i + 1] = y[i] - (x[i] >> i);
            angle[i + 1] = angle[i] + arctanAngles[i];
        }
    }
    return angle[12];
}
