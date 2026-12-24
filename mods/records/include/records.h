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
    Counts best;                        /* the quickest finished one; steps 0 = none */
    unsigned leastDeaths;               /* of the finished ones */
    unsigned chain;                     /* the most bounces in a row */
} StageRecord;

const StageRecord *records_of(int level, int stage);    /* 0 = there is no such stage */
const Counts *records_now(void);                        /* of the present visit       */

#endif
