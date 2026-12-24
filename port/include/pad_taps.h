/* =============================================================================
 * pad_taps.h  --  no press of a button gets lost between two steps
 * =============================================================================
 * The game looks at the pad once a step, 20 ms, and takes a button that is down
 * now and was not before as pressed. A tap that is over before the next look
 * would not be seen, nor a button that was let go and pressed again.
 *
 * So the changes in between are noted as they come. A tap counts as down for one
 * step. A new press of a button that the game still has as down is shown as up
 * for one step and as down in the next.
 * ========================================================================== */
#ifndef PAD_TAPS_H
#define PAD_TAPS_H

typedef struct PadTaps {
    unsigned live;                      /* what is down, after the last change      */
    unsigned pressed;                   /* went down since the last step            */
    unsigned owed;                      /* pressed again: down in the next step     */
    unsigned shown;                     /* what the game was given                  */
} PadTaps;

static inline void pad_taps_change(PadTaps *t, unsigned live) {
    t->pressed |= live & ~t->live;
    t->live = live;
}

static inline void pad_taps_forget(PadTaps *t) { t->live = t->pressed = t->owed = 0; }

/* One of two opposite ways that is over does not count against one that is held. */
static inline unsigned pad_taps_against(unsigned taps, unsigned live, unsigned a, unsigned b) {
    if (live & a) taps &= ~b;
    if (live & b) taps &= ~a;
    return taps;
}

/* What to give the game in this step, when `live` is down. */
static inline unsigned pad_taps_step(PadTaps *t, unsigned live) {
    unsigned again, taps;
    pad_taps_change(t, live);
    again = t->pressed & t->shown;
    taps = t->pressed | t->owed;
    taps = pad_taps_against(taps, live, 0x1000, 0x4000);        /* up, down */
    taps = pad_taps_against(taps, live, 0x8000, 0x2000);        /* left, right */
    t->shown = (live | taps) & ~again;
    t->owed = again;
    t->pressed = 0;
    return t->shown;
}

#endif
