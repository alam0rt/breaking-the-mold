#include "common.h"
#include "bios.h"

/* Sony's drawing library: the shapes, the drawing chip and its queue. */

typedef struct { s16 x, y, w, h; } RECT;
typedef struct { u32 addr : 24, len : 8; u8 r0, g0, b0, code; } P_TAG;
typedef struct { u32 tag; u32 code[2]; } DR_MODE;
typedef struct { u32 tag; u32 code[15]; } DR_ENV;
typedef struct {
    RECT clip;
    s16 ofs[2];
    RECT tw;
    u16 tpage;
    u8 dtd, dfe, isbg, r0, g0, b0;
    DR_ENV dr_env;
} DRAWENV;
typedef struct { RECT disp, screen; u8 isinter, isrgb24, pad0, pad1; } DISPENV;

#define setaddr(p, a) (((P_TAG *)(p))->addr = (u32)(a))
#define getaddr(p) (((P_TAG *)(p))->addr)
#define setlen(p, n) (((P_TAG *)(p))->len = (n))
#define getlen(p) (((P_TAG *)(p))->len)
#define setcode(p, c) (((P_TAG *)(p))->code = (c))
#define getcode(p) (((P_TAG *)(p))->code)
#define CLAMP(v, low, high) ((v) < (low) ? (low) : ((v) > (high) ? (high) : (v)))

/* The debug font's text windows; the rest of the font is in libcd.c. */
typedef struct { u8 shapes[0x1C]; s32 max; void *sprites; char *text; s32 length; s32 fits; } FntStream;
extern FntStream fntStream[8] asm("D_8009F4A8");
extern s32 fntCount asm("D_8009F628");
extern s32 fntDump asm("D_8009F62C");
extern char *fntDigits asm("D_800A0034");

typedef s32 (*QueueFunc)();

/* The functions that talk to the chip. */
typedef struct {
    char *id;
    s32 (*addque)(QueueFunc func, void *data, u32 arg);
    s32 (*addque2)(QueueFunc func, void *data, s32 size, u32 arg);
    s32 (*clr)(RECT *rect, u32 colour);
    void (*ctl)(u32 command);
    s32 (*cwb)(u32 *data, s32 count);
    s32 (*cwc)(u32 *data);
    s32 (*drs)(RECT *rect, u32 *to);
    s32 (*dws)(RECT *rect, u32 *from);
    s32 (*exeque)(void);
    s32 (*getctl)(s32 command);
    s32 (*otc)(u32 *ot, s32 count);
    s32 (*param)(s32 which);
    s32 (*reset)(s32 mode);
    u32 (*status)(void);
    s32 (*sync)(s32 mode);
} GpuFuncs;

/* What the library knows about the chip, and what it last told it. */
typedef struct {
    u8 type, queue, debug, reverse;
    s16 w, h;
    volatile s32 drawing;
    void (*drawSync)(void);
    DRAWENV draw;
    volatile DISPENV disp;
} GpuState;

extern GpuFuncs gpuFuncs asm("D_800A0040");
extern GpuFuncs *GPU asm("D_800A0080");
extern s32 (*GPU_printf)(const char *format, ...) asm("D_800A0084");
extern GpuState gpu asm("D_800A0088");
extern s32 gpuWidth[] asm("D_800A0108");
extern s32 gpuHeight[] asm("D_800A011C");
extern u32 moveImage[5] asm("D_800A0130");
extern u32 endOfTable[] asm("D_800A0144");

extern volatile u32 *GP0 asm("D_800A0158");
extern volatile u32 *GP1 asm("D_800A015C");
extern volatile u32 *GPU_madr asm("D_800A0160");
extern volatile u32 *GPU_bcr asm("D_800A0164");
extern volatile u32 *GPU_chcr asm("D_800A0168");
extern volatile u32 *OTC_madr asm("D_800A016C");
extern volatile u32 *OTC_bcr asm("D_800A0170");
extern volatile u32 *OTC_chcr asm("D_800A0174");
extern volatile u32 *D_pcr asm("D_800A0178");

typedef struct { QueueFunc func; void *data; u32 arg; } QueueCall;
typedef struct { QueueFunc func; void *data; u32 arg; u32 copy[21]; } QueueItem;
extern volatile QueueCall lastCall asm("D_800A017C");
extern volatile s32 queueIn asm("D_800A018C");
extern volatile s32 queueOut asm("D_800A0190");
extern s32 addMask asm("D_800A0194");
extern s32 runMask asm("D_800A0198");
extern s32 resetMask asm("D_800A019C");
extern s32 alarmTime asm("D_800A01A0");
extern s32 alarmCount asm("D_800A01A4");
extern u32 clearImage[9] asm("D_800ACA18");
extern u32 restoreArea[4] asm("D_800ACA3C");
extern u8 lastControl[256] asm("D_800ACA5C");
extern volatile QueueItem queue[64] asm("D_800ACBB8");

