/* records_pc.c  --  counts, and keeps the file (see ../README.md). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "evil.h"
#include "port_runtime.h"
#include "records.h"
#include "title.h"

#define VERSION 2
#define FAR     40                      /* pixels in a step: he was put there */

static int s_on = 1, s_pageOn = 1;
static StageRecord s_records[RECORDS_LEVELS][RECORDS_STAGES];
static BestRecord s_best[1024];
static int s_bestCount;
static Counts s_now;
static char s_rules[96];                /* since the visit began       */
static int s_mixed, s_code;             /* they changed; a code was used */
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

static BestRecord *find_best(int level, int stage, const char *rules, int make) {
    BestRecord *b;
    int i;
    for (i = 0; i < s_bestCount; i++) {
        b = &s_best[i];
        if (b->level == level && b->stage == stage && !strcmp(b->rules, rules)) return b;
    }
    if (!make || s_bestCount == sizeof(s_best) / sizeof(s_best[0]) || !find(level, stage)) return 0;
    b = &s_best[s_bestCount++];
    b->level = level;
    b->stage = stage;
    snprintf(b->rules, sizeof(b->rules), "%s", rules);
    return b;
}
const BestRecord *records_best(int level, int stage, const char *rules) { return find_best(level, stage, rules, 0); }

/* ---- the file ------------------------------------------------------------- *
 * Lines of words: stage LEVEL STAGE or best LEVEL STAGE RULES, then a name and a number
 * each time. A name that is not known is left out, one that is missing stays 0. Version 1
 * did not know under which rules its best ones were played: they are left out too. */
static void read_counts(Counts *c, const char *name, unsigned value) {
#define X(field) if (!strcmp(name, #field)) c->field = value;
    RECORDS_COUNTS(X)
#undef X
}

