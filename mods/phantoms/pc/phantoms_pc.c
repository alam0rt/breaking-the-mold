/* phantoms_pc.c  --  when phantoms are made and seen, and the page to write a message. See ../README.md. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Game/asset_ids.h"
#include "evil.h"
#include "phantoms.h"
#include "title.h"

enum { AT_ONCE = 3, STAINS = 40, NEAR_X = 45, NEAR_Y = 70, REST = 250, FADE_IN = 12, FADE_OUT = 25, READ_X = 45, READ_Y = 70, COMES = 16 };

static int s_on;
static int s_playing, s_level, s_stage, s_blink;
static unsigned s_clock;
static ReplayLook s_last[PHANTOM_LOOKS];    /* how he looked in the last steps, in a ring */
static unsigned s_lastCount;

static const ReplayLook *now(void) { return s_lastCount ? &s_last[(s_lastCount - 1) % PHANTOM_LOOKS] : 0; }
static int here(const Mark *m) { return m->level == s_level && m->stage == s_stage; }
static int far(int a, int b) { return abs(a - b); }

/* Where he last stood. He may have died in the air or fallen into a pit, and the stain is to be on the
 * ground. He stands from landing until he jumps. Nobody tells of walking over an edge: then he gets faster
 * downwards, which he does not on a slope, and it was a few steps before that shows. */
static int s_stands, s_falls, s_stood, s_groundX, s_groundY;    /* s_stands: steps since he landed */
static const ReplayLook *before(int steps) { return &s_last[(s_lastCount - 1 - (unsigned)steps) % PHANTOM_LOOKS]; }
static void note_ground(void) {
    enum { SPAN = 5, FASTER = 4, FASTEST = 6 * SPAN, SHOWS = 8 };
    const ReplayLook *he = now();
    if (!s_stands || !he->sprite) return;
    if (++s_stands > 2 * SPAN) {
        int late = he->y - before(SPAN)->y, early = before(SPAN)->y - before(2 * SPAN)->y;
        if (late - early >= FASTER || late > FASTEST) {
            if (!s_falls) he = before(SHOWS);
            else return;
            s_falls = 1;
        } else if (s_falls && late != early) return;
        else s_falls = 0;
    }
    if (!he->sprite) return;
    s_groundX = he->x;
    s_groundY = he->y;
    s_stood = 1;
}

/* ---- a step --------------------------------------------------------------------- */
static void died(void) {
    ReplayLook looks[PHANTOM_LOOKS];
    Mark m = { .level = s_level, .stage = s_stage, .own = 1, .looks = looks };
    unsigned n = s_lastCount < PHANTOM_LOOKS ? s_lastCount : PHANTOM_LOOKS, i;
    for (i = s_lastCount - n; i != s_lastCount; i++) {
        const ReplayLook *l = &s_last[i % PHANTOM_LOOKS];
        /* He is not to be seen while he falls towards the player, and blinks after he was hurt. */
        if (l->sprite) looks[m.count++] = *l;
    }
    if (!m.count) return;
    m.x = s_stood ? s_groundX : looks[m.count - 1].x;
    m.y = s_stood ? s_groundY : looks[m.count - 1].y;
    marks_add(&m);
}
static void show_marks(void) {
    const ReplayLook *he = now();
    int i, shown = 0;
    for (i = 0; i < g_markCount; i++) shown += here(&g_marks[i]) && g_marks[i].at;
    for (i = g_markCount - 1; i >= 0; i--) {        /* the latest first */
        Mark *m = &g_marks[i];
        const ReplayLook *l = m->looks;
        if (!here(m)) continue;
        if (m->message) {
            int near = he->sprite && far(he->x, l->x) < READ_X && far(he->y, l->y) < READ_Y;
            if (near && m->near < COMES) m->near++;
            if (!near && m->near) m->near--;
        } else if (m->at) {
            if (++m->at > m->count) {
                m->at = 0;
                m->wait = REST;
            }
        } else if (m->wait) m->wait--;
        else if (shown < AT_ONCE && he->sprite && far(he->x, m->x) < NEAR_X && far(he->y, m->y) < NEAR_Y) {
            m->at = 1;
            shown++;
        }
    }
}
static void event(const EvilEvent *e) {
    int i;
    if (e->what == EVIL_STAGE_LEFT) s_playing = 0;
    if (e->what == EVIL_STAGE_START) {
        s_playing = 1;
        s_level = e->kind;
        s_stage = e->count;
        s_lastCount = 0;
        s_stands = s_falls = s_stood = 0;
        for (i = 0; i < g_markCount; i++) g_marks[i].at = g_marks[i].wait = g_marks[i].near = 0;
    }
    if (!s_playing) return;
    if (!s_on) {                            /* it may be turned on in the midst of a stage */
        s_lastCount = 0;
        return;
    }
    if (e->what == EVIL_STEP && e->who) {
        marks_load();
        replay_look(&s_last[s_lastCount++ % PHANTOM_LOOKS]);
        s_clock++;
        note_ground();
        show_marks();
    }
    if (e->what == EVIL_LAND) {
        s_stands = 1;
        s_falls = 0;
    }
    if (e->what == EVIL_JUMP || e->what == EVIL_BOUNCE) s_stands = 0;
    if (e->what == EVIL_DIED && !e->watched) died();
}

