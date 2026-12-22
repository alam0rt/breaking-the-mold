# Movie functions that nearly match

These belong in `src/cxx/movie.cc`, where the rest of the file already matches.
The behaviour is right; what is left is which registers the compiler picks.

| function | instructions the same | what differs |
|---|---|---|
| `PlayMovieFromBLBSectors` | 259 of 263 | the buttons are kept in `v1` in the ROM after masking, and reused from `v0` |
| `DisplayLoadingScreen` | 165 of 169 | which instructions fill the delay slots at the start of the last loop |
| `MovieFrameDecodeCallback` | 73 of 80 | three registers in the branch that swaps screens |

`MovieFrameDecodeCallback` also shows something about the original tools. The
ROM loads the address of `slice` with `lui`/`addiu`, and nowhere takes an
address from `$gp`. maspsx does take it from `$gp` at our setting (2.86), and
only below 2.80 does not, so the original assembler may have been older. The
draft gets round this with a second name for `slice` (`sliceInMemory`).

```cpp
s32 PlayMovieFromBLBSectors(u16 sector, u16 count, u8 *memory) {
    DispEnv env;
    Rect r;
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
                    s32 pad = (u16)PadRead(1);
                    if (pad) {
                        if (pad & 0x800) completed = 0;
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
            s32 pad = (u16)PadRead(1);
            if (pad && (pad & 0x800)) completed = 0;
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
            if (choice) {
                if (pad & 0x10) return 0;
                if (pad & 0x800) break;
            } else {
                if ((u16)pad) break;
                most--;
            }
            VSync(0);
        } while (most);
    }
    return 1;
}


void MovieFrameDecodeCallback() {
    if (streamPending) {
        StCdInterrupt();
        streamPending = 0;
    }
    s32 old = sliceBuffer;
    Rect r = sliceInMemory;
    sliceBuffer = sliceBuffer == 0;
    slice.x += slice.w;
    if (slice.x < areas[screen].x + areas[screen].w) {
        DecDCTout(slices[sliceBuffer], slice.w * slice.h / 2);
    } else {
        screen = screen == 0;
        slice.x = areas[screen].x;
        slice.y = areas[screen].y;
        pictureDone = 1;
    }
    LoadImage(&r, slices[old]);
}

```
