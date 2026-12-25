/* =============================================================================
 * library.c  --  the games the player has imported, and the one that is played
 * =============================================================================
 * The levels come from one release, the base. Another may give the language: see
 * language.c for GAME.BLB, and lay_out() for films and music. The choice is the
 * line "game" of the settings, library:<base> or library:<base>:<language>, each
 * the SHA-256 of an image. It changes at the next start, never in a running game.
 * ========================================================================== */
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "host_options.h"
#include "library_store.h"
#include "port_runtime.h"

#define PREFIX "library:"

static Receipt **s_list;
static int s_count;
static int s_base = -1, s_translation = -1;             /* chosen  */
static int s_runBase = -1, s_runTranslation = -1;       /* running */
static int s_mounted;                                   /* sectors */
static const char *s_status = "";
static int s_known;                                     /* the last import was there already */

int library_count(void) { return s_count; }
const LibraryRelease *library_get(int i) { return i >= 0 && i < s_count ? &s_list[i]->info : NULL; }
int library_base(void) { return s_base; }
int library_translation(void) { return s_translation; }
int library_mounted(void) { return s_mounted; }
int library_active_translation(void) { return s_runTranslation; }
int library_pending(void) { return s_base >= 0 && (s_base != s_runBase || s_translation != s_runTranslation); }
const char *library_status(void) { return s_status; }
void library_clear_status(void) { s_status = ""; }

const char *library_language_name(LibraryLanguage language) {
    static const char *const k[] = { "UNKNOWN", "ENGLISH", "FRENCH", "GERMAN" };
    return k[language];
}

LibraryLanguage library_active_language(void) {
    if (s_runTranslation >= 0) return s_list[s_runTranslation]->info.language;
    switch (port_cd_blb_sectors()) {                    /* played directly: not worth a checksum */
    case 37120: return LIB_ENGLISH;
    case 37211: return LIB_FRENCH;
    case 37195: return LIB_GERMAN;
    default: return LIB_UNKNOWN;
    }
}

/* ---- the list ------------------------------------------------------------------ */

static int find(const char *hash) {
    int i;
    for (i = 0; i < s_count; i++) if (!strcmp(s_list[i]->info.sha256, hash)) return i;
    return -1;
}

/* Takes r over. One that is there keeps its place. */
static int put(Receipt *r) {
    int i = find(r->info.sha256);
    if (i >= 0) {
        *s_list[i] = *r;
        free(r);
        return i;
    }
    s_list = realloc(s_list, (s_count + 1) * sizeof(*s_list));
    if (!s_list) port_panic("out of memory");
    s_list[s_count] = r;
    return s_count++;
}

static int by_language(const void *a, const void *b) {
    const LibraryRelease *p = &(*(Receipt *const *)a)->info, *q = &(*(Receipt *const *)b)->info;
    if (p->playable != q->playable) return q->playable - p->playable;
    if (p->language != q->language) return !p->language ? 1 : !q->language ? -1 : (int)p->language - (int)q->language;
    return strcmp(p->sha256, q->sha256);
}

void library_scan(void) {
    DIR *d = store_dir()[0] ? opendir(store_dir()) : NULL;
    struct dirent *e;
    if (!d) return;
    while ((e = readdir(d)) != NULL) {
        char hash[65];
        Receipt *r;
        if (strlen(e->d_name) != 68 || strcmp(e->d_name + 64, ".txt")) continue;
        snprintf(hash, sizeof(hash), "%.64s", e->d_name);
        r = malloc(sizeof(*r));
        if (r && store_load(hash, r)) put(r);
        else free(r);
    }
    closedir(d);
    if (s_count) qsort(s_list, s_count, sizeof(*s_list), by_language);
}

/* ---- importing and checking ------------------------------------------------------ */

GameCheck library_import(const char *path, const char *cue, int *index) {
    Receipt *r = malloc(sizeof(*r));
    GameCheck check;
    int i;
    if (!r) return GAME_IMPORT_FAILED;
    check = store_import(path, cue, r);
    if (check != GAME_GOOD && check != GAME_JAPANESE) {
        free(r);
        return check;
    }
    s_known = find(r->info.sha256) >= 0;
    port_log("library: %s, SHA-256 %s", r->info.source, r->info.sha256);
    i = put(r);
    if (index) *index = i;
    return check;
}

