/* =============================================================================
 * stage.c  --  reading, changing and saving a stage. See stage.h.
 * ========================================================================== */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

#include "evil.h"
#include "host_options.h"
#include "own_stage.h"
#include "port_runtime.h"
#include "stage.h"

typedef unsigned char U8;
typedef unsigned short U16;
typedef unsigned U32;

typedef char header_is_36[sizeof(StageHeader) == 36 ? 1 : -1];
typedef char layer_is_92[sizeof(StageLayer) == 92 ? 1 : -1];
typedef char object_is_24[sizeof(StageObject) == 24 ? 1 : -1];

extern int CdBLB_ReadSectors(U16 sector, U16 count, U8 *to);

static U32 get16(const U8 *p) { return p[0] | p[1] << 8; }
static U32 get32(const U8 *p) { return get16(p) | get16(p + 2) << 16; }

/* ---- the disc ------------------------------------------------------------- */

enum { LEVEL_BYTES = 0x70, HEADER_LEVELS = 0xF31 };

static U8 *read_sectors(U32 sector, U32 count) {
    U8 *data = count ? calloc(count + 1, 2048) : NULL;      /* zeros after it end any list */
    if (data && !CdBLB_ReadSectors((U16)sector, (U16)count, data)) {
        free(data);
        data = NULL;
    }
    return data;
}
static const U8 *disc_header(void) {
    static U8 *header;
    if (!header) header = read_sectors(0, 2);
    return header;
}

enum { MOST_ADDED = 4 };
static const OwnStage *s_added[MOST_ADDED];
static int s_added_count;
extern void own_remember(const OwnStage *s);        /* for the game: game/own_stage.cc */
void own_stage_add(const OwnStage *s) {
    if (s_added_count == MOST_ADDED) return;
    s_added[s_added_count++] = s;
    own_remember(s);
}

int stage_levels(StageLevel *to, int most) {
    const U8 *header = disc_header();
    int i, count = header ? header[HEADER_LEVELS] : 0;
    if (count > most) count = most;
    for (i = 0; i < count; i++) {
        const U8 *e = header + i * LEVEL_BYTES;
        memcpy(to[i].id, e + 0x56, 5);
        memcpy(to[i].name, e + 0x5B, 21);
        to[i].id[4] = to[i].name[20] = 0;
        to[i].number = e[0x0C];
        to[i].stages = e[0x0E];
    }
    for (i = 0; header && i < s_added_count && count < most; i++, count++) {
        memset(&to[count], 0, sizeof(to[count]));
        memcpy(to[count].id, s_added[i]->id, 4);
        memcpy(to[count].name, s_added[i]->name, 20);
        to[count].number = s_added[i]->number;
        to[count].stages = 1;
    }
    return count;
}

const U8 *stage_asset(const U8 *file, unsigned number, unsigned *size) {
    U32 i, count = file ? get32(file) : 0;
    for (i = 0; i < count && i < 64; i++) {
        const U8 *item = file + 4 + i * 12;
        if (get32(item) != number) continue;
        if (size) *size = get32(item + 4);
        return file + get32(item + 8);
    }
    return NULL;
}

const U8 *stage_sprite(const Stage *s, unsigned id) {
    const U8 *lists[2] = { stage_asset(s->levelFile, 600, NULL), stage_asset(s->mapFile, 600, NULL) };
    int k;
    for (k = 0; k < 2; k++) {
        U32 i, count = lists[k] ? get32(lists[k]) : 0;
        for (i = 0; i < count && i < 4096; i++) {
            const U8 *item = lists[k] + 4 + i * 12;
            if (get32(item) == id) return lists[k] + get32(item + 8);
        }
    }
    return NULL;
}

