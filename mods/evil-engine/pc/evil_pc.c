/* evil_pc.c  --  fills the port's hooks, and passes them on to the mods. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>

#include "evil.h"
#include "intro.h"
#include "play.h"
#include "play_pc.h"
#include "port_runtime.h"
#include "port_saves.h"

#define EACH(m, what) \
    const EvilMod *const *m; \
    for (m = g_evilMods; *m; m++) if ((*m)->what)

static int s_skip = 1;

/* Not when a test drives the port, or asks for a level. */
int evil_intro_unwanted(void) { return s_skip && !host_options_scripted() && !getenv("PORT_LEVEL"); }

static const PortSetting k_own[] = {
    { "classic", &g_evilClassic, 0, 1, "custom games as on the PlayStation: everything that changes how the game plays or looks is off, and keeps its own setting for later",
      SETTING_GAME, "ALL AS IN KLASSIC", "EVERYTHING BELOW IS OFF, AND KEEPS ITS SETTING FOR LATER", .play = EVIL_OWN },
    { "skip_intro", &s_skip, 0, 1, "go straight to the menu, without the warnings, films and pages before it",
      SETTING_GAME, "SKIP INTRO", "STRAIGHT TO THIS MENU WHEN THE GAME STARTS" },
    { "passwords", &g_portPasswords, 0, 1, "show and ask for passwords as the original does; the game is saved after each world anyway",
      SETTING_GAME, "PASSWORDS", "SHOWN AND ASKED FOR AS WELL AS SAVED GAMES" },
};
enum { OWN = sizeof(k_own) / sizeof(k_own[0]) };

static const PortSetting *setting(int i) {
    if (i < OWN) return &k_own[i];
    i -= OWN;
    { EACH(m, settings) {
        if (i < (*m)->settingCount) return &(*m)->settings[i];
        i -= (*m)->settingCount;
    } }
    return 0;
}
static int key(int sym) { EACH(m, key) if ((*m)->key(sym)) return 1; return 0; }
static void loop(void) { EACH(m, loop) (*m)->loop(); }
static void ask_muffle(void);
static void frame(void) {
    { EACH(m, frame) (*m)->frame(); }
    ask_muffle();
}
/* While mods are checked ten pictures a second are enough, and the rest of the time is for the steps. */
static int show(void) {
    static Uint32 last;
    if (g_portJob) return 1;                /* nobody is looking */
    if (evil_checking()) {
        Uint32 now = SDL_GetTicks();
        if (now - last < 100) return 1;
        last = now;
    }
    { EACH(m, show) if ((*m)->show()) return 1; }
    return 0;
}
static void draw_over(void) { EACH(m, draw_over) (*m)->draw_over(); }
static void quit(void) { EACH(m, quit) (*m)->quit(); }
static int song(int level, int stage) { EACH(m, song) if ((*m)->song(level, stage)) return 1; return 0; }

int evil_more_memory(void) {
    int most = 0, n;
    { EACH(m, more_memory) if ((n = (*m)->more_memory()) > most) most = n; }
    return most;
}
void evil_muffle_set(float amount);         /* muffle.c */
void evil_muffle_mix(short *lr, int frames, int music);
static void ask_muffle(void) {
    float most = 0, v;
    { EACH(m, muffle) if ((v = (*m)->muffle()) > most) most = v; }
    evil_muffle_set(most);
}
static void sound(short *lr, int frames, int music) {
    { EACH(m, sound) (*m)->sound(lr, frames, music); }
    evil_muffle_mix(lr, frames, music);
}

static void game(int saved, int slot) {
    const SavedGame *g = port_saves_get(slot);
    evil_game(saved ? EVIL_GAME_SAVED : g ? EVIL_GAME_LOADED : EVIL_GAME_NEW, slot, g ? (int)g->order : 0);
    if (!saved) play_begin(g);
}

const char *evil_event_name(EvilWhat what) {
    static const char *const k[] = { "stage start", "stage left", "step", "pickup", "used", "jump", "bounce",
                                     "land", "hurt", "died", "secret", "enemy beaten", "code", "new game", "game loaded",
                                     "game saved", "game finished" };
    return (unsigned)what < sizeof(k) / sizeof(k[0]) ? k[what] : "?";
}

void evil_pass_on(const EvilEvent *e) {
    static int log = -1;
    if (log < 0) log = getenv("PORT_LOG_EVENTS") != 0;
    if (log && e->what != EVIL_STEP)
        port_log("event: %s, kind %d, count %d%s, at %d,%d", evil_event_name(e->what), e->kind, e->count, e->again ? ", again" : "", e->x, e->y);
    { EACH(m, event) (*m)->event(e); }
}

int evil_hold(unsigned pressed) {
    int waits = 0;
    EACH(m, hold) waits |= (*m)->hold(pressed);
    return waits;
}
void evil_rules(char *out, unsigned size) {
    out[0] = 0;
    { EACH(m, rule) {
        const char *word = (*m)->rule();
        size_t n = strlen(out);
        if (word) snprintf(out + n, size - n, "%s%s", n ? "," : "", word);
    } }
    if (!out[0]) snprintf(out, size, "original");
}

const char *evil_unofficial(void) {
    static char name[32];
    const char *why;
    int i;
    { EACH(m, unofficial) if ((why = (*m)->unofficial())) return why; }
    { EACH(m, rule) if ((*m)->rule()) {
        for (i = 0; (*m)->name[i] && i < (int)sizeof(name) - 1; i++) {
            char c = (*m)->name[i];
            name[i] = c == '-' ? ' ' : c >= 'a' && c <= 'z' ? (char)(c - 32) : c;
        }
        name[i] = 0;
        return name;
    } }
    return 0;
}

/* Before main, so that the port has nothing to call. */
__attribute__((constructor)) static void plug_in(void) {
    int i;
    g_portPasswords = 0;
    g_portHooks.setting = setting;
    g_portHooks.key = key;
    g_portHooks.loop = loop;
    g_portHooks.frame = frame;
    g_portHooks.show = show;
    g_portHooks.draw_over = draw_over;
    g_portHooks.quit = quit;
    g_portHooks.song = song;
    g_portHooks.sound = sound;
    g_portHooks.game = game;
    g_portHooks.mode = play_mode;
    g_portHooks.kept = play_kept;
    for (i = 0; setting(i); i++) play_know(setting(i));
    { EACH(m, init) (*m)->init(); }
}