extern s32 printf(const char *format, ...);
extern s32 SetIntrMask(s32 mask);
extern s32 VSync(s32 mode);
extern s32 GetVideoMode(void);
extern void *DMACallback(s32 channel, void *func);
extern s32 ResetCallback(void);
extern s32 GPU_cw(u32 command);
extern void *memcpy(void *to, const void *from, u32 size);
extern s32 strlen(const char *text);
extern void memset_2(void *to, s32 value, s32 size);
extern s32 get_mode(s32 dfe, s32 dtd, u16 tpage);
extern u32 get_cs(s16 x, s16 y);
extern u32 get_ce(s16 x, s16 y);
extern u32 get_ofs(s16 x, s16 y);
extern u32 get_tw(RECT *tw);
extern s32 get_dx(DISPENV *env);
extern s32 cwc(u32 *data);
extern s32 param(s32 which);
extern s32 addque2(QueueFunc func, void *data, s32 size, u32 arg);
extern s32 exeque(void);
extern s32 reset(s32 mode);
extern void set_alarm(void);
extern s32 get_alarm(void);
extern s32 version(s32 mode);
void SetDrawEnv2(void *to, DRAWENV *env);

typedef s32 *va_list[1];
#define va_start(ap, last) (*(ap) = &(last) + 1)
#define va_arg(ap, type) (*(type *)(*(ap))++)

/* Knows %d, %x, %c and %s, a width and leading zeros. */
s32 FntPrint(s32 id, ...) {
    char buffer[512];
    va_list args;
    FntStream *s;
    u8 *format;
    u8 *out;
    s32 c, width, count;
    u32 value;
    u8 zeros;

    va_start(args, id);
    if (id < 0 || id >= fntCount) {
        format = (u8 *)id;
        id = fntDump;
        if (fntStream[id].text == 0) return -1;
    } else {
        format = va_arg(args, u8 *);
    }
    s = &fntStream[id];
    if (s->length > s->max) return -1;
    while ((c = *format) != 0) {
        if (c == '%') {
            c = *++format;
            if (c != '%') goto directive;
        }
        s->text[s->length++] = c;
        if (s->length <= s->max) {
            format++;
            continue;
        }
        return -1;
        directive: {
            width = 0;
            zeros = c == '0';
            goto digit;
            do {
                width = width * 10 - ('0' - c);
                c = *++format;
            digit:;
            } while (c >= '0' && c <= '9');
            if (width <= 0) width = 1;
            out = (u8 *)&buffer[512];
            switch (c) {
            case 'd': {
                u8 sign = 0;

                value = va_arg(args, s32);
                if ((s32)value < 0) {
                    value = -value;
                    sign = '-';
                }
                count = 0;
                do {
                    *--out = value % 10 + '0';
                    value /= 10;
                    count++;
                } while (count == 0 || value);
                if (sign) {
                    *--out = sign;
                    count++;
                }
                break;
            }
            case 'x':
            case 'X':
                value = va_arg(args, u32);
                count = 0;
                do {
                    *--out = fntDigits[value & 15];
                    value >>= 4;
                    count++;
                } while (count == 0 || value);
                if (zeros) {
                    while (count < width) {
                        *--out = '0';
                        count++;
                    }
                }
                break;
            case 'c':
                *--out = va_arg(args, s32);
                count = 1;
                break;
            case 's':
                out = va_arg(args, u8 *);
                count = strlen((char *)out);
                break;
            }
            while (count < width) {
                s->text[s->length++] = ' ';
                if (s->length > s->max) return -1;
                width--;
            }
            while (--count != -1) {
                s->text[s->length++] = *out++;
                if (s->length > s->max) return -1;
            }
        }
        format++;
    }
    s->text[s->length] = 0;
    return s->length;
}

BIOS_CALL(strlen, 0xA0, 0x1B);

BIOS_CALL(memset_1, 0xA0, 0x2B);

u16 GetTPage(s32 mode, s32 blend, s32 x, s32 y) {
    return (mode & 3) << 7 | (blend & 3) << 5 | (y & 0x100) >> 4 | (x & 0x3FF) >> 6 | (y & 0x200) << 2;
}

u16 GetClut(s32 x, s32 y) {
    return y << 6 | ((x >> 4) & 0x3F);
}

static inline void PrintTPage(u16 tpage) {
    GPU_printf("tpage: (%d,%d,%d,%d)\n", (tpage >> 7) & 3, (tpage >> 5) & 3, (tpage << 6) & 0x7C0,
               ((tpage << 4) & 0x100) + ((tpage >> 2) & 0x200));
}

void DumpTPage(u16 tpage) {
    PrintTPage(tpage);
}

void DumpClut(u16 clut) {
    GPU_printf("clut: (%d,%d)\n", (clut & 0x3F) << 4, clut >> 6);
}

void *NextPrim(void *prim) {
    return (void *)(getaddr(prim) | 0x80000000);
}

s32 IsEndPrim(void *prim) {
    return getaddr(prim) == 0xFFFFFF;
}

void AddPrim(void *ot, void *prim) {
    setaddr(prim, getaddr(ot));
    setaddr(ot, prim);
}

void AddPrims(void *ot, void *first, void *last) {
    setaddr(last, getaddr(ot));
    setaddr(ot, first);
}

void CatPrim(void *prim, void *next) {
    setaddr(prim, next);
}

void TermPrim(void *prim) {
    setaddr(prim, 0xFFFFFF);
}

void SetSemiTrans(void *prim, s32 on) {
    if (on) {
        setcode(prim, getcode(prim) | 2);
    } else {
        setcode(prim, getcode(prim) & ~2);
    }
}

void SetShadeTex(void *prim, s32 on) {
    if (on) {
        setcode(prim, getcode(prim) | 1);
    } else {
        setcode(prim, getcode(prim) & ~1);
    }
}

