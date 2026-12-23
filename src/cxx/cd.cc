/*
 * The disc: finding the game's files on it, reading GAME.BLB, and playing music.
 * There are five music files, each of them eight songs interleaved.
 *
 * replyCell, modeCell and filterCell are second names, for taking an address: the
 * original assembler reached small variables through $gp only to load or store.
 */
#include "cd.hh"

extern "C" {
void CdInit();
void CdFlush();
CdFile *CdSearchFile(CdFile *f, char *name);
s32 CdPosToInt(CdLoc *p);
CdLoc *CdIntToPos(s32 sector, CdLoc *at);
s32 CdControl(u8 command, void *param, u8 *result);
s32 CdControlB(u8 command, void *param, u8 *result);
s32 CdControlF(u8 command, void *param);
s32 CdSync(s32 mode, u8 *result);
s32 CdLastCom();
s32 CdRead(s32 sectors, void *to, s32 mode);
s32 CdRead2(s32 mode);
s32 CdReadSync(s32 mode, u8 *result);
s32 CdReadFile(char *name, void *to, s32 size);

/* Where each music file starts, in sectors; and how long each song is, in steps
   of eight sectors. */
s32 musicStarts[5] asm("D_8009B3D8") = { 0 };
u16 songLengths[] asm("D_8009B3EC") = {
    2473, 2456, 2456, 2433, 2417, 2417, 2404, 2402,
    2397, 2397, 2331, 2324, 2324, 2317, 2317, 2310,
    2301, 2301, 2291, 2284, 2271, 2271, 2271, 2271,
    2261, 2261, 2253, 2253, 2156, 2230, 2204, 2193,
    2192, 2192, 2149, 2149, 1932, 1933, 1909, 1913
};
CdFile musicFiles[5] asm("D_8009B43C") = { 0 };
CdFile archiveFile asm("D_8009B4B4") = { 0 };
u8 filesFound asm("D_800A59E8") = 0;
u8 playing asm("D_800A59E9") = 0;
u8 paused asm("D_800A59EA") = 0;
u8 errors asm("D_800A59EB") = 0;
u8 track asm("D_800A59EC") = 0;
s32 archiveAt asm("D_800A59F0") = 0;
s32 at asm("D_800A59F4") = 0;
s32 end asm("D_800A59F8") = 0;
u8 reply[8] asm("D_800A59FC") = {0};
u8 mode[8] asm("D_800A5A04") = {0};
u8 filter[4] asm("D_800A5A0C") = {0};
#ifdef TARGET_PC
#define replyCell reply
#define modeCell mode
#define filterCell filter
#else
extern u8 replyCell[], modeCell[], filterCell[];
#endif

s32 LoadGameAssetLocations() {
    u8 a = 0, b = 0, c = 0, d = 0, e = 0;
    CdInit();
    if (!CdSearchFile(&archiveFile, "\\GAME.BLB;1")) return 0;
    archiveAt = CdPosToInt(&archiveFile.pos);
    if (CdSearchFile(&musicFiles[0], "\\MUSIC1.XA;1")) {
        a = 1;
        musicStarts[0] = CdPosToInt(&musicFiles[0].pos);
    }
    if (CdSearchFile(&musicFiles[1], "\\MUSIC2.XA;1")) {
        b = 1;
        musicStarts[1] = CdPosToInt(&musicFiles[1].pos);
    }
    if (CdSearchFile(&musicFiles[2], "\\MUSIC3.XA;1")) {
        c = 1;
        musicStarts[2] = CdPosToInt(&musicFiles[2].pos);
    }
    if (CdSearchFile(&musicFiles[3], "\\MUSIC4.XA;1")) {
        d = 1;
        musicStarts[3] = CdPosToInt(&musicFiles[3].pos);
    }
    if (CdSearchFile(&musicFiles[4], "\\MUSIC5.XA;1")) {
        e = 1;
        musicStarts[4] = CdPosToInt(&musicFiles[4].pos);
    }
    if (a && b && c && d && e) filesFound = 1;
    return 1;
}

void Cd_Unused() { }
s32 CdBLB_ReadSectors(u16 sector, u16 count, void *to) {
    CdLoc at;
    CdIntToPos(archiveAt + sector, &at);
    CdControl(2, &at, 0);
    CdRead(count, to, 0x80);
    CdReadSync(0, 0);
    return 1;
}

s32 CdReadFileSync(char *name, void *to) {
    if (CdReadFile(name, to, 0)) return CdReadSync(0, 0) >= 0;
    return 0;
}

u8 CdSetModeAndSeek() {
    at = musicStarts[track];
    if (CdControl(27, &musicFiles[track].pos, 0) == 1) return 1;
    return 0;
}

s32 PlayCDAudioTrack(u8 a, u8 channel) {
    if (filesFound) {
        s32 which = a;
        u16 whole = songLengths[which * 8 + channel];
        u16 length;
        track = a;
        if (channel) length = whole - 2;
        else length = whole - 3;
        end = musicStarts[which] + length * 8;
        mode[0] = 0xC0;
        CdControl(0xE, modeCell, 0);
        s32 tries = 8;
        while (1) {
            if (CdSetModeAndSeek()) goto found;
            if (--tries == 0) return 0;
        }
    }
    return 0;
found:
    mode[0] = 0xC8;
    CdControl(0xE, modeCell, 0);
    filter[0] = 1;
    filter[1] = channel;
    s32 done = CdControlB(0xD, filterCell, replyCell);
    playing = 1;
    return done;
}

s32 StopCDAudio() {
    if (!filesFound) return 0;
    CdControl(8, 0, 0);
    CdFlush();
    playing = 0;
#ifdef TARGET_PC
    return 1;
#endif
}

s32 PauseCDAudio() {
    if (!filesFound) return 0;
    if (paused) return 1;
    CdControl(9, 0, 0);
    paused = 1;
#ifdef TARGET_PC
    return 1;
#endif
}

s32 ResumeCDAudio() {
    if (!filesFound) return 0;
    if (!paused) return 1;
    CdControl(27, 0, 0);
    paused = 0;
#ifdef TARGET_PC
    return 1;
#endif
}

s32 ProcessCDStreamState() {
    if (paused) {
        CdControl(9, 0, 0);
        return 1;
    }
    if (!playing) return 1;
    if (!filesFound) return 1;
    u8 result[8];
    switch (CdSync(1, result)) {
    case 2: {
        if (at <= end) {
            s32 now;
            s32 moved = 0;
            if (CdLastCom() == 0x11) {
                now = CdPosToInt((CdLoc *)(result + 5));
                moved = now > 0;
            }
            if (moved) at = now;
            return CdControlF(0x11, 0);
        }
        at = musicStarts[track];
        s32 r = CdControl(0x1B, &musicFiles[track].pos, 0);
        errors = 0;
        return r;
    }
    case 1:
        break;
    case 5:
        if (++errors >= 6) {
            at = musicStarts[track];
            CdControl(0x1B, &musicFiles[track].pos, 0);
            errors = 0;
        }
        return 0;
    }
}

s32 CdSeekWithRetry(CdLoc *loc) {
    u16 outer = 8;
    do {
        u16 inner = 8;
        while (!CdControl(0x15, loc, 0)) {
            if (--inner == 0) return 0;
        }
        if (--outer == 0) return 0;
    } while (!CdRead2(0x1E0));
    return 1;
}

/* Nothing calls it. */
void CdPausePlayback() { CdControlB(9, 0, 0); }
}
