/* replays_pc.c  --  keeps the runs, and plays them. See ../include/replay.h and ../README.md. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <SDL2/SDL.h>
#ifdef _WIN32
#include <direct.h>
#endif

#include "evil.h"
#include "port_runtime.h"
#include "records.h"
#include "title.h"
#include "replay.h"
#include "view.h"

#define VERSION 1

/* ---- one run ---------------------------------------------------------------- */
typedef struct Keys { unsigned steps; ReplayKeys k; } Keys;     /* the same for so many steps */
typedef struct Change { unsigned at; int view[3]; char *settings; } Change;     /* settings: 0 = the view */
typedef struct Run {
    int level, stage, kind;
    ReplayStart start;
    char *settings, rules[96];
    unsigned steps;
    Keys *keys;       int keyCount, keyRoom;
    Change *changes;  int changeCount, changeRoom;
    ReplaySums *sums; int sumCount, sumRoom;
} Run;

static void *room_for_one(void *list, int count, int *room, size_t size) {
    if (count < *room) return list;
    *room = *room ? *room * 2 : 64;
    if (!(list = realloc(list, (size_t)*room * size))) abort();
    return list;
}
#define ADD(r, list, n, space) ((r)->list = room_for_one((r)->list, (r)->n, &(r)->space, sizeof(*(r)->list)), &(r)->list[(r)->n++])

static char *copy_text(const char *t) {
    size_t n = strlen(t) + 1;
    char *c = malloc(n);
    if (!c) abort();
    return memcpy(c, t, n);
}
static void empty(Run *r) {
    int i;
    for (i = 0; i < r->changeCount; i++) free(r->changes[i].settings);
    free(r->settings);
    free(r->keys);
    free(r->changes);
    free(r->sums);
    memset(r, 0, sizeof(*r));
}

/* ---- files -------------------------------------------------------------------- *
 * Lines of words. After the start: `k STEPS HELD PRESSED`, `s WHO THINGS LUCK` for each sum, and what
 * changed on the way, `view AT ...` and `set AT ...`. */
static int write_run(const Run *r, const char *path) {
    char other[1200];
    int i, bad;
    FILE *f;
    snprintf(other, sizeof(other), "%s.new", path);
    if (!(f = fopen(other, "w"))) return 0;
    fprintf(f, "skullmonkeys replay %d\nstage %d %d\nkind %d\nrules %s\nsteps %u\nseed %08x\nplayer ", VERSION, r->level, r->stage, r->kind,
            r->rules, r->steps, r->start.seed);
    for (i = 0; i < REPLAY_PLAYER; i++) fprintf(f, "%02x", r->start.player[i]);
    fprintf(f, "\nbuttons %x %x %x\n", r->start.buttons[0], r->start.buttons[1], r->start.buttons[2]);
    fprintf(f, "view 0 %d %d %d\nset 0 %s\n", r->start.view[0], r->start.view[1], r->start.view[2], r->settings);
    for (i = 0; i < r->changeCount; i++) {
        const Change *c = &r->changes[i];
        if (c->settings) fprintf(f, "set %u %s\n", c->at, c->settings);
        else fprintf(f, "view %u %d %d %d\n", c->at, c->view[0], c->view[1], c->view[2]);
    }
    for (i = 0; i < r->keyCount; i++) fprintf(f, "k %u %x %x\n", r->keys[i].steps, r->keys[i].k.held, r->keys[i].k.pressed);
    for (i = 0; i < r->sumCount; i++) fprintf(f, "s %08x %08x %08x\n", r->sums[i].who, r->sums[i].things, r->sums[i].luck);
    bad = ferror(f);
    if (fclose(f)) bad = 1;
    if (!bad) {
#ifdef _WIN32
        remove(path);
#endif
        bad = rename(other, path) != 0;
    }
    return !bad;
}

