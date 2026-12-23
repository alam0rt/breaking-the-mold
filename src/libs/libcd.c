#include "common.h"

typedef u32 CallbackToken;
typedef CallbackToken (*CallbackFunc)();
extern CallbackFunc *BIOS_CALLBACK_TABLES[] asm("D_8009F440");

extern u8 CD_statusByte asm("D_8009DF28");
extern u8 CD_MODE_BYTE[] asm("D_8009DF38");
extern u8 CD_LAST_COMMAND_BYTE[] asm("D_8009DF39");
extern u8 CD_LAST_POSITION[] asm("D_8009DF34");
extern u8 *CD_LIB_PTR_9DF18[] asm("D_8009DF18");
extern u8 *CD_LIB_PTR_9DF1C[] asm("D_8009DF1C");
extern u8 *CD_LIB_PTR_9DF24[] asm("D_8009DF24");
extern u8 *CD_LIB_PTR_9E230[] asm("D_8009E230");

typedef void (*CdlCB)(u8 status, u8 *result);
typedef struct { u8 minute, second, sector, track; } CdlLOC;       /* in BCD */
#define btoi(b) ((b) / 16 * 10 + (b) % 16)
#define itob(i) ((i) / 10 * 16 + (i) % 10)
typedef struct { u8 val0, val1, val2, val3; } CdlATV;               /* the CD's volumes */
typedef struct { CdlLOC pos; u32 size; char name[16]; } CdlFILE;

enum { CdlNop = 1, CdlSetloc = 2, CdlReset = 10, CdlDemute = 12, CdlSetmode = 14 };   /* commands */
enum { CdlComplete = 2, CdlDiskError = 5 };                                           /* interrupts */

extern CdlCB CD_cbsync asm("D_8009DF18");
extern CdlCB CD_cbready asm("D_8009DF1C");
extern s32 CD_debug asm("D_8009DF24");
extern s32 CD_status asm("D_8009DF28");
extern CdlCB CD_cbread asm("D_8009E230");
extern s32 CD_setloc[] asm("D_8009DE90");      /* the commands that take a place first */
extern char *CD_comstr[] asm("D_8009DF40");
extern char *CD_intstr[] asm("D_8009DFC0");
extern char nameNone[] asm("D_80012790");
extern s32 CD_cw(u8 com, u8 *param, u8 *result, s32 noWait);
extern CdlCB CdSyncCallback(CdlCB func);
extern CdlCB CdReadyCallback(CdlCB func);
extern CdlCB CdReadCallback(CdlCB func);
extern s32 CdReadMode(s32 mode);
extern s32 CdReset(s32 mode);
extern s32 printf(const char *format, ...);
extern void def_cbsync(u8 status, u8 *result);
extern void def_cbready(u8 status, u8 *result);
extern void def_cbread(u8 status, u8 *result);

/* The CD chip's registers and the DMA channel that empties it. */
extern volatile u8 *CD_reg0 asm("D_8009E1E0");
extern volatile u8 *CD_reg1 asm("D_8009E1E4");
extern volatile u8 *CD_reg2 asm("D_8009E1E8");
extern volatile u8 *CD_reg3 asm("D_8009E1EC");
extern volatile u32 *CD_comDelay asm("D_8009E1F0");
extern volatile u16 *CD_spu asm("D_8009E1F4");
extern volatile u32 *CD_romDelay asm("D_8009E214");
extern volatile u32 *DMA_pcr asm("D_8009E218");
extern volatile u32 *D3_madr asm("D_8009E21C");
extern volatile u32 *D3_bcr asm("D_8009E220");
extern volatile u32 *D3_chcr asm("D_8009E224");

/* The last interrupt of each kind, and the answer that came with it. */
extern volatile struct { u8 sync, ready, end; } CD_intr asm("D_8009E1F8");
extern u8 CD_syncResult[8] asm("D_800A6168");
extern u8 CD_readyResult[8] asm("D_800A6170");
extern u8 CD_endResult[8] asm("D_800A6178");
extern struct { s32 until, polls; char *name; } CD_alarm asm("D_800A6180");
extern u8 CD_com asm("D_8009DF39");
extern u8 CD_mode asm("D_8009DF38");
extern u8 CD_pos[4] asm("D_8009DF34");
extern s32 CD_error asm("D_8009DF2C");
extern s32 CD_openCount asm("D_8009DF30");
extern s32 CD_media asm("D_8009E22C");
extern s32 CD_clearsReady[] asm("D_8009E060");
extern s32 CD_needsParam[] asm("D_8009E160");
extern char CD_result[] asm("D_8009E1FC");

extern s32 CD_initvol(void);
extern char msgInitFailed[] asm("D_80012778");
extern char msgTimeout[] asm("D_800128D4");
extern char msgAlarm[] asm("D_800128E4");
extern char nameSync[] asm("D_8001295C");
extern char nameReady[] asm("D_80012964");
extern char msgCommand[] asm("D_80012970");
extern char msgNoParam[] asm("D_80012978");
extern char nameCw[] asm("D_80012988");
extern char msgInit[] asm("D_800129C4");
extern char msgInitAddr[] asm("D_800129D0");
extern char nameDatasync[] asm("D_800129DC");
extern char msgTooDeep[] asm("D_800129E8");
extern char msgNoDir[] asm("D_80012A04");
extern char msgDirRead[] asm("D_80012A1C");
extern char msgSearching[] asm("D_80012A38");
extern char msgFound[] asm("D_80012A58");
extern char msgNotFound[] asm("D_80012A64");

extern s32 VSync(s32 mode);
extern s32 InCallback(void) asm("CheckCallback");
extern CallbackToken ResetCallback(void);
extern CallbackToken InterruptCallback(s32 irq, void (*func)(void));
extern void BIOS_puts(char *text);
extern s32 getintr(void);
extern void callback(void);
extern s32 CD_sync(s32 mode, u8 *result);
extern s32 CD_newmedia(void);
extern s32 CD_searchdir(s32 parent, char *name);
extern s32 CD_cachefile(s32 dir);
extern s32 cmp(const char *s1, const char *s2);
extern CdlFILE CD_files[64] asm("D_800A6190");

static inline void SetAlarm(char *name) {
    CD_alarm.until = VSync(-1) + 960;
    CD_alarm.polls = 0;
    CD_alarm.name = name;
}

static inline void Flush(void) {
    *CD_reg0 = 1;
    while (*CD_reg3 & 7) {
        *CD_reg0 = 1;
        *CD_reg3 = 7;
        *CD_reg2 = 7;
    }
    CD_intr.ready = CD_intr.end = 0;
    CD_intr.sync = CdlComplete;
    *CD_reg0 = 0;
    *CD_reg3 = 0;
    *CD_comDelay = 0x1325;
}

static inline void Volume(CdlATV *vol) {
    *CD_reg0 = 2;
    *CD_reg2 = vol->val0;
    *CD_reg3 = vol->val1;
    *CD_reg0 = 3;
    *CD_reg1 = vol->val2;
    *CD_reg2 = vol->val3;
    *CD_reg3 = 0x20;
}

extern void CD_flush(void);

static inline s32 TimedOut(void) {
    if (VSync(-1) > CD_alarm.until || CD_alarm.polls++ > 0x3C0000) {
        BIOS_puts(msgTimeout);
        printf(msgAlarm, CD_alarm.name, CD_comstr[CD_com], CD_intstr[CD_intr.sync], CD_intstr[CD_intr.ready]);
        CD_flush();
        return -1;
    }
    return 0;
}

static inline void CopyResult(u8 *to, u8 *from) {
    s32 n;

    if (to) {
        for (n = 7; n != -1; n--) *to++ = *from++;
    }
}

/* Answers the interrupts that came since, as the interrupt itself would. */
static inline void RunCallbacks(void) {
    u8 bank = *CD_reg0 & 3;
    s32 intr;

    while ((intr = getintr()) != 0) {
        if ((intr & 4) && CD_cbready) CD_cbready(CD_intr.ready, CD_readyResult);
        if ((intr & 2) && CD_cbsync) CD_cbsync(CD_intr.sync, CD_syncResult);
    }
    *CD_reg0 = bank;
}

