/* =============================================================================
 * evil.h  --  what a mod can do
 * =============================================================================
 * Every mod defines one EvilMod, named after it: evil_modern_feel for
 * mods/modern-feel. Anything it does not need stays 0. They are called in the
 * order of mods/mods.py: after the mods that they need.
 *
 * Changes to the game's own code are in a mod's patches.py. See mods/README.md.
 * ========================================================================== */
#ifndef EVIL_H
#define EVIL_H

#include "events.h"
#include "memory.h"
#include "play.h"
#include "port_hooks.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct EvilMod {
    const char *name;
    const PortSetting *settings;        /* for the settings file and the menu       */
    int   settingCount;
    void (*init)(void);                 /* once, before the settings are read       */
    int  (*key)(int sym);               /* an SDL key went down; 1 = it was for us  */
    void (*loop)(void);                 /* before each step, outside of the game    */
    void (*frame)(void);                /* at the start of each step                */
    int  (*show)(void);                 /* shows the step and waits; 0 = not done   */
    void (*draw_over)(void);            /* over the finished picture                */
    void (*quit)(void);
    void (*event)(const EvilEvent *e);  /* something happened in the game, see events.h */
    int  (*song)(int level, int stage); /* 1 = music for the first level is started */
    /* EVIL_MORE_MEMORY, EVIL_MORE_EFFECTS (memory.h) or 0: does it need more than the console has,
     * as things are now? Asked whenever a sprite does not fit. */
    int  (*more_memory)(void);
    /* How far away all sounds are, 0 to 1: dull and with an echo, as in space (muffle.c). */
    float (*muffle)(void);
    /* On the sound thread: the game's voices, then the music; see PortHooks. */
    void (*sound)(short *lr, int frames, int music);
    /* The stage is finished, and the next one is about to start: asked in each step, with
     * the buttons that went down. 1 = wait; the game stands still behind it. */
    int  (*hold)(unsigned pressed);
    /* A word for how it changes what Klaymen or his enemies can do, as it is set now;
     * 0 = it does not. Results are only compared with others under the same rules. */
    const char *(*rule)(void);
    /* Why a run does not count as official, in the player's words, although the results are
     * compared with the original's: "WIDE VIEW" lets things begin earlier. 0 = nothing. A
     * mod with a rule needs none, its name is used. */
    const char *(*unofficial)(void);
} EvilMod;

extern const EvilMod *const g_evilMods[];   /* 0 after the last                     */
/* Klassic: as on the PlayStation. A mod that changes how the game plays or looks is off then,
 * whatever its own setting says. Its PortSetting has `.locked = evil_locked` and `.play`: play.h. */
int evil_classic(void);
void evil_rules(char *out, unsigned size);  /* of all mods, or "original"           */
/* What makes the game play differently from the original now, for the player; 0 = nothing. */
const char *evil_unofficial(void);

#ifdef __cplusplus
}
#endif
#endif
