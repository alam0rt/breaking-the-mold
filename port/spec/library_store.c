/* =============================================================================
 * library_store.c  --  copying the files off a disc image, and checking them
 * =============================================================================
 * The image is read once from start to end: its checksum covers every byte, also
 * those that are not kept. The receipt is written last, so an import that was
 * interrupted is never in the list.
 * ========================================================================== */
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "host_options.h"
#include "library_store.h"
#include "port_runtime.h"
#include "sha256.h"

#define RECEIPT "Skullmonkeys game files v1\n"

enum { RAW_SECTOR = 2352, BLOCK = 128 * RAW_SECTOR };

const char *store_dir(void) {
    static char root[1050];
    if (!root[0] && host_options_dir()[0]) snprintf(root, sizeof(root), "%slibrary", host_options_dir());
    return root;
}

void store_path(char *out, const char *hash, int receipt) {
    snprintf(out, STORE_PATH, "%s/%s%s%s", store_dir(), receipt ? "" : "objects/", hash, receipt ? ".txt" : "");
}

static int make_dir(const char *path) {
#if defined(_WIN32)
    return mkdir(path) == 0 || errno == EEXIST;
#else
    return mkdir(path, 0755) == 0 || errno == EEXIST;
#endif
}

static FILE *temporary(char *path) {
    int fd;
    FILE *f;
    snprintf(path, STORE_PATH, "%s/.import-XXXXXX", store_dir());
    fd = mkstemp(path);
    if (fd < 0) return NULL;
    f = fdopen(fd, "w+b");
    if (!f) {
        close(fd);
        remove(path);
    }
    return f;
}

static int put_in_place(const char *from, const char *to) {
#if defined(_WIN32)
    remove(to);                         /* rename does not replace a file there */
#endif
    return rename(from, to) == 0;
}

/* ---- checksums -------------------------------------------------------------- */

static unsigned s_done, s_total;        /* for the progress bar of a check */

static int hash_file(FILE *f, unsigned bytes, char hex[65]) {
    static unsigned char buf[1 << 18];
    Sha256 s;
    sha256_begin(&s);
    while (bytes) {
        unsigned n = bytes < sizeof(buf) ? bytes : sizeof(buf);
        if (fread(buf, 1, n, f) != n) return 0;
        sha256_add(&s, buf, n);
        bytes -= n;
        if (s_total) game_files_progress("CHECKING FILES", s_done += n, s_total);
    }
    sha256_end(&s, hex);
    return 1;
}

static int matches(const Asset *a) {
    char path[STORE_PATH], hash[65];
    FILE *f;
    int ok;
    store_path(path, a->hash, 0);
    f = fopen(path, "rb");
    if (!f) return 0;
    ok = hash_file(f, a->count * a->stride, hash) && fgetc(f) == EOF && !ferror(f) && !strcmp(hash, a->hash);
    fclose(f);
    return ok;
}

int store_has(const Asset *a) {
    char path[STORE_PATH];
    struct stat s;
    store_path(path, a->hash, 0);
    return stat(path, &s) == 0 && (unsigned long long)s.st_size == a->count * a->stride;
}

int store_verify(const Receipt *r) {
    unsigned i;
    int ok = 1;
    s_done = s_total = 0;
    for (i = 0; i < r->count; i++) s_total += r->assets[i].count * r->assets[i].stride;
    for (i = 0; i < r->count; i++) {
        if (matches(&r->assets[i])) continue;
        port_log("library: %s is missing or damaged, SHA-256 should be %s", r->assets[i].name, r->assets[i].hash);
        ok = 0;                         /* go on: the log then lists them all */
    }
    s_total = 0;
    return ok;
}

/* ---- which release it is ---------------------------------------------------- */

/* The data tells the language, also of a loose GAME.BLB. PAL English and US have
 * the same data and differ in the program; the three PAL programs are the same. */
