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
#include "library.h"

enum { PLAIN = 2048, RAW = 2352, RAW_HEADER = 24 };     /* sync, address, subheader */

static FILE *s_file;
static DiscImage s_image;
static int   s_looked;          /* for one, already */
static char  s_path[1024];

static unsigned get32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }

int disc_is_raw(void) { return s_image.stride == RAW; }

static int is_volume(FILE *f, int size) {
    unsigned char id[6];
    long at = 16L * size + (size == RAW ? RAW_HEADER : 0);
    return fseek(f, at, SEEK_SET) == 0 && fread(id, 1, 6, f) == 6 && memcmp(id, "\1CD001", 6) == 0;
}

static int read_sector(FILE *file, int size, int sector, DiscSector *to) {
    unsigned char raw[RAW];
    memset(to, 0, sizeof(*to));
    if (!file || sector < 0 || sector > 0x7fffffff / size || fseek(file, (long)sector * size, SEEK_SET) != 0) return 0;
    if (size == PLAIN) {
        to->bytes = PLAIN;
        to->channel = to->sound = -1;
        return fread(to->data, 1, PLAIN, file) == PLAIN;
    }
    if (fread(raw, 1, RAW, file) != RAW) return 0;
    to->channel = raw[17];
    to->sound = (raw[18] & 0x04) != 0;
    to->bytes = raw[18] & 0x20 ? 2324 : PLAIN;
    memcpy(to->data, raw + RAW_HEADER, (size_t)to->bytes);
    return 1;
}

int disc_read(int sector, DiscSector *to) {
    if (library_mounted()) return library_disc_read(sector, to);
    return read_sector(s_file, s_image.stride, sector, to);
}

int disc_find(const char *name, int *sector, int *count) {
    int i;
    if (library_mounted()) return library_disc_find(name, sector, count);
    for (i = 0; i < s_image.count; ++i) {
        const DiscFile *entry = &s_image.files[i];
        if (!strcasecmp(entry->name, name)) {
            *sector = entry->sector;
            *count = entry->count;
            return 1;
        }
    }
    return 0;
}

static int by_sector(const void *a, const void *b) {
    return ((const DiscFile *)a)->sector - ((const DiscFile *)b)->sector;
}

/* Read only the root. Imports inspect a second image without replacing the playing disc. */
GameCheck disc_inspect(FILE *file, DiscImage *image, unsigned char header[4096]) {
    DiscSector s;
    unsigned dir, blocks, total, i, blb = 0;
    int size = is_volume(file, RAW) ? RAW : is_volume(file, PLAIN) ? PLAIN : 0;
    if (!size || !read_sector(file, size, 16, &s)) return GAME_OTHER;
    if (fseek(file, 0, SEEK_END) || ftell(file) < 0) return GAME_MISSING;
    total = ftell(file) / size;
    /* Some rips omit empty sectors after the last file. */
    if (total + 150 < get32(s.data + 80)) return GAME_CUT_SHORT;
    dir = get32(s.data + 158);
    blocks = get32(s.data + 166) / PLAIN;
    if (dir >= total || blocks > total - dir) return GAME_OTHER;
    image->count = 0;
    image->stride = size;
    for (; blocks; --blocks, ++dir) {
        if (!read_sector(file, size, dir, &s)) return GAME_CUT_SHORT;
        for (i = 0; i < PLAIN && s.data[i]; i += s.data[i]) {
            const unsigned char *e = s.data + i;
            DiscFile *entry;
            unsigned len, start, bytes;
            if (e[0] < 34 || i + e[0] > PLAIN || 33 + e[32] > e[0]) return GAME_OTHER;
            if (e[25] & 2) continue; /* directory */
            for (len = 0; len < e[32] && e[33 + len] != ';'; ++len) {}
            if (!len || len >= sizeof(entry->name) || image->count >= DISC_FILES) return GAME_OTHER;
            entry = &image->files[image->count++];
            memcpy(entry->name, e + 33, len);
            entry->name[len] = 0;
            if (strspn(entry->name, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-") != len) return GAME_OTHER;
            start = get32(e + 2);
            bytes = get32(e + 10);
            if (start >= total || bytes > (total - start) * PLAIN) return GAME_CUT_SHORT;
            entry->sector = start;
            entry->count = (bytes + PLAIN - 1) / PLAIN;
            if (!strcasecmp(entry->name, "GAME.BLB")) {
                if (blb || bytes < 4096 || bytes % PLAIN || entry->count > 65535) return GAME_OTHER;
                blb = start;
            }
        }
    }
    if (!blb) return GAME_OTHER;
    qsort(image->files, image->count, sizeof(DiscFile), by_sector);
    for (i = 0; i < 2; ++i) {
        if (!read_sector(file, size, blb + i, &s)) return GAME_CUT_SHORT;
        memcpy(header + i * PLAIN, s.data, PLAIN);
    }
    return game_files_check_header(header);
}

const char *disc_path(void) { return s_file ? s_path : ""; }

static GameCheck try_image(const char *path) {
    FILE *f = fopen(path, "rb");
    DiscImage image;
    unsigned char header[4096];
    GameCheck good;
    if (!f) return GAME_MISSING;
    good = disc_inspect(f, &image, header);
    if (good == GAME_GOOD) {
        if (s_file) fclose(s_file);
        s_file = f;
        s_image = image;
        snprintf(s_path, sizeof(s_path), "%s", path);
        port_log("disc: %s (%s)", path, disc_is_raw() ? "raw" : "plain: a little of the sound is missing");
    } else fclose(f);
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

    if (library_mounted()) return library_has_disc();
    if (s_looked) return s_file != NULL;
    s_looked = 1;
    if (env && *env) {
        if (try_image(env) != GAME_GOOD) port_log("disc: %s is not an image of the game's disc", env);
        return s_file != NULL;
    }
    if (strrchr(blb, '/')) snprintf(beside, sizeof(beside), "%.*s", (int)(strrchr(blb, '/') - blb), blb);
    for (i = 0; i < sizeof(folders) / sizeof(folders[0]) && !disc_is_raw(); i++) {
        DIR *d = folders[i][0] ? opendir(folders[i]) : NULL;
        struct dirent *e;
        if (!d) continue;
        while (!disc_is_raw() && (e = readdir(d)) != NULL) {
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