void SetPolyF3(void *prim) {
    setlen(prim, 4);
    setcode(prim, 0x20);
}

void SetPolyFT3(void *prim) {
    setlen(prim, 7);
    setcode(prim, 0x24);
}

void SetPolyG3(void *prim) {
    setlen(prim, 6);
    setcode(prim, 0x30);
}

void SetPolyGT3(void *prim) {
    setlen(prim, 9);
    setcode(prim, 0x34);
}

void SetPolyF4(void *prim) {
    setlen(prim, 5);
    setcode(prim, 0x28);
}

void SetPolyFT4(void *prim) {
    setlen(prim, 9);
    setcode(prim, 0x2C);
}

void SetPolyG4(void *prim) {
    setlen(prim, 8);
    setcode(prim, 0x38);
}

void SetPolyGT4(void *prim) {
    setlen(prim, 12);
    setcode(prim, 0x3C);
}

void SetSprt8(void *prim) {
    setlen(prim, 3);
    setcode(prim, 0x74);
}

void SetSprt16(void *prim) {
    setlen(prim, 3);
    setcode(prim, 0x7C);
}

void SetSprt(void *prim) {
    setlen(prim, 4);
    setcode(prim, 0x64);
}

void SetTile1(void *prim) {
    setlen(prim, 2);
    setcode(prim, 0x68);
}

void SetTile8(void *prim) {
    setlen(prim, 2);
    setcode(prim, 0x70);
}

void SetTile16(void *prim) {
    setlen(prim, 2);
    setcode(prim, 0x78);
}

void SetTile(void *prim) {
    setlen(prim, 3);
    setcode(prim, 0x60);
}

void SetLineF2(void *prim) {
    setlen(prim, 3);
    setcode(prim, 0x40);
}

void SetLineG2(void *prim) {
    setlen(prim, 4);
    setcode(prim, 0x50);
}

void SetLineF3(void *prim) {
    setlen(prim, 5);
    setcode(prim, 0x48);
    ((u32 *)prim)[5] = 0x55555555;      /* ends the line */
}

void SetLineG3(void *prim) {
    setlen(prim, 7);
    setcode(prim, 0x58);
    ((u32 *)prim)[7] = 0x55555555;      /* ends the line */
}

void SetLineF4(void *prim) {
    setlen(prim, 6);
    setcode(prim, 0x4C);
    ((u32 *)prim)[6] = 0x55555555;      /* ends the line */
}

void SetLineG4(void *prim) {
    setlen(prim, 9);
    setcode(prim, 0x5C);
    ((u32 *)prim)[9] = 0x55555555;      /* ends the line */
}

void SetDrawTPage(DR_MODE *prim, s32 dfe, s32 dtd, s32 tpage) {
    setlen(prim, 1);
    prim->code[0] = 0xE1000000 | (dtd ? 0x200 : 0) | (dfe ? 0x400 : 0) | (tpage & 0x9FF);
}

void SetDrawMove(u32 *prim, RECT *rect, s32 x, s32 y) {
    s32 len = 5;

    if (rect->w == 0 || rect->h == 0) len = 0;
    prim[1] = 0x01000000;
    prim[2] = 0x80000000;
    setlen(prim, len);
    prim[3] = *(u32 *)&rect->x;
    prim[4] = y << 16 | (x & 0xFFFF);
    prim[5] = *(u32 *)&rect->w;
}

void SetDrawLoad(DR_ENV *prim, RECT *rect) {
    s32 size = (rect->w * rect->h + 1) / 2;
    s32 len = size + 4;

    if (size > sizeof(u32[12]) / 4) len = 0;
    setlen(prim, len);
    prim->code[0] = 0xA0000000;
    prim->code[1] = *(u32 *)&rect->x;
    prim->code[2] = *(u32 *)&rect->w;
    prim->code[len - 1] = 0x01000000;
}

s32 MargePrim(void *prim, void *next) {
    s32 len = getlen(prim) + getlen(next) + 1;

    if (len > 16) return -1;
    setlen(prim, len);
    *(u32 *)next = 0;
    return 0;
}

void DumpDrawEnv(DRAWENV *env) {
    GPU_printf("clip (%3d,%3d)-(%d,%d)\n", env->clip.x, env->clip.y, env->clip.w, env->clip.h);
    GPU_printf("ofs  (%3d,%3d)\n", env->ofs[0], env->ofs[1]);
    GPU_printf("tw   (%d,%d)-(%d,%d)\n", env->tw.x, env->tw.y, env->tw.w, env->tw.h);
    GPU_printf("dtd   %d\n", env->dtd);
    GPU_printf("dfe   %d\n", env->dfe);
    PrintTPage(env->tpage);
}

void DumpDispEnv(DISPENV *env) {
    GPU_printf("disp   (%3d,%3d)-(%d,%d)\n", env->disp.x, env->disp.y, env->disp.w, env->disp.h);
    GPU_printf("screen (%3d,%3d)-(%d,%d)\n", env->screen.x, env->screen.y, env->screen.w, env->screen.h);
    GPU_printf("isinter %d\n", env->isinter);
    GPU_printf("isrgb24 %d\n", env->isrgb24);
}

static const char sysId[] = "$Id: sys.c,v 1.129 1996/12/25 03:36:20 noda Exp $";

