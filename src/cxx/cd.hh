/* Sony's structures for reading the disc. */
#ifndef CD_HH
#define CD_HH
#include "types.hh"

struct CdLoc { u8 minute, second, sector, track; };
struct CdFile { CdLoc pos; u32 size; char name[16]; };

extern "C" {
void CdInit();
void CdFlush();
CdFile *CdSearchFile(CdFile *f, char *name);
s32 CdPosToInt(CdLoc *at);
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
/* Streaming, and unpacking its pictures. */
void StSetRing(u8 *ring, s32 sectors);
void StUnSetRing();
void StSetStream(s32 mode, s32 from, s32 to, void (*lost)(), void (*ended)());
u32 StGetNext(u32 **addr, u32 **header);
u32 StFreeRing(u32 *base);
s32 StGetBackloc(CdLoc *at);
void StCdInterrupt();
void DecDCTReset(s32 mode);
void DecDCToutCallback(void (*f)());
void DecDCTvlcBuild(void *table);
s32 DecDCTvlc2(void *bits, u32 *out, void *table);
void DecDCTin(u32 *buf, s32 mode);
void DecDCTout(u32 *buf, s32 size);

/* cd.cc */
s32 LoadGameAssetLocations();
u8 CdBLB_ReadSectors(u16 sector, u16 count, void *to);
s32 PlayCDAudioTrack(u8 a, u8 channel);
s32 StopCDAudio();
s32 PauseCDAudio();
s32 ResumeCDAudio();
s32 ProcessCDStreamState();
/* movie.cc */
u8 PlayMovieFromCD(char *name, s32 sector, s32 frames, u8 *memory);
u8 PlayMovieFromBLBSectors(u16 sector, u16 count, u8 *memory);
u8 DisplayLoadingScreen(u16 sector, u16 count, u8 *memory, u16 least, u16 most);
}
#endif
