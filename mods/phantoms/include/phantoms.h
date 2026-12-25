/* =============================================================================
 * phantoms.h  --  white phantoms: his last seconds before a death, and messages
 * =============================================================================
 * Nothing in the game knows of them. The mod has no patches.py: it is told of each step, looks at how
 * Klaymen looks (replay_look, which only reads), and draws over the finished picture.
 *
 *   pc/phantoms_pc.c     when they are made and seen, the page to write a message
 *   pc/phantom_files.c   the marks, and the folder they are kept in
 *   pc/phantom_words.c   what a message can say
 *   pc/phantom_draw.c    makes his pictures white
 * ========================================================================== */
#ifndef MOD_PHANTOMS_H
#define MOD_PHANTOMS_H
#include "replay.h"

enum { PHANTOM_LOOKS = 200 };               /* steps before a death that are kept: 4 seconds */

/* What a message says: the player's own words, or if there are none, numbers in the lists of
 * phantom_words.c, where join 0 = the first half only. */
enum { MESSAGE_TEXT = 60 };
typedef struct Message { char text[MESSAGE_TEXT + 1]; int form, word, join, form2, word2; } Message;

typedef struct Mark {
    int level, stage, own;                  /* own: made here, not by a friend */
    int message;                            /* 0 = a death */
    Message says;
    int x, y;                               /* the stain: where he last stood before he died */
    ReplayLook *looks;                      /* a message has one */
    int count;
    int at, wait;                           /* the step that is shown, 0 = none; how long until it may begin again */
    int near;                               /* 0 to 16: a message comes and goes */
} Mark;

/* ---- phantom_files.c ---- */
extern Mark *g_marks;
extern int g_markCount;
void marks_load(void);                      /* once */
int  marks_add(const Mark *m);              /* copies it, and writes it; 0 = could not be kept */
void marks_remove(int i);

/* ---- phantom_words.c ---- */
enum { WORDS_FORM, WORDS_WORD, WORDS_JOIN };
int  words_count(int list);
void words_choice(char *out, unsigned size, int list, int i);       /* for the menu */
int  words_letter(int c);                   /* as it is kept, in capitals; 0 = there is none */
int  words_fit(const Message *m);           /* 0 = there is something in it that cannot be */
void words_say(const Message *m, char *out, unsigned size);

/* ---- phantom_draw.c ---- */
/* The cursor of the password page, the card of clay behind the game's own hints, and the bits of clay that
 * hop off Klaymen when he stands still for long: they mark where a message is. */
#define PHANTOM_CURSOR SPR_OPTION_PASSWORD_CURSOR
#define PHANTOM_BOX    0x88329285u          /* SQ_OBJECT_TEXT_BOX */
#define PHANTOM_MARK   SPR_KLAY_IDLE_NIPPLES
/* Not on the disc: blood on the ground, made here. frame: which of the shapes. */
#define PHANTOM_STAIN  1u
enum { STAIN_SHAPES = 4 };
void phantom_draw(const ReplayLook *look, float strength);
void stain_draw(int x, int y, int shape, float strength);
int  phantom_frame(unsigned sprite, unsigned clock);        /* of one of those three, which goes round */
/* In pixels of the window, between port_title_over_begin and _end. */
void phantom_put(unsigned sprite, int frame, int white, int flip, double x, double y, double unit, float strength);
/* Where a point of the level is in the window, how large a pixel of the game is, and the picture's edges.
 * 0 = there is no window. */
typedef struct PhantomPlace { double x, y, unit, left, top, right, bottom; } PhantomPlace;
int  phantom_place(double x, double y, PhantomPlace *to);

#endif