/* ---- the picture ------------------------------------------------------------------- */
static float shimmer(int i) {               /* 0.8 to 1 and back in two seconds, each at its own time */
    int at = (int)((s_clock + (unsigned)i * 37) % 100);
    return 0.8f + 0.2f * (float)(at < 50 ? at : 100 - at) / 50;
}
enum { CARD_LINES = 8, CARD_LINE = 100 };
/* In lines no wider than `most`, cut between words; a word that is wider by itself is cut where it has to
 * be, and *cut is set. Returns how many, or one more than there is room for. */
static int wrap(const char *t, double most, char lines[CARD_LINES][CARD_LINE], int *cut) {
    int count = 0;
    *cut = 0;
    while (*t) {
        int n = 0, k;
        char *line = lines[count];
        if (count == CARD_LINES) return count + 1;
        for (k = 1; k < CARD_LINE && t[k - 1]; k++) {
            if (t[k] && t[k] != ' ') continue;
            snprintf(line, CARD_LINE, "%.*s", k, t);
            if (port_title_page_width(line) > most) break;
            n = k;
        }
        if (!n) {
            *cut = 1;
            for (n = (int)strcspn(t, " "); n > 1; n--) {
                snprintf(line, CARD_LINE, "%.*s", n, t);
                if (port_title_page_width(line) <= most) break;
            }
        }
        snprintf(line, CARD_LINE, "%.*s", n, t);
        count++;
        for (t += n; *t == ' '; t++) { }
    }
    return count;
}
/* A card of clay as those with the game's own hints: x, y is what its arrow points to. The words are as large
 * as fits. caret: with the cursor after them. */
static void draw_card(const char *say, double x, double y, double unit, int mirror, float alpha, int caret) {
    /* The part to write on, in the picture's pixels from that point. */
    enum { LEFT = -113, TOP = -55, WIDTH = 72, HEIGHT = 59, ROW = 15, CAP = 12 };
    char lines[CARD_LINES][CARD_LINE];
    double size, at, down;                  /* size: of a pixel of a letter, in those of the card */
    int count = 0, i, cut, rows;
    phantom_put(PHANTOM_BOX, 0, 0, mirror, x, y, unit, alpha);
    for (size = 0.8; ; size -= 0.05) {
        count = wrap(say, WIDTH / size, lines, &cut);
        rows = count ? count : 1;
        if (size < 0.35 || (count <= CARD_LINES && (!cut || size < 0.5) && ((rows - 1) * ROW + CAP) * size <= HEIGHT)) break;
    }
    if (count > CARD_LINES) count = CARD_LINES;
    if (!count) lines[count++][0] = 0;
    down = TOP + (HEIGHT - ((count - 1) * ROW + CAP) * size) / 2 + CAP * size;
    for (i = 0; i < count; i++, down += ROW * size) {
        double w = port_title_page_width(lines[i]) * size;
        at = (mirror ? -LEFT - WIDTH : LEFT) + (WIDTH - w) / 2;
        port_title_page_ink(x + at * unit, y + down * unit, size * unit, lines[i], 0x20140A, alpha);
        if (caret && i == count - 1) {
            /* Its picture is 19 wide, for the large buttons of a password: here as wide as a letter. */
            double small = size * 0.6;
            phantom_put(PHANTOM_CURSOR, phantom_frame(PHANTOM_CURSOR, (unsigned)s_blink), 0, 0,
                        x + (at + w + 7 * size) * unit, y + (down - 8 * small) * unit, small * unit, alpha);
        }
    }
}
/* Beside the mark, on the side where there is room. */
static void draw_message(const Mark *m) {
    PhantomPlace at;
    TitlePage p;
    char say[160];
    int mirror;
    words_say(&m->says, say, sizeof(say));
    if (!phantom_place(m->looks->x, m->looks->y, &at)) return;
    mirror = at.x - 145 * at.unit < at.left;
    if (!port_title_over_begin(&p)) return;
    draw_card(say, at.x + (mirror ? 28 : -28) * at.unit, at.y - 45 * at.unit, at.unit, mirror, (float)m->near / COMES, 0);
    port_title_page_end();
}
static void draw_mark(const Mark *m, float strength) {
    enum { LOW = 33, SIDE = 6 };                    /* they come out of his chest: from there to the ground */
    ReplayLook l = { .x = (short)(m->looks->x + SIDE), .y = (short)(m->looks->y + LOW), .sprite = PHANTOM_MARK, .scale = 0x10000 };
    l.frame = phantom_frame(PHANTOM_MARK, s_clock);
    phantom_draw(&l, strength);
}
static void draw(void) {
    int i, best = -1, stains = 0;
    if (!s_on || !s_playing || g_titlePaused) return;
    for (i = g_markCount - 1; i >= 0 && stains < STAINS; i--) {     /* the latest; under all phantoms */
        const Mark *m = &g_marks[i];
        if (!here(m) || m->message) continue;
        stain_draw(m->x, m->y, i % STAIN_SHAPES, shimmer(i));
        stains++;
    }
    for (i = 0; i < g_markCount; i++) {
        const Mark *m = &g_marks[i];
        if (!here(m)) continue;
        if (m->message) {
            draw_mark(m, shimmer(i));
            if (m->near && (best < 0 || m->near >= g_marks[best].near)) best = i;
        } else if (m->at) {
            int in = m->at, out = m->count - m->at;
            float strength = in < FADE_IN ? (float)in / FADE_IN : 1;
            if (out < FADE_OUT) strength *= (float)out / FADE_OUT;
            phantom_draw(&m->looks[m->at - 1], strength * shimmer(i));
        }
    }
    if (best >= 0) draw_message(&g_marks[best]);
}