static void identify(Receipt *r) {
    static const struct { const char *hash; LibraryLanguage language; } k_data[] = {
        { "58ed7ec2aee9a5666d2b9db04523cbf3d527b57dfbc8a52c3460f4da91c3f09e", LIB_ENGLISH },
        { "0458ce72c72f5e85352b03b9dd3f664a1bd2a87aecde8fb52149d87a6fb1b7ee", LIB_FRENCH },
        { "ede0144aabbde758b41ca32d6cd796ddc508403ee1daf403a9b21377b761c0b6", LIB_GERMAN },
    };
    static const struct { const char *serial, *hash; } k_programs[] = {
        { "SLES_010.90", "c659d3e0cb5dab30340299d927f3ed69e234bc2aae6805c65fa25bf007741f43" },
        { "SLES_010.91", "c659d3e0cb5dab30340299d927f3ed69e234bc2aae6805c65fa25bf007741f43" },
        { "SLES_010.92", "c659d3e0cb5dab30340299d927f3ed69e234bc2aae6805c65fa25bf007741f43" },
        { "SLUS_006.01", "2658344ee3b93753099b66b3e213240eceaa78689dc2ef5754c0a0dc7255dddd" },
    };
    LibraryRelease *v = &r->info;
    unsigned i, j;
    v->language = LIB_UNKNOWN;
    v->known = 0;
    for (i = 0; i < sizeof(k_data) / sizeof(k_data[0]); i++) {
        if (!strcmp(v->blb_sha256, k_data[i].hash)) v->language = k_data[i].language;
    }
    if (v->language == LIB_UNKNOWN) return;
    v->known = r->count == 1;                       /* a loose GAME.BLB */
    for (i = 0; i < r->count; i++) {
        for (j = 0; j < sizeof(k_programs) / sizeof(k_programs[0]); j++) {
            if (!strcmp(r->assets[i].name, k_programs[j].serial) && !strcmp(r->assets[i].hash, k_programs[j].hash)) v->known = 1;
        }
    }
}

/* ---- the receipt -------------------------------------------------------------- */

static int publish(const Receipt *r, const char *cue, const char *cue_hash) {
    const LibraryRelease *v = &r->info;
    char tmp[STORE_PATH], path[STORE_PATH], hash[65], date[32];
    time_t now = time(NULL);
    FILE *f = temporary(tmp);
    unsigned i;
    long end;
    int ok;
    if (!f) return 0;
    strftime(date, sizeof(date), "%Y-%m-%dT%H:%M:%SZ", gmtime(&now));
    fprintf(f, RECEIPT "Source: %s\nSource SHA-256: %s\nBytes: %u\nFormat: %s\nDisc ID: %s\nPlayable: %d\n",
            v->source, v->sha256, v->bytes, v->format, v->serial, v->playable);
    fprintf(f, "Language: %s\nKnown release: %s\nImported: %s\n", library_language_name(v->language), v->known ? "yes" : "no", date);
    if (cue) fprintf(f, "CUE: %s\nCUE SHA-256: %s\n", cue, cue_hash);
    fprintf(f, "\nThe files that were kept, in objects/ under their checksum. Sector: on the disc.\n"
               "2048 bytes a sector: data. 2328: a film or music, 4 bytes of XA subheader and 2324 of data.\n"
               "Files: %u\n", r->count);
    for (i = 0; i < r->count; i++) {
        const Asset *a = r->assets + i;
        fprintf(f, "%s %6u %6u %4u %s\n", a->hash, a->sector, a->count, a->stride, a->name);
    }
    end = ftell(f);
    ok = !ferror(f) && end > 0 && fseek(f, 0, SEEK_SET) == 0 && hash_file(f, (unsigned)end, hash) &&
         fseek(f, end, SEEK_SET) == 0 && fprintf(f, "Receipt SHA-256: %s\n", hash) > 0;
    if (fclose(f)) ok = 0;
    store_path(path, v->sha256, 1);
    if (ok && put_in_place(tmp, path)) return 1;
    remove(tmp);
    return 0;
}

static int is_hash(const char *s) { return strlen(s) == 64 && strspn(s, "0123456789abcdef") == 64; }

static int parse(FILE *f, const char *id, Receipt *r) {
    LibraryRelease *v = &r->info;
    char line[1200], expected[65], hash[65];
    unsigned i;
    long end;
    if (!fgets(line, sizeof(line), f) || strcmp(line, RECEIPT)) return 0;
    if (fscanf(f, "Source: %1023[^\n]\nSource SHA-256: %64s\nBytes: %u\nFormat: %11s\nDisc ID: %15s\nPlayable: %d\n",
               v->source, v->sha256, &v->bytes, v->format, v->serial, &v->playable) != 6 || strcmp(v->sha256, id)) return 0;
    do {
        if (!fgets(line, sizeof(line), f)) return 0;
    } while (sscanf(line, "Files: %u", &r->count) != 1);
    if (!r->count || r->count > MAX_ASSETS) return 0;
    r->blb = MAX_ASSETS;
    for (i = 0; i < r->count; i++) {
        Asset *a = r->assets + i;
        if (!fgets(line, sizeof(line), f) || sscanf(line, "%64s %u %u %u %31s", a->hash, &a->sector, &a->count, &a->stride, a->name) != 5 ||
            !is_hash(a->hash) || !a->count || a->count > 400000 || (a->stride != SECTOR && a->stride != STREAM)) return 0;
        if (!strcasecmp(a->name, "GAME.BLB") && a->stride == SECTOR && a->count <= 65535) r->blb = i;
    }
    if (r->blb == MAX_ASSETS) return 0;
    strcpy(v->blb_sha256, r->assets[r->blb].hash);
    v->blb_sectors = r->assets[r->blb].count;
    end = ftell(f);
    if (end <= 0 || fscanf(f, "Receipt SHA-256: %64s", expected) != 1 || fseek(f, 0, SEEK_SET) ||
        !hash_file(f, (unsigned)end, hash) || strcmp(hash, expected)) return 0;
    identify(r);
    return 1;
}

