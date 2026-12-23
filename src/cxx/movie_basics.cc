/* Starting a movie: the picture decoder, and reading from the disc. */
typedef unsigned char u8; typedef int s32;
struct CdLoc { u8 minute, second, sector, track; };
extern "C" {
u8 *work asm("D_800A5A44") = 0;
void DecDCTReset(s32 mode);
void DecDCToutCallback(void (*done)());
void StSetRing(u8 *ring, s32 sectors);
void StSetStream(s32 mode, s32 from, s32 to, void (*lost)(), void (*ended)());
s32 CdControl(s32 command, void *param, u8 *result);
s32 CdRead2(s32 mode);
void VSync(s32 mode);
void StubMovieStreamCallback();
void SeekAndStartCDRead(CdLoc *at);

void InitMovieDecoder(CdLoc *at, void (*sliceDone)()) {
    DecDCTReset(0);
    DecDCToutCallback(sliceDone);
    StSetRing(work + 0x67000, 0x100);
    StSetStream(1, 1, -1, 0, StubMovieStreamCallback);
    SeekAndStartCDRead(at);
}
void StubMovieStreamCallback() { }
void SeekAndStartCDRead(CdLoc *at) {
    u8 doubleSpeed = 0x80;
    do {
        while (!CdControl(2, at, 0)) ;
        while (!CdControl(14, &doubleSpeed, 0)) ;
        VSync(3);
    } while (!CdRead2(0x1E0));
}
}
