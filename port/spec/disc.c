/* =============================================================================
 * disc.c  --  reading the player's disc image
 * =============================================================================
 * The levels are in GAME.BLB, which the port reads by itself. The films (*.STR)
 * and the music (*.XA) are only on the disc. SKULLMONKEYS_DISC=path names an
 * image; otherwise .bin, .img and .iso files are tried in the usual folders, and
 * a raw one is preferred because its sound is complete.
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

static int try_image(const char *path) {
    FILE *f = fopen(path, "rb");
    FILE *old = s_file;
    int old_size = s_size, sector, count;
    if (!f) return 0;
    s_file = f;
    s_size = is_volume(f, RAW) ? RAW : is_volume(f, PLAIN) ? PLAIN : 0;
    if (s_size && disc_find("GAME.BLB", &sector, &count)) {
        if (old) fclose(old);
        port_log("disc: %s (%s)", path, s_size == RAW ? "raw" : "plain: a little of the sound is missing");
        return 1;
    }
    fclose(f);
    s_file = old;
    s_size = old_size;
    return 0;
}

static int is_image(const char *name) {
    const char *dot = strrchr(name, '.');
    return dot && (strcasecmp(dot, ".bin") == 0 || strcasecmp(dot, ".img") == 0 || strcasecmp(dot, ".iso") == 0);
}

int disc_open(void) {
    static int looked;
    const char *env = getenv("SKULLMONKEYS_DISC"), *blb = getenv("SKULLMONKEYS_BLB");
    char beside[1024] = "";
    const char *folders[] = { ".", "disks", "disks/pal", beside };
    size_t i;

    if (looked) return s_file != NULL;
    looked = 1;
    if (env && *env) {
        if (!try_image(env)) port_log("disc: %s is not an image of the game's disc", env);
        return s_file != NULL;
    }
    if (blb && strrchr(blb, '/')) snprintf(beside, sizeof(beside), "%.*s", (int)(strrchr(blb, '/') - blb), blb);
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
