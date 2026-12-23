#include "common.h"

/* cc1plus generates both wrappers from the definition of g_GameStateBase. */
INCLUDE_ASM("build/cxx", DestroyStaticGameState); /* src/cxx/main.cc */
INCLUDE_ASM("build/cxx", ConstructStaticGameState); /* src/cxx/main.cc */