extern u32 STREAM_RING_BASE[] asm("D_800AE3D8");
extern u32 STREAM_RING_SIZE[] asm("D_800AE3DC");
extern void StClearRing(void);

void StSetRing(u32 *ring, s32 size) {
    STREAM_RING_BASE[0] = (u32)ring;
    STREAM_RING_SIZE[0] = (u32)size;
    StClearRing();
}

s32 CdInit(void) {
    s32 tries = 4;
    s32 ok;
retry:
    ok = CdReset(1);
    tries--;
    if (ok != 1) {
        if (tries != -1) goto retry;
        printf(msgInitFailed);
        return 0;
    }
    CdSyncCallback(def_cbsync); CdReadyCallback(def_cbready); CdReadCallback(def_cbread); CdReadMode(0);
    return 1;
}

extern void DeliverEvent(u32 event, u32 spec);

void def_cbsync(u8 status, u8 *result) {
    DeliverEvent(0xF0000003, 0x0020);
}

void def_cbready(u8 status, u8 *result) {
    DeliverEvent(0xF0000003, 0x0040);
}

void def_cbread(u8 status, u8 *result) {
    DeliverEvent(0xF0000003, 0x0040);
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", printf);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", DeliverEvent);

u8 CdStatus(void) {
    return CD_statusByte;
}

u8 CdMode(void) {
    return CD_MODE_BYTE[0];
}

u8 CdLastCom(void) {
    return CD_LAST_COMMAND_BYTE[0];
}

u8 *CdLastPos(void) {
    return CD_LAST_POSITION;
}

extern s32 CD_initintr(void);
extern s32 CD_init(void);

s32 CdReset(s32 mode) {
    if (mode == 2) {
        CD_initintr();
        return 1;
    }
    if (CD_init() != 0) return 0;
    if (mode == 1 && CD_initvol() != 0) return 0;
    return 1;
}

void CdFlush(void) {
    CD_flush();
}

s32 CdSetDebug(s32 level) {
    s32 old = CD_debug;
    CD_debug = level;
    return old;
}

char *CdComstr(u8 com) {
    return com < 28 ? CD_comstr[com] : nameNone;
}

char *CdIntstr(u8 intr) {
    return intr < 7 ? CD_intstr[intr] : nameNone;
}

extern s32 CD_sync(s32 mode, u8 *result);
extern s32 CD_ready(s32 mode, u8 *result);
extern s32 CD_vol(CdlATV *vol);
extern s32 CD_getsector(u8 *madr, s32 size);
extern s32 CD_getsector2(u8 *madr, s32 size);

s32 CdSync(s32 mode, u8 *result) {
    return CD_sync(mode, result);
}

s32 CdReady(s32 mode, u8 *result) {
    return CD_ready(mode, result);
}

CdlCB CdSyncCallback(CdlCB func) {
    CdlCB old = CD_cbsync;
    CD_cbsync = func;
    return old;
}

CdlCB CdReadyCallback(CdlCB func) {
    CdlCB old = CD_cbready;
    CD_cbready = func;
    return old;
}

/* Sends a command, up to four times. Some need a place first. */
static inline s32 Command(u8 com, u8 *param, u8 *result, s32 noWait) {
    CdlCB old = CD_cbsync;
    s32 tries = 3;

    do {
        CD_cbsync = 0;
        if (com != CdlNop && (CD_statusByte & 0x10)) CD_cw(CdlNop, 0, 0, 0);
        if (param && CD_setloc[com] && CD_cw(CdlSetloc, param, result, 0) != 0) continue;
        CD_cbsync = old;
        if (CD_cw(com, param, result, noWait) == 0) return 0;
    } while (--tries != -1);
    CD_cbsync = old;
    return -1;
}

s32 CdControl(u8 com, u8 *param, u8 *result) {
    return Command(com, param, result, 0) + 1;
}

s32 CdControlF(u8 com, u8 *param) {
    return Command(com, param, 0, 1) + 1;
}

s32 CdControlB(u8 com, u8 *param, u8 *result) {
    if (Command(com, param, result, 0) != 0) return 0;
    return CD_sync(0, result) == 2;
}

s32 CdMix(CdlATV *vol) {
    CD_vol(vol);
    return 1;
}

s32 CdGetSector(u8 *madr, s32 size) {
    return CD_getsector(madr, size) == 0;
}

s32 CdGetSector2(u8 *madr, s32 size) {
    return CD_getsector2(madr, size) == 0;
}

extern CallbackToken DMACallback(s32 dma, CallbackToken func);

CallbackToken CdDataCallback(CallbackToken func) {
    return DMACallback(3, func);
}

extern s32 CD_datasync(s32 mode);

s32 CdDataSync(s32 mode) {
    return CD_datasync(mode);
}

CdlLOC *CdIntToPos(s32 i, CdlLOC *p) {
    i += 150;
    p->sector = itob(i % 75);
    i /= 75;
    p->second = itob(i % 60);
    i /= 60;
    p->minute = itob(i);
    return p;
}

