/* library.h  --  the player's imported games. Indices are stable during a run. */
#ifndef PORT_LIBRARY_H
#define PORT_LIBRARY_H

#include "game_files.h"

typedef enum LibraryLanguage { LIB_UNKNOWN, LIB_ENGLISH, LIB_FRENCH, LIB_GERMAN } LibraryLanguage;
typedef struct LibraryRelease {
    char source[1024];            /* original file name, not needed for playback   */
    char sha256[65];              /* of that whole file                            */
    char blb_sha256[65];
    char serial[16];              /* the program on the disc, or BLB               */
    char format[12];              /* BIN, ISO, CUE, BLB                            */
    unsigned bytes, blb_sectors;
    LibraryLanguage language;
    int playable;                 /* 0 = kept, but the port cannot play it yet     */
    int known;                    /* GAME.BLB and program are those of a retail disc */
} LibraryRelease;

int library_count(void);
const LibraryRelease *library_get(int index);   /* until the next import; NULL for -1 */
const char *library_language_name(LibraryLanguage language);

/* ---- what is chosen, which counts from the next start --------------------- */
int library_base(void);                         /* gives the levels, or -1         */
int library_translation(void);                  /* gives the language, or -1       */
int library_select(int base, int translation);  /* 1 = saved                       */
int library_pending(void);                      /* it differs from what is running */

/* ---- what is running ------------------------------------------------------- */
int library_mounted(void);                      /* sectors of the composed GAME.BLB, or 0 */
int library_active_translation(void);           /* or -1                           */
LibraryLanguage library_active_language(void);  /* also of a game played directly  */

/* ---- importing and checking ------------------------------------------------ */
void library_scan(void);
GameCheck library_import(const char *path, const char *cue, int *index);
void library_report(GameCheck check);           /* sets the status after an import */
int library_import_running(const char *path);   /* and choose it                   */
int library_verify(int index);                  /* compare all files to the receipt */
int library_open_receipt(int index);            /* in the desktop's viewer         */
const char *library_status(void);               /* a few words for the menu, or "" */
void library_clear_status(void);

/* ---- for disc.c, language.c and game_files.c -------------------------------- */
struct DiscSector;
int library_is_selection(const char *setting);  /* the line "game" names a library choice */
GameCheck library_mount(const char *setting);
int library_mount_any(void);                    /* the settings are gone, the games are not */
int library_has_disc(void);
int library_disc_find(const char *name, int *sector, int *count);
int library_disc_read(int sector, struct DiscSector *to);
int library_read(int index, unsigned sector, unsigned count, void *dst);    /* its own GAME.BLB */

/* ---- language.c -------------------------------------------------------------- */
int language_compatible(int base, int translation);
int language_mount(int base, int translation);  /* sectors, or 0 */
int language_read(unsigned sector, unsigned count, void *dst);

#endif