static int read_run(Run *r, const char *path) {
    static char line[8192];
    int version = 0, n, i;
    unsigned at, a, b, c, total = 0, viewed = 0;
    FILE *f = fopen(path, "r");
    empty(r);
    if (!f) return 0;
    if (!fgets(line, sizeof(line), f) || sscanf(line, "skullmonkeys replay %d", &version) != 1 || version != VERSION) {
        fclose(f);
        return 0;
    }
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        n = 0;
        if (sscanf(line, "k %u %x %x", &at, &a, &b) == 3) {
            Keys *k = ADD(r, keys, keyCount, keyRoom);
            *k = (Keys){ at, { (unsigned short)a, (unsigned short)b } };
            total += at;
        } else if (sscanf(line, "s %x %x %x", &a, &b, &c) == 3) *ADD(r, sums, sumCount, sumRoom) = (ReplaySums){ a, b, c };
        else if (sscanf(line, "stage %d %d", &r->level, &r->stage) == 2 || sscanf(line, "steps %u", &r->steps) == 1
                 || sscanf(line, "kind %d", &r->kind) == 1 || sscanf(line, "rules %95s", r->rules) == 1 || sscanf(line, "seed %x", &r->start.seed) == 1) { }
        else if (!strncmp(line, "player ", 7)) {
            for (i = 0; i < REPLAY_PLAYER && sscanf(line + 7 + 2 * i, "%2x", &a) == 1; i++) r->start.player[i] = (unsigned char)a;
        } else if (sscanf(line, "buttons %x %x %x", &a, &b, &c) == 3) {
            r->start.buttons[0] = (unsigned short)a;
            r->start.buttons[1] = (unsigned short)b;
            r->start.buttons[2] = (unsigned short)c;
        } else if (!strncmp(line, "view ", 5)) {
            Change v = { 0 };
            if (sscanf(line, "view %u %d %d %d", &v.at, &v.view[0], &v.view[1], &v.view[2]) != 4) continue;
            for (i = 0; i < 3; i++) if (v.view[i] < 0 || v.view[i] > VIEW_ZOOM_X) v.view[i] = 0;
            if (viewed++) *ADD(r, changes, changeCount, changeRoom) = v;
            else memcpy(r->start.view, v.view, sizeof(v.view));
        } else if (sscanf(line, "set %u %n", &at, &n) == 1 && n) {
            if (!r->settings) r->settings = copy_text(line + n);
            else *ADD(r, changes, changeCount, changeRoom) = (Change){ at, { 0 }, copy_text(line + n) };
        }
    }
    fclose(f);
    if (r->settings && r->steps && total == r->steps && r->level > 0 && r->level < 100 && r->stage > 0 && r->stage < 100
        && r->kind >= EVIL_PLAY_OWN && r->kind <= EVIL_PLAY_CUSTOM) return 1;
    empty(r);
    return 0;
}

/* ---- recording ------------------------------------------------------------------ */
static int s_on = 1;
static Run s_now;                           /* the present one */
static ReplayStart s_loaded;                /* what there was when the last level was loaded */
static int s_recording, s_view[3];
static unsigned s_settings;

static void begin(int level, int stage) {
    static char text[4096];
    empty(&s_now);
    s_now.level = level;
    s_now.stage = stage;
    s_now.kind = evil_play_kind();
    s_now.start = s_loaded;
    evil_settings_text(text, sizeof(text));
    s_now.settings = copy_text(text);
    s_settings = evil_settings_sum();
    memcpy(s_view, s_loaded.view, sizeof(s_view));
    s_recording = 1;
}
static void note_changes(void) {
    int view[3] = { g_playMargin, g_playMarginY, g_playEdge };
    if (memcmp(view, s_view, sizeof(view))) {
        Change *c = ADD(&s_now, changes, changeCount, changeRoom);
        *c = (Change){ s_now.steps, { view[0], view[1], view[2] }, 0 };
        memcpy(s_view, view, sizeof(view));
    }
    if (evil_settings_sum() != s_settings) {
        static char text[4096];
        evil_settings_text(text, sizeof(text));
        *ADD(&s_now, changes, changeCount, changeRoom) = (Change){ s_now.steps, { 0 }, copy_text(text) };
        s_settings = evil_settings_sum();
    }
}

/* ---- the same stage once more --------------------------------------------------------- */
static int s_again;                         /* 1 = asked for, 2 = it is being loaded */
static ReplayStart s_againFrom;
/* From exactly where this run began, chance included. In a game that goes on from level to level
 * a life would come back with it, so only in the others. */