Stage *stage_open(int level, int stage) {
    const U8 *header = disc_header(), *e, *p, *grids;
    U32 size = 0;
    Stage *s;
    int i, at = (stage - 1) * 2;

    if (!header || level < 0) return NULL;
    if (level >= header[HEADER_LEVELS]) {
        i = level - header[HEADER_LEVELS];
        s = i < s_added_count && stage == 1 ? s_added[i]->open() : NULL;
        if (s) s->level = level;
        return s;
    }
    e = header + level * LEVEL_BYTES;
    if (stage < 1 || stage > e[0x0E] || !(s = calloc(1, sizeof(*s)))) return NULL;
    memcpy(s->id, e + 0x56, 4);
    memcpy(s->name, e + 0x5B, 20);
    s->level = level;
    s->stage = stage;
    s->tileFile = read_sectors(get16(e + 0x1E + at), get16(e + 0x2C + at));
    s->mapFile = read_sectors(get16(e + 0x3A + at), get16(e + 0x48 + at));
    s->levelFile = read_sectors(get16(e), get16(e + 2));
    p = stage_asset(s->mapFile, 100, NULL);
    grids = stage_asset(s->mapFile, 200, NULL);
    if (!s->tileFile || !s->levelFile || !p || !grids || !stage_asset(s->mapFile, 201, NULL)) {
        stage_close(s);
        return NULL;
    }
    memcpy(&s->header, p, sizeof(s->header));
    s->layerCount = (int)get16(grids);
    if (s->layerCount > STAGE_LAYERS) s->layerCount = STAGE_LAYERS;
    for (i = 0; i < s->layerCount; i++) {
        StageLayer *l = &s->layers[i];
        memcpy(l, stage_asset(s->mapFile, 201, NULL) + i * 92, 92);
        size = (U32)(l->r * l->b * 2);
        s->cells[i] = malloc(size + 2);
        memcpy(s->cells[i], grids + get32(grids + 4 + i * 12 + 8), size);
    }
    p = stage_asset(s->mapFile, 500, &size);
    if (p) {
        s->kindsX = (int)get16(p);
        s->kindsY = (int)get16(p + 2);
        s->kindsW = (int)get16(p + 4);
        s->kindsH = (int)get16(p + 6);
        s->kinds = malloc((size_t)(s->kindsW * s->kindsH) + 1);
        memcpy(s->kinds, p + 8, (size_t)(s->kindsW * s->kindsH));
    }
    p = stage_asset(s->mapFile, 501, NULL);
    s->objectCount = p ? s->header.objects : 0;
    if (s->objectCount > STAGE_OBJECTS) s->objectCount = STAGE_OBJECTS;
    if (p) memcpy(s->objects, p, (size_t)s->objectCount * sizeof(StageObject));
    for (i = 0; i < s->objectCount; i++) s->from[i] = (short)i;
    p = stage_asset(s->mapFile, 502, NULL);
    s->zoneCount = p ? s->header.zones : 0;
    if (s->zoneCount > STAGE_ZONES) s->zoneCount = STAGE_ZONES;
    if (p) memcpy(s->zones, p, (size_t)s->zoneCount * sizeof(StageZone));
    for (i = 0; i < s->zoneCount; i++) s->zoneFrom[i] = (short)i;
    return s;
}

Stage *stage_copy(const Stage *s) {
    Stage *n = malloc(sizeof(*n));
    int i;
    *n = *s;
    for (i = 0; i < s->layerCount; i++) {
        size_t size = (size_t)(s->layers[i].r * s->layers[i].b * 2);
        n->cells[i] = malloc(size + 2);
        memcpy(n->cells[i], s->cells[i], size);
    }
    if (s->kinds) {
        n->kinds = malloc((size_t)(s->kindsW * s->kindsH) + 1);
        memcpy(n->kinds, s->kinds, (size_t)(s->kindsW * s->kindsH));
    }
    return n;
}
void stage_free_copy(Stage *s) {
    int i;
    if (!s) return;
    for (i = 0; i < s->layerCount; i++) free(s->cells[i]);
    free(s->kinds);
    free(s);
}
void stage_close(Stage *s) {
    if (!s) return;
    free(s->tileFile);
    free(s->mapFile);
    free(s->levelFile);
    stage_free_copy(s);
}

