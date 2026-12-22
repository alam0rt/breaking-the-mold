/*
 * Playing the movies: from the disc's own streams, and the still pictures and
 * short strips kept inside the level archive. It follows Sony's sample player.
 *
 * PlayMovieFromBLBSectors, DisplayLoadingScreen and MovieFrameDecodeCallback are
 * not matched yet: see docs/analysis/movie-draft.md.
 */
typedef unsigned char u8; typedef signed short s16; typedef unsigned short u16;
typedef signed int s32; typedef unsigned int u32;

struct Rect { s16 x, y, w, h; };
struct DispEnv { Rect disp, screen; u8 isinter, isrgb24, pad0, pad1; };
struct CdLoc { u8 minute, second, sector, track; };
struct CdFile { CdLoc pos; u32 size; char name[16]; };
struct StreamHeader { u16 id, type, part, parts; u32 frame, bytes; u16 width, height; };
/* A film strip is loaded at 0x67000 in the work memory: a count, then these from +4. */
struct FilmFrame { u32 p0, p4, offset; };

extern "C" {
u32 frameWidth asm("D_800A5A10") = 0;
u32 frameHeight asm("D_800A5A14") = 0;
u16 lastFrame asm("D_800A5A18") = 0;
u8 finished asm("D_800A5A1A") = 0;
u8 pictureDone asm("D_800A5A1B") = 0;
s32 sliceBuffer asm("D_800A5A20") = 0;
u32 *slices[2] asm("D_800A5A24") = {0, 0};
s32 codeBuffer asm("D_800A5A2C") = 0;
u32 *codes[2] asm("D_800A5A30") = {0, 0};
s32 screen asm("D_800A5A38") = 0;
Rect slice asm("D_800A5A3C") = {0, 0, 0, 0};
u8 *work asm("D_800A5A44") = 0;
extern Rect areas[2] asm("D_8009B4CC");
extern u8 musicVolume asm("D_800A6080");
extern s32 streamPending asm("D_800ACB78");

u32 PadRead(s32 id);
void SetAudioVolume(u8 volume);
void *CdSearchFile(CdFile *f, char *name);
CdLoc *CdIntToPos(s32 sector, CdLoc *loc);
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
s32 ClearImage(Rect *r, u8 red, u8 green, u8 blue);
s32 LoadImage(Rect *r, u32 *p);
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
    Rect r;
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
                if (pad & 0x800) completed = 0;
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
        Rect r;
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

void SetMovieDisplayEnvironment() {
    DispEnv env;
    Rect r;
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