s32 CdPosToInt(CdlLOC *p) {
    return (btoi(p->minute) * 60 + btoi(p->second)) * 75 + btoi(p->sector) - 150;
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", getintr);

s32 CD_sync(s32 mode, u8 *result) {
    s32 state;

    SetAlarm(nameSync);
    do {
        if (TimedOut()) return -1;
        if (InCallback()) RunCallbacks();
        state = CD_intr.sync;
        if (state == CdlComplete || state == CdlDiskError) {
            CD_intr.sync = CdlComplete;
            CopyResult(result, CD_syncResult);
            return state;
        }
    } while (mode == 0);
    return 0;
}

s32 CD_ready(s32 mode, u8 *result) {
    s32 state;

    SetAlarm(nameReady);
    do {
        if (TimedOut()) return -1;
        if (InCallback()) RunCallbacks();
        state = CD_intr.end;
        if (state) {
            CD_intr.end = 0;
            CopyResult(result, CD_endResult);
            return state;
        }
        state = CD_intr.ready;
        if (state) {
            CD_intr.ready = 0;
            CopyResult(result, CD_readyResult);
            return state;
        }
    } while (mode == 0);
    return 0;
}

s32 CD_cw(u8 com, u8 *param, u8 *result, s32 noWait) {
    s32 i;

    if (CD_debug > 1) printf(msgCommand, CD_comstr[com]);
    if (CD_needsParam[com] && !param) {
        if (CD_debug > 0) printf(msgNoParam, CD_comstr[com]);
        return -2;
    }
    CD_sync(0, 0);
    if (com == CdlSetloc) {
        for (i = 0; i < 4; i++) CD_pos[i] = param[i];
    }
    if (com == CdlSetmode) CD_mode = param[0];
    CD_intr.sync = 0;
    if (CD_clearsReady[com]) CD_intr.ready = 0;
    *CD_reg0 = 0;
    for (i = 0; i < CD_clearsReady[com + 64]; i++) *CD_reg2 = param[i];
    CD_com = com;
    *CD_reg1 = com;
    if (noWait) return 0;

    SetAlarm(nameCw);
    while (CD_intr.sync == 0) {
        if (TimedOut()) return -1;
        if (InCallback()) RunCallbacks();
    }
    CopyResult(result, CD_syncResult);
    return -(CD_intr.sync == CdlDiskError);
}

s32 CD_vol(CdlATV *vol) {
    Volume(vol);
    return 0;
}

void CD_flush(void) {
    Flush();
}

s32 CD_initvol(void) {
    CdlATV vol;

    if (CD_spu[0x1B8 / 2] == 0 && CD_spu[0x1BA / 2] == 0) {
        CD_spu[0x180 / 2] = 0x3FFF;
        CD_spu[0x182 / 2] = 0x3FFF;
    }
    CD_spu[0x1B0 / 2] = 0x3FFF;
    CD_spu[0x1B2 / 2] = 0x3FFF;
    CD_spu[0x1AA / 2] = 0xC001;
    vol.val0 = vol.val2 = 0x80;
    vol.val1 = vol.val3 = 0;
    Volume(&vol);
    return 0;
}

s32 CD_initintr(void) {
    CD_cbready = 0;
    CD_cbsync = 0;
    CD_status = CD_error = 0;
    ResetCallback();
    InterruptCallback(2, callback);
}

s32 CD_init(void) {
    BIOS_puts(msgInit);
    printf(msgInitAddr, CD_result);
    CD_mode = CD_com = 0;
    CD_cbready = 0;
    CD_cbsync = 0;
    CD_status = CD_error = 0;
    ResetCallback();
    InterruptCallback(2, callback);
    Flush();
    CD_cw(CdlNop, 0, 0, 0);
    if (CD_status & 0x10) CD_cw(CdlNop, 0, 0, 0);
    if (CD_cw(CdlReset, 0, 0, 0)) return -1;
    if (CD_cw(CdlDemute, 0, 0, 0)) return -1;
    return CD_sync(0, 0) == CdlComplete ? 0 : -1;
}

s32 CD_datasync(s32 mode) {
    SetAlarm(nameDatasync);
    for (;;) {
        if (TimedOut()) return -1;
        if (*D3_chcr & 0x1000000) {
            if (mode) return 1;
        } else return 0;
    }
}

s32 CD_getsector(u8 *madr, s32 size) {
    *CD_reg0 = 0;
    *CD_reg3 = 0x80;
    *CD_romDelay = 0x20943;
    *CD_comDelay = 0x1323;
    *DMA_pcr |= 0x8000;
    *D3_madr = (u32)madr;
    *D3_bcr = size | 0x10000;
    while (!(*CD_reg0 & 0x40));
    *D3_chcr = 0x11000000;
    while (*D3_chcr & 0x1000000);
    *CD_comDelay = 0x1325;
    return 0;
}

s32 CD_getsector2(u8 *madr, s32 size) {
    volatile s32 started;

    *CD_reg0 = 0;
    *CD_reg3 = 0x80;
    *CD_romDelay = 0x21020843;
    *CD_comDelay = 0x1325;
    *DMA_pcr |= 0x8000;
    *D3_madr = (u32)madr;
    *D3_bcr = size | 0x10000;
    while (!(*CD_reg0 & 0x40));
    *D3_chcr = 0x11400100;
    started = *D3_chcr;
    return 0;
}

extern s32 CD_TEST_PARAM_COUNT[] asm("D_8009E1C4");

void CD_set_test_parmnum(s32 num) {
    CD_TEST_PARAM_COUNT[0] = num;
}

void callback(void) {
    RunCallbacks();
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", func_800850C4);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", BIOS_puts);

CdlFILE *CdSearchFile(CdlFILE *file, char *path) {
    char name[32];
    char *p, *q;
    s32 i, dir;

    if (CD_media != CD_openCount) {
        if (CD_newmedia() == 0) return 0;
        CD_media = CD_openCount;
    }
    if (path[0] != '\\') return 0;
    name[0] = 0;
    dir = 1;
    p = path;
    for (i = 0; i < 8; i++) {
        q = name;
        while (*p != '\\') {
            if (*p == 0) goto found;
            *q++ = *p++;
        }
        if (*p == 0) break;
        p++;
        *q = 0;
        dir = CD_searchdir(dir, name);
        if (dir == -1) {
            name[0] = 0;
            break;
        }
    }
found:
    if (i >= 8) {
        if (CD_debug > 0) printf(msgTooDeep, path, i);
        return 0;
    }
    if (name[0] == 0) {
        if (CD_debug > 0) printf(msgNoDir, path);
        return 0;
    }
    *q = 0;
    if (CD_cachefile(dir) == 0) {
        if (CD_debug > 0) printf(msgDirRead);
        return 0;
    }
    if (CD_debug > 1) printf(msgSearching, name);
    for (i = 0; i < 64; i++) {
        if (CD_files[i].name[0] == 0) break;
        if (cmp(CD_files[i].name, name)) {
            if (CD_debug > 1) printf(msgFound, name);
            *file = CD_files[i];
            return &CD_files[i];
        }
    }
    if (CD_debug > 0) printf(msgNotFound, name);
    return 0;
}

extern s32 strncmp(const char *s1, const char *s2, s32 n);

s32 cmp(const char *s1, const char *s2) {
    return strncmp(s1, s2, 12) == 0;
}

/* The disc's path table (one entry per directory) and the last directory read. */
typedef struct { s32 index, parent; u32 sector; char name[32]; } CdPath;
typedef struct { u8 b[4]; } Bytes4;
#define COPY4(to, from) (*(Bytes4 *)(to) = *(Bytes4 *)(from))     /* the disc's numbers are not aligned */

extern CdPath CD_paths[128] asm("D_800A6790");
extern u8 CD_buffer[2048] asm("D_800A7D90");
extern s32 CD_cachedDir asm("D_8009E228");
extern char msgVolumeRead[] asm("D_80012A74");
extern char volumeId[] asm("D_80012AA0");
extern char msgVolumeFormat[] asm("D_80012AA8");
extern char msgPathRead[] asm("D_80012AD8");
extern char msgPathSearch[] asm("D_80012AFC");
extern char msgPathEntry[] asm("D_80012B1C");
extern char msgPathCount[] asm("D_80012B30");
extern char msgNoDirectory[] asm("D_80012B54");
extern char msgDirSearch[] asm("D_80012B74");
extern s32 nameThisDir[] asm("D_80012B90");
extern s32 nameParentDir[] asm("D_80012B94");
extern char msgDirEntry[] asm("D_80012B98");
extern char msgDirCount[] asm("D_80012BB4");
extern s32 cd_read(s32 sectors, s32 sector, u8 *to);
extern s32 strncmp(const char *s1, const char *s2, s32 n);
extern s32 strcmp(const char *s1, const char *s2);
extern void *memcpy(void *to, const void *from, s32 n);

s32 CD_newmedia(void) {
    u32 sector;
    u8 *p;
    s32 i, skip;

    if (cd_read(1, 16, CD_buffer) != 1) {
        if (CD_debug > 0) printf(msgVolumeRead);
        return 0;
    }
    if (strncmp(CD_buffer + 1, volumeId, 5) != 0) {
        if (CD_debug > 0) printf(msgVolumeFormat);
        return 0;
    }
    COPY4(&sector, CD_buffer + 140);
    if (cd_read(1, sector, CD_buffer) != 1) {
        if (CD_debug > 0) printf(msgPathRead, sector);
        return 0;
    }
    if (CD_debug > 1) printf(msgPathSearch);
    p = CD_buffer;
    for (i = 0; p < CD_buffer + 2048; ) {
        if (p[0] == 0) break;
        COPY4(&CD_paths[i].sector, p + 2);
        CD_paths[i].parent = p[6];
        CD_paths[i].index = i + 1;
        memcpy(CD_paths[i].name, p + 8, p[0]);
        CD_paths[i].name[p[0]] = 0;
        skip = (p[0] & 1) + 8;
        p += p[0] + skip;
        if (CD_debug > 1) printf(msgPathEntry, CD_paths[i].sector, CD_paths[i].index, CD_paths[i].parent, CD_paths[i].name);
        if (++i >= 128) break;
    }
    if (i < 128) CD_paths[i].parent = 0;
    CD_cachedDir = 0;
    if (CD_debug > 1) printf(msgPathCount, i);
    return 1;
}

s32 CD_searchdir(s32 parent, char *name) {
    s32 i;

    for (i = 0; i < 128; i++) {
        if (CD_paths[i].parent == 0) break;
        if (CD_paths[i].parent == parent && strcmp(name, CD_paths[i].name) == 0) return i + 1;
    }
    return -1;
}

s32 CD_cachefile(s32 dir) {
    u32 sector;
    u8 *p;
    s32 i;

    if (dir == CD_cachedDir) return 1;
    if (cd_read(1, (CD_paths + dir - 1)->sector, CD_buffer) != 1) {
        if (CD_debug > 0) printf(msgNoDirectory);
        return -1;
    }
    if (CD_debug > 1) printf(msgDirSearch);
    p = CD_buffer;
    for (i = 0; p < CD_buffer + 2048; ) {
        if (p[0] == 0) break;
        COPY4(&sector, p + 2);
        CdIntToPos(sector, &CD_files[i].pos);
        COPY4(&CD_files[i].size, p + 10);
        switch (i) {
        case 0: __builtin_memcpy(CD_files[0].name, nameThisDir, 2); break;
        case 1: __builtin_memcpy(CD_files[1].name, nameParentDir, 3); break;
        default:
            memcpy(CD_files[i].name, p + 33, p[32]);
            CD_files[i].name[p[32]] = 0;
            break;
        }
        if (CD_debug > 1) printf(msgDirEntry, CD_files[i].pos.minute, CD_files[i].pos.second, CD_files[i].pos.sector, CD_files[i].size, CD_files[i].name);
        p += p[0];
        if (++i >= 64) break;
    }
    CD_cachedDir = dir;
    if (i < 64) CD_files[i].name[0] = 0;
    if (CD_debug > 1) printf(msgDirCount, i);
    return 1;
}

extern s32 CdRead(s32 sectors, u32 *to, s32 mode);
extern s32 CdReadSync(s32 mode, u8 *result);

s32 cd_read(s32 sectors, s32 sector, u8 *to) {
    CdlLOC pos;

    CdIntToPos(sector, &pos);
    CdControl(CdlSetloc, (u8 *)&pos, 0);
    CdRead(sectors, (u32 *)to, 0x80);
    return CdReadSync(0, 0) == 0;
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", strncmp);

/* The read in progress. */
extern volatile struct {
    s32 sectors;
    u32 *start, *to;
    s32 mode;
    s32 words;               /* in one sector */
    s32 left;                /* sectors; below 0: try again */
    s32 lastTime, startTime; /* in frames */
    s32 pos;
    CdlCB oldSync, oldReady;
    CallbackToken oldData;
    s32 useDma;
    u8 *result;
} CD_reading asm("D_8009E234");
extern char msgSector[] asm("D_80012BD4");
extern char msgShellOpen[] asm("D_80012BEC");
extern char msgRetry[] asm("D_80012C04");
extern s32 cd_read_retry(s32 again);
extern void cb_data(void);
enum { CdlReadN = 6, CdlPause = 9 };

static inline void EndRead(void) {
    CdSyncCallback(CD_reading.oldSync);
    CdReadyCallback(CD_reading.oldReady);
    if (CD_reading.useDma & 1) CdDataCallback(CD_reading.oldData);
    CdControlF(CdlPause, 0);
}

void cb_read(u8 intr, u8 *result) {
    CdlLOC pos[3];

    CD_reading.result = result;
    if (intr == 1) {
        if (CD_reading.left > 0) {
            if (CD_reading.words == 512) {
                if (CD_reading.useDma & 1) {
                    CdDataCallback(0);
                    CdGetSector2((u8 *)pos, 3);
                    CdDataSync(0);
                    CdDataCallback((CallbackToken)cb_data);
                } else {
                    CdGetSector((u8 *)pos, 3);
                }
                if (CdPosToInt(pos) != CD_reading.pos) {
                    BIOS_puts(msgSector);
                    CD_reading.left = -1;
                }
            }
            if (CD_reading.useDma & 1) {
                CdGetSector2((u8 *)CD_reading.to, CD_reading.words);
            } else {
                CdGetSector((u8 *)CD_reading.to, CD_reading.words);
                CD_reading.to += CD_reading.words;
                CD_reading.left--;
                CD_reading.pos++;
            }
        }
    } else {
        CD_reading.left = -1;
    }
    CD_reading.lastTime = VSync(-1);
    if (CD_reading.left < 0) cd_read_retry(1);
    if (VSync(-1) > CD_reading.startTime + 1200) CD_reading.left = -1;
    if (CD_reading.left == 0 || VSync(-1) > CD_reading.startTime + 1200) {
        EndRead();
        if (CD_cbread) CD_cbread(CD_reading.left == 0 ? CdlComplete : CdlDiskError, result);
    }
}

void cb_data(void) {
    CD_reading.to += CD_reading.words;
    CD_reading.left--;
    CD_reading.pos++;
    if (CD_reading.left == 0) {
        EndRead();
        if (CD_cbread) CD_cbread(CdlComplete, CD_reading.result);
    }
}

s32 cd_read_retry(s32 again) {
    u8 param[8];
    u8 mode;

    CdSyncCallback(0);
    CdReadyCallback(0);
    if (CD_reading.useDma & 1) CdDataCallback(0);
    if (CdStatus() & 0x10) {
        if ((VSync(-1) & 63) == 0) BIOS_puts(msgShellOpen);
        CdControlF(CdlNop, 0);
        CD_reading.startTime = VSync(-1);
        CD_reading.left = -1;
        return CD_reading.left;
    }
    if (again) {
        BIOS_puts(msgRetry);
        CdControl(CdlPause, 0, 0);
        if (CdControl(CdlSetloc, CdLastPos(), 0) == 0) {
            CD_reading.left = -1;
            return CD_reading.left;
        }
    }
    CdFlush();
    mode = CD_reading.mode;
    param[0] = mode;
    if (mode != ((s32 (*)(void))CdMode)() || again) {
        if (CdControl(CdlSetmode, param, 0) == 0) {
            CD_reading.left = -1;
            return CD_reading.left;
        }
    }
    CD_reading.pos = CdPosToInt((CdlLOC *)CdLastPos());
    CdReadyCallback(cb_read);
    if (CD_reading.useDma & 1) CdDataCallback((CallbackToken)cb_data);
    CD_reading.to = CD_reading.start;
    CdControlF(CdlReadN, 0);
    CD_reading.left = CD_reading.sectors;
    CD_reading.lastTime = VSync(-1);
    return CD_reading.left;
}

void CdReadBreak(void) {
    if (CD_reading.useDma & 1) CdDataSync(0);
    CD_reading.left = 0;
    EndRead();
}

s32 CdRead(s32 sectors, u32 *to, s32 mode) {
    CD_reading.mode = mode;
    switch (CD_reading.mode & 0x30) {
    case 0: CD_reading.words = 512; break;
    case 0x20: CD_reading.words = 585; break;
    default: CD_reading.words = 582; break;
    }
    CD_reading.mode |= 0x20;
    CD_reading.start = to;
    CD_reading.sectors = sectors;
    CD_reading.oldSync = CdSyncCallback(0);
    CD_reading.oldReady = CdReadyCallback(0);
    if (CD_reading.useDma & 1) CD_reading.oldData = CdDataCallback(0);
    CD_reading.startTime = VSync(-1);
    if (CdStatus() & 0xE0) CdControlB(CdlPause, 0, 0);
    return cd_read_retry(0) > 0;
}

s32 CdReadSync(s32 mode, u8 *result) {
    s32 left;

    for (;;) {
        if (VSync(-1) > CD_reading.startTime + 1200) {
            left = -1;
        } else if (CD_reading.left < 0 || VSync(-1) > CD_reading.lastTime + 60) {
            cd_read_retry(1);
            left = CD_reading.sectors;
        } else {
            left = CD_reading.left;
        }
        if (mode || left <= 0) break;
    }
    CdReady(1, result);
    return left;
}

CdlCB CdReadCallback(CdlCB func) {
    CdlCB old = CD_cbread;
    CD_cbread = func;
    return old;
}

extern volatile struct { s32 mode; s32 more[3]; } CD_readMode asm("D_8009E264");

s32 CdReadMode(s32 mode) {
    s32 old = CD_readMode.mode;
    CD_readMode.mode = mode;
    return old;
}

/* Streaming: sectors of a film go into a ring of 2016-byte blocks, with one
 * header for each block before them. */
typedef struct {
    u16 state;               /* StFree... */
    u16 type;
    u16 sector, sectors;     /* of this frame */
    u32 frame, bytes;
    u16 width, height;
    u32 more[2];
    CdlLOC pos;
} StHEADER;
#define HEADER(index) (stRing + (index) * 8)
#define STATE(header) (*(volatile u16 *)(header))
enum { StFree = 0, StWrap = 1, StReady = 2, StInUse = 4 };

extern u32 *stRing asm("D_800AE3D8");
extern s32 stRingSize asm("D_800AE3DC");
extern s32 stReadIndex asm("D_800AE3C4");
extern s32 stFrameStart asm("D_800AE3BC");
extern s32 stWriteIndex asm("D_800AE3B8");
extern s32 stBusy asm("D_800ACBA4");
extern s32 stEndFrame asm("D_800AE3CC");
extern s32 streamPending;
extern u16 stSector asm("D_800ACB64");
extern s32 stFrame asm("D_800ACB60");
extern s32 stRgb24 asm("D_800ACB68");
extern s32 stMemory asm("D_800ACB6C");
extern void (*stOnFrame)(void) asm("D_800ACB70");
extern void (*stOnEnd)(void) asm("D_800ACB74");
extern s32 stUnknown94 asm("D_800ACB94");
extern s32 stUnknown9C asm("D_800ACB9C");
extern s32 stUnknownC8 asm("D_800AE3C8");
extern CdlLOC stLastPos asm("D_800A85E8");
extern s32 stLastFrame asm("D_800A85EC");
extern s32 stUsesDs asm("D_8009DF3C");
extern volatile u8 *stCdReg0 asm("D_8009E27C");
extern volatile u8 *stCdReg3 asm("D_8009E288");
extern void data_ready_callback(void);
extern s32 StCdInterrupt2(void);
extern void init_ring_status(u32 from, u32 count);
extern void StSetMask(u32 mask, u32 start, u32 end);
extern CallbackToken DsDataCallback(CallbackToken func);
extern CallbackToken DsReadyCallback(CallbackToken func);
enum { CdlReadS = 27 };

s32 CdRead2(s32 mode) {
    u8 param[8];

    param[0] = mode;
    CdControl(CdlSetmode, param, 0);
    if (mode & 0x100) {
        if (mode & 0x20) stMemory = 0;
        else stMemory = 1;
        CdDataCallback((CallbackToken)data_ready_callback);
        CdReadyCallback((CdlCB)StCdInterrupt2);
    }
    return CdControl(CdlReadS, 0, 0);
}

extern s32 StCdInterrupt(void);

s32 StCdInterrupt2(void) {
    return StCdInterrupt();
}

extern CdlFILE readFile asm("D_800A8590");
extern char fileVersion[] asm("D_80012C18");
extern char *strcpy(char *to, const char *from);
extern char *strcat(char *to, const char *from);

u32 CdReadFile(char *path, u32 *to, u32 size) {
    char name[80];
    s32 i;

    if (path) {
        strcpy(name, path);
        for (i = 0; name[i]; i++) {
            if (name[i] >= 'a' && name[i] <= 'z') name[i] += 'A' - 'a';
        }
        if (name[i - 2] != ';') strcat(name, fileVersion);
        if (CdSearchFile(&readFile, name) == 0) return 0;
    }
    if (size == 0 || size > readFile.size) size = readFile.size;
    if (CdControl(CdlSetloc, (u8 *)&readFile.pos, 0) == 0) return 0;
    i = (s32)(size + 2047) / 2048;
    if (CdRead(i, to, 0x80) == 0) return 0;
    CdIntToPos(CdPosToInt(&readFile.pos) + i, &readFile.pos);
    readFile.size -= i;
    return size;
}

typedef struct {
    u32 pc, gp, text, textSize, data, dataSize, bss, bssSize, stack, stackSize;
    u32 saved[5];
} EXEC;
extern EXEC readExec asm("D_800A85A8");

EXEC *CdReadExec(char *path) {
    struct { u32 magic[4]; EXEC exec; u8 rest[2048 - 16 - sizeof(EXEC)]; } header;

    if (CdReadFile(path, (u32 *)&header, 2048) == 0) return 0;
    if (CdReadSync(0, 0) != 0) return 0;
    if (CdReadFile(0, (u32 *)header.exec.text, 0) == 0) return 0;
    if (CdReadSync(0, 0) != 0) return 0;
    readExec = header.exec;
    readExec.stack = 0;
    readExec.stackSize = 0;
    return &readExec;
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", strcat);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", strcpy);

void StClearRing(void) {
    stReadIndex = 0;
    stFrameStart = 0;
    stWriteIndex = 0;
    stBusy = 0;
    init_ring_status(0, stRingSize);
    streamPending = 0;
    stSector = 0;
    stFrame = 0;
}

void StUnSetRing(void) {
    EnterCriticalSection();
    if (stUsesDs == 1) {
        DsDataCallback(0);
        DsReadyCallback(0);
    } else {
        CdDataCallback(0);
        CdReadyCallback(0);
    }
    *stCdReg0 = 0;
    *stCdReg3 = 0;
    ExitCriticalSection();
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", EnterCriticalSection);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", ExitCriticalSection);

void data_ready_callback(void) {
    u32 *header = HEADER(stFrameStart);

    STATE(header) = StReady;
    COPY4(&stLastPos, header + 7);
    stLastFrame = header[2];
    stFrameStart = stWriteIndex;
    if (stOnFrame) stOnFrame();
    stBusy = 0;
}

s32 StGetBackloc(CdlLOC *pos) {
    s32 frame;

    if (stMemory == 0) {
        CdIntToPos(CdPosToInt(&stLastPos) + 1, pos);
        frame = stLastFrame;
    } else {
        frame = -1;
    }
    return frame;
}

void StSetStream(u32 mode, u32 start, u32 end, void (*onFrame)(void), void (*onEnd)(void)) {
    StSetMask(1, start, end);
    stUnknownC8 = 0;
    stOnFrame = onFrame;
    stRgb24 = mode & 1;
    stUnknown9C = 0;
    stUnknown94 = 0;
    stSector = 0;
    stFrame = 0;
    stOnEnd = onEnd;
}

u32 StFreeRing(u32 *block) {
    s32 index = (block - HEADER(stRingSize)) / 504;
    s16 *header = (s16 *)HEADER(index);
    s16 state = header[0];
    s16 sectors = header[3];
    s32 i;

    if (state != StInUse) return 1;
    for (i = 0; i < sectors; i++) {
        u16 *entry = (u16 *)HEADER(i + index);
        *entry = StFree;
    }
    stReadIndex = i + index;
    return 0;
}

void init_ring_status(u32 from, u32 count) {
    u32 i;

    u32 *header;

    for (i = 0; i < count; i++) {
        header = HEADER(i + from);
        *header = StFree;
    }
}

u32 StGetNext(u32 **block, u32 **header) {
    u32 *next = HEADER(stReadIndex);

    if (STATE(next) == StWrap) {
        stReadIndex = 0;
        if (stEndFrame) STATE(next) = StFree;
        next = HEADER(stReadIndex);
    }
    if (STATE(next) != StReady) return 1;
    STATE(next) = StInUse;
    *block = HEADER(stRingSize) + stReadIndex * 504;
    *header = next;
    return 0;
}

extern u32 STREAM_MASK_VALUE[] asm("D_800AE3D0");
extern u32 STREAM_MASK_START[] asm("D_800ACB98");
extern u32 STREAM_MASK_END[] asm("D_800AE3CC");

void StSetMask(u32 mask, u32 start, u32 end) {
    STREAM_MASK_VALUE[0] = mask;
    STREAM_MASK_START[0] = start;
    STREAM_MASK_END[0] = end;
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", StCdInterrupt);

void mem2mem(s32 *dst, s32 *src, u32 count) {
    u32 i;
    for (i = 0; i < count; i++) {
        *dst++ = *src++;
    }
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", dma_execute);

extern CallbackToken DS_SYNC_CALLBACK[] asm("D_800ACBA8");

CallbackToken DsSyncCallback(CallbackToken func) {
    CallbackToken old = DS_SYNC_CALLBACK[0];
    DS_SYNC_CALLBACK[0] = func;
    return old;
}

extern CallbackToken DS_READY_CALLBACK[] asm("D_800ACBAC");

CallbackToken DsReadyCallback(CallbackToken func) {
    CallbackToken old = DS_READY_CALLBACK[0];
    DS_READY_CALLBACK[0] = func;
    return old;
}

CallbackToken DsDataCallback(CallbackToken func) {
    return DMACallback(3, func);
}

extern s32 padMode asm("D_800ACBA0");
extern s32 padData asm("D_800A85F8");
extern s32 padStarted asm("D_8009E33C");
extern volatile u16 *padPort asm("D_8009E340");
extern volatile u32 *padIntr asm("D_8009E344");
extern void *padPatch[4] asm("D_800A8600");
extern void PAD_init(s32 pad1, void *data1, s32 pad2, void *data2);
extern void PAD_init2(s32 pad1, void *data1, s32 pad2, void *data2);
extern void InitPAD2(void *data1, s32 size1, void *data2, s32 size2);
extern void SysEnqIntRP(s32 priority, void *patch);
extern void SysDeqIntRP(s32 priority, void *patch);
extern void remove_ChgclrPAD(void);
extern void patch_pad(void);
extern void send_pad(void);
extern void DisablePAD(void);
extern void StopPAD2(void);
extern s32 SetPatchPad(void);
extern s32 RemovePatchPad(void);
extern s32 Pad1(void);
extern s32 IsVSync(void);

void PadInit(s32 mode) {
    padMode = mode;
    padData = -1;
    ResetCallback();
    ((void (*)(s32, void *))PAD_init)(0x20000001, &padData);
    ChangeClearPAD(0);
}

extern void PAD_dr(void);
extern u32 PAD_DATA_WORD[] asm("D_800A85F8");

u32 PadRead(s32 pad) {
    PAD_dr();
    return ~PAD_DATA_WORD[0];
}

extern void StopPAD(void);

void PadStop(void) {
    StopPAD();
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", PAD_dr);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", ChangeClearPAD);

extern s32 PAD_INIT_FLAG[] asm("D_8009E33C");

void SetInitPadFlag(s32 flag) {
    PAD_INIT_FLAG[0] = flag;
}

s32 ReadInitPadFlag(void) {
    return PAD_INIT_FLAG[0];
}

void PAD_init(s32 pad1, void *data1, s32 pad2, void *data2) {
    remove_ChgclrPAD();
    EnterCriticalSection();
    patch_pad();
    ExitCriticalSection();
    ChangeClearPAD(0);
    SetPatchPad();
    PAD_init2(pad1, data1, pad2, data2);
    send_pad();
    padStarted = 1;
}

void InitPAD(void *data1, s32 size1, void *data2, s32 size2) {
    remove_ChgclrPAD();
    EnterCriticalSection();
    patch_pad();
    ExitCriticalSection();
    ChangeClearPAD(0);
    SetPatchPad();
    InitPAD2(data1, size1, data2, size2);
    send_pad();
    padStarted = 1;
}

extern void StartPAD2(void);
extern void ChangeClearPAD(s32 mode);
extern void EnablePAD(void);

void StartPAD(void) {
    StartPAD2();
    ChangeClearPAD(0);
    EnablePAD();
}

void StopPAD(void) {
    DisablePAD();
    StopPAD2();
    RemovePatchPad();
    padStarted = 0;
}

extern void *padPatchNext asm("D_800A8600");     /* padPatch[0] */
s32 SetPatchPad(void) {
    EnterCriticalSection();
    padPatch[1] = Pad1;
    padPatch[2] = IsVSync;
    padPatchNext = 0;
    padPatch[3] = 0;
    SysDeqIntRP(1, padPatch);
    SysEnqIntRP(1, padPatch);
    ExitCriticalSection();
    return 1;
}

s32 RemovePatchPad(void) {
    EnterCriticalSection();
    SysDeqIntRP(1, padPatch);
    ExitCriticalSection();
    return 1;
}

s32 Pad1(void) {
    volatile s32 left;
    s32 unused[2];

    padPort[5] = 0;
    left = 10;
    while (--left != -1);
    return 0;
}

s32 IsVSync(void) {
    if (!(padIntr[1] & 1) || !(padIntr[0] & 1)) return 0;
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", InitPAD2);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", StartPAD2);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", StopPAD2);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", PAD_init2);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", SysEnqIntRP);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", SysDeqIntRP);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", EnablePAD);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", DisablePAD);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", patch_pad);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", FlushCache);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", SendPAD);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", send_pad);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", func_80087BA8);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", SENDPAD_OBJ_B4);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", remove_ChgclrPAD);