int stage_kind_at(const Stage *s, int x, int y) {
    x -= s->kindsX;
    y -= s->kindsY;
    if (!s->kinds || x < 0 || y < 0 || x >= s->kindsW || y >= s->kindsH) return 0;
    return s->kinds[y * s->kindsW + x];
}

/* The disc's map covers only the part of the level that has any; this one grows. */
void stage_set_kind(Stage *s, int x, int y, int kind) {
    int l, t, r, b, i;
    U8 *n;
    if (x < 0 || y < 0 || x >= s->header.width || y >= s->header.height || stage_kind_at(s, x, y) == kind) return;
    l = s->kinds && s->kindsX < x ? s->kindsX : x;
    t = s->kinds && s->kindsY < y ? s->kindsY : y;
    r = s->kinds && s->kindsX + s->kindsW > x ? s->kindsX + s->kindsW : x + 1;
    b = s->kinds && s->kindsY + s->kindsH > y ? s->kindsY + s->kindsH : y + 1;
    if (!s->kinds || r - l != s->kindsW || b - t != s->kindsH) {
        n = calloc((size_t)((r - l) * (b - t)) + 1, 1);
        for (i = 0; s->kinds && i < s->kindsH; i++) {
            memcpy(n + (i + s->kindsY - t) * (r - l) + s->kindsX - l, s->kinds + i * s->kindsW, (size_t)s->kindsW);
        }
        free(s->kinds);
        s->kinds = n;
        s->kindsX = l;
        s->kindsY = t;
        s->kindsW = r - l;
        s->kindsH = b - t;
    }
    s->kinds[(y - t) * s->kindsW + x - l] = (U8)kind;
}

/* ---- stage files ---------------------------------------------------------- */

static const char *stages_dir(void) {
    static char dir[1100];
    const char *env = getenv("PORT_STAGES");
    if (env && *env) return env;
    if (host_options_scripted() || evil_checking()) return NULL;
    if (!dir[0]) snprintf(dir, sizeof(dir), "%sstages", host_options_dir());
    return dir;
}

const char *stage_path(const char *id, int stage) {
    static char path[1200];
    const char *dir = stages_dir();
    if (!dir) return NULL;
    snprintf(path, sizeof(path), "%s/%.4s-%d.txt", dir, id, stage);
    return path;
}