void library_report(GameCheck check) {
    static const char *const k[] = {
        [GAME_GOOD] = "IMPORT COMPLETE", [GAME_MISSING] = "CANNOT READ FILE", [GAME_OTHER] = "NOT A GAME DISC",
        [GAME_CUT_SHORT] = "INCOMPLETE IMAGE", [GAME_JAPANESE] = "ARCHIVED ONLY", [GAME_PACKED] = "UNPACK THE FILE FIRST",
        [GAME_IMPORT_FAILED] = "IMPORT FAILED", [GAME_DAMAGED] = "CHECKSUM FAILED",
    };
    s_status = check == GAME_GOOD && s_known ? "ALREADY INSTALLED" : k[check];
}

int library_import_running(const char *path) {
    int index = -1;
    GameCheck check = library_import(path, NULL, &index);
    library_report(check);
    if (check != GAME_GOOD) return 0;
    if ((int)s_list[index]->info.blb_sectors == port_cd_blb_sectors()) s_runBase = s_runTranslation = index;
    if (library_select(index, index)) library_report(check);
    return 1;
}

int library_verify(int index) {
    Receipt *r = malloc(sizeof(*r));
    int ok = r && library_get(index) && store_load(s_list[index]->info.sha256, r) && store_verify(r);
    free(r);
    s_status = ok ? "ALL FILES VERIFIED" : "CHECKSUM FAILED";
    return ok;
}

int library_open_receipt(int index) {
    char path[STORE_PATH];
    if (!library_get(index)) return 0;
    store_path(path, s_list[index]->info.sha256, 1);
    if (game_files_open(path)) return 1;
    s_status = "CANNOT OPEN RECEIPT";
    return 0;
}

/* ---- the choice --------------------------------------------------------------------- */

int library_is_selection(const char *setting) { return !strncmp(setting, PREFIX, sizeof(PREFIX) - 1); }

int library_select(int base, int translation) {
    const LibraryRelease *a = library_get(base), *b = library_get(translation);
    if (!a || !b || !a->playable || !language_compatible(base, translation)) {
        s_status = "INCOMPATIBLE RELEASE";
        return 0;
    }
    s_base = base;
    s_translation = translation;
    snprintf(g_host_options.game, sizeof(g_host_options.game), base == translation ? PREFIX "%s" : PREFIX "%s:%s", a->sha256, b->sha256);
    host_options_changed();
    if (!host_options_save()) {
        s_status = "CANNOT SAVE SELECTION";
        return 0;
    }
    s_status = library_pending() ? "RESTART TO APPLY" : "SELECTION SAVED";
    return 1;
}

/* ---- films and music ------------------------------------------------------------------ */

/* A disc made of the best files there are. Its sectors are numbered anew, and stay
 * below the 99 minutes that the game's way of counting can say. */
typedef struct Placed { const Asset *file; unsigned start; } Placed;
static Placed s_disc[MAX_ASSETS];
static int s_files;

static int ends_in(const char *name, const char *end) {
    size_t n = strlen(name), m = strlen(end);
    return n >= m && !strcasecmp(name + n - m, end);
}

/* Films have subtitles or speech, and follow the language. Music is the same on all
 * discs, so any will do. A raw image has all of the sound, a plain one has not. */
static int worth(int release, const Asset *a) {
    const LibraryRelease *v = &s_list[release]->info;
    LibraryLanguage language = s_list[s_translation]->info.language;
    int score = a->stride == STREAM;
    if (ends_in(a->name, ".STR")) {
        if (release == s_translation || (language != LIB_UNKNOWN && v->language == language)) score += 4;
        else if (release == s_base) score += 2;
    } else if (!ends_in(a->name, ".XA")) {
        return release == s_base ? 1 : -1;
    }
    return v->playable && store_has(a) ? score : -1;
}

static void lay_out(void) {
    enum { FIRST = 200, LAST = 440000 };
    unsigned next = FIRST, j;
    int i, k, best[MAX_ASSETS];
    s_files = 0;
    for (k = 0; k < s_count + 2; k++) {
        i = k == 0 ? s_translation : k == 1 ? s_base : k - 2;       /* these first, if equally good */
        for (j = 0; j < s_list[i]->count; j++) {
            const Asset *a = &s_list[i]->assets[j];
            int score = j == s_list[i]->blb ? -1 : worth(i, a), f;
            if (score < 0) continue;
            for (f = 0; f < s_files && strcasecmp(s_disc[f].file->name, a->name); f++) {}
            if (f == MAX_ASSETS || (f < s_files && best[f] >= score)) continue;
            if (f == s_files) s_files++;
            s_disc[f].file = a;
            best[f] = score;
        }
    }
    for (i = 0; i < s_files; i++) {
        if (next + s_disc[i].file->count > LAST) break;
        s_disc[i].start = next;
        next += s_disc[i].file->count;
    }
    s_files = i;
}

