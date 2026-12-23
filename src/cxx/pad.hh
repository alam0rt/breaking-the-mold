#ifndef PAD_HH
#define PAD_HH
/* The controller's buttons, as Sony's LIBETC.H names them. (The PAD_ values in
 * Game/input_state.h have their two bytes the other way round.) */
#define PADLup    0x1000
#define PADLright 0x2000
#define PADLdown  0x4000
#define PADLleft  0x8000
#define PADRup    0x0010                    /* triangle */
#define PADRright 0x0020                    /* circle */
#define PADRdown  0x0040                    /* cross */
#define PADRleft  0x0080                    /* square */
#define PADRany   0x00F0                    /* ours: any of these four */
#define PADL1     0x0004
#define PADL2     0x0001
#define PADR1     0x0008
#define PADR2     0x0002
#define PADselect 0x0100
#define PADstart  0x0800
#include "types.hh"

/* A recording: which buttons, for how many frames. */
struct PadStep { u16 buttons, frames; };
struct Pad {
    u16 held, pressed; u8 recording, playing, p06[2];
    u16 *count; PadStep *steps; u16 index, timer; /* 08, 0C, 10, 12 */
    Pad();
    void Update(u16 now) asm("UpdateInputState");
    void SetRecording(void *where) asm("InitEntityDataPointers");
    void Record(u8 on) asm("EnableDemoRecordingMode");
    void Play(u8 on) asm("EnableDemoPlaybackMode");
};

extern "C" {
void PadInit(s32 mode);
u32 PadRead(s32 id);
extern Pad *pad1 asm("D_800A5964"), *pad2 asm("D_800A5968");
}
#endif