extern volatile u32 *GPU_stat asm("D_8009E350");
extern volatile u32 *HBlankCounter asm("D_8009E354");
extern u32 lastHBlank asm("D_8009E358");
extern s32 lastVBlank asm("D_8009E35C");
extern volatile s32 Vcount asm("D_8009F474");
extern char msgVSync[] asm("D_80012C34");
extern void v_wait(s32 until, s32 frames);
extern void ChangeClearPAD(s32 on);
extern void ChangeClearRCnt(s32 counter, s32 on);

s32 VSync(s32 mode) {
    u32 status = *GPU_stat;
    s32 lines = (*HBlankCounter - lastHBlank) & 0xFFFF;

    if (mode < 0) return Vcount;
    if (mode == 1) return lines;
    v_wait(mode > 0 ? lastVBlank + (mode - 1) : lastVBlank, mode > 0 ? mode - 1 : 0);
    status = *GPU_stat;
    v_wait(Vcount + 1, 1);
    if (status & 0x400000) {
        if ((s32)(status ^ *GPU_stat) >= 0) {
            do {
            } while (!((status ^ *GPU_stat) & 0x80000000));
        }
    }
    lastVBlank = Vcount;
    lastHBlank = *HBlankCounter;
    return lines;
}

void v_wait(s32 until, s32 frames) {
    volatile s32 tries = frames << 15;

    while (Vcount < until) {
        if (--tries == -1) {
            BIOS_puts(msgVSync);
            ChangeClearPAD(0);
            ChangeClearRCnt(3, 0);
            return;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", ChangeClearRCnt);

CallbackToken ResetCallback(void) {
    CallbackFunc *table = BIOS_CALLBACK_TABLES[0];
    return table[3]();
}

CallbackToken InterruptCallback(s32 irq, void (*func)(void)) {
    CallbackFunc *table = BIOS_CALLBACK_TABLES[0];
    return table[2](irq, func);
}

CallbackToken DMACallback(s32 dma, CallbackToken func) {
    CallbackFunc *table = BIOS_CALLBACK_TABLES[0];
    return table[1](dma, func);
}

CallbackToken VSyncCallback(CallbackToken func) {
    CallbackFunc *table = BIOS_CALLBACK_TABLES[0];
    return table[5](4, func);
}

CallbackToken VSyncCallbacks(void) {
    CallbackFunc *table = BIOS_CALLBACK_TABLES[0];
    return table[5]();
}

CallbackToken StopCallback(void) {
    CallbackFunc *table = BIOS_CALLBACK_TABLES[0];
    return table[4]();
}

CallbackToken RestartCallback(void) {
    CallbackFunc *table = BIOS_CALLBACK_TABLES[0];
    return table[6]();
}

extern u16 CALLBACK_PENDING_FLAG[] asm("D_8009E3BA");

u16 CheckCallback(void) {
    return CALLBACK_PENDING_FLAG[0];
}

/* The interrupt handlers (intr.c, version 1.76). */
extern volatile u16 *I_stat asm("D_8009F444");
extern volatile u16 *I_mask asm("D_8009F448");
extern volatile u32 *D_pcr asm("D_8009F44C");
extern s32 intrTimeout asm("D_8009F450");

extern struct {
    u16 started, inside;
    void (*handler[11])(void);
    u16 enabled, savedMask;
    u32 savedPcr;
    s32 context[12];
    s32 stack[1024];
} intrEnv asm("D_8009E3B8");

u16 GetIntrMask(void) {
    return *I_mask;
}

u16 SetIntrMask(u16 mask) {
    u16 old = *I_mask;
    *I_mask = mask;
    return old;
}

extern s32 setjmp(s32 *context);
extern void HookEntryInt(s32 *context);
extern void ResetEntryInt(void);
extern void BIOS_96_remove(void);
extern void ExitCriticalSection(void);
extern void EnterCriticalSection(void);
extern void ReturnFromException(void);
extern void trapIntr(void);
extern CallbackFunc startIntrVSync(void);
extern CallbackFunc startIntrDMA(void);
extern void memclr_1(s32 *to, s32 words);
extern CallbackFunc *callbackTable asm("D_8009F440");
extern char msgUnexpected[] asm("D_80012C78");
extern char msgIntrTimeout[] asm("D_80012C94");

void *startIntr(void) {
    if (intrEnv.started) return 0;
    *I_stat = *I_mask = 0;
    *D_pcr = 0x33333333;
    memclr_1((s32 *)&intrEnv, sizeof(intrEnv) / 4);
    if (setjmp(intrEnv.context)) trapIntr();
    intrEnv.context[1] = (s32)&intrEnv.stack[1004];
    HookEntryInt(intrEnv.context);
    intrEnv.started = 1;
    callbackTable[5] = startIntrVSync();
    callbackTable[1] = startIntrDMA();
    /* It takes no argument, but the table is left in $a0 as if it did. */
    ((void (*)(CallbackFunc *))BIOS_96_remove)(callbackTable);
    ExitCriticalSection();
    return &intrEnv;
}

void trapIntr(void) {
    u16 waiting;
    s32 i;

    if (!intrEnv.started) {
        printf(msgUnexpected, *I_stat);
        ReturnFromException();
    }
    intrEnv.inside = 1;
    while ((waiting = intrEnv.enabled & *I_stat & *I_mask) != 0) {
        for (i = 0; waiting && i < 11; i++, waiting >>= 1) {
            if (waiting & 1) {
                *I_stat = ~(1 << i);
                if (intrEnv.handler[i]) intrEnv.handler[i]();
            }
        }
    }
    if (*I_stat & *I_mask) {
        if (intrTimeout++ > 2048) {
            printf(msgIntrTimeout, *I_stat, *I_mask);
            intrTimeout = 0;
            *I_stat = 0;
        }
    } else {
        intrTimeout = 0;
    }
    intrEnv.inside = 0;
    ReturnFromException();
}

void *setIntr(s32 i, void (*func)(void)) {
    void (*old)(void) = intrEnv.handler[i];
    s32 mask;

    if (func != old && intrEnv.started) {
        mask = *I_mask;
        *I_mask = 0;
        if (func) {
            intrEnv.handler[i] = func;
            mask |= 1 << i;
            intrEnv.enabled |= 1 << i;
        } else {
            intrEnv.handler[i] = 0;
            mask &= ~(1 << i);
            intrEnv.enabled &= ~(1 << i);
        }
        if (i == 0) {
            ChangeClearPAD(func == 0);
            ChangeClearRCnt(3, func == 0);
        }
        if (i == 4) ChangeClearRCnt(0, func == 0);
        if (i == 5) ChangeClearRCnt(1, func == 0);
        if (i == 6) ChangeClearRCnt(2, func == 0);
        *I_mask = mask;
    }
    return old;
}

void *stopIntr(void) {
    if (!intrEnv.started) return 0;
    EnterCriticalSection();
    intrEnv.savedMask = *I_mask;
    intrEnv.savedPcr = *D_pcr;
    *I_stat = *I_mask = 0;
    *D_pcr &= 0x77777777;
    ResetEntryInt();
    intrEnv.started = 0;
    return &intrEnv;
}

void *restartIntr(void) {
    if (intrEnv.started) return 0;
    HookEntryInt(intrEnv.context);
    intrEnv.started = 1;
    *I_mask = intrEnv.savedMask;
    *D_pcr = intrEnv.savedPcr;
    ExitCriticalSection();
    return &intrEnv;
}

void memclr_1(s32 *to, s32 words) {
    s32 i;

    for (i = words - 1; i != -1; i--) *to++ = 0;
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", setjmp);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", func_80088538);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", BIOS_96_remove);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", ReturnFromException);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", ResetEntryInt);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", HookEntryInt);

extern void (*vsyncCallback[8])(void) asm("D_8009F454");
extern volatile u32 *HBlankMode asm("D_8009F478");
extern void trapIntrVSync(void);
extern void setIntrVSync(s32 i, void (*func)(void));
extern void memclr_2(s32 *to, s32 words);

CallbackFunc startIntrVSync(void) {
    *HBlankMode = 0x107;
    Vcount = 0;
    memclr_2((s32 *)vsyncCallback, 8);
    InterruptCallback(0, trapIntrVSync);
    return (CallbackFunc)setIntrVSync;
}

void trapIntrVSync(void) {
    s32 i;

    Vcount++;
    for (i = 0; i < 8; i++) {
        if (vsyncCallback[i]) vsyncCallback[i]();
    }
}

void setIntrVSync(s32 i, void (*func)(void)) {
    if (func != vsyncCallback[i]) vsyncCallback[i] = func;
}

void memclr_2(s32 *to, s32 words) {
    s32 i;

    for (i = words - 1; i != -1; i--) *to++ = 0;
}

extern volatile u32 *D_icr asm("D_8009F47C");
extern void (*dmaCallback[8])(void) asm("D_8009F480");
extern volatile u32 *D_madr asm("D_8009F4A0");
extern char msgDmaError[] asm("D_80012CB0");
extern char msgDmaAddress[] asm("D_80012CCC");
extern void trapIntrDMA(void);
extern void *setIntrDMA(s32 i, void (*func)(void));
extern void memclr_3(s32 *to, s32 words);

CallbackFunc startIntrDMA(void) {
    memclr_3((s32 *)dmaCallback, 8);
    *D_icr = 0;
    InterruptCallback(3, trapIntrDMA);
    return (CallbackFunc)setIntrDMA;
}

void trapIntrDMA(void) {
    u32 waiting;
    s32 i;

    while ((waiting = (*D_icr >> 24) & 127) != 0) {
        for (i = 0; waiting && i < 7; i++, waiting >>= 1) {
            if (waiting & 1) {
                *D_icr &= (1 << (i + 24)) | 0xFFFFFF;
                if (dmaCallback[i]) dmaCallback[i]();
            }
        }
    }
    if ((*D_icr & 0xFF000000) == 0x80000000 || (*D_icr & 0x8000)) {
        printf(msgDmaError, *D_icr);
        for (i = 0; i < 7; i++) printf(msgDmaAddress, i, D_madr[i * 4]);
    }
}

void *setIntrDMA(s32 i, void (*func)(void)) {
    void (*old)(void) = dmaCallback[i];

    if (func != old) {
        if (func) {
            dmaCallback[i] = func;
            *D_icr = (*D_icr & 0xFFFFFF) | 0x800000 | (1 << (i + 16));
        } else {
            dmaCallback[i] = 0;
            *D_icr = ((*D_icr & 0xFFFFFF) | 0x800000) & ~(1 << (i + 16));
        }
    }
    return old;
}

void memclr_3(s32 *to, s32 words) {
    s32 i;

    for (i = words - 1; i != -1; i--) *to++ = 0;
}

extern s32 videoMode asm("D_8009F4A4");

s32 SetVideoMode(s32 mode) {
    s32 old = videoMode;
    videoMode = mode;
    return old;
}

extern s32 VIDEO_MODE_WORD[] asm("D_8009F4A4");

s32 GetVideoMode(void) {
    return VIDEO_MODE_WORD[0];
}

typedef struct { s16 x, y, w, h; } RECT;
extern s32 LoadImage(RECT *rect, void *pixels);
extern u16 GetTPage(s32 mode, s32 blend, s32 x, s32 y);
extern u16 GetClut(s32 x, s32 y);

u16 LoadTPage(void *pixels, s32 mode, s32 blend, s32 x, s32 y, s32 w, s32 h) {
    RECT rect;

    rect.x = x;
    rect.y = y;
    rect.h = h;
    switch (mode) {
    case 0: rect.w = w / 4; break;
    case 1: rect.w = w / 2; break;
    case 2: rect.w = w; break;
    }
    LoadImage(&rect, pixels);
    return GetTPage(mode, blend, x, y);
}

u16 LoadClut(void *colors, s32 x, s32 y) {
    RECT rect;

    rect.x = x;
    rect.y = y;
    rect.w = 256;
    rect.h = 1;
    LoadImage(&rect, colors);
    return GetClut(x, y);
}

u16 LoadClut2(void *colors, s32 x, s32 y) {
    RECT rect;

    rect.x = x;
    rect.y = y;
    rect.w = 16;
    rect.h = 1;
    LoadImage(&rect, colors);
    return GetClut(x, y);
}

typedef struct {
    RECT clip;
    s16 ofs[2];
    RECT tw;
    u16 tpage;
    u8 dtd, dfe, isbg, r0, g0, b0;
    u32 packet[16];
} DRAWENV;
typedef struct {
    RECT disp, screen;
    u8 isinter, isrgb24, pad0, pad1;
} DISPENV;

extern s32 GetVideoMode(void);

DRAWENV *SetDefDrawEnv(DRAWENV *env, s32 x, s32 y, s32 w, s32 h) {
    s32 pal = GetVideoMode();

    env->clip.x = x;
    env->clip.y = y;
    env->clip.w = w;
    env->tw.x = 0;
    env->tw.y = 0;
    env->tw.w = 0;
    env->tw.h = 0;
    env->r0 = 0;
    env->g0 = 0;
    env->b0 = 0;
    env->dtd = 1;
    env->clip.h = h;
    env->dfe = pal ? h <= 288 : h <= 256;
    env->ofs[0] = x;
    env->ofs[1] = y;
    env->tpage = 10;
    env->isbg = 0;
    return env;
}

DISPENV *SetDefDispEnv(DISPENV *env, s32 x, s32 y, s32 w, s32 h) {
    env->disp.x = x;
    env->disp.y = y;
    env->disp.w = w;
    env->disp.h = h;
    env->screen.x = 0;
    env->screen.y = 0;
    env->screen.w = 0;
    env->screen.h = 0;
    env->isinter = env->isrgb24 = 0;
    env->pad0 = env->pad1 = 0;
    return env;
}

/* The debug font: up to eight text windows. */
typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0, w, h; } TILE;
typedef struct { u32 tag; u32 code[2]; } DR_MODE;
typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut; } SPRT_8;
typedef struct {
    TILE tile;
    DR_MODE mode;
    s32 max;
    SPRT_8 *sprites;
    char *text;
    s32 length;
    s32 fits;                /* the background follows the text */
} FntStream;