int store_load(const char *hash, Receipt *r) {
    char path[STORE_PATH];
    FILE *f;
    int ok;
    memset(r, 0, sizeof(*r));
    if (!is_hash(hash)) return 0;
    store_path(path, hash, 1);
    f = fopen(path, "rb");
    if (!f) return 0;
    ok = parse(f, hash, r);
    fclose(f);
    if (!ok) port_log("library: damaged receipt %s", path);
    return ok;
}

/* ---- importing ------------------------------------------------------------------ */

static int is_program(const char *name) {
    return !strncasecmp(name, "SLES_", 5) || !strncasecmp(name, "SLUS_", 5) || !strncasecmp(name, "SLPS_", 5) || !strncasecmp(name, "PAPX_", 5);
}

/* What the port plays, and the program, which tells the releases apart. The rest is
 * SYSTEM.CNF and padding. */
static int choose_files(Receipt *r, const DiscImage *image) {
    unsigned end = 0;
    int i;
    strcpy(r->info.serial, "UNKNOWN");
    for (i = 0; i < image->count; i++) {
        const DiscFile *e = image->files + i;           /* in the order of the disc */
        const char *ext = strrchr(e->name, '.');
        int stream = ext && (!strcasecmp(ext, ".XA") || !strcasecmp(ext, ".STR"));
        int blb = !strcasecmp(e->name, "GAME.BLB"), program = is_program(e->name);
        Asset *a = &r->assets[r->count];
        if (!stream && !blb && !program) continue;
        if (r->count >= MAX_ASSETS || !e->count || (unsigned)e->sector < end) return 0;
        if (program && strlen(e->name) < sizeof(r->info.serial)) strcpy(r->info.serial, e->name);
        if (blb) r->blb = r->count;
        strcpy(a->name, e->name);
        a->sector = e->sector;
        a->count = e->count;
        a->stride = stream && image->stride == RAW_SECTOR ? STREAM : SECTOR;
        end = a->sector + a->count;
        r->count++;
    }
    return 1;
}

typedef struct Import {
    FILE *file;
    Sha256 whole, object;
    unsigned pos, bytes, stride;        /* stride: of a sector in the image */
    unsigned char block[BLOCK];
} Import;

static int read_block(Import *s, unsigned bytes) {
    if (fread(s->block, 1, bytes, s->file) != bytes) return 0;
    sha256_add(&s->whole, s->block, bytes);
    s->pos += bytes;
    game_files_progress("IMPORTING", s->pos, s->bytes);
    return 1;
}

static int advance(Import *s, unsigned to) {
    if (to > s->bytes || to < s->pos) return 0;
    while (to > s->pos) if (!read_block(s, to - s->pos > BLOCK ? BLOCK : to - s->pos)) return 0;
    return 1;
}

static int extract(Import *s, Asset *a) {
    char tmp[STORE_PATH], path[STORE_PATH];
    FILE *f = temporary(tmp);
    unsigned left = a->count;
    int ok = 1;
    if (!f) return 0;
    sha256_begin(&s->object);
    while (ok && left) {
        unsigned i, n = left > BLOCK / s->stride ? BLOCK / s->stride : left;
        unsigned bytes = n * a->stride;
        ok = read_block(s, n * s->stride);
        if (!ok) break;
        if (s->stride == RAW_SECTOR) {
            unsigned offset = a->stride == SECTOR ? 24 : 20;
            for (i = 0; i < n; i++) memmove(s->block + i * a->stride, s->block + i * s->stride + offset, a->stride);
        }
        sha256_add(&s->object, s->block, bytes);
        ok = fwrite(s->block, 1, bytes, f) == bytes;
        left -= n;
    }
    if (fclose(f)) ok = 0;
    if (ok) {
        sha256_end(&s->object, a->hash);
        store_path(path, a->hash, 0);
        /* One that is there already is read, not trusted: importing again repairs. */
        if (!matches(a)) ok = put_in_place(tmp, path);
    }
    remove(tmp);
    return ok;
}

