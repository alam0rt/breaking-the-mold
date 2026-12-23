#include "common.h"
#include "bios.h"

/* The sound chip's library. */

typedef char *va_list;
#define va_start(ap, last) ((ap) = (char *)&(last) + 4)
#define va_arg(ap, type) ((ap) += 4, *(type *)((ap) - 4))

typedef struct { u16 volumeL, volumeR, pitch, address, adsr1, adsr2, envelope, repeat; } SpuVoice;
typedef struct {
    SpuVoice voice[24];
    u16 mainL, mainR, reverbL, reverbR;         /* 0x180 */
    u16 keyOn[2], keyOff[2], pitchMod[2], noise[2], reverb[2];
    u16 ended[2], pad1A0, reverbWork, irqAddress, transfer, data, control, transferControl, status;
    u16 cdL, cdR, externL, externR;             /* 0x1B0 */
} SpuRegs;

extern volatile SpuRegs *SPU asm("D_800A55F4");
extern volatile u32 *D4_madr asm("D_800A55F8");
extern volatile u32 *D4_bcr asm("D_800A55FC");
extern volatile u32 *D4_chcr asm("D_800A5600");
extern volatile u32 *SPU_pcr asm("D_800A5604");
extern volatile u32 *SPU_delay asm("D_800A5608");
extern u16 spuTransfer asm("D_800A560C");
extern s32 spuByHand asm("D_800A5610");
extern s32 spuUnused14 asm("D_800A5614");
extern s32 spuMode asm("D_800A5618");
extern s32 spuShift asm("D_800A561C");
extern u32 spuAlign asm("D_800A5620");
extern u32 spuAlignMask asm("D_800A5624");
extern s32 spuDone asm("D_800A5628");
extern void (*volatile spuTransferCallback)(void) asm("D_800A562C");
extern void (*volatile spuIrqCallback)(void) asm("D_800A5630");
extern u16 spuSilence[8] asm("D_800A5634");
extern s32 spuReading asm("D_800A5644");
extern u32 spuDmaFrom asm("D_800A5648");
extern u32 spuDmaBlocks asm("D_800A564C");
extern s32 spuEnvMode asm("D_800A55EC");
extern s32 spuStarted asm("D_800A55F0");
extern s32 spuEvent asm("D_800A5188");
extern s32 spuKeysOn asm("D_800A518C");
extern s32 spuTransferMode asm("D_800A5190");
extern s32 spuReverbOn asm("D_800A5194");
extern s32 spuReserve asm("D_800A5198");
extern s32 spuReverbStart asm("D_800A519C");
extern s32 spuReverbMode asm("D_800A51A4");
extern s16 spuReverbDepthL asm("D_800A51A8");
extern s16 spuReverbDepthR asm("D_800A51AA");
extern s32 spuReverbDelay asm("D_800A51AC");
extern s32 spuReverbFeedback asm("D_800A51B0");
extern volatile s32 spuEnvKeys asm("D_800A51B4");
extern volatile s32 spuEnvChanged asm("D_800A51B8");
extern u16 spuNote[24] asm("D_800A51BC");
extern s32 spuBlocks asm("D_800A5650");
extern s32 spuBlockSize asm("D_800A5654");
extern s32 spuBlockList asm("D_800A5658");
extern s32 spuReverbDefault asm("D_800A565C");
/* Keys to press and to release at the next SpuFlush: low and high half of each. */
enum { ON_LOW, ON_HIGH, OFF_LOW, OFF_HIGH };
extern volatile u16 spuNext[10] asm("D_800ACB80");

extern s32 printf(const char *format, ...);
extern s32 ResetCallback(void);
extern void *DMACallback(s32 channel, void (*func)(void));
extern void EnterCriticalSection(void);
extern void ExitCriticalSection(void);
extern s32 OpenEvent(u32 desc, s32 spec, s32 mode, void *func);
extern void EnableEvent(s32 event);
extern void DisableEvent(s32 event);
extern void CloseEvent(s32 event);
extern s32 TestEvent(s32 event);
extern void DeliverEvent(u32 desc, s32 spec);
extern s32 SpuInit(s32 hot);
extern void SpuStart(void);
extern s32 spu_init(s32 hot);
extern void spu_FwriteByIO(u16 *from, u32 size);
extern void spu_FiDMA(void);
extern s32 spu_t(s32 what, ...);
extern s32 spu_Fw(void *from, u32 size);
extern void spu_FsetRXX(s32 reg, u32 value, s32 raw);
extern u32 spu_FsetRXXa(s32 reg, u32 value);
extern void spu_FsetDelayW(void);
extern void spu_FsetDelayR(void);
extern void spu_Fw1ts(void);
extern void *SpuDataCallback(void (*func)(void));
extern s32 SpuRSetVoiceAttr(void *attr, s32 from, s32 to, s32 later);

