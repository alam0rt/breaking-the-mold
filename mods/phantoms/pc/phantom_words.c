/* phantom_words.c  --  what a message can say: the player's own words for now, or these lists.
 *
 * Before messages come from strangers it is to be the lists only (btm-7hc.5): then there is nothing to read
 * that should not be there. The files have the numbers. So new ones go at the END of a list, and none
 * is ever taken out or moved. */
#include <stdio.h>
#include <string.h>

#include "phantoms.h"

static const char *const k_forms[] = {
    "%s AHEAD", "BEWARE OF %s", "TRY %s", "NEED %s", "NO %s HERE", "PRAISE THE %s", "IF ONLY I HAD %s",
    "VISIONS OF %s", "COULD THIS BE %s", "TIME FOR %s", "ALWAYS %s", "HURRAH FOR %s", "FIRST %s", "%s",
};
static const char *const k_words[] = {
    "MONKEY", "MANY MONKEYS", "BOSS", "KLOGG", "AMBUSH", "BOTTOMLESS PIT", "TRAP", "SECRET", "HIDDEN PATH", "DEAD END",
    "CLAYBALLS", "SWIRLY Q", "HALO", "EXTRA LIFE", "GREEN BULLET", "PHART HEAD", "PHOENIX HAND", "UNIVERSE ENEMA", "SUPER WILLIE", "1970",
    "JUMPING", "BOUNCING", "DUCKING", "SHOOTING", "RUNNING", "WAITING", "TURNING BACK", "LEAP OF FAITH", "GOING LEFT", "GOING RIGHT",
    "GOING UP", "GOING DOWN", "LIAR", "FRIEND", "CLAY", "PATIENCE", "HOPE", "DESPAIR", "BEANS", "DEATH",
};
static const char *const k_joins[] = { "NOTHING MORE", "AND THEN", "BUT", "THEREFORE", "OR ELSE", "IN SHORT" };
#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

int words_count(int list) { return list == WORDS_FORM ? COUNT(k_forms) : list == WORDS_WORD ? COUNT(k_words) : COUNT(k_joins); }
void words_choice(char *out, unsigned size, int list, int i) {
    if (list == WORDS_FORM) snprintf(out, size, k_forms[i], "...");
    else snprintf(out, size, "%s", list == WORDS_WORD ? k_words[i] : k_joins[i]);
}
static int within(int v, int n) { return v >= 0 && v < n; }
int words_letter(int c) {
    if (c >= 'a' && c <= 'z') return c - 32;
    return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (c && strchr(" .,:!?-'", c)) ? c : 0;
}
int words_fit(const Message *m) {
    const char *c;
    for (c = m->text; *c; c++) if (words_letter(*c) != *c) return 0;
    if (m->text[0]) return 1;
    return within(m->form, COUNT(k_forms)) && within(m->word, COUNT(k_words)) && within(m->join, COUNT(k_joins))
        && within(m->form2, COUNT(k_forms)) && within(m->word2, COUNT(k_words));
}
void words_say(const Message *m, char *out, unsigned size) {
    int n;
    if (m->text[0]) {
        snprintf(out, size, "%s", m->text);
        return;
    }
    n = snprintf(out, size, k_forms[m->form], k_words[m->word]);
    if (!m->join || n < 0 || (unsigned)n >= size) return;
    n += snprintf(out + n, size - (unsigned)n, " %s ", k_joins[m->join]);
    if ((unsigned)n < size) snprintf(out + n, size - (unsigned)n, k_forms[m->form2], k_words[m->word2]);
}