s32 ResetGraph(s32 mode) {
    switch (mode & 7) {
    case 0:
    case 3:
        printf("ResetGraph:jtb=%08x,env=%08x\n", &gpuFuncs, &gpu);
    case 5:
        memset_2(&gpu, 0, sizeof(gpu));
        ResetCallback();
        GPU_cw((u32)GPU & 0xFFFFFF);
        gpu.type = reset(mode);
        gpu.queue = 1;
        gpu.w = gpuWidth[gpu.type];
        gpu.h = gpuHeight[gpu.type];
        memset_2(&gpu.draw, -1, sizeof(gpu.draw));
        memset_2(&gpu.disp, -1, sizeof(gpu.disp));
        return gpu.type;
    default:
        if (gpu.debug >= 2) GPU_printf("ResetGraph(%d)...\n", mode);
        return GPU->reset(1);
    }
}

s32 SetGraphReverse(s32 on) {
    u8 was = gpu.reverse;

    if (gpu.debug >= 2) GPU_printf("SetGraphReverse(%d)...\n", on);
    gpu.reverse = on;
    GPU->ctl(GPU->getctl(8) | (gpu.reverse ? 0x08000080 : 0x08000000));
    if (gpu.type == 2) GPU->ctl(gpu.reverse ? 0x20000501 : 0x20000504);
    return was;
}

s32 SetGraphDebug(s32 level) {
    u8 was = gpu.debug;

    gpu.debug = level;
    if (gpu.debug) {
        GPU_printf("SetGraphDebug:level:%d,type:%d reverse:%d\n", gpu.debug, gpu.type, gpu.reverse);
    }
    return was;
}

s32 SetGraphQueue(s32 on) {
    u8 was = gpu.queue;

    if (gpu.debug >= 2) GPU_printf("SetGrapQue(%d)...\n", on);
    if (on != gpu.queue) {
        GPU->reset(1);
        gpu.queue = on;
        DMACallback(2, 0);
    }
    return was;
}

s32 GetGraphType(void) {
    return gpu.type;
}

s32 GetGraphDebug(void) {
    return gpu.debug;
}

void *DrawSyncCallback(void (*func)(void)) {
    void (*was)(void);

    if (gpu.debug >= 2) GPU_printf("DrawSyncCallback(%08x)...\n", func);
    was = gpu.drawSync;
    gpu.drawSync = func;
    return was;
}

void SetDispMask(s32 on) {
    if (gpu.debug >= 2) GPU_printf("SetDispMask(%d)...\n", on);
    if (on == 0) memset_2(&gpu.disp, -1, sizeof(gpu.disp));
    GPU->ctl(on ? 0x03000000 : 0x03000001);
}

s32 DrawSync(s32 mode) {
    if (gpu.debug >= 2) GPU_printf("DrawSync(%d)...\n", mode);
    return GPU->sync(mode);
}

void checkRECT(char *name, RECT *rect) {
    switch (gpu.debug) {
    case 1:
        if (rect->w > gpu.w || rect->w + rect->x > gpu.w || rect->y > gpu.h || rect->y + rect->h > gpu.h ||
            rect->w <= 0 || rect->x < 0 || rect->y < 0 || rect->h <= 0) {
            GPU_printf("%s:bad RECT", name);
            GPU_printf("(%d,%d)-(%d,%d)\n", rect->x, rect->y, rect->w, rect->h);
        }
        break;
    case 2:
        GPU_printf("%s:", name);
        GPU_printf("(%d,%d)-(%d,%d)\n", rect->x, rect->y, rect->w, rect->h);
        break;
    }
}

s32 ClearImage(RECT *rect, u8 r, u8 g, u8 b) {
    checkRECT("ClearImage", rect);
    return GPU->addque2(GPU->clr, rect, sizeof(RECT), b << 16 | g << 8 | r);
}

s32 ClearImage2(RECT *rect, u8 r, u8 g, u8 b) {
    checkRECT("ClearImage", rect);
    return GPU->addque2(GPU->clr, rect, sizeof(RECT), 0x80000000 | b << 16 | g << 8 | r);
}

s32 LoadImage(RECT *rect, u32 *pixels) {
    checkRECT("LoadImage", rect);
    return GPU->addque2(GPU->dws, rect, sizeof(RECT), (u32)pixels);
}

s32 StoreImage(RECT *rect, u32 *pixels) {
    checkRECT("StoreImage", rect);
    return GPU->addque2(GPU->drs, rect, sizeof(RECT), (u32)pixels);
}

s32 MoveImage(RECT *rect, s32 x, s32 y) {
    checkRECT("MoveImage", rect);
    if (rect->w == 0 || rect->h == 0) return -1;
    moveImage[2] = *(u32 *)&rect->x;
    moveImage[3] = y << 16 | (x & 0xFFFF);
    moveImage[4] = *(u32 *)&rect->w;
    return GPU->addque2(GPU->cwc, moveImage, sizeof(moveImage), 0);
}

u32 *ClearOTag(u32 *ot, s32 count) {
    if (gpu.debug >= 2) GPU_printf("ClearOTag(%08x,%d)...\n", ot, count);
    while (--count) {
        setlen(ot, 0);
        setaddr(ot, ot + 1);
        ot++;
    }
    *ot = (u32)endOfTable & 0xFFFFFF;
    return ot;
}

