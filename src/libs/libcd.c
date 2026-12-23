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

INCLUDE_ASM("asm/nonmatchings/libs/libcd", CD_newmedia);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", CD_searchdir);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", CD_cachefile);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", cd_read);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", strncmp);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", cb_read);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", cb_data);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", cd_read_retry);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", CdReadBreak);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", CdRead);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", CdReadSync);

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

INCLUDE_ASM("asm/nonmatchings/libs/libcd", CdRead2);

extern s32 StCdInterrupt(void);

s32 StCdInterrupt2(void) {
    return StCdInterrupt();
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", CdReadFile);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", CdReadExec);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", strcat);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", strcpy);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", StClearRing);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", StUnSetRing);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", EnterCriticalSection);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", ExitCriticalSection);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", data_ready_callback);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", StGetBackloc);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", StSetStream);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", StFreeRing);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", init_ring_status);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", StGetNext);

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

INCLUDE_ASM("asm/nonmatchings/libs/libcd", PadInit);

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

INCLUDE_ASM("asm/nonmatchings/libs/libcd", PAD_init);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", InitPAD);

extern void StartPAD2(void);
extern void ChangeClearPAD(s32 mode);
extern void EnablePAD(void);

void StartPAD(void) {
    StartPAD2();
    ChangeClearPAD(0);
    EnablePAD();
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", StopPAD);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", SetPatchPad);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", RemovePatchPad);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", Pad1);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", IsVSync);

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

INCLUDE_ASM("asm/nonmatchings/libs/libcd", VSync);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", v_wait);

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

INCLUDE_ASM("asm/nonmatchings/libs/libcd", GetIntrMask);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", SetIntrMask);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", startIntr);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", trapIntr);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", setIntr);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", stopIntr);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", restartIntr);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", memclr_1);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", setjmp);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", func_80088538);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", BIOS_96_remove);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", ReturnFromException);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", ResetEntryInt);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", HookEntryInt);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", startIntrVSync);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", trapIntrVSync);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", setIntrVSync);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", memclr_2);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", startIntrDMA);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", trapIntrDMA);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", setIntrDMA);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", memclr_3);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", SetVideoMode);

extern s32 VIDEO_MODE_WORD[] asm("D_8009F4A4");

s32 GetVideoMode(void) {
    return VIDEO_MODE_WORD[0];
}

INCLUDE_ASM("asm/nonmatchings/libs/libcd", LoadTPage);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", LoadClut);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", LoadClut2);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", SetDefDrawEnv);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", SetDefDispEnv);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", SetDumpFnt);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", FntLoad);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", FntOpen);

INCLUDE_ASM("asm/nonmatchings/libs/libcd", FntFlush);

/* .data island 0x8009E1C4 (28B, libcd) migrated from asm. */
/* CD test-parameter scratch: 7 s32 slots, index 0 is the parameter count
 * (see CD_set_test_parmnum / CD_TEST_PARAM_COUNT above). */
s32 D_8009E1C4[7] asm("D_8009E1C4") = {
    0, 0, 0, 0, 0, 0, 0,
};
