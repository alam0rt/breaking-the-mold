/* =============================================================================
 * UploadAudioToSPU.c  --  PC-port level ADPCM bank upload
 * =============================================================================
 * Transcribed from asm/nonmatchings/sound/UploadAudioToSPU.s (0x8007C088).
 * Called once per loaded audio bank. The blob it receives is
 *
 *     u32 count;                       -- number of sounds in the bank
 *     struct { u32 id; u32 pad; u32 offset; } entry[count];
 *     <ADPCM sample data>
 *
 * and it does three things: append the per-sound records to the global sound
 * table (D_8009CC60), push the ADPCM payload into SPU RAM at the running
 * allocation cursor, and record the bank in D_8009CFA8 so the next call knows
 * where its samples start.
 *
 * Tables (all indexed globals, 12 bytes per record):
 *   D_8009CC60[i]  {u32 soundId, u32 spuAddr, u16 volume, u16 flags}
 *   D_8009CFA8[b]  {u32 spuAddr, u32 size,    s16 count}
 *   D_800A6078     total registered sounds     D_800A6081  bank count
 *   D_8009CC18[24] per-voice "which sound"     D_800A6082  variant-set index
 *
 * header == NULL appends an empty bank (a level with no audio of its own),
 * which keeps the bank indices lined up with the level's asset list.
 *
 * Base address 0x1010 leaves the SPU's reserved first 4 KB alone, as on
 * hardware.
 * ========================================================================== */
#include "common.h"
#include <stdlib.h>
extern void port_log(const char *fmt, ...);

extern long SpuSetTransferMode(long mode);
extern unsigned long SpuSetTransferStartAddr(unsigned long addr);
extern unsigned long SpuRead(const void *src, unsigned long size);
extern long SpuIsTransferCompleted(long mode);

/* 12-byte records; declared as byte arrays so the strides match the ROM's. */
extern u8 SOUND_TABLE[]  asm("D_8009CC60");   /* [i]  id/addr/vol/flags */
extern u8 BANK_TABLE[]   asm("D_8009CFA8");   /* [b]  addr/size/count   */
extern u8 VOICE_SOUND[]  asm("D_8009CC18");   /* [24] voice -> sound    */
extern s32 g_SoundCount  asm("D_800A6078");
extern u8  g_BankCount   asm("D_800A6081");
extern u8  g_VariantSet  asm("D_800A6082");

#define SND(i)  (SOUND_TABLE + (i) * 12)
#define BANK(b) (BANK_TABLE  + (b) * 12)

void UploadAudioToSPU(s32 *header, u16 *pitchTable, s32 dataEnd, s16 flags) {
    u32 spuAddr;
    s32 count;
    s32 headerBytes;
    s32 dataSize;
    u8 *entry;
    s32 i;
    (void)flags;

    /* Samples for this bank start where the previous bank's ended. */
    if (g_BankCount != 0) {
        spuAddr = *(u32 *)(BANK(g_BankCount - 1) + 0) +
                  *(u32 *)(BANK(g_BankCount - 1) + 4);
    } else {
        spuAddr = 0x1010;
    }

    if (header == NULL) {
        *(u32 *)(BANK(g_BankCount) + 0) = spuAddr;
        *(u32 *)(BANK(g_BankCount) + 4) = 0;
        *(s16 *)(BANK(g_BankCount) + 8) = 0;
        g_BankCount = (u8)(g_BankCount + 1);
        return;
    }

    g_BankCount = (u8)(g_BankCount + 1);

    count       = header[0];
    headerBytes = (s32)(s16)count * 12 + 4;
    /* Clamp so the sound table (0x47 entries) cannot overflow. */
    if ((u32)(g_SoundCount + (s16)count) >= 0x47) {
        count = g_SoundCount - 0x46;
    }

    entry = (u8 *)header + 4;
    for (i = 0; i < (s16)count; i++) {
        u8 *rec = SND(g_SoundCount + i);
        *(u32 *)(rec + 0) = *(u32 *)(entry + 0);                       /* id   */
        *(u32 *)(rec + 4) = *(u32 *)(entry + 8) + spuAddr - headerBytes; /* addr */
        if (pitchTable != NULL) {
            *(u16 *)(rec + 8)  = pitchTable[0];   /* volume */
            *(u16 *)(rec + 10) = pitchTable[1];   /* flags  */
            pitchTable += 2;
        } else {
            *(u16 *)(rec + 8)  = 0x3FFF;
            *(u16 *)(rec + 10) = 0;
        }
        entry += 12;
    }

    dataSize = dataEnd - headerBytes;
    SpuSetTransferMode(0);
    SpuSetTransferStartAddr(spuAddr);
    SpuRead((u8 *)header + headerBytes, (unsigned long)dataSize);
    SpuIsTransferCompleted(1);

    g_SoundCount += (s16)count;
    *(u32 *)(BANK(g_BankCount - 1) + 0) = spuAddr;
    *(u32 *)(BANK(g_BankCount - 1) + 4) = (u32)dataSize;
    *(s16 *)(BANK(g_BankCount - 1) + 8) = (s16)count;

    if (getenv("PORT_LOG_SPU")) {
        port_log("spu: bank %d -> addr 0x%05X size %d, %d sounds (total %d)",
                 g_BankCount - 1, spuAddr, dataSize, (s16)count, g_SoundCount);
    }
    for (i = 0; i < 24; i++) {
        VOICE_SOUND[i] = 0;
    }
    g_VariantSet = 0;
}
