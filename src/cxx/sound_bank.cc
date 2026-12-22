/*
 * Loading a bank of sounds into the sound chip.
 */
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32; typedef unsigned int u32;
struct Sound { u32 id, address; u16 pitch, volume; };
struct Bank { s32 address, size; u16 sounds; };
struct SoundEntry { u32 id, size, offset; };
extern "C" {
extern Sound sounds[] asm("D_8009CC60");
extern Bank banks[] asm("D_8009CFA8");
extern u8 voiceSounds[] asm("D_8009CC18");
u32 soundCount asm("D_800A6078") = 0;
u8 bankCount asm("D_800A6081") = 0;
u8 soundMode asm("D_800A6082") = 0;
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
            sounds[soundCount + i].pitch = settings[0];
            sounds[soundCount + i].volume = settings[1];
            settings += 2;
        } else {
            sounds[soundCount + i].pitch = 0x3FFF;
            sounds[soundCount + i].volume = 0;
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
    soundMode = 0;
}
}
