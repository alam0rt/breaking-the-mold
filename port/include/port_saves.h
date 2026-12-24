/* =============================================================================
 * port_saves.h  --  saved games, and the page that loads them
 * =============================================================================
 * The PAL game only has passwords. The Japanese one saves to a memory card after
 * each world; this does the same with a file (docs/analysis/japanese-memory-card.md).
 *   spec/saves.c              the file
 *   spec/native_art.c         pictures and lettering, put together from the disc
 *   cxx/extra/load_game.cc    the page itself, and saving on the results screen
 * ========================================================================== */
#ifndef PORT_SAVES_H
#define PORT_SAVES_H

#ifdef __cplusplus
extern "C" {
#endif

/* ---- spec/saves.c --------------------------------------------------------- */
#define PORT_SAVE_SLOTS 32

/* The first 15 bytes are those of the Japanese version's record. */
typedef struct SavedGame {
    unsigned char  easy;            /* never set: PAL has no Easy mode         */
    unsigned char  level;           /* the one to start at; 0 = free slot      */
    unsigned short total;
    unsigned char  lives, orbs, bullets, phoenixHands, phartHeads, universeEnemas;
    unsigned char  superWillies, powerups, icons1970, swirlyQTotal, bossHP;
    unsigned char  levelsDone;
    unsigned int   order;           /* the highest is the newest               */
    unsigned int   checksum;
} SavedGame;

int  port_saves_on(void);                       /* 0 in a scripted test run    */
const SavedGame *port_saves_get(int slot);      /* 0 = nothing saved there     */
int  port_saves_newest(void);                   /* -1 = none                   */
int  port_saves_step(int slot, int by);         /* next used slot, going round */
int  port_saves_put(int slot, SavedGame *game); /* slot -1 = a free one, or else
                                                   the oldest; -1 = failed     */
int  port_saves_erase(int slot);                /* 0 = failed                  */

/* ---- cxx/extra/load_game.cc ----------------------------------------------- */
void port_saves_start(int slot);                /* goes on with it; -1 = a new game */

/* ---- spec/native_art.c ---------------------------------------------------- */
/* The menu level has six stages. The page is a seventh: the sound page, with
 * other lettering. */
#define PORT_LOAD_PAGE 7

/* Sprites that are not on the disc. */
enum {
    PORT_SPR_LOAD_GAME = 0x7F0A0000,    /* on the title page's fourth button   */
    PORT_SPR_LOAD_GAME_TITLE,
    PORT_SPR_LOAD,
    PORT_SPR_ERASE,
    PORT_SPR_PASSWORD,
    PORT_SPR_NOT_USED,
    PORT_SPR_SAVED,
    PORT_SPR_DIGITS,
    PORT_SPR_WORLD                      /* + level: its loading picture, small */
};

void *port_art_table(void);                             /* for SetSpriteTables */
int   port_art_make(unsigned int id);                   /* 0 = failed          */
void  port_load_page_header(unsigned char *header);     /* adds the stage      */
unsigned short port_load_page_sector(unsigned short sector);
void  port_load_page_edit(unsigned short sector, unsigned char *map);

#ifdef __cplusplus
}
#endif

#endif /* PORT_SAVES_H */
