/* check.c  --  does a mod that is only for the looks leave the game as it was?
 *
 * The runs in check_runs.c were played without mods. They are played again: first with everything
 * off, so that it is known that this disc and this port do what they should; then with all settings
 * that promise it (PortSetting::looks) at once, and if that is another game, with each alone. The other
 * settings of the picture promise nothing, and each is tried alone: it is good to know. */
#include <stdio.h>
#include <string.h>

#include "evil.h"
#include "port_runtime.h"
#include "replay.h"
#include "title.h"

enum { MOST = 32, UNTRIED = -1, NOTHING = -1, TOGETHER = -2 };
typedef struct Tried { const PortSetting *setting; int run, step; } Tried;  /* run: the first that was another game */
static Tried s_tried[MOST];
static int s_count, s_state;                /* 0 = never done, 1 = going on, 2 = done, 3 = stopped */
static int s_with, s_run, s_runs;           /* which are on now: a number in s_tried, or one of the above */
static int s_good, s_bad[64];               /* runs that this port plays as it should; those that it does not */
static int s_together, s_togetherStep;      /* as Tried::run */
static int s_done, s_all;                   /* for the bar */

static int is_on(const PortSetting *s) { return (s->looks || (s->play && s->group == SETTING_PICTURE)) && *s->value != s->min; }
int check_keeps(const PortSetting *s) {
    if (s_with == TOGETHER) return s->looks;
    return s_with >= 0 && s_tried[s_with].setting == s;
}
/* How a run is called, for the player. */
static void run_name(char *out, unsigned size, int run) {
    int level = 0, stage = 0, i;
    const char *at = strstr(g_checkRuns[run], "\nstage ");
    if (at) sscanf(at, "\nstage %d %d", &level, &stage);
    snprintf(out, size, "LEVEL %d", level);
    for (i = 0; i < g_titleLevelCount; i++) if (g_titleLevels[i].number == level) snprintf(out, size, "%s", g_titleLevels[i].name);
}

static void report(void) {
    int i, bad = s_good < s_runs;
    char name[64];
    printf("%d of %d runs are as they should be without mods\n", s_good, s_runs);
    for (i = 0; i < s_count; i++) {
        const Tried *t = &s_tried[i];
        if (t->run == UNTRIED) printf("%s: the same\n", t->setting->name);
        else {
            run_name(name, sizeof(name), t->run);
            printf("%s: changes the game, %s from step %d on%s\n", t->setting->name, name, t->step, t->setting->looks ? ", although it promises not to" : "");
            bad = 1;
        }
    }
    if (s_together != UNTRIED) bad = 1;
    fflush(stdout);
    g_portJobResult = s_state == 2 ? bad : 2;
    port_pad_request_quit();
}
static void end(int state) {
    s_state = state;
    if (g_portJob) report();
    else {
        g_portHurry = 0;
        port_spu_set_volume(g_host_options.volume);
    }
}
static int wanted(int with) { return with < 0 || !s_tried[with].setting->looks || s_together != UNTRIED; }
static void over(int step);
static void next(void) {
    for (;;) {
        for (; s_run < s_runs; s_run++) if (!s_bad[s_run]) {
            if (!replay_check(g_checkRuns[s_run], over)) end(3);
            return;
        }
        s_run = 0;
        s_with = s_with == NOTHING ? TOGETHER : s_with == TOGETHER ? 0 : s_with + 1;
        while (s_with >= 0 && s_with < s_count && !wanted(s_with)) s_with++;
        if (s_with >= s_count) {
            end(2);
            return;
        }
    }
}
static void over(int step) {
    if (step == CHECK_STOPPED) {
        end(3);
        return;
    }
    s_done++;
    if (s_with == NOTHING) {
        s_bad[s_run] = step >= 0;
        s_good += step < 0;
    } else if (step >= 0) {
        if (s_with == TOGETHER) {
            s_together = s_run;
            s_togetherStep = step;
            s_all += s_runs;
        } else {
            s_tried[s_with].run = s_run;
            s_tried[s_with].step = step;
        }
        s_done += s_runs - s_run - 1;
        s_run = s_runs;                     /* one is enough */
    }
    s_run++;
    next();
}
int check_begin(void) {
    const PortSetting *s;
    int i;
    if (s_state == 1) return 0;
    s_count = 0;
    for (i = 0; (s = host_setting(i)) && s_count < MOST; i++) if (is_on(s)) s_tried[s_count++] = (Tried){ s, UNTRIED, 0 };
    for (s_runs = 0; g_checkRuns[s_runs] && s_runs < 64; s_runs++) s_bad[s_runs] = 0;
    s_all = 2 * s_runs;
    for (i = 0; i < s_count; i++) if (!s_tried[i].setting->looks) s_all += s_runs;
    s_state = 1;
    s_with = NOTHING;
    s_together = UNTRIED;
    s_run = s_done = s_good = 0;
    if (!g_portJob) {
        g_portHurry = 1;
        port_spu_set_volume(0);
    }
    next();
    return s_state == 1;
}

