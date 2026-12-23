#include "common.h"

INCLUDE_ASM("build/cxx", PlayMovieFromCD); /* src/cxx/movie.cc */

INCLUDE_ASM("build/cxx", PlayMovieFromBLBSectors); /* src/cxx/movie.cc */

INCLUDE_ASM("build/cxx", DisplayLoadingScreen); /* src/cxx/movie.cc */

INCLUDE_ASM("build/cxx", SetupMovieDisplay); /* src/cxx/movie.cc */

INCLUDE_ASM("build/cxx", InitMovieStreamingBuffers); /* src/cxx/movie.cc */

/* Tentative def to unlock gp_rel via maspsx --use-comm-section. */

INCLUDE_ASM("build/cxx", InitMovieDecoder); /* src/cxx/movie_basics.cc */

INCLUDE_ASM("build/cxx", MovieFrameDecodeCallback); /* src/cxx/movie.cc */

INCLUDE_ASM("build/cxx", StubMovieStreamCallback); /* src/cxx/movie_basics.cc */

INCLUDE_ASM("build/cxx", DecodeNextMovieFrame); /* src/cxx/movie.cc */

INCLUDE_ASM("build/cxx", GetNextStreamSector); /* src/cxx/movie.cc */

INCLUDE_ASM("build/cxx", DecodeStaticFrame); /* src/cxx/movie.cc */

INCLUDE_ASM("build/cxx", WaitForDecodeBufferSync); /* src/cxx/movie.cc */

INCLUDE_ASM("build/cxx", SeekAndStartCDRead); /* src/cxx/movie_basics.cc */

INCLUDE_ASM("build/cxx", SetMovieDisplayEnvironment); /* src/cxx/movie.cc */

/* .data island 0x8009B4CC..0x8009B4DC (16B, movie halfword scratch table) migrated from asm. */
/* Zero-initialized halfword slots; accessed at +2 granularity by the movie asm
 * (D_8009B4CE/D2/D6/DA referenced). Aliases preserve the individual addresses. */
s16 D_8009B4CC[8] asm("D_8009B4CC") = {0, 0, 0, 0, 0, 0, 0, 0};
asm(".globl D_8009B4CE\n.set D_8009B4CE, D_8009B4CC + 2\n.globl D_8009B4D0\n.set D_8009B4D0, D_8009B4CC + 4\n.globl D_8009B4D2\n.set D_8009B4D2, D_8009B4CC + 6\n.globl D_8009B4D4\n.set D_8009B4D4, D_8009B4CC + 8\n.globl D_8009B4D6\n.set D_8009B4D6, D_8009B4CC + 10\n.globl D_8009B4D8\n.set D_8009B4D8, D_8009B4CC + 12\n.globl D_8009B4DA\n.set D_8009B4DA, D_8009B4CC + 14\n");
