/* Going straight to the menu when the game starts. See include/intro.h. */
#include "game.hh"
#include "intro.h"

extern "C" void evil_skip_intro(void *data) {
    static u8 started;
    LevelData *level = (LevelData *)data;
    if (started) return;
    started = 1;
    if (level->step == 0xFF && evil_intro_unwanted()) level->SeekLevel(0, 0, 0);
}