u32 *ClearOTagR(u32 *ot, s32 count) {
    if (gpu.debug >= 2) GPU_printf("ClearOTagR(%08x,%d)...\n", ot, count);
    GPU->otc(ot, count);
    *ot = (u32)endOfTable & 0xFFFFFF;
    return ot;
}

void DrawPrim(u32 *prim) {
    s32 len = getlen(prim);

    GPU->sync(0);
    GPU->cwb(prim + 1, len);
}

void DrawOTag(u32 *ot) {
    if (gpu.debug >= 2) GPU_printf("DrawOTag(%08x)...\n", ot);
    GPU->addque2(GPU->cwc, ot, 0, 0);
}

DRAWENV *PutDrawEnv(DRAWENV *env) {
    if (gpu.debug >= 2) GPU_printf("PutDrawEnv(%08x)...\n", env);
    SetDrawEnv2(&env->dr_env, env);
    setaddr(&env->dr_env, 0xFFFFFF);
    GPU->addque2(GPU->cwc, &env->dr_env, sizeof(DR_ENV), 0);
    gpu.draw = *env;
    return env;
}

void DrawOTagEnv(u32 *ot, DRAWENV *env) {
    if (gpu.debug >= 2) GPU_printf("DrawOTagEnv(%08x,&08x)...\n", ot, env);
    SetDrawEnv2(&env->dr_env, env);
    setaddr(&env->dr_env, ot);
    GPU->addque2(GPU->cwc, &env->dr_env, sizeof(DR_ENV), 0);
    gpu.draw = *env;
}

DRAWENV *GetDrawEnv(DRAWENV *env) {
    memcpy(env, &gpu.draw, sizeof(DRAWENV));
    return env;
}

DISPENV *PutDispEnv(DISPENV *env) {
    s32 left, right, top, bottom, height, fits;
    u32 mode = 0x08000000;

    if (gpu.debug >= 2) GPU_printf("PutDispEnv(%08x)...\n", env);
    GPU->ctl(gpu.type == 1 || gpu.type == 2
                 ? (env->disp.y & 0xFFF) << 12 | (get_dx(env) & 0xFFF) | 0x05000000
                 : (env->disp.y & 0x3FF) << 10 | (env->disp.x & 0x3FF) | 0x05000000);
    if (gpu.disp.screen.x != env->screen.x || gpu.disp.screen.y != env->screen.y ||
        gpu.disp.screen.w != env->screen.w || gpu.disp.screen.h != env->screen.h) {
        env->pad0 = GetVideoMode();
        left = env->screen.x * 10 + 0x260;
        top = env->screen.y + (env->pad0 ? 0x13 : 0x10);
        right = left + (env->screen.w ? env->screen.w * 10 : 2560);
        bottom = top + (env->screen.h ? env->screen.h : 240);
        left = CLAMP(left, 500, 3290);
        right = CLAMP(right, left + 0x50, 3290);
        top = CLAMP(top, 0x10, env->pad0 ? 310 : 256);
        bottom = CLAMP(bottom, top + 2, env->pad0 ? 312 : 258);
        GPU->ctl(0x06000000 | (right & 0xFFF) << 12 | (left & 0xFFF));
        GPU->ctl(0x07000000 | (bottom & 0x3FF) << 10 | (top & 0x3FF));
    }
    if (*(s32 *)&gpu.disp.isinter != *(s32 *)&env->isinter || gpu.disp.disp.x != env->disp.x ||
        gpu.disp.disp.y != env->disp.y || gpu.disp.disp.w != env->disp.w || gpu.disp.disp.h != env->disp.h) {
        env->pad0 = GetVideoMode();
        if (env->pad0 == 1) mode |= 8;
        if (env->isrgb24) mode |= 0x10;
        if (env->isinter) mode |= 0x20;
        if (gpu.reverse) mode |= 0x80;
        if (env->disp.w <= 280) {
        } else if (env->disp.w <= 352) {
            mode |= 1;
        } else if (env->disp.w <= 400) {
            mode |= 0x40;
        } else if (env->disp.w <= 560) {
            mode |= 2;
        } else {
            mode |= 3;
        }
        height = env->disp.h;
        fits = env->pad0 ? height <= 288 : height <= 256;
        if (!fits) mode |= 0x24;
        GPU->ctl(mode);
    }
    memcpy(&gpu.disp, env, sizeof(DISPENV));
    return env;
}

DISPENV *GetDispEnv(DISPENV *env) {
    memcpy(env, &gpu.disp, sizeof(DISPENV));
    return env;
}

s32 GetODE(void) {
    return GPU->status() >> 31;
}

void SetTexWindow(DR_MODE *prim, RECT *tw) {
    setlen(prim, 2);
    prim->code[0] = get_tw(tw);
    prim->code[1] = 0;
}

void SetDrawArea(DR_MODE *prim, RECT *area) {
    setlen(prim, 2);
    prim->code[0] = get_cs(area->x, area->y);
    prim->code[1] = get_ce(area->x + area->w - 1, area->y + area->h - 1);
}

void SetDrawOffset(DR_MODE *prim, u16 *offset) {
    setlen(prim, 2);
    prim->code[0] = get_ofs(offset[0], offset[1]);
    prim->code[1] = 0;
}

void SetPriority(DR_MODE *prim, s32 check, s32 set) {
    u32 code;

    setlen(prim, 2);
    code = 0xE6000000;
    if (check) code |= 2;
    if (set) code |= 1;
    prim->code[0] = code;
    prim->code[1] = 0;
}