/* ---- the page in the pause menu ------------------------------------------------------- */
enum { HOW, TEXT, FORM, WORD, JOIN, FORM2, WORD2, LEAVE, ERASE, BACK };
static const char k_rows[2][10] = { { HOW, TEXT, LEAVE, ERASE, BACK }, { HOW, FORM, WORD, JOIN, FORM2, WORD2, LEAVE, ERASE, BACK } };
static Message s_says;
static int s_lists;                         /* 1 = from the word lists */
static int s_writing;

static int own_here(void) {                 /* the message of ours that he stands at, or -1 */
    int i;
    for (i = g_markCount - 1; i >= 0; i--) if (here(&g_marks[i]) && g_marks[i].own && g_marks[i].message && g_marks[i].near) return i;
    return -1;
}
static int can_write(void) { return s_on && s_playing && !evil_watching() && now() && now()->sprite; }
static void opened(void) { memset(&s_says, 0, sizeof(s_says)); }
static int row_count(void) { return s_lists ? 9 : 5; }
static int row_can(int row) {
    row = k_rows[s_lists][row];
    return row == ERASE ? own_here() >= 0 : row == FORM2 || row == WORD2 ? s_says.join != 0 : row == LEAVE ? s_lists || s_says.text[0] : 1;
}
static int *choice(int what, int *list) {
    *list = what == JOIN ? WORDS_JOIN : what == FORM || what == FORM2 ? WORDS_FORM : WORDS_WORD;
    return what == FORM ? &s_says.form : what == WORD ? &s_says.word : what == JOIN ? &s_says.join : what == FORM2 ? &s_says.form2 : what == WORD2 ? &s_says.word2 : 0;
}
static void row_text(int row, char *left, char *right, unsigned size) {
    static const char *const k[] = { "WITH", "WRITE", "SAY", "WORD", "THEN", "SAY", "WORD", "LEAVE IT HERE", "ERASE THE ONE HERE", "BACK" };
    int what = k_rows[s_lists][row], list, *v = choice(what, &list);
    snprintf(left, size, "%s", k[what]);
    if (what == HOW) snprintf(right, size, s_lists ? "THE WORD LISTS" : "YOUR OWN WORDS");
    if (what == TEXT) snprintf(right, size, "%d OF %d", (int)strlen(s_says.text), MESSAGE_TEXT);
    if (v && row_can(row)) words_choice(right, size, list, *v);
}
static void row_help(int row, char *out, unsigned size) {
    int what = k_rows[s_lists][row];
    if (what == ERASE) snprintf(out, size, "THE MESSAGE BESIDE YOU, WHICH IS YOURS");
    else if (what == TEXT) snprintf(out, size, s_writing ? "ENTER WHEN IT IS DONE" : "CHOOSE THIS, THEN TYPE. A CONTROLLER: UP AND DOWN FOR THE LETTER, RIGHT FOR THE NEXT");
}
/* The card as it will be, over the menu. Its pixels are as large as the game's, never larger. */
static void row_draw(void) {
    PhantomPlace at;
    TitlePage p;
    char say[160] = "";
    double unit;
    if (s_lists || s_says.text[0]) words_say(&s_says, say, sizeof(say));
    if (!phantom_place(0, 0, &at) || !port_title_over_begin(&p)) return;
    unit = at.unit;
    draw_card(say, (at.left + at.right) / 2 + 77 * unit, at.top + (at.bottom - at.top) * 0.27 + 21 * unit, unit, 0, 1, s_writing);
    port_title_page_end();
}
static int row_move(int row, int by) {
    int what = k_rows[s_lists][row], list, *v = choice(what, &list), n;
    if (what == HOW) {
        opened();
        s_lists = !s_lists;
        return 1;
    }
    if (!v) return 0;
    n = words_count(list);
    *v = (*v + by + n) % n;
    return 1;
}

