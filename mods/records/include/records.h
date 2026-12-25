/* records.h  --  what was done in each stage, and the best of it. */
#ifndef MOD_RECORDS_H
#define MOD_RECORDS_H

/* The order is that of the file; add new ones at the end of the list. */
#define RECORDS_COUNTS(X) \
    X(steps)     /* 50 a second, without pauses */ \
    X(deaths) X(jumps) X(bounces) X(hurts) X(clayballs) X(enemies) X(shots) X(secrets) \
    X(distance)  /* in pixels */

typedef struct Counts {
#define X(name) unsigned name;
    RECORDS_COUNTS(X)
#undef X
} Counts;

enum { RECORDS_LEVELS = 32, RECORDS_STAGES = 16 };
typedef struct StageRecord {
    unsigned started, finished;
    Counts all;                         /* every visit together */
    unsigned chain;                     /* the most bounces in a row */
    unsigned official;                  /* finished with everything as in the original */
} StageRecord;

/* The best of the same kind of game and under the same rules (EvilMod.rule): with a double
 * jump, say, a stage takes less. "klassic", "reskullpted" or "custom", and the rules after it. */
typedef struct BestRecord {
    int level, stage;
    char rules[96];
    unsigned finished;
    Counts quickest;                    /* the whole of that visit */
    unsigned leastDeaths;               /* maybe of another one    */
} BestRecord;

/* A game from its start to where it is now. It goes on with the saved game of that order,
 * also with what was played after saving and then lost. */
typedef struct GameRecord {
    unsigned order;                     /* of the saved game; 0 = not saved yet */
    char rules[96];
    unsigned whole;                     /* from the first level on      */
    unsigned mixed, code;               /* the rules changed; a cheat code was used */
    unsigned score;                     /* when finished                */
    Counts all;
} GameRecord;

const StageRecord *records_of(int level, int stage);    /* 0 = there is no such stage */
const BestRecord *records_best(int level, int stage, const char *rules);     /* or 0 */
const Counts *records_now(void);                        /* of the present visit       */

void records_time(char *out, unsigned size, unsigned steps);      /* 1:02.34 */
const char *records_key(void);              /* what the present visit would be kept under; known after its first step */
/* Called when the present run is the quickest so far, with what it is kept under. */
extern void (*g_recordsBest)(int level, int stage, const char *rules);

#endif
