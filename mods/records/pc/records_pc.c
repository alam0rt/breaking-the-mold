/* records_pc.c  --  counts, and keeps the file (see ../README.md). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "evil.h"
#include "port_runtime.h"
#include "port_saves.h"
#include "records.h"
#include "title.h"

#define VERSION 2
#define FAR     40                      /* pixels in a step: he was put there */

static int s_on = 1, s_pageOn = 1, s_timer;
static StageRecord s_records[RECORDS_LEVELS][RECORDS_STAGES];
static BestRecord s_best[1024];
static int s_bestCount;
static Counts s_now;
static char s_rules[96];                /* since the visit began       */
static int s_mixed, s_code;             /* they changed; a code was used */
static EvilPlay s_kind;                 /* of the game it belongs to    */
static char s_why[32];                  /* the first thing that made it no official run */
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
void (*g_recordsBest)(int level, int stage, const char *rules);
const Counts *records_now(void) { return &s_now; }

/* ---- whole games ---------------------------------------------------------- */
static GameRecord s_game;               /* the present one                     */
static int s_gameBegins;                /* its first stage is still to come     */
static GameRecord s_games[PORT_SAVE_SLOTS + 1];     /* of the saved ones; order 0 = free */
static GameRecord s_finished[256];      /* the oldest first                    */
static int s_finishedCount;
enum { SAVED_GAMES = PORT_SAVE_SLOTS + 1, MOST_FINISHED = sizeof(s_finished) / sizeof(s_finished[0]) };

static int is_saved(unsigned order) {
    int i;
    for (i = 0; i < PORT_SAVE_SLOTS; i++) {
        const SavedGame *g = port_saves_get(i);
        if (g && g->order == order) return 1;
    }
    return 0;
}
static GameRecord *find_game(unsigned order) {
    int i;
    for (i = 0; i < SAVED_GAMES; i++) if (order && s_games[i].order == order) return &s_games[i];
    return 0;
}
/* Beside its saved game. What belongs to one that is gone makes room. */
static void keep_game(void) {
    GameRecord *g = find_game(s_game.order);
    int i;
    if (!s_game.order) return;
    for (i = 0; i < SAVED_GAMES && !g; i++) if (!s_games[i].order || !is_saved(s_games[i].order)) g = &s_games[i];
    if (g) *g = s_game;
}
static int compared(const GameRecord *g) { return g->whole && !g->mixed && !g->code; }
/* The best of each among the finished ones; 0 = there is none under these rules. */
static int best_game(const char *rules, unsigned *steps, unsigned *deaths, unsigned *score) {
    int i, n = 0;
    for (i = 0; i < s_finishedCount; i++) {
        const GameRecord *g = &s_finished[i];
        if (!compared(g) || strcmp(g->rules, rules)) continue;
        if (!n || g->all.steps < *steps) *steps = g->all.steps;
        if (!n || g->all.deaths < *deaths) *deaths = g->all.deaths;
        if (!n || g->score > *score) *score = g->score;
        n++;
    }
    return n;
}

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
 * each time. The same for game ORDER RULES, which goes with a saved game, and finished SCORE
 * RULES. A name that is not known is left out, one that is missing stays 0. Version 1
 * did not know under which rules its best ones were played: they are left out too. */
static void read_counts(Counts *c, const char *name, unsigned value) {
#define X(field) if (!strcmp(name, #field)) c->field = value;
    RECORDS_COUNTS(X)
#undef X
}

static void write_counts(FILE *f, const Counts *c) {
#define X(field) if (c->field) fprintf(f, " " #field " %u", c->field);
    RECORDS_COUNTS(X)
#undef X
}

static void read_game(GameRecord *g, const char *rules) {
    char *word, *number;
    snprintf(g->rules, sizeof(g->rules), "%s", rules);
    while ((word = strtok(0, " \n")) && (number = strtok(0, " \n"))) {
        unsigned value = strtoul(number, 0, 10);
        if (!strcmp(word, "whole")) g->whole = value;
        else if (!strcmp(word, "mixed")) g->mixed = value;
        else if (!strcmp(word, "code")) g->code = value;
        else read_counts(&g->all, word, value);
    }
}
static void write_game(FILE *f, const char *what, unsigned number, const GameRecord *g) {
    fprintf(f, "%s %u %s whole %u mixed %u code %u", what, number, g->rules[0] ? g->rules : "original", g->whole, g->mixed, g->code);
    write_counts(f, &g->all);
    fputc('\n', f);
}