extern FntStream fntStream[8] asm("D_8009F4A8");
extern s32 fntCount asm("D_8009F628");
extern s32 fntDump asm("D_8009F62C");
extern u32 fntPixels[] asm("D_8009F630");
extern s32 fntUsed asm("D_800A0030");
extern void *GPU_printf asm("D_800A0084");
extern u16 fntTPage asm("D_800ACA10");
extern u16 fntClut asm("D_800ACA14");
extern char fntText[1024] asm("D_800A8610");
extern SPRT_8 fntSprites[1024] asm("D_800A8A10");
extern s32 FntPrint();
extern void memset_1(void *to, s32 value, s32 size);
extern void SetDrawMode(DR_MODE *mode, s32 dfe, s32 dtd, s32 tpage, RECT *tw);
extern void SetTile(void *prim);
extern void SetSprt8(void *prim);
extern void SetSemiTrans(void *prim, s32 on);
extern void TermPrim(void *prim);
extern void AddPrim(void *ot, void *prim);
extern void DrawOTag(void *ot);

void SetDumpFnt(s32 id) {
    if (id >= 0 && fntCount >= id) {
        fntDump = id;
        GPU_printf = FntPrint;
    }
}

void FntLoad(s32 x, s32 y) {
    fntClut = LoadClut2(fntPixels, x, y + 128);
    fntTPage = LoadTPage(fntPixels + 128, 0, 0, x, y, 128, 32);
    fntCount = 0;
    memset_1(fntStream, 0, sizeof(fntStream));
}

