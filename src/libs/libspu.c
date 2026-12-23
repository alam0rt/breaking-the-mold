#include "common.h"

INCLUDE_ASM("asm/nonmatchings/libs/libspu", SpuSetCommonAttr);

INCLUDE_ASM("asm/nonmatchings/libs/libspu", SpuRSetVoiceAttr);

/* Pitch is a rate, 0x1000 being the sample's own; a semitone is 128 steps and an
 * octave 1536. 0x103B / 0x1000 is a quarter of a semitone, the 48th root of 2:
 * between two of those the rate is taken as a straight line. */
static inline u32 Rate(u32 octave, u32 steps) {
    u32 quarters = steps >> 5;
    u32 rest = steps & 31;
    u32 from = octave << 12;
    u32 rate = 0x103B;
    u32 to = octave * rate;
    s32 i;

    for (i = 0; i < (s32)quarters; i++) {
        from = octave * rate;
        rate *= 0x103B;
        rate >>= 12;
        to = octave * rate;
    }
    return (from + ((to - from) >> 5) * rest) >> 12;
}

u32 spu_2pitch(u32 octave, u32 steps) {
    return Rate(octave, steps);
}

u16 spu_note2pitch(u16 ownNote, u16 ownFine, u16 note, u16 fine) {
    s32 own = ownNote * 128 + ownFine;
    s32 steps = note * 128 + fine - own;
    s32 distance = steps < 0 ? -steps : steps;
    s32 octaves = distance / 1536;
    s32 rest = distance % 1536;
    u16 octave;
    u32 pitch;

    if (steps >= 0) {
        octave = 0x1000 << octaves;
    } else {
        if (rest) {
            octaves++;
            rest = 1536 - rest;
        }
        octave = 0x1000 >> octaves;
    }
    pitch = Rate(octave, (rest < 0 ? -rest : rest));
    if (pitch >= 0x4000) pitch = 0x3FFF;
    return pitch;
}

INCLUDE_ASM("asm/nonmatchings/libs/libspu", spu_pitch2note);