void SsUtReverbOff(void) {
    SpuInit(0);
}

s32 SpuInit(s32 hot) {
    s32 i;

    ResetCallback();
    spu_init(hot);
    if (hot == 0) {
        for (i = 0; i < 24; i++) spuNote[i] = 0xC000;
    }
    SpuStart();
    spuReverbOn = 0;
    spuReserve = 0;
    spuReverbMode = 0;
    spuReverbDepthL = 0;
    spuReverbDepthR = 0;
    spuReverbDelay = 0;
    spuReverbFeedback = 0;
    spuReverbStart = spuReverbDefault;
    spu_FsetRXX(0xD1, spuReverbStart, 0);
    spuBlocks = 0;
    spuBlockSize = 0;
    spuBlockList = 0;
    spuTransferMode = 0;
    spuByHand = 0;
    spuKeysOn = 0;
    spuEnvChanged = 0;
    spuEnvKeys = 0;
    spuEnvMode = 0;
}

void SpuStart(void) {
    if (spuStarted == 0) {
        spuStarted = 1;
        EnterCriticalSection();
        SpuDataCallback(spu_FiDMA);
        spuEvent = OpenEvent(0xF0000009, 0x20, 0x2000, 0);
        EnableEvent(spuEvent);
        ExitCriticalSection();
    }
}

BIOS_CALL(OpenEvent, 0xB0, 0x8);

BIOS_CALL(EnableEvent, 0xB0, 0xC);

#define TIMED_OUT(tries) (++(tries) > 0xF00)

s32 spu_init(s32 hot) {
    s32 i;
    u32 tries;

    *SPU_pcr |= 0xB0000;
    spuByHand = 0;
    spuUnused14 = 0;
    spuTransfer = 0;
    SPU->mainL = 0;
    SPU->mainR = 0;
    SPU->control = 0;
    spu_Fw1ts();
    SPU->mainL = 0;
    SPU->mainR = 0;
    tries = 0;
    while (SPU->status & 0x7FF) {
        if (++tries > 0xF00) {
            printf("SPU:T/O [%s]\n", "wait (reset)");
            break;
        }
    }
    spuMode = 2;
    spuShift = 3;
    spuAlign = 8;
    spuAlignMask = 7;
    SPU->transferControl = 4;
    SPU->reverbL = 0;
    SPU->reverbR = 0;
    SPU->keyOff[0] = 0xFFFF;
    SPU->keyOff[1] = 0xFFFF;
    SPU->reverb[0] = 0;
    SPU->reverb[1] = 0;
    for (i = 0; i < 10; i++) spuNext[i] = 0;
    if (hot == 0) {
        spuTransfer = 0x200;
        SPU->pitchMod[0] = 0;
        SPU->pitchMod[1] = 0;
        SPU->noise[0] = 0;
        SPU->noise[1] = 0;
        SPU->cdL = 0;
        SPU->cdR = 0;
        SPU->externL = 0;
        SPU->externR = 0;
        spu_FwriteByIO(spuSilence, 16);
        for (i = 0; i < 24; i++) {
            SPU->voice[i].volumeL = 0;
            SPU->voice[i].volumeR = 0;
            SPU->voice[i].pitch = 0x3FFF;
            SPU->voice[i].address = 0x200;
            SPU->voice[i].adsr1 = 0;
            SPU->voice[i].adsr2 = 0;
        }
        SPU->keyOn[0] = 0xFFFF;
        SPU->keyOn[1] = 0xFF;
        spu_Fw1ts();
        spu_Fw1ts();
        spu_Fw1ts();
        spu_Fw1ts();
        SPU->keyOff[0] = 0xFFFF;
        SPU->keyOff[1] = 0xFF;
        spu_Fw1ts();
        spu_Fw1ts();
        spu_Fw1ts();
        spu_Fw1ts();
    }
    spuDone = 1;
    SPU->control = 0xC000;
    spuTransferCallback = 0;
    spuIrqCallback = 0;
    return 0;
}

