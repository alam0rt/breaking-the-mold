#include "common.h"

INCLUDE_ASM("build/cxx", PassThroughFunction); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", InitEndingSequence); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", ConditionalDelete); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", InitLevelDataContext); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", ResetGameStateInputAndContext); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", ClearContextOffsets68to7C); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", ClearLevelDataContext); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", AdvancePlaybackSequence); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", SetSequenceIndexByMode); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", SeekToLevelInSequence); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", LevelData_SeekMovie); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", AdvanceLevelSequence); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", PeekNextPlaybackMode); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", GetPrimaryBufferSize); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", LevelData_LoadLevel); /* src/cxx/level_first.cc */

INCLUDE_ASM("build/cxx", LoadLevelByWorldIndex); /* src/cxx/level_basics.cc */

INCLUDE_ASM("build/cxx", LoadLevelByWorldId); /* src/cxx/level_basics.cc */