s32 FntOpen(s32 x, s32 y, s32 w, s32 h, s32 background, s32 max) {
    RECT tw;
    SPRT_8 *sprite;
    s32 i;

    if (fntCount >= 8) return -1;
    if (fntCount == 0) fntUsed = 0;
    fntStream[fntCount].fits = w == 0;
    if (fntUsed + max > 1024) max = 1024 - fntUsed;
    tw.x = 0;
    tw.y = 0;
    tw.w = 256;
    tw.h = 256;
    SetDrawMode(&fntStream[fntCount].mode, 0, 0, fntTPage, &tw);
    if (background) {
        SetTile(&fntStream[fntCount].tile);
        ((TILE *)&fntStream[fntCount])->r0 = 0;
        ((TILE *)&fntStream[fntCount])->g0 = 0;
        ((TILE *)&fntStream[fntCount])->b0 = 0;
        SetSemiTrans(&fntStream[fntCount].tile, background == 2);
    }
    ((TILE *)&fntStream[fntCount])->x0 = x;
    ((TILE *)&fntStream[fntCount])->y0 = y;
    ((TILE *)&fntStream[fntCount])->w = w;
    ((TILE *)&fntStream[fntCount])->h = h;
    fntStream[fntCount].max = max;
    fntStream[fntCount].length = 0;
    fntStream[fntCount].text = &fntText[fntUsed];
    fntStream[fntCount].sprites = &fntSprites[fntUsed];
    fntStream[fntCount].text[0] = 0;
    sprite = fntStream[fntCount].sprites;
    for (i = 0; i < max; i++, sprite++) {
        SetSprt8(sprite);
        sprite->clut = fntClut;
    }
    fntUsed += max;
    return fntCount++;
}

