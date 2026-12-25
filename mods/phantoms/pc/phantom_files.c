/* phantom_files.c  --  the marks, and the folder phantoms/ beside the settings.
 *
 * own.phantoms has what was made here. Every other *.phantoms in there is a friend's, and is only read. Text:
 * `death LEVEL STAGE X Y` with where the stain is, `say LEVEL STAGE TEXT` or `message LEVEL STAGE FORM WORD JOIN FORM2 WORD2`, then how he
 * looked: `p SPRITE FRAME FLIP SCALE X Y` for a picture, `g STEPS DX DY` for steps with it that move so much, and `end`.
 * A friend's file can have anything in it: what does not fit is left out. */
#define _FILE_OFFSET_BITS 64                /* or a 32-bit program finds no files with large numbers */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

#include "phantoms.h"
#include "port_runtime.h"

/* Every death is kept, at 1.3 KB each. Only so that it cannot grow for ever, the oldest FEWER go at once
 * when there are OWN_DEATHS. */
enum { VERSION = 1, MOST = 20000, OWN_DEATHS = 10000, FEWER = 1000 };
#define OWN "own.phantoms"

Mark *g_marks;
int g_markCount;
static int s_room, s_dropped, s_foreign;    /* s_foreign: own.phantoms is of a later version */

static const char *folder(void) {
    static char dir[1100];
    const char *env = getenv("PORT_PHANTOMS");
    if (dir[0]) return dir;
    if (env) snprintf(dir, sizeof(dir), "%s/", env);
    else if (host_options_keeps() && host_options_dir()[0]) snprintf(dir, sizeof(dir), "%sphantoms/", host_options_dir());
    else return dir;
#ifdef _WIN32
    mkdir(dir);
#else
    mkdir(dir, 0755);
#endif
    return dir;
}

static void take_out(int i) {
    free(g_marks[i].looks);
    memmove(&g_marks[i], &g_marks[i + 1], (size_t)(--g_markCount - i) * sizeof(Mark));
}
static int keep(const Mark *m) {
    Mark *to;
    ReplayLook *looks;
    int i, n, deaths = 0;
    if (m->own && !m->message) {
        for (i = 0; i < g_markCount; i++) deaths += g_marks[i].own && !g_marks[i].message;
        if (deaths >= OWN_DEATHS) {
            for (i = n = 0; i < g_markCount && n < FEWER; ) {
                if (!g_marks[i].own || g_marks[i].message) { i++; continue; }
                take_out(i);
                n++;
            }
            s_dropped = 1;
        }
    }
    if (g_markCount >= MOST) return 0;
    if (g_markCount == s_room) {
        int room = s_room ? s_room * 2 : 64;
        if (!(to = realloc(g_marks, (size_t)room * sizeof(Mark)))) return 0;
        g_marks = to;
        s_room = room;
    }
    if (!(looks = malloc((size_t)m->count * sizeof(*looks)))) return 0;
    memcpy(looks, m->looks, (size_t)m->count * sizeof(*looks));
    to = &g_marks[g_markCount++];
    *to = *m;
    to->looks = looks;
    to->at = to->wait = to->near = 0;
    return 1;
}

static int same_picture(const ReplayLook *a, const ReplayLook *b) {
    return a->sprite == b->sprite && a->frame == b->frame && a->flip == b->flip && a->scale == b->scale;
}
static void write_mark(FILE *f, const Mark *m) {
    int i, n;
    if (m->says.text[0]) fprintf(f, "say %d %d %s\n", m->level, m->stage, m->says.text);
    else if (m->message) fprintf(f, "message %d %d %d %d %d %d %d\n", m->level, m->stage, m->says.form, m->says.word, m->says.join, m->says.form2, m->says.word2);
    else fprintf(f, "death %d %d %d %d\n", m->level, m->stage, m->x, m->y);
    for (i = 0; i < m->count; i += n) {
        const ReplayLook *l = &m->looks[i];
        int dx = 0, dy = 0;
        n = 1;
        if (!i || !same_picture(l, l - 1)) fprintf(f, "p %x %d %d %x %d %d\n", l->sprite, l->frame, l->flip, l->scale, l->x, l->y);
        else {
            dx = l->x - l[-1].x;
            dy = l->y - l[-1].y;
            for (; i + n < m->count && same_picture(l + n, l) && l[n].x - l[n - 1].x == dx && l[n].y - l[n - 1].y == dy; n++) { }
            fprintf(f, "g %d %d %d\n", n, dx, dy);
        }
    }
    fprintf(f, "end\n");
}