static int key(int sym) {
    if (sym != SDLK_F5) return 0;
    if (s_recording && (s_now.kind == EVIL_PLAY_CUSTOM || s_now.kind == EVIL_PLAY_OWN) && !s_again) s_again = 1;
    return 1;
}

/* ---- playing ----------------------------------------------------------------------- */
enum { NOTHING, ASKED, PLAYING };
static Run s_shown;
static int s_playing;
static unsigned s_at, s_left;               /* the step; how many more with these buttons */
static int s_key, s_change, s_differs;      /* s_differs: the step from which on it is another game, or -1 */

static void stop(void) {
    if (s_playing == PLAYING) {
        g_viewKept = 0;
        evil_watch_end();
        if (s_differs >= 0) port_log("replay: level %d stage %d: another game from step %d on", s_shown.level, s_shown.stage, s_differs);
        else port_log("replay: level %d stage %d: the same in all %u of %u steps", s_shown.level, s_shown.stage, s_at, s_shown.steps);
    }
    s_playing = NOTHING;
}
static int play_file(const char *path) {
    if (s_playing || !read_run(&s_shown, path)) return 0;
    s_playing = ASKED;
    s_recording = 0;
    replay_go(s_shown.level, s_shown.stage);
    return 1;
}
static void apply(const int *view) {
    g_playMargin = view[0];
    g_playMarginY = view[1];
    g_playEdge = view[2];
}

int replay_begins(ReplayStart *s) {
    int i;
    s_recording = 0;
    if (s_playing == ASKED) {
        s_playing = PLAYING;
        s_at = s_left = 0;
        s_key = s_change = 0;
        s_differs = -1;
        evil_watch((EvilPlay)s_shown.kind, s_shown.settings);
        g_viewKept = 1;
        apply(s_shown.start.view);
        *s = s_shown.start;
        return 1;
    }
    stop();
    if (s_again == 2) {
        memcpy(s_againFrom.view, s->view, sizeof(s->view));     /* that is as it is now */
        *s = s_againFrom;
    }
    s_loaded = *s;
    i = s_again == 2;
    s_again = 0;
    return i;
}

static ReplayKeys s_keys;                   /* of this step */
int replay_next(ReplayKeys *k) {
    static int tried, restarted;
    const char *test = tried ? 0 : getenv("PORT_REPLAY");
    tried = 1;
    if (test && !play_file(test)) port_log("replay: cannot read %s", test);
    if (s_playing == PLAYING) {
        if (s_at >= s_shown.steps) return -1;
        for (; s_change < s_shown.changeCount && s_shown.changes[s_change].at <= s_at; s_change++) {
            const Change *c = &s_shown.changes[s_change];
            if (c->settings) evil_watch_set(c->settings);
            else apply(c->view);
        }
        *k = s_shown.keys[s_key].k;
        return 1;
    }
    if (s_recording && !restarted && getenv("PORT_RECORD")) s_again = 1;     /* a test begins as the menu does it */
    if (s_again == 1 && s_recording) {
        restarted = 1;
        s_again = 2;
        s_againFrom = s_now.start;
        replay_go(s_now.level, s_now.stage);
    }
    s_keys = *k;
    if (s_recording) note_changes();
    return 0;
}

void replay_done(const ReplaySums *(*sums)(void)) {
    if (s_playing == PLAYING) {
        if (++s_left == s_shown.keys[s_key].steps) {
            s_left = 0;
            s_key++;
        }
        if (++s_at % REPLAY_CHECK == 0 && s_differs < 0 && (int)(s_at / REPLAY_CHECK) <= s_shown.sumCount) {
            const ReplaySums *now = sums(), *then = &s_shown.sums[s_at / REPLAY_CHECK - 1];
            if (!memcmp(now, then, sizeof(*now))) return;
            s_differs = (int)s_at - REPLAY_CHECK;
            port_log("replay: not the same at step %u:%s%s%s", s_at, now->who != then->who ? " Klaymen" : "",
                     now->things != then->things ? " things" : "", now->luck != then->luck ? " luck" : "");
        }
        return;
    }
    if (!s_recording) return;
    if (s_now.keyCount && !memcmp(&s_now.keys[s_now.keyCount - 1].k, &s_keys, sizeof(s_keys))) s_now.keys[s_now.keyCount - 1].steps++;
    else *ADD(&s_now, keys, keyCount, keyRoom) = (Keys){ 1, s_keys };
    if (++s_now.steps % REPLAY_CHECK == 0) *ADD(&s_now, sums, sumCount, sumRoom) = *sums();
}

