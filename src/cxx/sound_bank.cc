/*
 * Loading a bank of sounds into the sound chip.
 */
#include "sound.hh"
struct SoundEntry { u32 id, size, offset; };
extern "C" {
u32 soundCount asm("D_800A6078") = 0;
u8 bankCount asm("D_800A6081") = 0;
u8 variant asm("D_800A6082") = 0;
void SpuSetTransferMode(s32 mode);
void SpuSetTransferStartAddr(u32 a);
void SpuRead(void *p, u32 size);
void SpuIsTransferCompleted(s32 wait);

void UploadAudioToSPU(u32 *data, u16 *settings, s32 size) {
    s32 address;
    if (bankCount) address = banks[bankCount - 1].address + banks[bankCount - 1].size;
    else address = 0x1010;
    if (data == 0) {
        banks[bankCount].address = address;
        banks[bankCount].size = 0;
        banks[bankCount].sounds = 0;
        bankCount++;
        return;
    }
    bankCount++;
    s16 count = *data;
    s32 header = count * sizeof(SoundEntry) + 4;
    SoundEntry *e = (SoundEntry *)(data + 1);
    if (soundCount + count > 70) count = soundCount - 70;
    for (s32 i = 0; i < count; i++) {
        sounds[soundCount + i].id = e->id;
        sounds[soundCount + i].address = e->offset + address - header;
        if (settings) {
            sounds[soundCount + i].volume = settings[0];
            sounds[soundCount + i].flags = settings[1];
            settings += 2;
        } else {
            sounds[soundCount + i].volume = 0x3FFF;
            sounds[soundCount + i].flags = 0;
        }
        e++;
    }
    SpuSetTransferMode(0);
    SpuSetTransferStartAddr(address);
    SpuRead(e, size - header);
    SpuIsTransferCompleted(1);
    soundCount += count;
    banks[bankCount - 1].address = address;
    banks[bankCount - 1].size = size - header;
    banks[bankCount - 1].sounds = count;
    s32 v = 23;
    u8 *p = &voiceSounds[23];
    for (; v >= 0; v--, p--) *p = 0;
    variant = 0;
}
}
