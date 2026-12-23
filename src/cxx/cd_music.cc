/*
 * Music from the disc.
 *
 * The second names are for taking an address: the original compiler did not
 * reach those through $gp, only loads and stores.
 * @symbol modeAt D_800A5A04
 * @symbol filterAt D_800A5A0C
 * @symbol replyAt D_800A59FC
 */
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32; typedef unsigned int u32;
struct CdLoc { u8 minute, second, sector, track; };
struct CdFile { CdLoc pos; u32 size; char name[16]; };
extern "C" {
extern CdFile D_8009B4B4, D_8009B43C[5];
extern s32 D_8009B3D8[5];
extern u16 D_8009B3EC[];
extern char D_80010BE8[], D_80010BF4[], D_80010C04[], D_80010C14[], D_80010C24[], D_80010C34[];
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
extern u8 modeAt[], filterAt[], replyAt[];
void CdInit(); CdFile *CdSearchFile(CdFile *f, char *name); s32 CdPosToInt(CdLoc *p);
s32 CdControl(u8 cmd, void *param, u8 *result); s32 CdControlB(u8 cmd, void *param, u8 *result); s32 CdControlF(u8 cmd, void *param);
s32 CdSync(s32 mode, u8 *result); s32 CdLastCom(); s32 CdRead2(s32 mode);
s32 LoadGameAssetLocations() {
    u8 a = 0, b = 0, c = 0, d = 0, e = 0;
    CdInit();
    if (!CdSearchFile(&D_8009B4B4, D_80010BE8)) return 0;
    archiveAt = CdPosToInt(&D_8009B4B4.pos);
    if (CdSearchFile(&D_8009B43C[0], D_80010BF4)) {
        a = 1;
        D_8009B3D8[0] = CdPosToInt(&D_8009B43C[0].pos);
    }
    if (CdSearchFile(&D_8009B43C[1], D_80010C04)) {
        b = 1;
        D_8009B3D8[1] = CdPosToInt(&D_8009B43C[1].pos);
    }
    if (CdSearchFile(&D_8009B43C[2], D_80010C14)) {
        c = 1;
        D_8009B3D8[2] = CdPosToInt(&D_8009B43C[2].pos);
    }
    if (CdSearchFile(&D_8009B43C[3], D_80010C24)) {
        d = 1;
        D_8009B3D8[3] = CdPosToInt(&D_8009B43C[3].pos);
    }
    if (CdSearchFile(&D_8009B43C[4], D_80010C34)) {
        e = 1;
        D_8009B3D8[4] = CdPosToInt(&D_8009B43C[4].pos);
    }
    if (a && b && c && d && e) filesFound = 1;
    return 1;
}
static inline u8 Start() {
    at = D_8009B3D8[track];
    if (CdControl(0x1B, &D_8009B43C[track].pos, 0) == 1) return 1;
    return 0;
}
static inline u8 Seek(s32 *starts) { at = starts[track]; if (CdControl(0x1B, &D_8009B43C[track].pos, 0) == 1) return 1; return 0; }
s32 PlayCDAudioTrack(u8 a, u8 channel) {
    if (filesFound) {
        s32 which = a;
        u16 whole = D_8009B3EC[which * 8 + channel];
        u16 length;
        track = a;
        if (channel) length = whole - 2;
        else length = whole - 3;
        end = D_8009B3D8[which] + length * 8;
        mode[0] = 0xC0;
        CdControl(0xE, modeAt, 0);
        s32 *starts = D_8009B3D8;
        s32 tries = 8;
        s32 ok;
again:
        ok = Seek(starts);
        tries--;
        if (ok) goto found;
        if (tries) goto again;
    }
    return 0;
found:
    mode[0] = 0xC8;
    CdControl(0xE, modeAt, 0);
    filter[0] = 1;
    filter[1] = channel;
    s32 done = CdControlB(0xD, filterAt, replyAt);
    playing = 1;
    return done;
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
        at = D_8009B3D8[track];
        s32 r = CdControl(0x1B, &D_8009B43C[track].pos, 0);
        errors = 0;
        return r;
    }
    case 1:
        break;
    case 5:
        if (++errors >= 6) {
            at = D_8009B3D8[track];
            CdControl(0x1B, &D_8009B43C[track].pos, 0);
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
}
