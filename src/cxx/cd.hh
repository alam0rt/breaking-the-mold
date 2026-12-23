/* Sony's structures for reading the disc. */
#ifndef CD_HH
#define CD_HH
#include "types.hh"

struct CdLoc { u8 minute, second, sector, track; };
struct CdFile { CdLoc pos; u32 size; char name[16]; };

#endif
