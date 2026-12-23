/*
 * Playing the movies: from the disc's own streams, and the still pictures and
 * short strips kept inside the level archive. It follows Sony's sample player.
 */
#include "cd.hh"
#include "gpu.hh"
#include "pad.hh"

struct StreamHeader { u16 id, type, part, parts; u32 frame, bytes; u16 width, height; };
/* The memory a movie works in; a film strip is loaded at its end. */
struct FilmStrip { u8 count, p01[3]; struct { u32 p0, p4, offset; } frames[1]; };
struct FilmFrame { u32 p0, p4, offset; };
struct Work { u8 tables[0x67000]; FilmStrip strip; };

extern "C" {
u32 frameWidth asm("D_800A5A10") = 0;
u32 frameHeight asm("D_800A5A14") = 0;
u16 lastFrame asm("D_800A5A18") = 0;
u8 finished asm("D_800A5A1A") = 0;
u8 pictureDone asm("D_800A5A1B") = 0;
s32 movieUnused asm("D_800A5A1C") = 0;       /* nothing uses it */
s32 sliceBuffer asm("D_800A5A20") = 0;
u32 *slices[2] asm("D_800A5A24") = {0, 0};
s32 codeBuffer asm("D_800A5A2C") = 0;
u32 *codes[2] asm("D_800A5A30") = {0, 0};
s32 screen asm("D_800A5A38") = 0;
SonyRect slice asm("D_800A5A3C") = {0, 0, 0, 0};
u8 *work asm("D_800A5A44") = 0;
/* The same as slice. Our assembler would take the address of a small variable
   from $gp, which the original one never does. */
#ifdef TARGET_PC
#define sliceCell slice
#else
extern SonyRect sliceCell;
#endif
SonyRect areas[2] asm("D_8009B4CC") = { { 0 } };
extern u8 musicVolume asm("D_800A6080");
extern s32 streamPending asm("D_800ACB78");

u32 PadRead(s32 id);
void SetAudioVolume(u8 volume);
void *CdSearchFile(CdFile *f, char *name);
CdLoc *CdIntToPos(s32 sector, CdLoc *loc);
s32 CdControl(u8 cmd, void *param, u8 *result);
s32 CdRead2(s32 mode);
void StSetRing(u8 *ring, s32 sectors);
void StSetStream(s32 mode, s32 from, s32 to, void (*lost)(), void (*ended)());
void StubMovieStreamCallback();
s32 CdControlB(u8 cmd, u8 *param, u8 *result);
u8 CdBLB_ReadSectors(u16 sector, u16 count, void *to);
void StartCDAudioForLevel(s32 a, s32 b);
void TickCDStreamBuffer();
void StopCDStreaming();
void DecDCTReset(s32 mode);
void DecDCToutCallback(void (*f)());
void DecDCTvlcBuild(void *table);
s32 DecDCTvlc2(void *bits, u32 *out, void *table);
void DecDCTin(u32 *buf, s32 mode);
void DecDCTout(u32 *buf, s32 size);
u32 StGetNext(u32 **addr, u32 **header);
u32 StFreeRing(u32 *base);
s32 StGetBackloc(CdLoc *loc);
void StUnSetRing();
void StCdInterrupt();
s32 VSync(s32 mode);
void SetDispMask(s32 on);
DispEnv *SetDefDispEnv(DispEnv *env, s32 x, s32 y, s32 w, s32 h);
DispEnv *PutDispEnv(DispEnv *env);
s32 ClearImage(SonyRect *r, u8 red, u8 green, u8 blue);
s32 LoadImage(SonyRect *r, u32 *p);
void SeekAndStartCDRead(CdLoc *loc);
void InitMovieDecoder(CdLoc *loc, void (*f)());
void InitMovieStreamingBuffers(s16 height, u8 colour24, u8 second);
void SetupMovieDisplay(s32 which);
void SetMovieDisplayEnvironment();
void MovieFrameDecodeCallback();
s32 DecodeNextMovieFrame();
u32 *GetNextStreamSector();
u8 DecodeStaticFrame(u32 frame);
void WaitForDecodeBufferSync();

s32 PlayMovieFromCD(char *name, s32 sector, s32 frames, u8 *memory) {
    DispEnv env;
    CdFile file;
    SonyRect r;
    CdLoc loc;
    u8 completed = 1;
    u8 held = (u16)PadRead(1) != 0;
    SetupMovieDisplay(0);
    work = memory;
    lastFrame = frames - 1;
    if (sector == 0) {
        if (!CdSearchFile(&file, name)) return 1;
    } else {
        CdIntToPos(sector, &file.pos);
    }
    u8 volume = musicVolume;
    SetAudioVolume(4);
    InitMovieStreamingBuffers(0xF0, 1, 0);
    InitMovieDecoder(&file.pos, MovieFrameDecodeCallback);
    DecDCTvlcBuild(work);
    while (DecodeNextMovieFrame() == -1) {
        loc = file.pos;
        SeekAndStartCDRead(&loc);
    }
    finished = 0;
    for (;;) {
        DecDCTin(codes[codeBuffer], 3);
        DecDCTout(slices[sliceBuffer], slice.w * slice.h / 2);
        while (DecodeNextMovieFrame() == -1) {
            s32 at = StGetBackloc(&loc);
            if (at > lastFrame || at <= 0) loc = file.pos;
            SeekAndStartCDRead(&loc);
        }
        WaitForDecodeBufferSync();
        VSync(0);
        SetDefDispEnv(&env, 0, screen == 0 ? 0xF0 : 0, 0x1E0, 0x100);
        env.disp.w = env.disp.w * 2 / 3;
        env.screen.x = 4;
        env.screen.y = 0x20;
        env.screen.w = 0;
        env.screen.h = 0xF0;
        env.isrgb24 = 1;
        PutDispEnv(&env);
        SetDispMask(1);
        if (finished) break;
        if (held && (u16)PadRead(1) == 0) held = 0;
        if (!held) {
            u32 pad = PadRead(1);
            if (pad & 0xFFF) {
                if (pad & PADstart) completed = 0;
                CdControlB(9, 0, 0);
                break;
            }
        }
    }
    r.x = 0;
    r.y = screen == 0 ? 0xF0 : 0;
    r.w = 0x1E0;
    r.h = 0x100;
    ClearImage(&r, 0, 0, 0);
    VSync(0);
    SetDefDispEnv(&env, 0, screen == 0 ? 0xF0 : 0, 0x140, 0x100);
    env.isrgb24 = 0;
    env.screen.x = 4;
    env.screen.y = 0x20;
    env.screen.w = 0;
    env.screen.h = 0xF0;
    PutDispEnv(&env);
    screen = screen == 0;
    r.x = 0;
    r.y = screen == 0 ? 0xF0 : 0;
    r.w = 0x1E0;
    r.h = 0x100;
    ClearImage(&r, 0, 0, 0);
    VSync(0);
    SetDefDispEnv(&env, 0, screen == 0 ? 0xF0 : 0, 0x140, 0x100);
    env.isrgb24 = 0;
    env.screen.x = 4;
    env.screen.y = 0x20;
    env.screen.w = 0;
    env.screen.h = 0xF0;
    PutDispEnv(&env);
    DecDCToutCallback(0);
    StUnSetRing();
    CdControlB(9, 0, 0);
    SetAudioVolume(volume);
    return completed;
}

s32 PlayMovieFromBLBSectors(u16 sector, u16 count, u8 *memory) {
    DispEnv env;
    SonyRect r;
    u32 pad;
    s32 any;
    u8 first = 1;
    u8 completed = 1;
    u8 held = (u16)PadRead(1) != 0;
    work = memory;
    if (!CdBLB_ReadSectors(sector, count, memory + 0x67000)) return 1;
    u8 volume = musicVolume;
    SetAudioVolume(4);
    StartCDAudioForLevel(5, 6);
    InitMovieStreamingBuffers(0x100, 1, 1);
    DecDCTReset(0);
    DecDCToutCallback(MovieFrameDecodeCallback);
    s32 frame = 1;
    DecDCTvlcBuild(work);
    DecodeStaticFrame(0);
    finished = 0;
    while (!finished) {
        DecDCTin(codes[codeBuffer], 3);
        DecDCTout(slices[sliceBuffer], slice.w * slice.h / 2);
        if (!DecodeStaticFrame(frame++)) finished = 1;
        WaitForDecodeBufferSync();
        if (!first) {
            s32 i = 0;
            for (;;) {
                TickCDStreamBuffer();
                if (held && (u16)PadRead(1) == 0) held = 0;
                if (!held) {
                    pad = PadRead(1);
                    any = pad & 0xFFFF;
                    if (any) {
                        if (pad & PADstart) completed = 0;
                        finished = 1;
                        break;
                    }
                }
                VSync(0);
                i++;
                if (i >= 0x150) break;
            }
        } else {
            first = 0;
        }
        VSync(0);
        if (finished) break;
        SetDefDispEnv(&env, 0, screen == 0 ? 0x100 : 0, 0x1E0, 0x100);
        env.disp.w = env.disp.w * 2 / 3;
        env.screen.x = 0;
        env.screen.y = 0x18;
        env.screen.w = 0;
        env.screen.h = 0x100;
        env.isrgb24 = 1;
        PutDispEnv(&env);
        SetDispMask(1);
        if (held && (PadRead(1) & 0xFFF) == 0) held = 0;
        if (!held) {
            pad = PadRead(1);
            any = pad & 0xFFFF;
            if (any) { if (pad & PADstart) completed = 0; }
        }
    }
    r.x = 0;
    r.y = screen == 0 ? 0x100 : 0;
    r.w = 0x1E0;
    r.h = 0x100;
    ClearImage(&r, 0, 0, 0);
    VSync(0);
    SetDefDispEnv(&env, 0, screen == 0 ? 0x100 : 0, 0x140, 0x100);
    env.isrgb24 = 0;
    env.screen.x = 0;
    env.screen.y = 0x20;
    env.screen.w = 0;
    env.screen.h = 0x100;
    PutDispEnv(&env);
    screen = screen == 0;
    r.x = 0;
    r.y = screen == 0 ? 0x100 : 0;
    r.w = 0x1E0;
    r.h = 0x100;
    ClearImage(&r, 0, 0, 0);
    VSync(0);
    SetDefDispEnv(&env, 0, screen == 0 ? 0x100 : 0, 0x140, 0x100);
    env.isrgb24 = 0;
    env.screen.x = 0;
    env.screen.y = 0x20;
    env.screen.w = 0;
    env.screen.h = 0x100;
    PutDispEnv(&env);
    DecDCToutCallback(0);
    StopCDStreaming();
    SetAudioVolume(volume);
    return completed;
}

/* Shows one picture for at least so many seconds and at most so many. */
s32 DisplayLoadingScreen(u16 sector, u16 count, u8 *memory, u16 least, u16 most) {
    DispEnv env;
    u8 choice = most == 99;
    work = memory;
    if (CdBLB_ReadSectors(sector, count, memory + 0x67000)) {
        InitMovieStreamingBuffers(0x100, 0, 0);
        VSync(0);
        SetDefDispEnv(&env, 0, 0x100, 0x140, 0x100);
        env.screen.x = 0;
        env.screen.y = 0x18;
        env.screen.w = 0;
        env.screen.h = 0x100;
        env.isrgb24 = 0;
        PutDispEnv(&env);
        SetDispMask(1);
        DecDCTReset(0);
        DecDCToutCallback(MovieFrameDecodeCallback);
        DecDCTvlcBuild(work);
        codeBuffer = codeBuffer == 0;
        DecDCTvlc2(work + 0x67000, codes[codeBuffer], work);
        DecDCTin(codes[codeBuffer], 2);
        DecDCTout(slices[sliceBuffer], slice.w * slice.h / 2);
        WaitForDecodeBufferSync();
        VSync(0);
        SetDefDispEnv(&env, 0, screen == 0 ? 0x100 : 0, 0x140, 0x100);
        env.screen.x = 0;
        env.screen.y = 0x18;
        env.screen.w = 0;
        env.screen.h = 0x100;
        env.isrgb24 = 0;
        PutDispEnv(&env);
        SetDispMask(1);
        DecDCToutCallback(0);
        least = least * 60;
        most = most * 60;
        if (most == 0) return 1;
        while (least) {
            least--;
            most--;
            VSync(0);
        }
        if (most) do {
            u32 pad = PadRead(1);
            s32 any = pad & 0xFFFF;
            if (choice) {
                if (pad & PADRup) return 0;
                if (pad & PADstart) break;
            } else {
                if (any) break;
                most--;
            }
            VSync(0);
        } while (most);
    }
    return 1;
}

void SetupMovieDisplay(s32 which) {
    DispEnv env;
    SetMovieDisplayEnvironment();
    SetDefDispEnv(&env, 0, which == 0 ? 0x100 : 0, 0x1E0, 0x100);
    env.disp.w = env.disp.w * 2 / 3;
    env.screen.x = 0;
    env.screen.y = 0x20;
    env.screen.w = 0;
    env.screen.h = 0x100;
    env.isrgb24 = 1;
    PutDispEnv(&env);
}

void InitMovieStreamingBuffers(s16 height, u8 colour24, u8 second) {
    codeBuffer = 0;
    codes[0] = (u32 *)(work + 0x11000);
    codes[1] = (u32 *)(work + 0x39000);
    sliceBuffer = 0;
    slices[0] = (u32 *)(work + 0x61000);
    slices[1] = (u32 *)(work + 0x64000);
    areas[0].x = 0;
    areas[0].y = 0;
    areas[0].w = colour24 ? 0x1E0 : 0x140;
    areas[0].h = height;
    areas[1].x = 0;
    areas[1].y = height;
    areas[1].w = colour24 ? 0x1E0 : 0x140;
    areas[1].h = height;
    screen = second;
    slice.x = 0;
    if (second) slice.y = height;
    else slice.y = 0;
    slice.w = colour24 ? 24 : 16;
    slice.h = height;
    pictureDone = 0;
}

void InitMovieDecoder(CdLoc *at, void (*sliceDone)()) {
    DecDCTReset(0);
    DecDCToutCallback(sliceDone);
    StSetRing(work + 0x67000, 0x100);
    StSetStream(1, 1, -1, 0, StubMovieStreamCallback);
    SeekAndStartCDRead(at);
}

void MovieFrameDecodeCallback() {
    if (streamPending) {
        StCdInterrupt();
        streamPending = 0;
    }
    s32 old = sliceBuffer;
    SonyRect r = sliceCell;
    sliceBuffer = sliceBuffer == 0;
    slice.x += slice.w;
    if (slice.x < areas[screen].x + areas[screen].w) {
        DecDCTout(slices[sliceBuffer], slice.w * slice.h / 2);
    } else {
        pictureDone = 1;
        screen = screen == 0;
        slice.x = areas[screen].x;
        slice.y = areas[screen].y;
    }
    LoadImage(&r, slices[old]);
}

void StubMovieStreamCallback() { }

s32 DecodeNextMovieFrame() {
    s32 tries = 2000;
    u32 *next;
    while ((next = GetNextStreamSector()) == 0) {
        if (--tries == 0) return -1;
    }
    codeBuffer = codeBuffer == 0;
    DecDCTvlc2(next, codes[codeBuffer], work);
    StFreeRing(next);
    return 0;
}

u32 *GetNextStreamSector() {
    u32 *addr;
    StreamHeader *header;
    s32 tries = 2000;
    while (StGetNext(&addr, (u32 **)&header)) {
        if (--tries == 0) return 0;
    }
    if (header->frame >= lastFrame) finished = 1;
    if (frameWidth != header->width || frameHeight != header->height) {
        SonyRect r;
        r.x = 0;
        r.y = 0;
        r.w = 0x1E0;
        r.h = 0x200;
        ClearImage(&r, 0, 0, 0);
        frameWidth = header->width;
        frameHeight = header->height;
    }
    areas[0].w = areas[1].w = (s32)frameWidth * 3 / 2;
    areas[0].h = areas[1].h = frameHeight;
    slice.h = frameHeight;
    return addr;
}

u8 DecodeStaticFrame(u32 frame) {
    if (frame >= work[0x67000]) return 0;
    {
        FilmFrame *f = (FilmFrame *)(work + (frame * 12 + 0x67004));
        codeBuffer = codeBuffer == 0;
        DecDCTvlc2(work + (f->offset + 0x67000), codes[codeBuffer], work);
        return 1;
    }
}

void WaitForDecodeBufferSync() {
    volatile u32 patience = 0x800000;
    while (!pictureDone) {
        if (--patience == 0) {
            pictureDone = 1;
            screen = screen == 0;
            slice.x = areas[screen].x;
            slice.y = areas[screen].y;
        }
    }
    pictureDone = 0;
}

void SeekAndStartCDRead(CdLoc *at) {
    u8 doubleSpeed = 0x80;
    do {
        while (!CdControl(2, at, 0)) ;
        while (!CdControl(14, &doubleSpeed, 0)) ;
        VSync(3);
    } while (!CdRead2(0x1E0));
}

void SetMovieDisplayEnvironment() {
    DispEnv env;
    SonyRect r;
    VSync(0);
    SetDefDispEnv(&env, 0, 0, 0x140, 0x100);
    env.isrgb24 = 0;
    env.screen.x = 4;
    env.screen.y = 0x20;
    env.screen.w = 0;
    env.screen.h = 0xF0;
    PutDispEnv(&env);
    r.x = 0;
    r.y = 0;
    r.w = 0x1E0;
    r.h = 0x100;
    ClearImage(&r, 0, 0, 0);
    r.y = 0x100;
    ClearImage(&r, 0, 0, 0);
}
}