static int unpack(FILE *f, Receipt *r, unsigned stride) {
    Import *s = calloc(1, sizeof(*s));
    unsigned i;
    int ok;
    if (!s) return 0;
    s->file = f;
    s->bytes = r->info.bytes;
    s->stride = stride;
    sha256_begin(&s->whole);
    ok = fseek(f, 0, SEEK_SET) == 0;
    for (i = 0; ok && i < r->count; i++) ok = advance(s, r->assets[i].sector * stride) && extract(s, &r->assets[i]);
    ok = ok && advance(s, s->bytes);
    if (ok) sha256_end(&s->whole, r->info.sha256);
    free(s);
    return ok;
}

static const char *filename(const char *path) {
    const char *p = strrchr(path, '/');
    return p ? p + 1 : path;
}

static long file_size(FILE *f) {
    long size = fseek(f, 0, SEEK_END) ? -1 : ftell(f);
    rewind(f);
    return size;
}

GameCheck store_import(const char *path, const char *cue, Receipt *r) {
    DiscImage image = { .stride = SECTOR };
    LibraryRelease *v = &r->info;
    unsigned char header[4096];
    const char *ext = strrchr(path, '.');
    char cue_hash[65] = "", place[STORE_PATH];
    Receipt *prior;
    GameCheck check;
    long size;
    FILE *f;

    memset(r, 0, sizeof(*r));
    if (!store_dir()[0]) return GAME_IMPORT_FAILED;
    if (cue) {
        f = fopen(cue, "rb");
        if (!f) return GAME_MISSING;
        size = file_size(f);
        if (size < 0 || !hash_file(f, (unsigned)size, cue_hash)) size = -1;
        fclose(f);
        if (size < 0) return GAME_MISSING;
        cue = filename(cue);
        if (strpbrk(cue, "\r\n")) return GAME_OTHER;
    }
    f = fopen(path, "rb");
    if (!f) return GAME_MISSING;
    size = file_size(f);
    snprintf(v->source, sizeof(v->source), "%s", filename(path));
    if (size < 0 || strpbrk(v->source, "\r\n")) {
        fclose(f);
        return size < 0 ? GAME_MISSING : GAME_OTHER;
    }
    v->bytes = (unsigned)size;
    if (ext && !strcasecmp(ext, ".blb")) {
        check = fread(header, 1, sizeof(header), f) == sizeof(header) ? game_files_check_header(header) : GAME_OTHER;
        if (check != GAME_OTHER && (size % SECTOR || size / SECTOR > 65535)) check = GAME_CUT_SHORT;
        strcpy(v->format, "BLB");
        strcpy(v->serial, "BLB");
        strcpy(r->assets[0].name, "GAME.BLB");
        r->assets[0].count = (unsigned)size / SECTOR;
        r->assets[0].stride = SECTOR;
        r->count = 1;
    } else {
        check = disc_inspect(f, &image, header);
        strcpy(v->format, cue ? "CUE" : image.stride == RAW_SECTOR ? "BIN" : "ISO");
        if ((check == GAME_GOOD || check == GAME_JAPANESE) && !choose_files(r, &image)) check = GAME_OTHER;
    }
    if (check != GAME_GOOD && check != GAME_JAPANESE) {
        fclose(f);
        return check;
    }
    v->playable = check == GAME_GOOD;
    store_path(place, "", 0);
    if (!make_dir(store_dir()) || !make_dir(place) || !unpack(f, r, image.stride)) check = GAME_IMPORT_FAILED;
    fclose(f);
    if (check == GAME_IMPORT_FAILED) {
        port_log("library: cannot import %s: %s", path, strerror(errno));
        return check;
    }
    strcpy(v->blb_sha256, r->assets[r->blb].hash);
    v->blb_sectors = r->assets[r->blb].count;
    identify(r);

    /* Dropping the .bin again must not lose what the receipt says of its .cue. */
    prior = malloc(sizeof(*prior));
    if (!cue && prior && store_load(v->sha256, prior)) *r = *prior;
    else if (!publish(r, cue, cue_hash)) check = GAME_IMPORT_FAILED;
    free(prior);
    return check;
}
