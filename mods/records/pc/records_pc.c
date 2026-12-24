/* records_pc.c  --  counts, and keeps the file (see ../README.md). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "evil.h"
#include "port_runtime.h"
#include "records.h"

#define VERSION 1
#define FAR     40                      /* pixels in a step: he was put there */

static int s_on = 1;
static StageRecord s_records[RECORDS_LEVELS][RECORDS_STAGES];
static Counts s_now;
static StageRecord *s_stage;            /* the one that is played */
static int s_level, s_number;
static int s_x, s_y, s_placed;
static unsigned s_chain;
static char s_path[1100];

static StageRecord *find(int level, int stage) {
    if (level < 0 || level >= RECORDS_LEVELS || stage < 0 || stage >= RECORDS_STAGES) return 0;
    return &s_records[level][stage];
}
const StageRecord *records_of(int level, int stage) { return find(level, stage); }
const Counts *records_now(void) { return &s_now; }

/* ---- the file ------------------------------------------------------------- *
 * Lines of words: stage LEVEL STAGE, then a name and a number each time. A name
 * that is not known is left out, one that is missing stays 0. */
static void read_counts(Counts *c, const char *name, unsigned value) {
#define X(field) if (!strcmp(name, #field)) c->field = value;
    RECORDS_COUNTS(X)
#undef X
}

static void read_line(char *line) {
    char *word = strtok(line, " \n"), *number;
    StageRecord *r;
    int level, stage;
    if (!word || strcmp(word, "stage")) return;
    word = strtok(0, " \n");
    number = strtok(0, " \n");
    if (!word || !number) return;
    level = atoi(word);
    stage = atoi(number);
    if (!(r = find(level, stage))) return;
    while ((word = strtok(0, " \n")) && (number = strtok(0, " \n"))) {
        unsigned value = strtoul(number, 0, 10);
        if (!strcmp(word, "started")) r->started = value;
        else if (!strcmp(word, "finished")) r->finished = value;
        else if (!strcmp(word, "least_deaths")) r->leastDeaths = value;
        else if (!strcmp(word, "chain")) r->chain = value;
        else if (!strncmp(word, "best_", 5)) read_counts(&r->best, word + 5, value);
        else read_counts(&r->all, word, value);
    }
}

static void load(void) {
    char line[1024];
    int version = 0;
    FILE *f = fopen(s_path, "r");
    if (!f) return;
    if (!fgets(line, sizeof(line), f) || sscanf(line, "skullmonkeys records %d", &version) != 1 || version > VERSION) {
        port_log("records: %s is not of this version, and is left alone", s_path);
        s_path[0] = 0;
    } else while (fgets(line, sizeof(line), f)) read_line(line);
    fclose(f);
}

static void write_counts(FILE *f, const char *before, const Counts *c) {
#define X(field) if (c->field) fprintf(f, " %s" #field " %u", before, c->field);
    RECORDS_COUNTS(X)
#undef X
}

static void save(void) {
    char other[1200];
    int level, stage, bad;
    FILE *f;
    if (!s_path[0]) return;
    snprintf(other, sizeof(other), "%s.new", s_path);
    if (!(f = fopen(other, "w"))) {
        port_log("records: cannot write %s", other);
        return;
    }
    fprintf(f, "skullmonkeys records %d\n", VERSION);
    for (level = 0; level < RECORDS_LEVELS; level++) {
        for (stage = 0; stage < RECORDS_STAGES; stage++) {
            const StageRecord *r = &s_records[level][stage];
            if (!r->started) continue;
            fprintf(f, "stage %d %d started %u finished %u least_deaths %u chain %u", level, stage,
                    r->started, r->finished, r->leastDeaths, r->chain);
            write_counts(f, "", &r->all);
            write_counts(f, "best_", &r->best);
            fputc('\n', f);
        }
    }
    bad = ferror(f);
    if (fclose(f)) bad = 1;
    if (!bad) {
#ifdef _WIN32
        remove(s_path);
#endif
        bad = rename(other, s_path) != 0;
    }
    if (bad) port_log("records: cannot write %s", s_path);
}

/* Where: beside the settings. A test has none, unless PORT_RECORDS names a file. */
static void find_file(void) {
    static int done;
    const char *env = getenv("PORT_RECORDS");
    if (done) return;
    done = 1;
    if (env) snprintf(s_path, sizeof(s_path), "%s", env);
    else if (!host_options_scripted() && host_options_dir()[0])
        snprintf(s_path, sizeof(s_path), "%sskullmonkeys.records", host_options_dir());
    if (s_path[0]) load();
}

/* ---- counting -------------------------------------------------------------- */
static void leave(int finished) {
    StageRecord *r = s_stage;
    if (!r) return;
#define X(field) r->all.field += s_now.field;
    RECORDS_COUNTS(X)
#undef X
    if (finished) {
        if (!r->finished || s_now.deaths < r->leastDeaths) r->leastDeaths = s_now.deaths;
        if (!r->best.steps || s_now.steps < r->best.steps) r->best = s_now;
        r->finished++;
    }
    port_log("records: level %d stage %d %s: %u.%02u s, %u deaths, %u jumps, %u clayballs, %u enemies", s_level, s_number,
             finished ? "finished" : "left", s_now.steps / 50, s_now.steps % 50 * 2, s_now.deaths, s_now.jumps,
             s_now.clayballs, s_now.enemies);
    s_stage = 0;
    save();
}

static void start(const EvilEvent *e) {
    s_placed = 0;
    s_chain = 0;
    if (e->again && s_stage) return;            /* after a death: the same visit */
    leave(0);
    memset(&s_now, 0, sizeof(s_now));
    if (!s_on) return;
    find_file();
    s_level = e->kind;
    s_number = e->count;
    if ((s_stage = find(s_level, s_number))) s_stage->started++;
}

static int apart(int a, int b) { return a > b ? a - b : b - a; }

static void step(const EvilEvent *e) {
    s_now.steps++;
    if (s_placed && apart(e->x, s_x) < FAR && apart(e->y, s_y) < FAR) s_now.distance += apart(e->x, s_x);
    s_x = e->x;
    s_y = e->y;
    s_placed = 1;
}

static void event(const EvilEvent *e) {
    if (e->what == EVIL_STAGE_START) start(e);
    if (!s_stage) return;
    switch (e->what) {
    case EVIL_STAGE_LEFT: leave(!e->again); break;
    case EVIL_STEP: step(e); break;
    case EVIL_DIED: s_now.deaths++; break;
    case EVIL_JUMP: s_now.jumps++; break;
    case EVIL_HURT: s_now.hurts++; break;
    case EVIL_SECRET: s_now.secrets++; break;
    case EVIL_ENEMY_BEATEN: s_now.enemies++; break;
    case EVIL_PICKUP: if (e->kind == EVIL_CLAYBALL) s_now.clayballs += e->count; break;
    case EVIL_USED: if (e->kind == EVIL_BULLET) s_now.shots++; break;
    case EVIL_LAND: s_chain = 0; break;
    case EVIL_BOUNCE:
        s_now.bounces++;
        if (++s_chain > s_stage->chain) s_stage->chain = s_chain;
        break;
    default: break;
    }
}

static void quit(void) { leave(0); }

static const PortSetting k_settings[] = {
    { "records", &s_on, 0, 1, "count what happens in each stage, in skullmonkeys.records beside this file",
      SETTING_GAME, "RECORDS", "COUNTS TIME, DEATHS, JUMPS AND MORE FOR EACH STAGE" },
};
const EvilMod evil_records = {
    .name = "records", .settings = k_settings, .settingCount = 1, .event = event, .quit = quit,
};