/* ---- which ones are kept --------------------------------------------------------------- */
static const char *folder(void) {
    static char dir[1100];
    const char *env = getenv("PORT_REPLAYS");
    if (dir[0]) return dir;
    if (env) snprintf(dir, sizeof(dir), "%s/", env);
    else if (!host_options_scripted() && host_options_dir()[0]) snprintf(dir, sizeof(dir), "%sreplays/", host_options_dir());
    else return dir;
#ifdef _WIN32
    mkdir(dir);
#else
    mkdir(dir, 0755);
#endif
    return dir;
}
static int file_of(char *out, size_t size, int level, int stage, const char *rules) {
    if (!folder()[0]) return 0;
    return snprintf(out, size, "%s%d-%d-%s.replay", folder(), level, stage, rules) < (int)size;
}
/* From records: the present run is the quickest under these rules. */
static void best(int level, int stage, const char *rules) {
    char path[1300];
    if (!s_on || s_now.level != level || s_now.stage != stage || !s_now.steps || !file_of(path, sizeof(path), level, stage, rules)) return;
    snprintf(s_now.rules, sizeof(s_now.rules), "%s", rules);
    if (write_run(&s_now, path)) port_log("replay: kept level %d stage %d, %u steps", level, stage, s_now.steps);
    else port_log("replay: cannot write %s", path);
}

static void test_write(void) {
    const char *test = getenv("PORT_RECORD");
    if (!test || !s_now.steps) return;
    snprintf(s_now.rules, sizeof(s_now.rules), "test");
    write_run(&s_now, test);
}
static void event(const EvilEvent *e) {
    if (e->watched) {
        if (e->what == EVIL_STAGE_START && !e->again && s_playing == PLAYING) replay_first();
        return;
    }
    if (e->what == EVIL_STAGE_START && !e->again && s_on) begin(e->kind, e->count);
    /* What a code does is not in the buttons. */
    if (e->what == EVIL_CODE) {
        s_recording = 0;
        empty(&s_now);
    }
    if (e->what == EVIL_STAGE_LEFT && s_recording) {
        s_recording = 0;
        test_write();
    }
}
/* The Hall of Records asks for the run of one of its rows. */
static int hall(const TitleHall *row, int play) {
    char path[1300];
    FILE *f;
    if (!row->level || !file_of(path, sizeof(path), row->level, row->stage, row->rules)) return 0;
    if (play) return play_file(path);
    if (!(f = fopen(path, "r"))) return 0;
    fclose(f);
    return 1;
}
static void draw(void) {
    TitlePage p;
    char now[32], all[32], text[80];
    if (s_playing != PLAYING || g_titlePaused || !port_title_over_begin(&p)) return;
    records_time(now, sizeof(now), s_at);
    records_time(all, sizeof(all), s_shown.steps);
    snprintf(text, sizeof(text), "REPLAY %s OF %s", now, all);
    port_title_page_text((p.w - port_title_page_width(text)) / 2, p.row * 3 / 2, text, 1);
    if (s_differs >= 0) {
        const char *say = "NOT AS IT WAS PLAYED: ANOTHER VERSION OF THE GAME";
        port_title_page_text((p.w - port_title_page_width(say)) / 2, p.row * 5 / 2, say, 0.7f);
    }
    port_title_page_end();
}
static void quit(void) {
    if (s_recording) test_write();
    stop();
}
static void init(void) {
    g_recordsBest = best;
    g_titleReplay = hall;
}

static const PortSetting k_settings[] = {
    { "replays", &s_on, 0, 1, "with records: keep the buttons of the quickest run of each stage, in the folder replays beside this file",
      SETTING_GAME, "REPLAYS", "WITH RECORDS: KEEPS THE QUICKEST RUN OF EACH STAGE" },
};
const EvilMod evil_replays = {
    .name = "replays", .settings = k_settings, .settingCount = 1, .init = init, .key = key, .draw_over = draw, .event = event, .quit = quit,
};
