/* play_pc.c  --  which kind of game is played, and the settings for it. See include/play.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "evil.h"
#include "play.h"
#include "play_pc.h"

enum { MOST = 128 };
static const PortSetting *s_settings[MOST];
static int s_default[MOST], s_own[MOST], s_count;
static int s_swapped;                       /* s_own holds the player's values */
static EvilPlay s_kind, s_next;
static unsigned s_boxes, s_nextBoxes;
static int s_watching, s_checking;
int g_evilClassic;

EvilPlay evil_play_kind(void) { return s_kind; }
const char *evil_play_name(EvilPlay kind) {
    static const char *const k[] = { "OWN SETTINGS", "KLASSIC", "RESKULLPTED", "CUSTOM", "" };
    return k[kind];
}
int evil_box_of(int play) { return play >= EVIL_BOX ? (play & ~EVIL_UNDER) - EVIL_BOX : -1; }

int evil_classic(void) {
    static int forced = -1;
    if (forced < 0) {
        const char *env = getenv("PORT_CLASSIC");
        forced = env && atoi(env);
    }
    return forced || s_kind == EVIL_PLAY_KLASSIC || (g_evilClassic && (s_kind == EVIL_PLAY_OWN || s_kind == EVIL_PLAY_CUSTOM));
}
/* In the menu too, for the page of Custom Game. */
int evil_locked(void) {
    if (s_watching) return evil_classic() ? 1 : 2;
    if (s_kind == EVIL_PLAY_RESKULLPTED) return 2;
    return evil_classic() || (s_kind == EVIL_PLAY_MENU && g_evilClassic);
}
int evil_endless_lives(void) { return s_kind == EVIL_PLAY_CUSTOM; }

void play_know(const PortSetting *s) {      /* before the file is read */
    if ((!s->play && !s->looks) || s_count == MOST) return;
    s_default[s_count] = *s->value;
    s_settings[s_count++] = s;
}

static void set(EvilPlay kind, unsigned boxes) {
    int i, box, v;
    for (i = 0; s_swapped && i < s_count; i++) *s_settings[i]->value = s_own[i];
    s_swapped = kind == EVIL_PLAY_RESKULLPTED;
    for (i = 0; s_swapped && i < s_count; i++) {
        const PortSetting *s = s_settings[i];
        v = s_own[i] = *s->value;
        box = evil_box_of(s->play);
        if (box >= 0) v = boxes >> box & 1 && (!(s->play & EVIL_UNDER) || (box && boxes >> (box - 1) & 1));
        else if (s->play == EVIL_PART) v = 1;
        else if (s->play == EVIL_FIXED) v = s_default[i];
        *s->value = v;
    }
    s_kind = kind;
    s_boxes = boxes;
}
int evil_watching(void) { return s_watching; }
void evil_watch_set(const char *text) {
    char name[64];
    int i, v, n;
    for (; sscanf(text, "%63s %d%n", name, &v, &n) == 2; text += n) {
        for (i = 0; i < s_count; i++) {
            const PortSetting *s = s_settings[i];
            if (strcmp(s->name, name) || *s->value == v || v < s->min || v > s->max) continue;
            *s->value = v;
            if (s->changed) s->changed();
        }
    }
}
void evil_watch(EvilPlay kind, const char *text) {
    int i;
    set(kind == EVIL_PLAY_RESKULLPTED ? EVIL_PLAY_OWN : kind, 0);
    for (i = 0; i < s_count; i++) s_own[i] = *s_settings[i]->value;
    s_swapped = s_watching = 1;
    s_kind = kind;
    evil_watch_set(text);
}
void evil_check(int (*keep)(const PortSetting *s)) {
    int i;
    evil_watch(EVIL_PLAY_OWN, "");
    s_checking = 1;
    for (i = 0; i < s_count; i++) if (!keep(s_settings[i])) *s_settings[i]->value = s_settings[i]->min;
}
int evil_checking(void) { return s_checking; }
int evil_test_plain(void) { return host_options_scripted() && !s_checking; }
void evil_watch_end(void) {
    if (!s_watching) return;
    s_watching = s_checking = 0;
    set(EVIL_PLAY_MENU, 0);
}
void evil_settings_text(char *out, unsigned size) {
    unsigned n = 0;
    int i;
    out[0] = 0;
    for (i = 0; i < s_count && n < size; i++) if (s_settings[i]->play) n += (unsigned)snprintf(out + n, size - n, "%s%s %d", n ? " " : "", s_settings[i]->name, *s_settings[i]->value);
}
unsigned evil_settings_sum(void) {
    unsigned sum = 2166136261u;
    int i;
    for (i = 0; i < s_count; i++) if (s_settings[i]->play) sum = (sum ^ (unsigned)*s_settings[i]->value) * 16777619u;
    return sum;
}

void evil_play_menu(void) { set(EVIL_PLAY_MENU, 0); }
void evil_play_next(EvilPlay kind, unsigned boxes) { s_next = kind; s_nextBoxes = boxes; }

int play_kept(const PortSetting *s, int *value) {
    int i;
    for (i = 0; s_swapped && i < s_count; i++) {
        if (s_settings[i] == s) { *value = s_own[i]; return 1; }
    }
    return 0;
}
void evil_settings_reset(void) {
    int i;
    if (s_swapped) return;
    for (i = 0; i < s_count; i++) {
        if (!s_settings[i]->play) continue;
        *s_settings[i]->value = s_default[i];
        if (s_settings[i]->changed) s_settings[i]->changed();
    }
    host_options_changed();
}

/* SavedGame::mode: 0 = from before there was this. */
unsigned char play_mode(void) {
    return s_kind == EVIL_PLAY_KLASSIC || s_kind == EVIL_PLAY_RESKULLPTED ? (unsigned char)(s_kind | s_boxes << 2) : 0;
}
EvilPlay evil_play_of(unsigned char mode) { return mode & 3 ? (EvilPlay)(mode & 3) : EVIL_PLAY_OWN; }
void play_begin(const SavedGame *g) {
    if (g) set(evil_play_of(g->mode), g->mode >> 2);
    else set(s_next, s_nextBoxes);
    s_next = EVIL_PLAY_OWN;
    s_nextBoxes = 0;
}
