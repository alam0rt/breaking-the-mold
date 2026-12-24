/* =============================================================================
 * hd_pack.c  --  better pictures, made by tools/hdpack.py from the player's disc
 * =============================================================================
 * A pack is a folder: PORT_HD=path, or "hd" beside the settings file, or "hd"
 * in the current folder. A picture in it is named after the compressed picture
 * it stands for (pictures/<64-bit FNV-1a of the bytes>.qoi), so it fits every
 * version of the game that has that picture, and never a changed one.
 *
 * films/MVWIN.film is a film: "SKFILM1\0", width, height and number of frames,
 * for each frame where it starts, its size and the hash of the disc's frame,
 * then the frames as JPEG pictures. All numbers have their lowest byte first.
 * ========================================================================== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hd_pack.h"
#include "host_options.h"
#include "port_runtime.h"

typedef unsigned char U8;

enum { HEADER = 14, SIZE_MAX_PIXELS = 4096 * 4096 };

static unsigned get32be(const U8 *p) { return (unsigned)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

/* The QOI format (qoiformat.org). NULL if the file is damaged. */
static U8 *qoi_read(const U8 *p, size_t size, int *w, int *h) {
    U8 seen[64][4], c[4] = { 0, 0, 0, 255 }, *out, *to, *end;
    const U8 *stop = p + size;
    unsigned wide, high;
    int run = 0;

    if (size < HEADER || memcmp(p, "qoif", 4) != 0) return NULL;
    wide = get32be(p + 4);
    high = get32be(p + 8);
    if (!wide || !high || wide > 16384 || high > SIZE_MAX_PIXELS / wide) return NULL;
    if (!(out = malloc((size_t)wide * high * 4))) return NULL;
    memset(seen, 0, sizeof(seen));
    p += HEADER;
    for (to = out, end = out + (size_t)wide * high * 4; to < end; to += 4) {
        if (run) {
            run--;
        } else {
            int op, more;
            if (p >= stop) goto damaged;
            op = *p++;
            more = op == 0xFE ? 3 : op == 0xFF ? 4 : op >> 6 == 2 ? 1 : 0;
            if (stop - p < more) goto damaged;
            if (op == 0xFE || op == 0xFF) {
                memcpy(c, p, (size_t)more);
            } else if (op >> 6 == 0) {
                memcpy(c, seen[op], 4);
            } else if (op >> 6 == 1) {
                c[0] += (op >> 4 & 3) - 2;
                c[1] += (op >> 2 & 3) - 2;
                c[2] += (op & 3) - 2;
            } else if (op >> 6 == 2) {
                int green = (op & 63) - 32;
                c[0] += green - 8 + (*p >> 4);
                c[1] += green;
                c[2] += green - 8 + (*p & 15);
            } else {
                run = op & 63;
            }
            p += more;
            memcpy(seen[(c[0] * 3 + c[1] * 5 + c[2] * 7 + c[3] * 11) & 63], c, 4);
        }
        memcpy(to, c, 4);
    }
    *w = (int)wide;
    *h = (int)high;
    return out;
damaged:
    free(out);
    return NULL;
}

static FILE *open_in_pack(const char *name) {
    const char *env = getenv("PORT_HD");
    char path[1200];
    FILE *f = NULL;
    if (env && *env) {
        snprintf(path, sizeof(path), "%s/%s", env, name);
        return fopen(path, "rb");
    }
    if (host_options_dir()[0]) {
        snprintf(path, sizeof(path), "%shd/%s", host_options_dir(), name);
        f = fopen(path, "rb");
    }
    if (!f) {
        snprintf(path, sizeof(path), "hd/%s", name);
        f = fopen(path, "rb");
    }
    return f;
}

static unsigned long long hash_of(const U8 *data, unsigned size) {
    unsigned long long hash = 0xcbf29ce484222325ull;
    unsigned i;
    for (i = 0; i < size; i++) hash = (hash ^ data[i]) * 0x100000001b3ull;
    return hash;
}

unsigned char *hd_picture(const unsigned char *data, unsigned size, int *w, int *h) {
    char name[48];
    U8 *file = NULL, *out = NULL;
    long length;
    FILE *f;

    if (!g_host_options.hd) return NULL;
    snprintf(name, sizeof(name), "pictures/%016llx.qoi", hash_of(data, size));
    if (!(f = open_in_pack(name))) return NULL;
    if (fseek(f, 0, SEEK_END) == 0 && (length = ftell(f)) > 0 && fseek(f, 0, SEEK_SET) == 0
        && (file = malloc((size_t)length)) && fread(file, 1, (size_t)length, f) == (size_t)length) {
        out = qoi_read(file, (size_t)length, w, h);
    }
    fclose(f);
    free(file);
    if (out) port_log("hd: %s, %d x %d", name, *w, *h);
    else port_log("hd: %s is damaged; showing the disc's own picture", name);
    return out;
}

/* ---- films ---------------------------------------------------------------- */

enum { ENTRY = 16, FRAME_MAX = 8 << 20 };

static struct Film {
    FILE *f;
    int w, h, count;
    U8 *table, *data, *rgba;
} s_film;

static unsigned get32(const U8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }

void hd_film_close(void) {
    if (s_film.f) fclose(s_film.f);
    free(s_film.table);
    free(s_film.data);
    free(s_film.rgba);
    memset(&s_film, 0, sizeof(s_film));
}

int hd_film_open(const char *name) {
    char path[64];
    U8 head[20];
    hd_film_close();
    if (!g_host_options.hd) return 0;
    snprintf(path, sizeof(path), "films/%.*s.film", (int)strcspn(name, "."), name);
    if (!(s_film.f = open_in_pack(path))) return 0;
    if (fread(head, 1, sizeof(head), s_film.f) == sizeof(head) && memcmp(head, "SKFILM1", 8) == 0) {
        unsigned w = get32(head + 8), h = get32(head + 12), count = get32(head + 16);
        if (w && h && w <= 4096 && h <= 4096 && count && count < 100000) {
            s_film.w = (int)w;
            s_film.h = (int)h;
            s_film.count = (int)count;
            s_film.table = malloc((size_t)count * ENTRY);
            s_film.rgba = malloc((size_t)w * h * 4);
            if (s_film.table && s_film.rgba && fread(s_film.table, ENTRY, count, s_film.f) == count) {
                port_log("hd: %s, %u x %u, %u frames", path, w, h, count);
                return 1;
            }
        }
    }
    port_log("hd: %s is damaged; showing the disc's own film", path);
    hd_film_close();
    return 0;
}

const unsigned char *hd_film_frame(int number, const unsigned char *data, unsigned size, int *w, int *h) {
    const U8 *entry;
    U8 *room;
    unsigned at, length;
    unsigned long long hash;
    if (!s_film.f || number < 1 || number > s_film.count) return NULL;
    entry = s_film.table + (size_t)(number - 1) * ENTRY;
    at = get32(entry);
    length = get32(entry + 4);
    hash = get32(entry + 8) | (unsigned long long)get32(entry + 12) << 32;
    if (!length || length > FRAME_MAX || hash != hash_of(data, size)) return NULL;
    if (!(room = realloc(s_film.data, length))) return NULL;
    s_film.data = room;
    if (fseek(s_film.f, (long)at, SEEK_SET) != 0 || fread(room, 1, length, s_film.f) != length
        || !jpeg_picture(room, length, s_film.w, s_film.h, s_film.rgba)) return NULL;
    *w = s_film.w;
    *h = s_film.h;
    return s_film.rgba;
}
