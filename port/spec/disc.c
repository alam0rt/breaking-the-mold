/* =============================================================================
 * disc.c  --  reading the player's disc image
 * =============================================================================
 * The levels are in GAME.BLB, which the port reads by itself. The films (*.STR)
 * and the music (*.XA) are only on the disc. game_files.c says which image it is.
 * If the game is a loose GAME.BLB, .bin, .img and .iso files are tried in the usual
 * folders, and a raw one is preferred because its sound is complete.
 * ========================================================================== */
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "disc.h"
#include "port_runtime.h"

enum { PLAIN = 2048, RAW = 2352, RAW_HEADER = 24 };     /* sync, address, subheader */

static FILE *s_file;
static int   s_size;            /* of a sector in the image */
static int   s_looked;          /* for one, already */
static char  s_path[1024];

static unsigned get32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }

int disc_is_raw(void) { return s_size == RAW; }

static int is_volume(FILE *f, int size) {
    unsigned char id[6];
    long at = 16L * size + (size == RAW ? RAW_HEADER : 0);
    return fseek(f, at, SEEK_SET) == 0 && fread(id, 1, 6, f) == 6 && memcmp(id, "\1CD001", 6) == 0;
}

int disc_read(int sector, DiscSector *to) {
    unsigned char raw[RAW];
    memset(to, 0, sizeof(*to));
    if (!s_file || sector < 0 || fseek(s_file, (long)sector * s_size, SEEK_SET) != 0) return 0;
    if (s_size == PLAIN) {
        to->bytes = PLAIN;
        to->channel = to->sound = -1;
        return fread(to->data, 1, PLAIN, s_file) == PLAIN;
    }
    if (fread(raw, 1, RAW, s_file) != RAW) return 0;
    to->channel = raw[17];
    to->sound = (raw[18] & 0x04) != 0;
    to->bytes = raw[18] & 0x20 ? 2324 : PLAIN;
    memcpy(to->data, raw + RAW_HEADER, (size_t)to->bytes);
    return 1;
}

int disc_find(const char *name, int *sector, int *count) {
    DiscSector s;
    int dir, sectors, i;
    if (!s_file || !disc_read(16, &s)) return 0;
    dir = (int)get32(s.data + 158);
    sectors = (int)(get32(s.data + 166) / PLAIN);
    for (; sectors > 0; sectors--, dir++) {
        if (!disc_read(dir, &s)) return 0;
        for (i = 0; i + 33 < PLAIN && s.data[i]; i += s.data[i]) {
            const unsigned char *e = s.data + i;
            if (e[32] >= strlen(name) && strncasecmp((const char *)e + 33, name, strlen(name)) == 0) {
                *sector = (int)get32(e + 2);
                *count = (int)(get32(e + 10) / PLAIN);
                return 1;
            }
        }
    }
    return 0;
}

/* The volume says how long it is. A few images leave out empty sectors at the end. */
static int is_cut_short(void) {
    enum { SPARE = 150 };
    static DiscSector s;
    int sector, count;
    if (!disc_read(16, &s) || fseek(s_file, 0, SEEK_END) != 0) return 1;
    if (ftell(s_file) / s_size < (long)get32(s.data + 80) - SPARE) return 1;
    return !disc_find("GAME.BLB", &sector, &count) || !disc_read(sector + count - 1, &s);
}

static GameCheck check(void) {
    static DiscSector s[2];
    unsigned char start[2 * PLAIN];
    int sector, count, i;
    if (!disc_find("GAME.BLB", &sector, &count)) return GAME_OTHER;
    for (i = 0; i < 2; i++) {
        if (!disc_read(sector + i, &s[i])) return GAME_CUT_SHORT;
        memcpy(start + i * PLAIN, s[i].data, PLAIN);
    }
    i = game_files_check_header(start);
    return i == GAME_GOOD && is_cut_short() ? GAME_CUT_SHORT : (GameCheck)i;
}

const char *disc_path(void) { return s_file ? s_path : ""; }

static GameCheck try_image(const char *path) {
    FILE *f = fopen(path, "rb");
    FILE *old = s_file;
    int old_size = s_size;
    GameCheck good;
    if (!f) return GAME_MISSING;
    s_file = f;
    s_size = is_volume(f, RAW) ? RAW : is_volume(f, PLAIN) ? PLAIN : 0;
    good = s_size ? check() : GAME_OTHER;
    if (good == GAME_GOOD) {
        if (old) fclose(old);
        snprintf(s_path, sizeof(s_path), "%s", path);
        port_log("disc: %s (%s)", path, s_size == RAW ? "raw" : "plain: a little of the sound is missing");
        return good;
    }
    fclose(f);
    s_file = old;
    s_size = old_size;
    return good;
}

GameCheck disc_use(const char *path) {
    GameCheck good = try_image(path);
    if (good == GAME_GOOD) s_looked = 1;
    return good;
}

static int is_image(const char *name) {
    const char *dot = strrchr(name, '.');
    return dot && (strcasecmp(dot, ".bin") == 0 || strcasecmp(dot, ".img") == 0 || strcasecmp(dot, ".iso") == 0);
}

int disc_open(void) {
    const char *env = getenv("SKULLMONKEYS_DISC"), *blb = port_cd_path();
    char beside[1024] = "";
    const char *folders[] = { ".", "disks", "disks/pal", beside, game_files_folder() };
    size_t i;

    if (s_looked) return s_file != NULL;
    s_looked = 1;
    if (env && *env) {
        if (try_image(env) != GAME_GOOD) port_log("disc: %s is not an image of the game's disc", env);
        return s_file != NULL;
    }
    if (strrchr(blb, '/')) snprintf(beside, sizeof(beside), "%.*s", (int)(strrchr(blb, '/') - blb), blb);
    for (i = 0; i < sizeof(folders) / sizeof(folders[0]) && s_size != RAW; i++) {
        DIR *d = folders[i][0] ? opendir(folders[i]) : NULL;
        struct dirent *e;
        if (!d) continue;
        while (s_size != RAW && (e = readdir(d)) != NULL) {
            char path[1400];
            if (!is_image(e->d_name)) continue;
            snprintf(path, sizeof(path), "%s/%s", folders[i], e->d_name);
            if (!s_file || !disc_is_raw()) try_image(path);
        }
        closedir(d);
    }
    if (!s_file) port_log("disc: no image of the disc found, so no films and no music (set SKULLMONKEYS_DISC)");
    return s_file != NULL;
}