static void read_line(char *line) {
    char *word = strtok(line, " \n"), *number;
    StageRecord *r;
    BestRecord *b = 0;
    int level, stage, best;
    if (!word || ((best = strcmp(word, "stage")) && strcmp(word, "best"))) return;
    word = strtok(0, " \n");
    number = strtok(0, " \n");
    if (!word || !number) return;
    level = atoi(word);
    stage = atoi(number);
    if (!(r = find(level, stage))) return;
    if (best && (!(word = strtok(0, " \n")) || !(b = find_best(level, stage, word, 1)))) return;
    while ((word = strtok(0, " \n")) && (number = strtok(0, " \n"))) {
        unsigned value = strtoul(number, 0, 10);
        if (b) {
            if (!strcmp(word, "finished")) b->finished = value;
            else if (!strcmp(word, "least_deaths")) b->leastDeaths = value;
            else read_counts(&b->quickest, word, value);
        } else if (!strcmp(word, "started")) r->started = value;
        else if (!strcmp(word, "finished")) r->finished = value;
        else if (!strcmp(word, "chain")) r->chain = value;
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

static void write_counts(FILE *f, const Counts *c) {
#define X(field) if (c->field) fprintf(f, " " #field " %u", c->field);
    RECORDS_COUNTS(X)
#undef X
}

static void save(void) {
    char other[1200];
    int level, stage, bad, i;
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
            fprintf(f, "stage %d %d started %u finished %u chain %u", level, stage, r->started, r->finished, r->chain);
            write_counts(f, &r->all);
            fputc('\n', f);
        }
    }
    for (i = 0; i < s_bestCount; i++) {
        const BestRecord *b = &s_best[i];
        if (!b->finished) continue;
        fprintf(f, "best %d %d %s finished %u least_deaths %u", b->level, b->stage, b->rules, b->finished, b->leastDeaths);
        write_counts(f, &b->quickest);
        fputc('\n', f);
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

static BestRecord s_before;             /* the best until now, for the page */

/* ---- counting -------------------------------------------------------------- */
static void leave(int finished) {
    StageRecord *r = s_stage;
    if (!r) return;
#define X(field) r->all.field += s_now.field;
    RECORDS_COUNTS(X)
#undef X
    if (finished) {
        BestRecord *b = s_mixed || s_code ? 0 : find_best(s_level, s_number, s_rules, 1);
        s_before = b ? *b : (BestRecord){ 0 };
        r->finished++;
        if (b) {
            if (!b->finished || s_now.deaths < b->leastDeaths) b->leastDeaths = s_now.deaths;
            if (!b->finished || s_now.steps < b->quickest.steps) b->quickest = s_now;
            b->finished++;
        }
    }
    port_log("records: level %d stage %d %s: %u.%02u s, %u deaths, %u jumps, %u clayballs, %u enemies", s_level, s_number,
             finished ? "finished" : "left", s_now.steps / 50, s_now.steps % 50 * 2, s_now.deaths, s_now.jumps,
             s_now.clayballs, s_now.enemies);
    s_stage = 0;
    save();
}

static int s_page;                      /* steps that the page has been there, or 0 */
static int s_goOn;

static void start(const EvilEvent *e) {
    s_placed = 0;
    s_chain = 0;
    if (e->again && s_stage) return;            /* after a death: the same visit */
    leave(0);
    memset(&s_now, 0, sizeof(s_now));
    s_mixed = s_code = s_page = 0;
    if (!s_on) return;
    find_file();
    s_level = e->kind;
    s_number = e->count;
    if ((s_stage = find(s_level, s_number))) s_stage->started++;
}

static int apart(int a, int b) { return a > b ? a - b : b - a; }

static void step(const EvilEvent *e) {
    char rules[sizeof(s_rules)];
    evil_rules(rules, sizeof(rules));
    if (!s_now.steps++) strcpy(s_rules, rules);
    else if (strcmp(s_rules, rules)) s_mixed = 1;
    if (s_placed && apart(e->x, s_x) < FAR && apart(e->y, s_y) < FAR) s_now.distance += apart(e->x, s_x);
    s_x = e->x;
    s_y = e->y;
    s_placed = 1;
}

static void event(const EvilEvent *e) {
    if (e->what == EVIL_STAGE_LEFT) s_page = 0;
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
    case EVIL_CODE: s_code = 1; break;
    case EVIL_BOUNCE:
        s_now.bounces++;
        if (++s_chain > s_stage->chain) s_stage->chain = s_chain;
        break;
    default: break;
    }
}

static void quit(void) { leave(0); }

/* ---- the page at the end of a stage ----------------------------------------- */
enum { SOON = 15, BUTTONS = 0x8F0 };     /* steps in which no button counts; Start and the four */

static int hold(unsigned pressed) {
    if (!s_page) {
        if (!s_stage || !s_pageOn || (host_options_scripted() && !getenv("PORT_RECORDS"))) return 0;
        leave(1);
        s_goOn = 0;
    }
    s_page++;
    /* A step later, or the game would take the same button. */
    if (s_goOn) return 0;
    if (s_page > SOON && pressed & BUTTONS) s_goOn = 1;
    return 1;
}

static void time_text(char *out, unsigned size, unsigned steps) {
    snprintf(out, size, "%u:%02u.%02u", steps / 3000, steps / 50 % 60, steps % 50 * 2);
}
static void name_text(char *out, unsigned size, int level, int stage) {
    int i;
    snprintf(out, size, "LEVEL %d, PART %d", level, stage);
    for (i = 0; i < g_titleLevelCount; i++) {
        const TitleLevel *l = &g_titleLevels[i];
        if (l->number != level) continue;
        if (l->bonus && stage == l->parts) snprintf(out, size, "%s, BONUS", l->name);
        else if (l->parts > 1) snprintf(out, size, "%s, PART %d", l->name, stage);
        else snprintf(out, size, "%s", l->name);
    }
}

static void draw(void) {
    enum { ROWS = 6 };
    TitlePage p;
    char text[96], was[48];
    const char *note = 0;
    int x, value, best, line, first = !s_before.finished;
    if (!s_page || !port_title_page_begin(&p)) return;
    x = p.x;
    value = x + port_title_page_width("CLAYBALLS") + 16;
    best = value + port_title_page_width("00:00.00") + 16;
    line = (p.h - ROWS * p.row) / 3;
    name_text(text, sizeof(text), s_level, s_number);
    port_title_page_text(x, line, text, 1);
    line += p.row * 2;

    port_title_page_text(x, line, "TIME", 0.7f);
    time_text(text, sizeof(text), s_now.steps);
    port_title_page_text(value, line, text, 1);
    if (!first) {
        time_text(was, sizeof(was), s_before.quickest.steps);
        snprintf(text, sizeof(text), s_now.steps < s_before.quickest.steps ? "BEATS %s" : "BEST %s", was);
        port_title_page_text(best, line, text, s_now.steps < s_before.quickest.steps ? 1 : 0.7f);
    }
    line += p.row;
    port_title_page_text(x, line, "DEATHS", 0.7f);
    snprintf(text, sizeof(text), "%u", s_now.deaths);
    port_title_page_text(value, line, text, 1);
    if (!first) {
        snprintf(text, sizeof(text), s_now.deaths < s_before.leastDeaths ? "BEATS %u" : "BEST %u", s_before.leastDeaths);
        port_title_page_text(best, line, text, s_now.deaths < s_before.leastDeaths ? 1 : 0.7f);
    }
    line += p.row;
#define ROW(name, field) \
    port_title_page_text(x, line, name, 0.7f); \
    snprintf(text, sizeof(text), "%u", s_now.field); \
    port_title_page_text(value, line, text, 1); \
    line += p.row;
    ROW("CLAYBALLS", clayballs)
    ROW("ENEMIES", enemies)
    if (s_now.secrets) { ROW("SECRETS", secrets) }
#undef ROW
    if (s_code) note = "A CODE WAS USED, SO THIS IS NOT COMPARED";
    else if (s_mixed) note = "OPTIONS WERE CHANGED, SO THIS IS NOT COMPARED";
    else if (first) note = "FINISHED FOR THE FIRST TIME WITH THESE OPTIONS";
    if (note) port_title_page_note(x, line + p.row / 2, note, p.w - 2 * x);
    if (s_page > SOON) port_title_page_text(x, p.h - p.row * 2, "ANY BUTTON GOES ON", 0.7f);
    port_title_page_end();
}

/* In Level Select: with the options as they are now. */
static void level_note(int level, int part, char *out, unsigned size) {
    char rules[sizeof(s_rules)], time[32];
    const BestRecord *b;
    if (!s_on) return;
    find_file();
    evil_rules(rules, sizeof(rules));
    if (!(b = records_best(level, part, rules)) || !b->finished) return;
    time_text(time, sizeof(time), b->quickest.steps);
    snprintf(out, size, "BEST TIME %s, FEWEST DEATHS %u", time, b->leastDeaths);
}
static void init(void) { g_titleNote = level_note; }

static const PortSetting k_settings[] = {
    { "records", &s_on, 0, 1, "count what happens in each stage, in skullmonkeys.records beside this file",
      SETTING_GAME, "RECORDS", "COUNTS TIME, DEATHS, JUMPS AND MORE FOR EACH STAGE" },
    { "records_page", &s_pageOn, 0, 1, "with records: show time, deaths and the best ones when a stage is finished",
      SETTING_GAME, "RESULTS PAGE", "WITH RECORDS: TIME, DEATHS AND THE BEST ONES AFTER EACH STAGE" },
};
const EvilMod evil_records = {
    .name = "records", .settings = k_settings, .settingCount = 2, .init = init, .event = event, .quit = quit,
    .hold = hold, .draw_over = draw,
};