int library_has_disc(void) { return s_files > 0; }

int library_disc_find(const char *name, int *sector, int *count) {
    int i;
    for (i = 0; i < s_files; i++) {
        if (strcasecmp(s_disc[i].file->name, name)) continue;
        *sector = (int)s_disc[i].start;
        *count = (int)s_disc[i].file->count;
        return 1;
    }
    return 0;
}

/* The file that was read last stays open: one for GAME.BLB, one for films and music. */
typedef struct Open { char hash[65]; FILE *file; } Open;

static int read_object(Open *o, const Asset *a, unsigned sector, unsigned count, void *dst) {
    if (sector >= a->count || count > a->count - sector) return 0;
    if (!o->file || strcmp(o->hash, a->hash)) {
        char path[STORE_PATH];
        if (o->file) fclose(o->file);
        store_path(path, a->hash, 0);
        o->file = fopen(path, "rb");
        if (!o->file) {
            port_log("library: cannot open %s, %s", a->name, path);
            return 0;
        }
        strcpy(o->hash, a->hash);
    }
    return fseek(o->file, (long)(sector * a->stride), SEEK_SET) == 0 && fread(dst, a->stride, count, o->file) == count;
}

int library_disc_read(int sector, DiscSector *to) {
    static Open open;
    unsigned char raw[STREAM];
    int i;
    memset(to, 0, sizeof(*to));
    for (i = 0; i < s_files; i++) {
        const Asset *a = s_disc[i].file;
        unsigned at = (unsigned)sector - s_disc[i].start;
        if (sector < (int)s_disc[i].start || at >= a->count) continue;
        if (a->stride == SECTOR) {
            to->bytes = SECTOR;
            to->channel = to->sound = -1;
            return read_object(&open, a, at, 1, to->data);
        }
        if (!read_object(&open, a, at, 1, raw)) return 0;
        to->channel = raw[1];
        to->sound = (raw[2] & 0x04) != 0;
        to->bytes = raw[2] & 0x20 ? 2324 : SECTOR;
        memcpy(to->data, raw + 4, to->bytes);
        return 1;
    }
    return 0;
}

int library_read(int index, unsigned sector, unsigned count, void *dst) {
    static Open open[2];                    /* the base and the language */
    const Receipt *r;
    if (!library_get(index)) return 0;
    r = s_list[index];
    return read_object(&open[index != s_runBase], &r->assets[r->blb], sector, count, dst);
}

/* ---- starting ----------------------------------------------------------------------------- */

static int usable(int i) { return library_get(i) && s_list[i]->info.playable && store_has(&s_list[i]->assets[s_list[i]->blb]); }

GameCheck library_mount(const char *setting) {
    char base[65], translation[65];
    int a, b;
    if (!library_is_selection(setting)) return GAME_MISSING;
    setting += sizeof(PREFIX) - 1;
    switch (sscanf(setting, "%64[0-9a-f]:%64[0-9a-f]", base, translation)) {
    case 1: strcpy(translation, base); break;
    case 2: break;
    default: return GAME_DAMAGED;
    }
    a = find(base);
    b = find(translation);
    if (!usable(a)) return GAME_DAMAGED;
    if (!usable(b) || !(s_mounted = language_mount(a, b))) {
        if (a != b) port_log("library: the language cannot be used, playing the base as it is");
        b = a;
        s_mounted = language_mount(a, b);
    }
    if (!s_mounted) return GAME_DAMAGED;
    s_base = s_runBase = a;
    s_translation = s_runTranslation = b;
    lay_out();
    port_log("library: levels %s (%s), language %s (%s), %d other files", s_list[a]->info.serial, s_list[a]->info.source,
             library_language_name(s_list[b]->info.language), s_list[b]->info.source, s_files);
    return GAME_GOOD;
}

int library_mount_any(void) {
    int i;
    for (i = 0; i < s_count; i++) {
        if (usable(i) && library_select(i, i) && library_mount(g_host_options.game) == GAME_GOOD) {
            library_clear_status();
            return 1;
        }
    }
    return 0;
}
