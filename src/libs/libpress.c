#include "common.h"

/* The film decoder: hands pictures to the decoding chip and collects them. */

typedef struct { u8 luminance[64], colour[64]; u16 cosines[64]; } DECDCTENV;

extern struct { u32 command; u32 luminance[16], colour[16]; } quantTable asm("D_800A4200");
extern struct { u32 command; u32 cosines[32]; } cosineTable asm("D_800A4284");
extern u32 quantLuminance[16] asm("D_800A4204");
extern u32 quantColour[16] asm("D_800A4244");
extern u32 quantCosines[32] asm("D_800A4288");

extern volatile u32 *D0_madr asm("D_800A4310");
extern volatile u32 *D0_bcr asm("D_800A4314");
extern volatile u32 *D0_chcr asm("D_800A4318");
extern volatile u32 *D1_madr asm("D_800A431C");
extern volatile u32 *D1_bcr asm("D_800A4320");
extern volatile u32 *D1_chcr asm("D_800A4324");
extern volatile u32 *MDEC0 asm("D_800A4340");
extern volatile u32 *MDEC1 asm("D_800A4344");
extern volatile u32 *MDEC_pcr asm("D_800A4348");

extern s32 printf(const char *format, ...);
extern s32 ResetCallback(void);
extern void *DMACallback(s32 channel, void (*func)(void));
s32 MDEC_reset(s32 mode);
void MDEC_in(u32 *data, u32 words);
void MDEC_out(u32 *data, u32 words);
s32 MDEC_in_sync(void);
s32 MDEC_out_sync(void);
u32 MDEC_status(void);
s32 timeout(char *name);

static inline void Copy(u32 *to, u32 *from, s32 count) {
    while (--count != -1) *to++ = *from++;
}

void DecDCTReset(s32 mode) {
    if (mode == 0) ResetCallback();
    MDEC_reset(mode);
}

DECDCTENV *DecDCTGetEnv(DECDCTENV *env) {
    Copy((u32 *)env->luminance, quantLuminance, 16);
    Copy((u32 *)env->colour, quantColour, 16);
    Copy((u32 *)env->cosines, quantCosines, 32);
    return env;
}

DECDCTENV *DecDCTPutEnv(DECDCTENV *env) {
    Copy(quantLuminance, (u32 *)env->luminance, 16);
    Copy(quantColour, (u32 *)env->colour, 16);
    MDEC_in((u32 *)&quantTable, 32);
    MDEC_in((u32 *)&cosineTable, 32);
    return env;
}

s32 DecDCTBufSize(u16 *data) {
    return *data;
}

/* mode & 1: 24 bits a pixel; mode & 2: set the top bit of each pixel. */
void DecDCTin(u32 *data, s32 mode) {
    if (mode & 1) {
        *data &= ~0x08000000;
    } else {
        *data |= 0x08000000;
    }
    if (mode & 2) {
        *data |= 0x02000000;
    } else {
        *data &= ~0x02000000;
    }
    MDEC_in(data, *(u16 *)data);
}

void DecDCTout(u32 *to, s32 words) {
    MDEC_out(to, words);
}

s32 DecDCTinSync(s32 mode) {
    return mode ? (MDEC_status() >> 29) & 1 : MDEC_in_sync();
}

s32 DecDCToutSync(s32 mode) {
    return mode ? (MDEC_status() >> 24) & 1 : MDEC_out_sync();
}

void *DecDCTinCallback(void (*func)(void)) {
    return DMACallback(0, func);
}

void *DecDCToutCallback(void (*func)(void)) {
    return DMACallback(1, func);
}

s32 MDEC_reset(s32 mode) {
    switch (mode) {
    case 0:
        *MDEC1 = 0x80000000;
        *D0_chcr = 0;
        *D1_chcr = 0;
        *MDEC1 = 0x60000000;
        MDEC_in((u32 *)&quantTable, 32);
        MDEC_in((u32 *)&cosineTable, 32);
        break;
    case 1:
        *MDEC1 = 0x80000000;
        *D0_chcr = 0;
        *D1_chcr = 0;
        *D1_chcr;
        *MDEC1 = 0x60000000;
        break;
    default:
        printf("MDEC_rest:bad option(%d)\n", mode);
        break;
    }
}

void MDEC_in(u32 *data, u32 words) {
    MDEC_in_sync();
    *MDEC_pcr |= 0x88;
    *D0_madr = (u32)(data + 1);
    *D0_bcr = (words >> 5) << 16 | 32;
    *MDEC0 = *data;
    *D0_chcr = 0x01000201;
}

void MDEC_out(u32 *data, u32 words) {
    MDEC_out_sync();
    *MDEC_pcr |= 0x88;
    *D1_chcr = 0;
    *D1_madr = (u32)data;
    *D1_bcr = (words >> 5) << 16 | 32;
    *D1_chcr = 0x01000200;
}

s32 MDEC_in_sync(void) {
    volatile s32 tries = 0x100000;

    while (*MDEC1 & 0x20000000) {
        if (--tries == -1) {
            timeout("MDEC_in_sync");
            return -1;
        }
    }
    return 0;
}

s32 MDEC_out_sync(void) {
    volatile s32 tries = 0x100000;

    while (*D1_chcr & 0x01000000) {
        if (--tries == -1) {
            timeout("MDEC_out_sync");
            return -1;
        }
    }
    return 0;
}

u32 MDEC_status(void) {
    return *MDEC1;
}

static inline void PrintStatus(void) {
    u32 status;

    status = *MDEC1;
    printf("\t DMA=(%d,%d), ADDR=(0x%08x->0x%08x)\n", (*D0_chcr >> 24) & 1, (*D1_chcr >> 24) & 1, *D0_madr, *D1_madr);
    printf("\t FIFO=(%d,%d),BUSY=%d,DREQ=(%d,%d),RGB24=%d,STP=%d\n", ~status >> 31, (status >> 30) & 1,
           (status >> 29) & 1, (status >> 28) & 1, (status >> 27) & 1, (status >> 25) & 1, (status >> 23) & 1);
}

s32 timeout(char *name) {
    printf("%s timeout:\n", name);
    PrintStatus();
    *MDEC1 = 0x80000000;
    *D0_chcr = 0;
    *D1_chcr = 0;
    *D1_chcr;
    *MDEC1 = 0x60000000;
    return 0;
}

/* The assembler left each file's strings a whole number of words long. */
__asm__(".section .rodata # maspsx-keep\n.align 2 # maspsx-keep\n.text # maspsx-keep\n");