void spu_FwriteByIO(u16 *data, u32 size) {
    u16 *from = data;
    s32 i, now;
    u32 tries;
    u16 status;
    u16 control;

    status = SPU->status & 0x7FF;
    SPU->transfer = spuTransfer;
    spu_Fw1ts();
    while (size) {
        now = size > 64 ? 64 : size;
        for (i = 0; i < now; i += 2) SPU->data = *from++;
        control = SPU->control;
        control = (control & 0xFFCF) | 0x10;
        SPU->control = control;
        spu_Fw1ts();
        tries = 0;
        while (SPU->status & 0x400) {
            if (++tries > 0xF00) {
                printf("SPU:T/O [%s]\n", "wait (wrdy H -> L)");
                break;
            }
        }
        spu_Fw1ts();
        spu_Fw1ts();
        size -= now;
    }
    control = SPU->control;
    control &= 0xFFCF;
    SPU->control = control;
    tries = 0;
    while ((SPU->status & 0x7FF) != status) {
        if (++tries > 0xF00) {
            printf("SPU:T/O [%s]\n", "wait (dmaf clear/W)");
            break;
        }
    }
}

void spu_FiDMA(void) {
    u32 tries;

    if (spuReading == 0) spu_Fw1ts();
    SPU->control &= 0xFFCF;
    tries = 0;
    while (SPU->control & 0x30) {
        if (++tries > 0xF00) break;
    }
    if (spuTransferCallback) {
        spuTransferCallback();
    } else {
        DeliverEvent(0xF0000009, 0x20);
    }
}

void spu_Fr(u32 to, u16 address, u32 blocks) {
    SPU->transfer = address;
    spu_Fw1ts();
    SPU->control |= 0x30;
    spu_Fw1ts();
    spu_FsetDelayR();
    *D4_madr = to;
    *D4_bcr = blocks << 16 | 16;
    spuReading = 1;
    *D4_chcr = 0x01000200;
}

s32 spu_t(s32 what, ...) {
    va_list args;
    u32 tries;
    u16 control;
    u32 value, start, from;

    va_start(args, what);
    switch (what) {
    case 2:
        value = va_arg(args, u32);
        spuTransfer = value >> spuShift;
        SPU->transfer = spuTransfer;
        break;
    case 1:
        spuReading = 0;
        tries = 0;
        while (SPU->transfer != spuTransfer) {
            if (++tries > 0xF00) return -2;
        }
        control = SPU->control;
        control = (control & 0xFFCF) | 0x20;
        SPU->control = control;
        break;
    case 0:
        spuReading = 1;
        tries = 0;
        while (SPU->transfer != spuTransfer) {
            if (++tries > 0xF00) return -2;
        }
        control = SPU->control;
        control |= 0x30;
        SPU->control = control;
        break;
    case 3:
        control = spuReading == 1 ? 0x30 : 0x20;
        tries = 0;
        while ((SPU->control & 0x30) != control) {
            if (++tries > 0xF00) return -2;
        }
        if (spuReading == 1) {
            spu_FsetDelayR();
        } else {
            spu_FsetDelayW();
        }
value = va_arg(args, u32);
spuDmaFrom = value;
value = va_arg(args, u32);
spuDmaBlocks = (value >> 6) + ((value & 63) != 0);
*D4_madr = spuDmaFrom;
*D4_bcr = spuDmaBlocks << 16 | 16;
start = spuReading == 1 ? 0x01000200 : 0x01000201;
*D4_chcr = start;
        break;
    }
    return 0;
}

s32 spu_Fw(void *from, u32 size) {
    if (spuByHand == 0) {
        spu_t(2, spuTransfer << spuShift);
        spu_t(1);
        spu_t(3, from, size);
    } else {
        spu_FwriteByIO(from, size);
    }
    return size;
}

s32 spu_Fr_8008F294(void *to, u32 size) {
    spu_t(2, spuTransfer << spuShift);
    spu_t(0);
    spu_t(3, to, size);
    return size;
}

void spu_FsetRXX(s32 reg, u32 value, s32 raw) {
    if (raw == 0) {
        ((volatile u16 *)SPU)[reg] = value;
    } else {
        ((volatile u16 *)SPU)[reg] = value >> spuShift;
    }
}

u32 spu_FsetRXXa(s32 reg, u32 value) {
    u16 units;

    if (spuMode && value % spuAlign) {
        value += spuAlign;
        value &= ~spuAlignMask;
    }
    units = value >> spuShift;
    switch (reg) {
    case -1:
        return units;
    case -2:
        return value;
    default:
        ((volatile u16 *)SPU)[reg] = units;
        return value;
    }
}

u32 spu_FgetRXXa(s32 reg, s32 raw) {
 u16 units = ((volatile u16 *)SPU)[reg];
 switch (raw) { case -1: return units; default: return units << spuShift; }
}

