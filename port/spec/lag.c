/* lag.c  --  how long from a button to the picture (see lag.h). */
#include <stdlib.h>

#include "lag.h"
#include "port_runtime.h"

#if defined(PORT_HAVE_SDL2)
#include <SDL2/SDL.h>

#define PRESSES 10

enum { NOTHING, PRESSED, STEPPED, SEEN };
enum { STEP, FIRST, WHOLE, PARTS };

static int s_at;                    /* how far the press that is followed has come */
static unsigned s_when;
static int s_next;                  /* the step after it has begun */
static unsigned s_time[PARTS][PRESSES];
static int s_count, s_all;

static int level(void) {
    static int on = -1;
    if (on < 0) {
        const char *env = getenv("PORT_LOG_LAG");
        on = env ? atoi(env) : 0;
    }
    return on;
}

int lag_waits(void) { return level() > 1; }

static int compare(const void *a, const void *b) {
    unsigned x = *(const unsigned *)a, y = *(const unsigned *)b;
    return x < y ? -1 : x > y;
}

static void log_all(void) {
    int i;
    for (i = 0; i < PARTS; i++) qsort(s_time[i], PRESSES, sizeof(unsigned), compare);
    port_log("lag, least/middle/most ms: step %u/%u/%u, first %u/%u/%u, whole %u/%u/%u",
             s_time[STEP][0], s_time[STEP][PRESSES / 2], s_time[STEP][PRESSES - 1],
             s_time[FIRST][0], s_time[FIRST][PRESSES / 2], s_time[FIRST][PRESSES - 1],
             s_time[WHOLE][0], s_time[WHOLE][PRESSES / 2], s_time[WHOLE][PRESSES - 1]);
}

void lag_pressed(unsigned when) {
    if (!level() || s_at != NOTHING) return;
    s_when = when;
    s_at = PRESSED;
}

void lag_step(void) {
    if (s_at == PRESSED) {
        s_time[STEP][s_count] = SDL_GetTicks() - s_when;
        s_at = STEPPED;
        s_next = 0;
    } else if (s_at != NOTHING) s_next = 1;
}

void lag_whole(void) { s_all = 1; }

void lag_shown(float part) {
    unsigned now;
    if (s_all) part = 1;
    s_all = 0;
    if (s_at < STEPPED) return;
    now = SDL_GetTicks() - s_when;
    if (s_at == STEPPED && (part > 0 || s_next)) {
        s_time[FIRST][s_count] = now;
        s_at = SEEN;
    }
    /* The next step's pictures start from the whole of this one. */
    if (s_at == SEEN && (part > 0.99f || s_next)) {
        s_time[WHOLE][s_count] = now;
        s_at = NOTHING;
        if (++s_count == PRESSES) {
            log_all();
            s_count = 0;
        }
    }
}
#else
void lag_pressed(unsigned when) { (void)when; }
void lag_step(void) {}
int  lag_waits(void) { return 0; }
void lag_whole(void) {}
void lag_shown(float part) { (void)part; }
#endif