/* Text: from the keyboard, or letter by letter with a controller. */
static void end_writing(void) {
    size_t n = strlen(s_says.text);
    while (n && s_says.text[n - 1] == ' ') s_says.text[--n] = 0;
    s_writing = 0;
    g_portTyping = 0;
}
static void typed(int c) {
    size_t n = strlen(s_says.text);
    if (c == 8) {
        if (n) s_says.text[n - 1] = 0;
    } else if (c == 13 || c == 27) end_writing();
    else if ((c = words_letter(c)) && n < MESSAGE_TEXT && (n || c != ' ')) {
        s_says.text[n] = (char)c;
        s_says.text[n + 1] = 0;
    }
}
static int writing(unsigned pressed) {
    static const char k[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ .,:!?-'0123456789";
    enum { UP = 0x1000, RIGHT = 0x2000, DOWN = 0x4000, LEFT = 0x8000, START = 0x800, BUTTONS = 0xF0, LETTERS = sizeof(k) - 1 };
    size_t n = strlen(s_says.text);
    if (!s_writing) return 0;
    s_blink++;
    if (pressed & (UP | DOWN)) {
        if (!n) typed('A');
        else {
            int at = (int)(strchr(k, s_says.text[n - 1]) - k), by = pressed & DOWN ? 1 : LETTERS - 1;
            do at = (at + by) % LETTERS; while (n == 1 && k[at] == ' ');
            s_says.text[n - 1] = k[at];
        }
    } else if (pressed & RIGHT) typed('A');
    else if (pressed & LEFT) typed(8);
    else if (pressed & (START | BUTTONS)) end_writing();
    return 1;
}
static const char *row_choose(int row) {
    int what = k_rows[s_lists][row];
    ReplayLook look;
    Mark m = { .level = s_level, .stage = s_stage, .own = 1, .message = 1, .says = s_says, .looks = &look, .count = 1 };
    if (what == BACK) return "";
    if (what == ERASE) {
        marks_remove(own_here());
        return "ERASED";
    }
    if (what == TEXT) {
        s_writing = 1;
        g_portTyping = typed;
        return 0;
    }
    if (what != LEAVE) {
        row_move(row, 1);
        return 0;
    }
    look = *now();
    return marks_add(&m) ? "IT STAYS HERE NOW" : "IT COULD NOT BE WRITTEN DOWN";
}
static const TitleExtra k_page = { "LEAVE A MESSAGE", "FOR WHOEVER COMES THIS WAY", can_write, opened, row_count, row_can, row_text, row_help, row_move, writing, row_draw, row_choose };

static void init(void) {
    g_titleExtra = &k_page;
    if (getenv("PORT_PHANTOMS")) s_on = 1;
}

static const PortSetting k_settings[] = {
    { "phantoms", &s_on, 0, 1, "bloodstains are where you died, white phantoms show how, and there are messages, which are written in the pause menu. "
      "Files of friends go into the folder phantoms beside this file. Nothing in the game changes with it, in Klassic neither",
      SETTING_GAME, "WHITE PHANTOMS", "BLOODSTAINS, HOW YOU DIED THERE, AND MESSAGES. THE GAME STAYS AS IT IS, KLASSIC TOO", .looks = 1 },
};
const EvilMod evil_phantoms = {
    .name = "phantoms", .settings = k_settings, .settingCount = 1, .init = init, .draw_over = draw, .event = event,
};