void SetDrawMode(DR_MODE *prim, s32 dfe, s32 dtd, s32 tpage, RECT *tw) {
    setlen(prim, 2);
    prim->code[0] = get_mode(dfe, dtd, tpage);
    prim->code[1] = get_tw(tw);
}

void SetDrawEnv(void *to, DRAWENV *env) {
    DR_ENV *prim = to;
    RECT rect;
    s32 i;

    prim->code[0] = get_cs(env->clip.x, env->clip.y);
    prim->code[1] = get_ce(env->clip.w + env->clip.x - 1, env->clip.y + env->clip.h - 1);
    prim->code[2] = get_ofs(env->ofs[0], env->ofs[1]);
    prim->code[3] = get_mode(env->dfe, env->dtd, env->tpage);
    prim->code[4] = get_tw(&env->tw);
    prim->code[5] = 0xE6000000;
    i = 7;
    if (env->isbg) {
        rect.x = env->clip.x;
        rect.y = env->clip.y;
        rect.w = env->clip.w;
        rect.h = env->clip.h;
        rect.w = CLAMP(rect.w, 0, gpu.w - 1);
        rect.h = CLAMP(rect.h, 0, gpu.h - 1);
        rect.x -= env->ofs[0];
        rect.y -= env->ofs[1];
        ((u32 *)prim)[i++] = 0x60000000 | env->b0 << 16 | env->g0 << 8 | env->r0;
        ((u32 *)prim)[i++] = *(u32 *)&rect.x;
        ((u32 *)prim)[i++] = *(u32 *)&rect.w;
        rect.x += env->ofs[0];
        rect.y += env->ofs[1];
    }
    setlen(prim, i - 1);
}

void SetDrawEnv2(void *to, DRAWENV *env) {
    DR_ENV *prim = to;
    RECT rect;
    s32 i;

    prim->code[0] = get_cs(env->clip.x, env->clip.y);
    prim->code[1] = get_ce(env->clip.w + env->clip.x - 1, env->clip.y + env->clip.h - 1);
    prim->code[2] = get_ofs(env->ofs[0], env->ofs[1]);
    prim->code[3] = get_mode(env->dfe, env->dtd, env->tpage);
    prim->code[4] = get_tw(&env->tw);
    prim->code[5] = 0xE6000000;
    i = 7;
    if (env->isbg) {
        rect.x = env->clip.x;
        rect.y = env->clip.y;
        rect.w = env->clip.w;
        rect.h = env->clip.h;
        rect.w = CLAMP(rect.w, 0, gpu.w - 1);
        rect.h = CLAMP(rect.h, 0, gpu.h - 1);
        if ((rect.x & 0x3F) || (rect.w & 0x3F)) {
            rect.x -= env->ofs[0];
            rect.y -= env->ofs[1];
            ((u32 *)prim)[i++] = 0x60000000 | env->b0 << 16 | env->g0 << 8 | env->r0;
            ((u32 *)prim)[i++] = *(u32 *)&rect.x;
            ((u32 *)prim)[i++] = *(u32 *)&rect.w;
            rect.x += env->ofs[0];
            rect.y += env->ofs[1];
        } else {
            ((u32 *)prim)[i++] = 0x02000000 | env->b0 << 16 | env->g0 << 8 | env->r0;
            ((u32 *)prim)[i++] = *(u32 *)&rect.x;
            ((u32 *)prim)[i++] = *(u32 *)&rect.w;
        }
    }
    setlen(prim, i - 1);
}

s32 get_mode(s32 dfe, s32 dtd, u16 tpage) {
    if (gpu.type == 1 || gpu.type == 2) return 0xE1000000 | (dtd ? 0x800 : 0) | (dfe ? 0x1000 : 0) | (tpage & 0x27FF);
    return 0xE1000000 | (dtd ? 0x200 : 0) | (dfe ? 0x400 : 0) | (tpage & 0x9FF);
}

u32 get_cs(s16 x, s16 y) {
    x = CLAMP(x, 0, gpu.w - 1);
    y = CLAMP(y, 0, gpu.h - 1);
    if (gpu.type == 1 || gpu.type == 2) return 0xE3000000 | (y & 0xFFF) << 12 | (x & 0xFFF);
    return 0xE3000000 | (y & 0x3FF) << 10 | (x & 0x3FF);
}

u32 get_ce(s16 x, s16 y) {
    x = CLAMP(x, 0, gpu.w - 1);
    y = CLAMP(y, 0, gpu.h - 1);
    if (gpu.type == 1 || gpu.type == 2) return 0xE4000000 | (y & 0xFFF) << 12 | (x & 0xFFF);
    return 0xE4000000 | (y & 0x3FF) << 10 | (x & 0x3FF);
}

u32 get_ofs(s16 x, s16 y) {
    if (gpu.type == 1 || gpu.type == 2) return 0xE5000000 | (y & 0xFFF) << 12 | (x & 0xFFF);
    return 0xE5000000 | (y & 0x7FF) << 11 | (x & 0x7FF);
}

u32 get_tw(RECT *tw) {
    u32 v[4];
    u32 code;
    if (tw == 0) { code = 0; } else {
    v[0] = (u8)tw->x >> 3;
    v[2] = ((-tw->w) & 0xFF) >> 3;
    v[1] = (u8)tw->y >> 3;
    v[3] = ((-tw->h) & 0xFF) >> 3;
    code = 0xE2000000 | v[1] << 15 | v[0] << 10 | v[3] << 5 | v[2]; }
    return code;
}