/* ---- for the menu ---- */
int check_row(int i, TitleCheck *row) {
    char name[64];
    if (i < 0) return check_begin();
    memset(row, 0, sizeof(*row));
    if (s_state < 2) return 0;
    if (!i) {
        snprintf(row->name, sizeof(row->name), "WITHOUT MODS");
        snprintf(row->result, sizeof(row->result), s_state == 3 ? "STOPPED" : s_good == s_runs ? "THE SAME" : "%d OF %d", s_good, s_runs);
        snprintf(row->detail, sizeof(row->detail), s_state == 3 ? "NOT FINISHED, SO NOTHING IS KNOWN" : s_good == s_runs ? "%d RECORDED RUNS, AS IN THE ORIGINAL"
                 : "OF %d RECORDED RUNS SOME ARE ANOTHER GAME ALREADY. ANOTHER DISC OR VERSION", s_runs);
        return 1;
    }
    if (s_state == 3 || i > s_count) return 0;
    snprintf(row->name, sizeof(row->name), "%s", s_tried[i - 1].setting->label);
    if (s_tried[i - 1].run != UNTRIED) {
        run_name(name, sizeof(name), s_tried[i - 1].run);
        snprintf(row->result, sizeof(row->result), "CHANGES IT");
        snprintf(row->detail, sizeof(row->detail), "ANOTHER GAME IN %s, FROM STEP %d ON", name, s_tried[i - 1].step);
    } else if (s_tried[i - 1].setting->looks && s_together != UNTRIED) {
        run_name(name, sizeof(name), s_together);
        snprintf(row->result, sizeof(row->result), "THE SAME");
        snprintf(row->detail, sizeof(row->detail), "BUT WITH THE OTHERS IT IS ANOTHER GAME IN %s, STEP %d", name, s_togetherStep);
    } else {
        snprintf(row->result, sizeof(row->result), "THE SAME");
        snprintf(row->detail, sizeof(row->detail), "THE GAME GOES AS WITHOUT IT, IN THIS WINDOW");
    }
    return 1;
}
void check_draw(void) {
    TitlePage p;
    char text[96];
    const char *what = s_with == NOTHING ? "WITHOUT MODS" : s_with == TOGETHER ? "ALL THAT ARE ONLY FOR THE LOOKS" : s_tried[s_with].setting->label;
    if (!port_title_page_begin(&p)) return;
    snprintf(text, sizeof(text), "CHECKING MODS, %d OF %d", s_done + 1 < s_all ? s_done + 1 : s_all, s_all);
    port_title_page_text((p.w - port_title_page_width(text)) / 2, p.h / 2 - p.row, text, 1);
    port_title_page_text((p.w - port_title_page_width(what)) / 2, p.h / 2, what, 0.7f);
    port_title_page_text((p.w - port_title_page_width("ANY BUTTON STOPS IT")) / 2, p.h - p.row * 3 / 2, "ANY BUTTON STOPS IT", 0.5f);
    port_title_page_end();
}