static int read_object(const char *text, StageObject *o) {
    int v[13];
    if (sscanf(text, "%d %d %d %d %d %d %d %d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6],
               &v[7], &v[8], &v[9], &v[10], &v[11], &v[12]) != 13) return 0;
    memset(o, 0, sizeof(*o));
    o->type = (U16)v[0]; o->layer = (U8)v[1]; o->x = (short)v[2]; o->y = (short)v[3]; o->group = v[4];
    o->l = (short)v[5]; o->t = (short)v[6]; o->r = (short)v[7]; o->b = (short)v[8];
    o->channel = (U8)v[9]; o->flags = (U8)v[10]; o->once = (U16)v[11]; o->pad = (U8)v[12];
    return 1;
}
static int read_zone(const char *text, StageZone *z) {
    int v[6];
    if (sscanf(text, "%d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) != 6) return 0;
    z->kind = (U32)v[0]; z->arg = v[1];
    z->l = (short)v[2]; z->t = (short)v[3]; z->r = (short)v[4]; z->b = (short)v[5];
    return 1;
}
static void write_object(FILE *f, const StageObject *o) {
    fprintf(f, "%d %d  %d %d  %d  %d %d %d %d  %d %d %d %d\n", o->type, o->layer, o->x, o->y, o->group,
            o->l, o->t, o->r, o->b, o->channel, o->flags, o->once, o->pad);
}

int stage_load(Stage *s, const char *path) {
    static char line[8192];
    U8 gone[STAGE_OBJECTS] = { 0 }, zoneGone[STAGE_ZONES] = { 0 };
    int bad = 0, i, n, total = s->header.bigTiles + s->header.smallTiles + s->header.movingTiles;
    FILE *f = path ? fopen(path, "r") : NULL;
    if (!f) return -1;
    while (fgets(line, sizeof(line), f)) {
        char *p = line, id[8] = "";
        int a, b, c, used = 0, ok = 0;
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        if (sscanf(line, "stage %7s %d", id, &a) == 2) {
            ok = strcmp(id, s->id) == 0 && a == s->stage;
        } else if (sscanf(line, "start %d %d", &a, &b) == 2) {
            ok = a >= 0 && b >= 0 && a < s->header.width && b < s->header.height;
            if (ok) { s->header.startX = (short)a; s->header.startY = (short)b; }
        } else if (sscanf(line, "tiles %d %d %d :%n", &a, &b, &c, &used) == 3 && used) {
            ok = a >= 0 && a < s->layerCount && b >= 0 && c >= 0 && c < s->layers[a].b;
            for (p += used; ok && *p; b++) {
                char *end;
                unsigned long v = strtoul(p, &end, 16);
                if (end == p) break;
                if (b >= s->layers[a].r || (int)(v & 0xFFF) > total) ok = 0;
                else s->cells[a][c * s->layers[a].r + b] = (U16)v;
                p = end;
            }
        } else if (sscanf(line, "kinds %d %d :%n", &a, &b, &used) == 2 && used) {
            ok = a >= 0 && b >= 0 && b < s->header.height;
            for (p += used; ok && *p; a++) {
                char *end;
                unsigned long v = strtoul(p, &end, 16);
                if (end == p) break;
                if (a >= s->header.width || v > 255) ok = 0;
                else stage_set_kind(s, a, b, (int)v);
                p = end;
            }
        } else if (sscanf(line, "remove zone %d", &a) == 1) {
            ok = a >= 0 && a < s->zoneCount && s->zoneFrom[a] == a;
            if (ok) zoneGone[a] = 1;
        } else if (sscanf(line, "zone %d :%n", &a, &used) == 1 && used) {
            ok = a >= 0 && a < s->zoneCount && s->zoneFrom[a] == a && read_zone(line + used, &s->zones[a]);
        } else if (strncmp(line, "add zone :", 10) == 0) {
            ok = s->zoneCount < STAGE_ZONES && read_zone(line + 10, &s->zones[s->zoneCount]);
            if (ok) s->zoneFrom[s->zoneCount++] = -1;
        } else if (sscanf(line, "remove %d", &a) == 1) {
            ok = a >= 0 && a < s->objectCount && s->from[a] == a;
            if (ok) gone[a] = 1;
        } else if (sscanf(line, "object %d :%n", &a, &used) == 1 && used) {
            ok = a >= 0 && a < s->objectCount && s->from[a] == a && read_object(line + used, &s->objects[a]);
        } else if (strncmp(line, "add :", 5) == 0) {
            ok = s->objectCount < STAGE_OBJECTS && read_object(line + 5, &s->objects[s->objectCount]);
            if (ok) s->from[s->objectCount++] = -1;
        }
        if (!ok) {
            if (!bad++) port_log("stage: %s: not understood: %.60s", path, line);
        }
    }
    fclose(f);
    for (i = n = 0; i < s->objectCount; i++) {
        if (gone[i]) continue;
        s->objects[n] = s->objects[i];
        s->from[n++] = s->from[i];
    }
    s->objectCount = n;
    for (i = n = 0; i < s->zoneCount; i++) {
        if (zoneGone[i]) continue;
        s->zones[n] = s->zones[i];
        s->zoneFrom[n++] = s->zoneFrom[i];
    }
    s->zoneCount = n;
    return bad;
}

static void make_dir(const char *path) {
    char dir[1200];
    char *slash;
    snprintf(dir, sizeof(dir), "%s", path);
    slash = strrchr(dir, '/');
    if (!slash) return;
    *slash = 0;
#ifdef _WIN32
    _mkdir(dir);
#else
    mkdir(dir, 0777);
#endif
}

int stage_save(const Stage *s, const Stage *disc, const char *path) {
    char part[1300];
    int i, x, y, changes = 0, ok;
    U8 kept[STAGE_OBJECTS] = { 0 }, zoneKept[STAGE_ZONES] = { 0 };
    FILE *f;

    if (!path) return 0;
    make_dir(path);
    snprintf(part, sizeof(part), "%s.part", path);
    if (!(f = fopen(part, "w"))) {
        port_log("stage: cannot write %s: %s", part, strerror(errno));
        return 0;
    }
    fprintf(f, "# Skullmonkeys: what is different in stage %d of \"%s\". Positions of tiles count tiles, of objects pixels.\n"
               "stage %s %d\n", s->stage, s->name, s->id, s->stage);
    if (s->header.startX != disc->header.startX || s->header.startY != disc->header.startY) {
        fprintf(f, "start %d %d\n", s->header.startX, s->header.startY);
        changes++;
    }
    /* Runs of changed tiles: layer, column, row, then each tile and colour (hex). */
    for (i = 0; i < s->layerCount; i++) {
        int w = s->layers[i].r;
        for (y = 0; y < s->layers[i].b; y++) for (x = 0; x < w; x++) {
            const U16 *now = s->cells[i] + y * w, *was = disc->cells[i] + y * w;
            if (now[x] == was[x]) continue;
            fprintf(f, "tiles %d %d %d :", i, x, y);
            for (; x < w && now[x] != was[x]; x++) fprintf(f, " %x", now[x]);
            fputc('\n', f);
            changes++;
        }
    }
    for (y = 0; y < s->header.height; y++) for (x = 0; x < s->header.width; x++) {
        if (stage_kind_at(s, x, y) == stage_kind_at(disc, x, y)) continue;
        fprintf(f, "kinds %d %d :", x, y);
        for (; x < s->header.width && stage_kind_at(s, x, y) != stage_kind_at(disc, x, y); x++) {
            fprintf(f, " %x", stage_kind_at(s, x, y));
        }
        fputc('\n', f);
        changes++;
    }
    /* Objects: type layer  x y  group  left top right bottom  channel flags once unused. */
    for (i = 0; i < s->objectCount; i++) {
        if (s->from[i] >= 0) {
            kept[s->from[i]] = 1;
            if (memcmp(&s->objects[i], &disc->objects[s->from[i]], sizeof(StageObject)) == 0) continue;
            fprintf(f, "object %d : ", s->from[i]);
        } else {
            fprintf(f, "add : ");
        }
        write_object(f, &s->objects[i]);
        changes++;
    }
    for (i = 0; i < disc->objectCount; i++) if (!kept[i]) {
        fprintf(f, "remove %d\n", i);
        changes++;
    }
    /* Zones: kind argument  left top right bottom. */
    for (i = 0; i < s->zoneCount; i++) {
        const StageZone *z = &s->zones[i];
        if (s->zoneFrom[i] >= 0) {
            zoneKept[s->zoneFrom[i]] = 1;
            if (memcmp(z, &disc->zones[s->zoneFrom[i]], sizeof(*z)) == 0) continue;
            fprintf(f, "zone %d : ", s->zoneFrom[i]);
        } else {
            fprintf(f, "add zone : ");
        }
        fprintf(f, "%u %d  %d %d %d %d\n", z->kind, z->arg, z->l, z->t, z->r, z->b);
        changes++;
    }
    for (i = 0; i < disc->zoneCount; i++) if (!zoneKept[i]) {
        fprintf(f, "remove zone %d\n", i);
        changes++;
    }
    ok = !ferror(f);
    if (fclose(f) != 0) ok = 0;
    if (ok && changes) {
#ifdef _WIN32
        remove(path);
#endif
        ok = rename(part, path) == 0;
    } else {
        remove(part);
        if (ok) remove(path);       /* the same as on the disc again */
    }
    if (!ok) port_log("stage: cannot write %s", path);
    return ok;
}

/* ---- for the game --------------------------------------------------------- */

static const Stage *s_live;
static int s_start_x = -1, s_start_y;

void stage_set_live(const Stage *s, int startX, int startY) {
    s_live = s;
    s_start_x = startX;
    s_start_y = startY;
}

void stage_view(const Stage *s, StageView *view) {
    static StageView old;
    StageHeader *header;
    U32 size = 4 + (U32)s->layerCount * 12, at = size;
    U8 *maps;
    int i;

    free(old.header); free(old.tilemaps); free(old.layers); free(old.kinds); free(old.objects); free(old.zones);
    memset(&old, 0, sizeof(old));
    old.header = header = malloc(sizeof(*header));
    *header = s->header;
    header->objects = (U16)s->objectCount;
    for (i = 0; i < s->layerCount; i++) size += (U32)(s->layers[i].r * s->layers[i].b * 2 + 3) & ~3u;
    old.tilemaps = maps = calloc(size, 1);
    old.layers = malloc(sizeof(StageLayer) * (size_t)(s->layerCount + 1));
    memcpy(maps, &s->layerCount, 4);
    for (i = 0; i < s->layerCount; i++) {
        StageLayer *l = (StageLayer *)old.layers + i;
        int k, cells = s->layers[i].r * s->layers[i].b, used = 0;
        U32 item[3] = { (U32)i, (U32)cells * 2, at };
        memcpy(maps + 4 + i * 12, item, 12);
        memcpy(maps + at, s->cells[i], (size_t)cells * 2);
        at += (U32)(cells * 2 + 3) & ~3u;
        for (k = 0; k < cells; k++) used += s->cells[i][k] != 0;
        *l = s->layers[i];
        l->tiles = (U16)used;       /* the game makes that many */
    }
    if (s->kinds) {
        short *k = malloc(8 + (size_t)(s->kindsW * s->kindsH));
        k[0] = (short)s->kindsX; k[1] = (short)s->kindsY; k[2] = (short)s->kindsW; k[3] = (short)s->kindsH;
        memcpy(k + 4, s->kinds, (size_t)(s->kindsW * s->kindsH));
        old.kinds = k;
    }
    old.objects = malloc(sizeof(StageObject) * (size_t)(s->objectCount + 1));
    memcpy(old.objects, s->objects, sizeof(StageObject) * (size_t)s->objectCount);
    header->zones = (U16)s->zoneCount;
    old.zones = malloc(sizeof(StageZone) * (size_t)(s->zoneCount + 1));
    memcpy(old.zones, s->zones, sizeof(StageZone) * (size_t)s->zoneCount);
    *view = old;
}

static int find_for_game(const char *id, int stage, StageView *view) {
    StageLevel levels[32];
    const char *path;
    FILE *f;
    int i, count;
    enum { NO_TELEPORTER = 0x1000 };

    if (s_live && strcmp(s_live->id, id) == 0 && s_live->stage == stage) {
        stage_view(s_live, view);
        if (s_start_x >= 0) {       /* "play from here": once, and at once */
            StageHeader *h = view->header;
            h->startX = (short)s_start_x;
            h->startY = (short)s_start_y;
            h->flags |= NO_TELEPORTER;
            s_start_x = -1;
        }
        return 1;
    }
    path = stage_path(id, stage);
    if (!path || !(f = fopen(path, "r"))) return 0;
    fclose(f);
    count = stage_levels(levels, 32);
    for (i = 0; i < count; i++) if (strcmp(levels[i].id, id) == 0) {
        Stage *s = stage_open(i, stage);
        if (!s) return 0;
        if (stage_load(s, path) >= 0) {
            stage_view(s, view);
            port_log("stage: %s", path);
            stage_close(s);
            return 1;
        }
        stage_close(s);
    }
    return 0;
}

static int s_changed;
int stage_for_game(const char *id, int stage, StageView *view) { return s_changed = !evil_classic() && find_for_game(id, stage, view); }
int stage_is_changed(void) { return s_changed; }
