/* =============================================================================
 * hd_pack.c  --  better pictures, made by tools/hdpack.py from the player's disc
 * =============================================================================
 * A pack is a folder: PORT_HD=path, or "hd" beside the settings file, or "hd"
 * in the current folder. A picture in it is named after the compressed picture
 * it stands for (pictures/<64-bit FNV-1a of the bytes>.qoi), so it fits every
 * version of the game that has that picture, and never a changed one.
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

unsigned char *hd_picture(const unsigned char *data, unsigned size, int *w, int *h) {
    unsigned long long hash = 0xcbf29ce484222325ull;
    char name[48];
    U8 *file = NULL, *out = NULL;
    long length;
    unsigned i;
    FILE *f;

    if (!g_host_options.hd) return NULL;
    for (i = 0; i < size; i++) hash = (hash ^ data[i]) * 0x100000001b3ull;
    snprintf(name, sizeof(name), "pictures/%016llx.qoi", hash);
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