void *FntFlush(s32 id) {
    DR_MODE *ot;
    s32 widest = 0;
    s32 x, y, right, bottom, left, fits, newLine, c;
    s32 r = 128, g = 128, b = 128;
    FntStream *s;
    SPRT_8 *sprite;
    char *p;

    if (id < 0 || id >= fntCount) {
        id = fntDump;
        if (fntStream[id].text == 0) return 0;
    }
    s = &fntStream[id];
    ot = &s->mode;
    p = s->text;
    left = s->max;
    x = s->tile.x0;
    y = s->tile.y0;
    right = x + s->tile.w;
    bottom = y + s->tile.h;
    sprite = s->sprites;
    fits = s->fits;
    TermPrim(ot);
    while (*p && left) {
        newLine = 0;
        switch (*p) {
        case '~':
            p++;
            if (*p == 'c') {
                r = (*++p - '0') * 16;
                g = (*++p - '0') * 16;
                b = (*++p - '0') * 16;
            }
            break;
        case '\t':
            x += 32;
            if (x >= right && !fits) newLine = 1;
            break;
        case '\n':
            newLine = 1;
            break;
        default:
            c = *p >= 'a' && *p <= 'z' ? *p - 64 : *p - 32;
            {
                u8 u = c % 16 * 8, v = c / 16 * 8;

                sprite->u0 = u;
                sprite->v0 = v;
            }
            sprite->x0 = x;
            sprite->y0 = y;
            sprite->r0 = r;
            sprite->g0 = g;
            sprite->b0 = b;
            AddPrim(ot, sprite++);
            x += 8;
            if (x >= right && !fits) newLine = 1;
            break;
        case ' ':
            x += 8;
            if (x >= right && !fits) newLine = 1;
            break;
        }
        if (newLine) {
            if (widest < x) widest = x;
            y += 8;
            x = s->tile.x0;
            if (y >= bottom) break;
        }
        p++;
        left--;
    }
    if (s->tile.code) {
        AddPrim(ot, s);
        if (fits) {
            s->tile.w = widest - s->tile.x0;
            s->tile.h = y - (s16)(s->tile.y0 - 8);
        }
    }
    DrawOTag(ot);
    s->length = 0;
    s->text[0] = 0;
    return ot;
}

/* .data island 0x8009E1C4 (28B, libcd) migrated from asm. */
/* CD test-parameter scratch: 7 s32 slots, index 0 is the parameter count
 * (see CD_set_test_parmnum / CD_TEST_PARAM_COUNT above). */
s32 D_8009E1C4[7] asm("D_8009E1C4") = {
    0, 0, 0, 0, 0, 0, 0,
};