void spu_FsetPCR(s32 on) {
    *SPU_pcr &= 0xFFF8FFFF;
    if (on) {
        *SPU_pcr |= 0x30000;
    } else {
        *SPU_pcr |= 0x50000;
    }
}

void spu_FsetDelayW(void) {
    *SPU_delay = (*SPU_delay & 0xF0FFFFFF) | 0x20000000;
}

void spu_FsetDelayR(void) {
    *SPU_delay = (*SPU_delay & 0xF0FFFFFF) | 0x22000000;
}

/* Waits for the chip to notice. */
void spu_Fw1ts(void) {
    volatile s32 i;
    volatile s32 n = 13;

    for (i = 0; i < 60; i++) n *= 13;
}

void *SpuDataCallback(void (*func)(void)) {
    return DMACallback(4, func);
}

void SpuQuit(void) {
    if (spuStarted == 1) {
        spuStarted = 0;
        EnterCriticalSection();
        spuTransferCallback = 0;
        spuIrqCallback = 0;
        SpuDataCallback(0);
        CloseEvent(spuEvent);
        DisableEvent(spuEvent);
        ExitCriticalSection();
    }
}

BIOS_CALL(CloseEvent, 0xB0, 0x9);

BIOS_CALL(DisableEvent, 0xB0, 0xD);

void SpuSetVoiceAttr(void *attr) {
    SpuRSetVoiceAttr(attr, 0, 23, 0);
}

void SpuSetKey(s32 on, u32 voices) {
    u16 low, high;

    voices &= 0xFFFFFF;
    low = voices;
    high = voices >> 16;
    switch (on) {
    case 1:
        if (spuEnvMode & 1) {
            spuNext[ON_LOW] = low;
            spuNext[ON_HIGH] = high;
            spuEnvChanged |= 1;
            spuEnvKeys |= voices;
            if (spuNext[OFF_LOW] & low) spuNext[OFF_LOW] &= ~low;
            if (spuNext[OFF_HIGH] & high) spuNext[OFF_HIGH] &= ~high;
        } else {
            SPU->keyOn[0] = low;
            SPU->keyOn[1] = high;
            spuKeysOn |= voices;
        }
        break;
    case 0:
        if (spuEnvMode & 1) {
            spuNext[OFF_LOW] = low;
            spuNext[OFF_HIGH] = high;
            spuEnvChanged |= 1;
            spuEnvKeys &= ~voices;
            if (spuNext[ON_LOW] & low) spuNext[ON_LOW] &= ~low;
            if (spuNext[ON_HIGH] & high) spuNext[ON_HIGH] &= ~high;
        } else {
            SPU->keyOff[0] = low;
            SPU->keyOff[1] = high;
            spuKeysOn &= ~voices;
        }
        break;
    }
}

s32 SpuGetKeyStatus(u32 voices) {
    s32 found = -1;
    s32 i, mask;
    u16 envelope;

    for (i = 0; i < 24; i++) {
        if (voices & (1 << i)) {
            found = i;
            break;
        }
    }
    if (found == -1) return -1;
    envelope = ((volatile u16 *)SPU)[found * 8 + 6];
    mask = 1 << found;
    if (spuKeysOn & mask) return envelope ? 1 : 3;
    return envelope ? 2 : 0;
}

u32 SpuRead(void *from, u32 size) {
    if (size > 0x7EFF0) size = 0x7EFF0;
    spu_Fw(from, size);
    if (spuTransferCallback == 0) spuDone = 0;
    return size;
}

u32 SpuSetTransferStartAddr(u32 address) {
    if (address - 0x1010 > 0x7EFE8) return 0;
    spuTransfer = spu_FsetRXXa(-1, address);
    return spuTransfer << spuShift;
}

s32 SpuSetTransferMode(s32 mode) {
    s32 byHand;

    switch (mode) {
    case 0:
        byHand = 0;
        break;
    case 1:
        byHand = 1;
        break;
    default:
        byHand = 0;
        break;
    }
    spuTransferMode = mode;
    spuByHand = byHand;
    return byHand;
}

s32 SpuIsTransferCompleted(s32 wait) {
    s32 done;

    if (spuTransferMode == 1 || spuDone == 1) return 1;
    done = TestEvent(spuEvent);
    if (wait == 1) {
        if (done == 0) {
            while (TestEvent(spuEvent) == 0);
        }
        done = 1;
        spuDone = done;
    } else if (done == 1) {
        spuDone = done;
    }
    return done;
}

BIOS_CALL(TestEvent, 0xB0, 0xB);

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