static void read_line(char *line) {
    char *word = strtok(line, " \n"), *number;
    StageRecord *r;
    BestRecord *b = 0;
    int level, stage, best;
    if (word && (!strcmp(word, "game") || !strcmp(word, "finished"))) {
        GameRecord g = { 0 };
        int i, done = word[0] == 'f';
        number = strtok(0, " \n");
        if (!number || !(word = strtok(0, " \n"))) return;
        read_game(&g, word);
        if (done) {
            g.score = strtoul(number, 0, 10);
            if (s_finishedCount < MOST_FINISHED) s_finished[s_finishedCount++] = g;
            return;
        }
        g.order = strtoul(number, 0, 10);
        for (i = 0; i < SAVED_GAMES; i++) if (!s_games[i].order) { s_games[i] = g; return; }
        return;
    }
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
        else if (!strcmp(word, "official")) r->official = value;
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
            if (r->official) fprintf(f, " official %u", r->official);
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
    for (i = 0; i < SAVED_GAMES; i++) if (s_games[i].order) write_game(f, "game", s_games[i].order, &s_games[i]);
    for (i = 0; i < s_finishedCount; i++) write_game(f, "finished", s_finished[i].score, &s_finished[i]);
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

/* What the results are kept under. Games from before there were kinds have the rules only. */
static const char *key(void) {
    static char out[128];
    const char *kind = s_kind == EVIL_PLAY_KLASSIC || (s_kind == EVIL_PLAY_CUSTOM && !s_why[0]) ? "klassic"
                       : s_kind == EVIL_PLAY_RESKULLPTED ? "reskullpted" : s_kind == EVIL_PLAY_CUSTOM ? "custom" : "";
    if (!*kind) return s_rules;
    if (!strcmp(kind, "klassic") || !strcmp(s_rules, "original")) return kind;
    snprintf(out, sizeof(out), "%s,%s", kind, s_rules);
    return out;
}

const char *records_key(void) { return key(); }

/* ---- counting -------------------------------------------------------------- */
static void not_official(const char *why) { if (!s_why[0]) snprintf(s_why, sizeof(s_why), "%s", why); }
/* What a code gave stays with him in the stages after it. */
static int official(void) {
    if (s_game.code) not_official("A CODE");
    return s_now.steps && !s_why[0];
}

static void leave(int finished) {
    StageRecord *r = s_stage;
    if (!r) return;
#define X(field) r->all.field += s_now.field; s_game.all.field += s_now.field;
    RECORDS_COUNTS(X)
#undef X
    if (s_code) s_game.code = 1;
    official();
    if (s_now.steps) {
        if (!s_game.rules[0]) snprintf(s_game.rules, sizeof(s_game.rules), "%s", key());
        if (s_mixed || strcmp(s_game.rules, key())) s_game.mixed = 1;
    }
    keep_game();
    if (finished) {
        BestRecord *b = s_mixed || s_code ? 0 : find_best(s_level, s_number, key(), 1);
        s_before = b ? *b : (BestRecord){ 0 };
        r->finished++;
        if (official()) r->official++;
        if (b) {
            if (!b->finished || s_now.deaths < b->leastDeaths) b->leastDeaths = s_now.deaths;
            if (!b->finished || s_now.steps < b->quickest.steps) {
                b->quickest = s_now;
                if (g_recordsBest) g_recordsBest(s_level, s_number, key());
            }
            b->finished++;
        }
    }
    port_log("records: level %d stage %d %s%s%s: %u.%02u s, %u deaths, %u jumps, %u clayballs, %u enemies", s_level, s_number,
             finished ? "finished" : "left", !finished ? "" : s_why[0] ? ", not official: " : ", official", finished ? s_why : "", s_now.steps / 50, s_now.steps % 50 * 2, s_now.deaths, s_now.jumps,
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
    s_why[0] = 0;
    if (!s_on) return;
    find_file();
    s_level = e->kind;
    s_kind = evil_play_kind();
    s_number = e->count;
    if (s_gameBegins) s_game.whole = s_level <= 2 && s_number == 1;     /* a new game leaves out level 1 */
    s_gameBegins = 0;
    if ((s_stage = find(s_level, s_number))) s_stage->started++;
}

static int apart(int a, int b) { return a > b ? a - b : b - a; }

static void step(const EvilEvent *e) {
    char rules[sizeof(s_rules)];
    const char *why = evil_unofficial();
    if (why) not_official(why);
    evil_rules(rules, sizeof(rules));
    if (!s_now.steps++) strcpy(s_rules, rules);
    else if (strcmp(s_rules, rules)) s_mixed = 1;
    if (s_placed && apart(e->x, s_x) < FAR && apart(e->y, s_y) < FAR) s_now.distance += apart(e->x, s_x);
    s_x = e->x;
    s_y = e->y;
    s_placed = 1;
}

static int s_whole;                     /* the page is about the whole game */
static GameRecord s_done;
static unsigned s_was[3];               /* the best before: steps, deaths, score */
static int s_hasBest;

static void game_event(const EvilEvent *e) {
    const GameRecord *g;
    leave(0);                           /* the stage that is played still belongs to the one before */
    s_whole = 0;
    if (!s_on) return;
    find_file();
    switch (e->what) {
    case EVIL_GAME_SAVED:
        s_game.order = (unsigned)e->count;
        keep_game();
        save();
        return;
    case EVIL_GAME_FINISHED:
        if (!s_game.all.steps) return;
        s_done = s_game;
        s_done.score = (unsigned)e->kind;
        s_hasBest = compared(&s_done) && best_game(s_done.rules, &s_was[0], &s_was[1], &s_was[2]);
        if (s_done.whole) {
            if (s_finishedCount == MOST_FINISHED) memmove(s_finished, s_finished + 1, sizeof(s_finished[0]) * --s_finishedCount);
            s_finished[s_finishedCount++] = s_done;
            save();
        }
        s_whole = 1;
        memset(&s_game, 0, sizeof(s_game));
        return;
    default:
        g = e->what == EVIL_GAME_LOADED ? find_game((unsigned)e->count) : 0;
        if (g) s_game = *g;
        else memset(&s_game, 0, sizeof(s_game));
        s_game.order = (unsigned)e->count;
        s_gameBegins = e->what == EVIL_GAME_NEW;
        return;
    }
}

static void event(const EvilEvent *e) {
    if (e->watched) return;
    if (e->what >= EVIL_GAME_NEW) {
        game_event(e);
        return;
    }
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
        if (s_stage && port_title_ends()) leave(1);     /* the menu has a page of its own there */
        if (port_title_ends()) return 0;
        if ((!s_stage && !s_whole) || !s_pageOn || (host_options_scripted() && !getenv("PORT_RECORDS"))) return 0;
        leave(1);
        s_goOn = 0;
    }
    s_page++;
    /* A step later, or the game would take the same button. */
    if (s_goOn) return 0;
    if (s_page > SOON && pressed & BUTTONS) s_goOn = 1;
    return 1;
}

void records_time(char *out, unsigned size, unsigned steps) {
    if (steps >= 180000) snprintf(out, size, "%u:%02u:%02u", steps / 180000, steps / 3000 % 60, steps / 50 % 60);
    else snprintf(out, size, "%u:%02u.%02u", steps / 3000, steps / 50 % 60, steps % 50 * 2);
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

/* One line: what, how much, and the best before it or 0. */
static void row(const TitlePage *p, int *line, const char *name, const char *value, const char *best, int beaten) {
    int at = p->x + port_title_page_width("CLAYBALLS") + 16;
    char text[64];
    port_title_page_text(p->x, *line, name, 0.7f);
    port_title_page_text(at, *line, value, 1);
    if (best) {
        snprintf(text, sizeof(text), "%s %s", beaten ? "BEATS" : "BEST", best);
        port_title_page_text(at + port_title_page_width("00:00.00") + 16, *line, text, beaten ? 1 : 0.7f);
    }
    *line += p->row;
}
static void number_row(const TitlePage *p, int *line, const char *name, unsigned value, const unsigned *best, int beaten) {
    char text[16], was[16];
    snprintf(text, sizeof(text), "%u", value);
    if (best) snprintf(was, sizeof(was), "%u", *best);
    row(p, line, name, text, best ? was : 0, beaten);
}
static void time_row(const TitlePage *p, int *line, unsigned steps, const unsigned *best) {
    char text[16], was[16];
    records_time(text, sizeof(text), steps);
    if (best) records_time(was, sizeof(was), *best);
    row(p, line, "TIME", text, best ? was : 0, best && steps < *best);
}

static void draw_results(const TitlePage *page) {
    enum { ROWS = 8 };
    TitlePage p = *page;
    char title[96];
    const char *note = 0;
    const Counts *c = s_whole ? &s_done.all : &s_now;
    int line, best = s_whole ? s_hasBest : s_before.finished != 0;
    int code = s_whole ? s_done.code : s_code, mixed = s_whole ? s_done.mixed : s_mixed;
    unsigned steps = s_whole ? s_was[0] : s_before.quickest.steps, deaths = s_whole ? s_was[1] : s_before.leastDeaths;
    line = (p.h - ROWS * p.row) / 3;
    if (s_whole) snprintf(title, sizeof(title), "THE WHOLE GAME");
    else name_text(title, sizeof(title), s_level, s_number);
    port_title_page_text(p.x, line, title, 1);
    line += p.row * 2;

    time_row(&p, &line, c->steps, best ? &steps : 0);
    number_row(&p, &line, "DEATHS", c->deaths, best ? &deaths : 0, c->deaths < deaths);
    if (s_whole) number_row(&p, &line, "SCORE", s_done.score, best ? &s_was[2] : 0, s_done.score > s_was[2]);
    number_row(&p, &line, "CLAYBALLS", c->clayballs, 0, 0);
    number_row(&p, &line, "ENEMIES", c->enemies, 0, 0);
    if (!s_whole && c->secrets) number_row(&p, &line, "SECRETS", c->secrets, 0, 0);

    if (s_whole && !s_done.whole) note = "NOT PLAYED FROM THE START, SO THIS IS NOT COMPARED";
    else if (code) note = "A CODE WAS USED, SO THIS IS NOT COMPARED";
    else if (mixed) note = "OPTIONS WERE CHANGED, SO THIS IS NOT COMPARED";
    else if (!best) note = "FINISHED FOR THE FIRST TIME WITH THESE OPTIONS";
    if (!s_whole) {
        if (s_kind == EVIL_PLAY_RESKULLPTED) snprintf(title, sizeof(title), "RESKULLPTED");
        else if (s_why[0]) snprintf(title, sizeof(title), "NOT AN OFFICIAL RUN: %s", s_why);
        else snprintf(title, sizeof(title), "OFFICIAL RUN");
        port_title_page_text(p.x, line, title, s_why[0] ? 0.7f : 1);
        line += p.row;
    }
    if (note) port_title_page_note(p.x, line + p.row / 2, note, p.w - 2 * p.x);
}
/* While he plays: the time so far, between the two counters at the top. */
static void draw_timer(void) {
    TitlePage p;
    char text[32];
    if (!s_timer || !s_stage || s_page || g_titlePaused || !port_title_over_begin(&p)) return;
    records_time(text, sizeof(text), s_now.steps);
    port_title_page_text((p.w - port_title_page_width("0:00.00")) / 2, p.row * 3 / 2, text, 1);
    port_title_page_end();
}
static void draw(void) {
    TitlePage p;
    draw_timer();
    if (!s_page || !port_title_page_begin(&p)) return;
    draw_results(&p);
    if (s_page > SOON) port_title_page_text(p.x, p.h - p.row * 2, "ANY BUTTON GOES ON", 0.7f);
    port_title_page_end();
}

/* ---- the Hall of Records --------------------------------------------------- */
/* What a key says: the kind, and the rules in the player's words. */
static EvilPlay kind_of(const char *rules, char *out, size_t size) {
    static const struct { const char *word; EvilPlay kind; } k[] = {
        { "klassic", EVIL_PLAY_KLASSIC }, { "reskullpted", EVIL_PLAY_RESKULLPTED }, { "custom", EVIL_PLAY_CUSTOM } };
    EvilPlay kind = EVIL_PLAY_OWN;
    size_t i, n;
    for (i = 0; i < 3; i++) {
        n = strlen(k[i].word);
        if (strncmp(rules, k[i].word, n) || (rules[n] && rules[n] != ',')) continue;
        kind = k[i].kind;
        rules += n + (rules[n] == ',');
        break;
    }
    if (!strcmp(rules, "original")) rules = "";
    for (n = 0; *rules && n + 3 < size; rules++) {
        out[n++] = *rules == '-' || *rules == '+' ? ' ' : *rules >= 'a' && *rules <= 'z' ? (char)(*rules - 32) : *rules;
        if (*rules == ',') out[n++] = ' ';
    }
    out[n] = 0;
    return kind;
}
static void hall_row(TitleHall *row, const char *rules, const Counts *c) {
    char words[96];
    size_t n = strlen(row->detail);
    row->kind = kind_of(rules, words, sizeof(words));
    records_time(row->time, sizeof(row->time), c->steps);
    row->deaths = c->deaths;
    snprintf(row->detail + n, sizeof(row->detail) - n, "CLAY %u, ENEMIES %u%s%s", c->clayballs, c->enemies, words[0] ? ". " : "", words);
}
/* Whole games first, then the levels in the order of the game, each quickest first. */
static int hall(int i, TitleHall *row) {
    static const GameRecord *games[MOST_FINISHED];
    static const BestRecord *best[sizeof(s_best) / sizeof(s_best[0])];
    static int gameCount, bestCount;
    int j, k, level, part;
    if (!i) {
        find_file();
        gameCount = bestCount = 0;
        for (j = 0; j < s_finishedCount; j++) {
            if (!compared(&s_finished[j])) continue;
            for (k = gameCount++; k && games[k - 1]->all.steps > s_finished[j].all.steps; k--) games[k] = games[k - 1];
            games[k] = &s_finished[j];
        }
        for (level = 0; level < g_titleLevelCount; level++) for (part = 1; part <= g_titleLevels[level].parts; part++) {
            int from = bestCount;
            for (j = 0; j < s_bestCount; j++) {
                const BestRecord *b = &s_best[j];
                if (b->level != g_titleLevels[level].number || b->stage != part || !b->finished) continue;
                for (k = bestCount++; k > from && best[k - 1]->quickest.steps > b->quickest.steps; k--) best[k] = best[k - 1];
                best[k] = b;
            }
        }
    }
    memset(row, 0, sizeof(*row));
    if (i < gameCount) {
        snprintf(row->name, sizeof(row->name), "THE WHOLE GAME");
        snprintf(row->detail, sizeof(row->detail), "SCORE %u, ", games[i]->score);
        hall_row(row, games[i]->rules, &games[i]->all);
        return 1;
    }
    i -= gameCount;
    if (i >= bestCount) return 0;
    for (j = 0; j < g_titleLevelCount; j++) {
        const TitleLevel *l = &g_titleLevels[j];
        if (l->number != best[i]->level) continue;
        snprintf(row->name, sizeof(row->name), "%s", l->name);
        if (l->bonus && best[i]->stage == l->parts) snprintf(row->part, sizeof(row->part), "BONUS");
        else if (l->parts > 1) snprintf(row->part, sizeof(row->part), "%d", best[i]->stage);
    }
    row->level = best[i]->level;
    row->stage = best[i]->stage;
    snprintf(row->rules, sizeof(row->rules), "%s", best[i]->rules);
    hall_row(row, best[i]->rules, &best[i]->quickest);
    return 1;
}

static int level_mark(int level, int part) {
    const StageRecord *r;
    if (!s_on) return 0;
    find_file();
    return (r = records_of(level, part)) && r->official;
}
/* In Custom Game: the best time in Klassic, or else in any other way. */
static void level_note(int level, int part, char *out, unsigned size) {
    char time[32];
    const BestRecord *b;
    int i;
    if (!s_on) return;
    find_file();
    b = records_best(level, part, "klassic");
    for (i = 0; (!b || strcmp(b->rules, "klassic")) && i < s_bestCount; i++) {
        const BestRecord *c = &s_best[i];
        if (c->level == level && c->stage == part && c->finished && (!b || c->quickest.steps < b->quickest.steps)) b = c;
    }
    if (b && b->finished) {
        records_time(time, sizeof(time), b->quickest.steps);
        snprintf(out, size, "BEST %s, DEATHS %u", time, b->leastDeaths);
    }
    if (level_mark(level, part)) snprintf(out + strlen(out), size - strlen(out), "%sOFFICIAL RUN", out[0] ? "\n" : "");
}
static void init(void) {
    g_titleNote = level_note;
    g_titleMark = level_mark;
    g_titleHall = hall;
    g_titleResults = draw_results;
}

static const PortSetting k_settings[] = {
    { "records", &s_on, 0, 1, "count what happens in each stage, in skullmonkeys.records beside this file",
      SETTING_GAME, "RECORDS", "COUNTS TIME, DEATHS, JUMPS AND MORE FOR EACH STAGE" },
    { "records_page", &s_pageOn, 0, 1, "with records: show time, deaths and the best ones when a stage is finished",
      SETTING_GAME, "RESULTS PAGE", "WITH RECORDS: TIME, DEATHS AND THE BEST ONES AFTER EACH STAGE" },
    { "timer", &s_timer, 0, 1, "with records: show the time of the present run while playing",
      SETTING_GAME, "TIMER", "WITH RECORDS: THE TIME SO FAR, AT THE TOP. PAUSES DO NOT COUNT" },
};
const EvilMod evil_records = {
    .name = "records", .settings = k_settings, .settingCount = 3, .init = init, .event = event, .quit = quit,
    .hold = hold, .draw_over = draw,
};