static void read_file(const char *path, int own) {
    static ReplayLook looks[PHANTOM_LOOKS];
    char line[256];
    Mark m = { 0 };
    ReplayLook l;
    int version = 0, open = 0, n, dx, dy, x = 0, y = 0, left = 0, stained = 0;
    FILE *f = fopen(path, "r");
    if (!f) return;
    if (!fgets(line, sizeof(line), f) || sscanf(line, "skullmonkeys phantoms %d", &version) != 1 || version != VERSION) {
        port_log("phantoms: %s is not of this version, and is left alone", path);
        s_foreign |= own;
        fclose(f);
        return;
    }
    while (fgets(line, sizeof(line), f)) {
        Message *s = &m.says;
        int places = sscanf(line, "death %d %d %d %d", &m.level, &m.stage, &x, &y), death = places >= 2, say = 0;
        line[strcspn(line, "\r\n")] = 0;
        if (death || !strncmp(line, "message ", 8)) s->text[0] = 0;
        if (!death && sscanf(line, "say %d %d %n", &m.level, &m.stage, &say) == 2 && say) snprintf(s->text, sizeof(s->text), "%s", line + say);
        if (death || (say && s->text[0]) || sscanf(line, "message %d %d %d %d %d %d %d", &m.level, &m.stage, &s->form, &s->word, &s->join, &s->form2, &s->word2) == 7) {
            m.own = own;
            m.message = !death;
            m.looks = looks;
            m.count = 0;
            stained = places == 4 && x == (short)x && y == (short)y;
            m.x = x;
            m.y = y;
            open = m.level > 0 && m.level < 100 && m.stage > 0 && m.stage < 100 && (death || words_fit(s));
            left += !open;
        } else if (!open) continue;
        else if (sscanf(line, "p %x %d %d %x %d %d", &l.sprite, &l.frame, &l.flip, (unsigned *)&l.scale, &x, &y) == 6) {
            if (l.flip < 0 || l.flip > 3 || l.scale < 0x1000 || l.scale > 0x80000 || x != (short)x || y != (short)y || m.count == PHANTOM_LOOKS) open = 0;
            else {
                l.x = (short)x;
                l.y = (short)y;
                looks[m.count++] = l;
            }
            left += !open;
        } else if (sscanf(line, "g %d %d %d", &n, &dx, &dy) == 3) {
            if (!m.count || n < 1 || n > PHANTOM_LOOKS - m.count) {
                open = 0;
                left++;
                continue;
            }
            for (; n; n--, m.count++) {
                looks[m.count] = looks[m.count - 1];
                looks[m.count].x = (short)(looks[m.count].x + dx);
                looks[m.count].y = (short)(looks[m.count].y + dy);
            }
        } else if (!strncmp(line, "end", 3)) {
            if (m.message && m.count > 1) m.count = 1;
            if (m.count && !stained) {      /* from before there were stains */
                m.x = looks[m.count - 1].x;
                m.y = looks[m.count - 1].y;
            }
            if (m.count) keep(&m);
            open = 0;
        }
    }
    fclose(f);
    if (left) port_log("phantoms: %d in %s are not right, and are left out", left, path);
}

static int own_path(char *out, size_t size) { return folder()[0] && !s_foreign && snprintf(out, size, "%s" OWN, folder()) < (int)size; }
static int write_all(void) {
    char path[1300], other[1320];
    int i, bad;
    FILE *f;
    if (!own_path(path, sizeof(path))) return 0;
    snprintf(other, sizeof(other), "%s.new", path);
    if (!(f = fopen(other, "w"))) return 0;
    fprintf(f, "skullmonkeys phantoms %d\n", VERSION);
    for (i = 0; i < g_markCount; i++) if (g_marks[i].own) write_mark(f, &g_marks[i]);
    bad = ferror(f);
    if (fclose(f)) bad = 1;
    if (bad) return 0;
#ifdef _WIN32
    remove(path);
#endif
    s_dropped = 0;
    return !rename(other, path);
}

void marks_load(void) {
    static int done;
    char path[1400];
    struct dirent *e;
    DIR *d;
    if (done) return;
    done = 1;
    if (!folder()[0]) return;
    snprintf(path, sizeof(path), "%s" OWN, folder());
    read_file(path, 1);
    if (!(d = opendir(folder()))) return;
    while ((e = readdir(d))) {
        size_t n = strlen(e->d_name);
        if (n < 10 || strcmp(e->d_name + n - 9, ".phantoms") || !strcmp(e->d_name, OWN)) continue;
        if (snprintf(path, sizeof(path), "%s%s", folder(), e->d_name) < (int)sizeof(path)) read_file(path, 0);
    }
    closedir(d);
    if (g_markCount) port_log("phantoms: %d", g_markCount);
}
int marks_add(const Mark *m) {
    char path[1300];
    int bad;
    FILE *f;
    if (!keep(m)) return 0;
    if (!own_path(path, sizeof(path))) return 0;
    if (s_dropped) return write_all();
    if (!(f = fopen(path, "a"))) return 0;  /* at the end is enough, and quick */
    fseek(f, 0, SEEK_END);
    if (!ftell(f)) fprintf(f, "skullmonkeys phantoms %d\n", VERSION);
    write_mark(f, m);
    bad = ferror(f);
    return !fclose(f) && !bad;
}
void marks_remove(int i) {
    take_out(i);
    if (!write_all()) port_log("phantoms: cannot write " OWN);
}