s32 get_dx(DISPENV *env) {
    switch (gpu.type) {
    case 1:
        return gpu.reverse ? 1024 - env->disp.x - env->disp.w : env->disp.x;
    case 2:
        return gpu.reverse ? 1024 - env->disp.x - env->disp.w / 2 : env->disp.x / 2;
    }
    return env->disp.x;
}

u32 status(void) {
    return *GP1;
}

s32 otc(u32 *ot, s32 count) {
    *D_pcr |= 0x08000000;
    *OTC_chcr = 0;
    *OTC_madr = (u32)ot - 4 + count * 4;
    *OTC_bcr = count;
    *OTC_chcr = 0x11000002;
    set_alarm();
    while (*OTC_chcr & 0x01000000) {
        if (get_alarm()) return -1;
    }
    return count;
}

static inline u32 Command(u32 code, u32 value) {
    return code | value;
}

s32 clr(RECT *rect, u32 colour) {
    rect->w = CLAMP(rect->w, 0, gpu.w - 1);
    rect->h = CLAMP(rect->h, 0, gpu.h - 1);
    if ((rect->x & 0x3F) || (rect->w & 0x3F)) {
        clearImage[0] = 0x08000000 | ((u32)restoreArea & 0xFFFFFF);
        clearImage[1] = 0xE3000000;
        clearImage[2] = 0xE4FFFFFF;
        clearImage[3] = 0xE5000000;
        clearImage[4] = 0xE6000000;
        clearImage[5] = (*GP1 & 0x7FF) | Command(0xE1000000, (colour >> 31) << 10);
        clearImage[6] = 0x60000000 | (colour & 0xFFFFFF);
        clearImage[7] = *(u32 *)&rect->x;
        clearImage[8] = *(u32 *)&rect->w;
        restoreArea[0] = 0x03FFFFFF;
        restoreArea[1] = 0xE3000000 | param(3);
        restoreArea[2] = 0xE4000000 | param(4);
        restoreArea[3] = 0xE5000000 | param(5);
    } else {
        clearImage[0] = 0x05FFFFFF;
        clearImage[1] = 0xE6000000;
        clearImage[2] = (*GP1 & 0x7FF) | Command(0xE1000000, (colour >> 31) << 10);
        clearImage[3] = 0x02000000 | (colour & 0xFFFFFF);
        clearImage[4] = *(u32 *)&rect->x;
        clearImage[5] = *(u32 *)&rect->w;
    }
    cwc(clearImage);
    return 0;
}

s32 dws(RECT *rect, u32 *pixels) {
    s32 size, rest, blocks;
    s32 masked = 0;

    set_alarm();
    rect->w = CLAMP(rect->w, 0, gpu.w);
    rect->h = CLAMP(rect->h, 0, gpu.h);
    size = (rect->w * rect->h + 1) / 2;
    if (size <= 0) return -1;
    rest = size % 16;
    blocks = size / 16;
    while (!(*GP1 & 0x04000000)) {
        if (get_alarm()) return -1;
    }
    *GP1 = 0x04000000;
    *GP0 = 0x01000000;
    *GP0 = masked ? 0xB0000000 : 0xA0000000;
    *GP0 = *(u32 *)&rect->x;
    *GP0 = *(u32 *)&rect->w;
    while (--rest != -1) *GP0 = *pixels++;
    if (blocks) {
        *GP1 = 0x04000002;
        *GPU_madr = (u32)pixels;
        *GPU_bcr = blocks << 16 | 16;
        *GPU_chcr = 0x01000201;
    }
    return 0;
}

s32 drs(RECT *rect, u32 *pixels) {
    s32 size, rest, blocks;

    set_alarm();
    rect->w = CLAMP(rect->w, 0, gpu.w);
    rect->h = CLAMP(rect->h, 0, gpu.h);
    size = (rect->w * rect->h + 1) / 2;
    if (size <= 0) return -1;
    rest = size % 16;
    blocks = size / 16;
    while (!(*GP1 & 0x04000000)) {
        if (get_alarm()) return -1;
    }
    *GP1 = 0x04000000;
    *GP0 = 0x01000000;
    *GP0 = 0xC0000000;
    *GP0 = *(u32 *)&rect->x;
    *GP0 = *(u32 *)&rect->w;
    while (!(*GP1 & 0x08000000)) {
        if (get_alarm()) return -1;
    }
    while (--rest != -1) *pixels++ = *GP0;
    if (blocks) {
        *GP1 = 0x04000003;
        *GPU_madr = (u32)pixels;
        *GPU_bcr = blocks << 16 | 16;
        *GPU_chcr = 0x01000200;
    }
    return 0;
}

void ctl(u32 command) {
    *GP1 = command;
    lastControl[command >> 24] = command;
}

s32 getctl(s32 command) {
    return lastControl[command];
}

s32 cwb(u32 *data, s32 count) {
    *GP1 = 0x04000000;
    while (--count != -1) *GP0 = *data++;
    return 0;
}

s32 cwc(u32 *data) {
    *GP1 = 0x04000002;
    *GPU_madr = (u32)data;
    *GPU_bcr = 0;
    *GPU_chcr = 0x01000401;
}

