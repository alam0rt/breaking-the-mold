/* =============================================================================
 * play.h  --  what is being played: Klassic, ReSkullpted or a custom game
 * =============================================================================
 * New Game asks for one of the first two, which then stays with that game and its
 * saves. A custom game is one map with the player's own settings.
 *
 * In a ReSkullpted game the settings of the mods have the values that belong to it.
 * The player's own ones are kept, are what goes into the file, and come back after it.
 * ========================================================================== */
#ifndef EVIL_PLAY_H
#define EVIL_PLAY_H
#include "host_options.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum EvilPlay {
    EVIL_PLAY_OWN,              /* as it is set: the original menu, tests, games saved before there was this */
    EVIL_PLAY_KLASSIC,
    EVIL_PLAY_RESKULLPTED,
    EVIL_PLAY_CUSTOM,
    EVIL_PLAY_MENU              /* the title menu */
} EvilPlay;

/* PortSetting::play. 0 = has nothing to do with this, and is under Options. The others are on
 * the page of Custom Game. */
enum {
    EVIL_OWN = 1,               /* only there                                       */
    EVIL_PART,                  /* ReSkullpted: on                                  */
    EVIL_FIXED,                 /* ReSkullpted: as when the game was installed      */
    EVIL_BOX = 8,               /* + n, 0 to 5: a box to tick at New Game. The number is in the
                                 * saves, so it never gets another meaning. */
    EVIL_BOXES = 6,
    EVIL_UNDER = 64             /* added: only with the box before it               */
};

EvilPlay evil_play_kind(void);
void evil_play_next(EvilPlay kind, unsigned boxes);     /* for the game that begins now */
void evil_play_menu(void);
const char *evil_play_name(EvilPlay kind);              /* in capitals */
/* For PortSetting::locked: 1 = off, as in Klassic; 2 = stays as it is in this game. */
int  evil_locked(void);
EvilPlay evil_play_of(unsigned char mode);              /* SavedGame::mode */
int  evil_box_of(int play);                             /* -1 = none */
void evil_settings_reset(void);                         /* all that Custom Game shows */
int  evil_endless_lives(void);

/* ---- a replay is shown (mods/replays) ---- */
int  evil_watching(void);
/* As in a ReSkullpted game: these settings now, and the player's own after it. */
void evil_watch(EvilPlay kind, const char *settings);
void evil_watch_set(const char *settings);              /* one was changed on the way */
void evil_watch_end(void);
void evil_settings_text(char *out, unsigned size);      /* those with .play: "name value name value" */
/* ---- do the mods change the game? (mods/replays, check.c) ----
 * As evil_watch, but every setting is at its lowest, that is off, except those that `keep` says 1 to. */
void evil_check(int (*keep)(const PortSetting *s));
int  evil_checking(void);
/* A test drives the port, so mods are off unless it asks for them. */
int  evil_test_plain(void);
unsigned evil_settings_sum(void);                       /* another one when one has changed */

#ifdef __cplusplus
}
#endif
#endif
