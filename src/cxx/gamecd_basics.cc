/* Reading GAME.BLB from the disc, and the music tracks. */
typedef unsigned char u8; typedef unsigned short u16; typedef int s32;
struct CdLoc { u8 minute, second, sector, track; };
struct CdFile { CdLoc at; u8 p04[20]; };
extern "C" {
extern s32 trackStart[] asm("D_8009B3D8");
extern CdFile trackFile[] asm("D_8009B43C");
u8 musicReady asm("D_800A59E8") = 0;
u8 playing asm("D_800A59E9") = 0;
u8 paused asm("D_800A59EA") = 0;
u8 track asm("D_800A59EC") = 0;
s32 archiveStart asm("D_800A59F0") = 0;
s32 currentStart asm("D_800A59F4") = 0;
s32 CdControl(s32 command, void *param, u8 *result);
s32 CdControlB(s32 command, void *param, u8 *result);
void CdFlush();
CdLoc *CdIntToPos(s32 sector, CdLoc *at);
s32 CdRead(s32 sectors, void *to, s32 mode);
s32 CdReadSync(s32 mode, u8 *result);
s32 CdReadFile(char *name, void *to, s32 size);

void func_80038B98() { }
s32 CdBLB_ReadSectors(u16 sector, u16 count, void *to) {
    CdLoc at;
    CdIntToPos(archiveStart + sector, &at);
    CdControl(2, &at, 0);
    CdRead(count, to, 0x80);
    CdReadSync(0, 0);
    return 1;
}
s32 CdReadFileSync(char *name, void *to) {
    if (CdReadFile(name, to, 0)) return CdReadSync(0, 0) >= 0;
    return 0;
}
s32 CdSetModeAndSeek() {
    currentStart = trackStart[track];
    return CdControl(27, &trackFile[track].at, 0) == 1;
}
/* These three were meant to return something at the end as well. */
s32 StopCDAudio() {
    if (!musicReady) return 0;
    CdControl(8, 0, 0);
    CdFlush();
    playing = 0;
#ifdef TARGET_PC
    return 1;
#endif
}
s32 PauseCDAudio() {
    if (!musicReady) return 0;
    if (paused) return 1;
    CdControl(9, 0, 0);
    paused = 1;
#ifdef TARGET_PC
    return 1;
#endif
}
s32 ResumeCDAudio() {
    if (!musicReady) return 0;
    if (!paused) return 1;
    CdControl(27, 0, 0);
    paused = 0;
#ifdef TARGET_PC
    return 1;
#endif
}
void CdPausePlayback() { CdControlB(9, 0, 0); }
}