s32 param(s32 which) {
    *GP1 = 0x10000000 | which;
    return *GP0 & 0xFFFFFF;
}

s32 addque(QueueFunc func, void *data, u32 arg) {
    return addque2(func, data, 0, arg);
}

s32 addque2(QueueFunc func, void *data, s32 size, u32 arg) {
    s32 i;

    set_alarm();
    while (((queueIn + 1) & 0x3F) == queueOut) {
        if (get_alarm()) return -1;
        exeque();
    }
    addMask = SetIntrMask(0);
    gpu.drawing = 1;
    if (gpu.queue == 0 || (queueIn == queueOut && !(*GPU_chcr & 0x01000000) && gpu.drawSync == 0)) {
        while (!(*GP1 & 0x04000000));
        func(data, arg);
        lastCall.func = func;
        lastCall.data = data;
        lastCall.arg = arg;
        SetIntrMask(addMask);
        return 0;
    }
    DMACallback(2, exeque);
    if (size) {
        for (i = 0; i < size / 4; i++) queue[queueIn].copy[i] = ((u32 *)data)[i];
        queue[queueIn].data = queue[queueIn].copy;
    } else {
        queue[queueIn].data = data;
    }
    queue[queueIn].arg = arg;
    queue[queueIn].func = func;
    queueIn = (queueIn + 1) & 0x3F;
    SetIntrMask(addMask);
    exeque();
    return (queueIn - queueOut) & 0x3F;
}

s32 exeque(void) {
    if (*GPU_chcr & 0x01000000) return 1;
    runMask = SetIntrMask(0);
    while (queueIn != queueOut && !(*GPU_chcr & 0x01000000)) {
        if (((queueOut + 1) & 0x3F) == queueIn && gpu.drawSync == 0) DMACallback(2, 0);
        while (!(*GP1 & 0x04000000));
        queue[queueOut].func(queue[queueOut].data, queue[queueOut].arg);
        lastCall.func = queue[queueOut].func;
        lastCall.data = queue[queueOut].data;
        lastCall.arg = queue[queueOut].arg;
        queueOut = (queueOut + 1) & 0x3F;
    }
    SetIntrMask(runMask);
    if (queueIn == queueOut && !(*GPU_chcr & 0x01000000) && gpu.drawing && gpu.drawSync) {
        gpu.drawing = 0;
        gpu.drawSync();
    }
    return (queueIn - queueOut) & 0x3F;
}

s32 reset(s32 mode) {
    resetMask = SetIntrMask(0);
    queueIn = queueOut = 0;
    switch (mode & 7) {
    case 0:
    case 5:
        *GPU_chcr = 0x401;
        *D_pcr |= 0x800;
        *GP1 = 0;
        memset_2(lastControl, 0, sizeof(lastControl));
        memset_2(queue, 0, sizeof(queue));
        break;
    case 1:
    case 3:
        *GPU_chcr = 0x401;
        *D_pcr |= 0x800;
        *GP1 = 0x02000000;
        *GP1 = 0x01000000;
        break;
    }
    SetIntrMask(resetMask);
    return (mode & 7) == 0 ? version(mode) : 0;
}

s32 sync(s32 mode) {
    s32 left;

    if (mode == 0) {
        set_alarm();
        while (queueIn != queueOut) {
            exeque();
            if (get_alarm()) return -1;
        }
        while ((*GPU_chcr & 0x01000000) || !(*GP1 & 0x04000000)) {
            if (get_alarm()) return -1;
        }
        return 0;
    }
    left = (queueIn - queueOut) & 0x3F;
    if (left) exeque();
    if ((*GPU_chcr & 0x01000000) || !(*GP1 & 0x04000000)) return left ? left : 1;
    return left;
}

void set_alarm(void) {
    alarmTime = VSync(-1) + 240;
    alarmCount = 0;
}

s32 get_alarm(void) {
    if (alarmTime < VSync(-1) || alarmCount++ > 0xF0000) {
        *GP1;
        printf("GPU timeout:que=%d,stat=%08x,chcr=%08x,madr=%08x,", (queueIn - queueOut) & 0x3F, *GP1, *GPU_chcr,
               *GPU_madr);
        printf("func=(%08x)(%08x,%08x)\n", lastCall.func, lastCall.data, lastCall.arg);
        resetMask = SetIntrMask(0);
        queueIn = queueOut = 0;
        *GPU_chcr = 0x401;
        *D_pcr |= 0x800;
        *GP1 = 0x02000000;
        *GP1 = 0x01000000;
        SetIntrMask(resetMask);
        return -1;
    }
    return 0;
}

s32 version(s32 mode) {
    *GP1 = 0x10000007;
    if ((*GP0 & 0xFFFFFF) != 2) {
        *GP0 = 0xE1001000 | (*GP1 & 0x3FFF);
        *GP0;
        if (!(*GP1 & 0x1000)) return 0;
        if (!(mode & 8)) return 1;
        *GP1 = 0x20000504;
        return 2;
    }
    if (!(mode & 8)) return 3;
    *GP1 = 0x09000001;
    return 4;
}

void memset_2(void *to, s32 value, s32 size) {
    s32 i;

    for (i = size - 1; i != -1; i--) *((u8 *)to)++ = value;
}

BIOS_CALL(GPU_cw, 0xA0, 0x49);
