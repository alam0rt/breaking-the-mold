/* =============================================================================
 * saves.c  --  the file with the saved games
 * =============================================================================
 * skullmonkeys.sav, beside the settings (host_options.c). PORT_SAVES=path uses
 * another file, also in a scripted test run, which otherwise has no saves.
 * ========================================================================== */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_runtime.h"
#include "host_options.h"
#include "port_saves.h"

static const char k_magic[8] = "SKMSAVE1";
_Static_assert(sizeof(SavedGame) == 24, "the file holds these as they are");

static SavedGame s_games[PORT_SAVE_SLOTS];
static char s_path[1024];
static int  s_on = -1;

static unsigned int checksum(const SavedGame *game) {
    const unsigned char *b = (const unsigned char *)game;
    unsigned int sum = 1;
    size_t i;
    for (i = 0; i < offsetof(SavedGame, checksum); i++) sum += b[i];
    return sum;
}

static int used(int slot) {
    return slot >= 0 && slot < PORT_SAVE_SLOTS && s_games[slot].level;
}

/* Keeps a file that this version cannot read, instead of writing over it. */
static void set_aside(void) {
    char bad[1040];
    snprintf(bad, sizeof(bad), "%s.bad", s_path);
    if (rename(s_path, bad) == 0) port_log("saves: %s is damaged; kept as %s", s_path, bad);
}

static void load(void) {
    char magic[sizeof(k_magic)];
    int i, damaged;
    FILE *f = fopen(s_path, "rb");
    if (!f) return;
    damaged = fread(magic, 1, sizeof(magic), f) != sizeof(magic) || memcmp(magic, k_magic, sizeof(magic)) != 0
              || fread(s_games, sizeof(SavedGame), PORT_SAVE_SLOTS, f) != PORT_SAVE_SLOTS;
    fclose(f);
    if (damaged) memset(s_games, 0, sizeof(s_games));
    for (i = 0; i < PORT_SAVE_SLOTS; i++) {
        if (used(i) && s_games[i].checksum != checksum(&s_games[i])) {
            memset(&s_games[i], 0, sizeof(SavedGame));
            damaged = 1;
        }
    }
    if (damaged) set_aside();
}

int port_saves_on(void) {
    if (s_on < 0) {
        const char *env = getenv("PORT_SAVES");
        if (env && *env) snprintf(s_path, sizeof(s_path), "%s", env);
        else if (!host_options_scripted() && host_options_dir()[0])
            snprintf(s_path, sizeof(s_path), "%sskullmonkeys.sav", host_options_dir());
        s_on = s_path[0] != 0;
        if (s_on) load();
    }
    return s_on;
}

int g_portPasswords = 1;
int port_passwords(void) { return g_portPasswords || !port_saves_on(); }

static int write_file(void) {
    char tmp[1040];
    int ok;
    FILE *f;
    /* To a second file first: a crash here must not lose the other saves. */
    snprintf(tmp, sizeof(tmp), "%s.new", s_path);
    f = fopen(tmp, "wb");
    ok = f && fwrite(k_magic, 1, sizeof(k_magic), f) == sizeof(k_magic)
         && fwrite(s_games, sizeof(SavedGame), PORT_SAVE_SLOTS, f) == PORT_SAVE_SLOTS;
    if (f && fclose(f) != 0) ok = 0;
    if (ok && rename(tmp, s_path) == 0) return 1;
    port_log("saves: cannot write %s", s_path);
    remove(tmp);
    return 0;
}

const SavedGame *port_saves_get(int slot) {
    return port_saves_on() && used(slot) ? &s_games[slot] : 0;
}

int port_saves_newest(void) {
    int i, best = -1;
    if (!port_saves_on()) return -1;
    for (i = 0; i < PORT_SAVE_SLOTS; i++) {
        if (used(i) && (best < 0 || s_games[i].order > s_games[best].order)) best = i;
    }
    return best;
}

int port_saves_step(int slot, int by) {
    int i;
    for (i = 0; i < PORT_SAVE_SLOTS; i++) {
        slot = (slot + by + PORT_SAVE_SLOTS) % PORT_SAVE_SLOTS;
        if (used(slot)) return slot;
    }
    return -1;
}

int port_saves_put(int slot, SavedGame *game) {
    int i, newest = port_saves_newest();
    SavedGame before;
    if (!s_on) return -1;
    if (slot < 0) {
        slot = 0;
        for (i = 0; i < PORT_SAVE_SLOTS; i++) {
            if (!used(i)) { slot = i; break; }
            if (s_games[i].order < s_games[slot].order) slot = i;
        }
    }
    game->order = newest < 0 ? 1 : s_games[newest].order + 1;
    game->checksum = checksum(game);
    before = s_games[slot];
    s_games[slot] = *game;
    if (write_file()) return slot;
    s_games[slot] = before;
    return -1;
}

int port_saves_erase(int slot) {
    SavedGame before;
    if (!port_saves_get(slot)) return 0;
    before = s_games[slot];
    memset(&s_games[slot], 0, sizeof(SavedGame));
    if (write_file()) return 1;
    s_games[slot] = before;
    return 0;
}
