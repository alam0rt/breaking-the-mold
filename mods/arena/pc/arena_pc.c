/* The arena in the menu, and what it needs of evil-engine. */
#include "arena.h"
#include "evil.h"
#include "title.h"

static int on(void) { return own_stage_here() == ARENA_LEVEL; }
static void init(void) {
    static const TitleLevel k_level = { ARENA_LEVEL, 1, 0, "SPACE ARENA" };
    title_add_level(&k_level);
}
/* A map that is not on the disc has no official runs. */
static const char *unofficial(void) { return on() ? "NOT ON THE DISC" : 0; }
/* All those lights. */
static int more_memory(void) { return on() ? EVIL_MORE_EFFECTS : 0; }
static float muffle(void) { return on() ? 1 : 0; }
const EvilMod evil_arena = { .name = "arena", .more_memory = more_memory, .init = init, .muffle = muffle, .unofficial = unofficial };
