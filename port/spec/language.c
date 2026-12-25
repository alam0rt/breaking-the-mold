/* language.c -- a GAME.BLB whose playable levels never change discs.
 * Leave every base sector in place. Append the other disc's presentation
 * blocks and redirect only their entries in the two header sectors. */
#include <stdlib.h>
#include <string.h>

#include "library.h"
#include "native_art.h"

/* Header and LevelEntry in src/cxx/level_data.hh. The Western discs use 17
 * of the 19 result slots and at most six of the seven slots per stage table. */
enum {
    SECTOR_BYTES = 2048, HEADER_SECTORS = 2, MAX_SECTORS = 65535,
    LEVEL_STAGES = 0x0E, LEVEL_ID = 0x56, MAX_STAGES = 6,
    MOVIES = 13, SCREENS = 32, RESULTS = 17, CREDITS = 2, HEADER_CREDITS = 0xF18,
    SCREEN_BYTES = 16, RESULT_BYTES = 4, CREDIT_BYTES = 12,
    STEPS = MOVIES + CREDITS + LEVEL_COUNT + SCREENS + RESULTS
};

typedef struct Range { unsigned source, end; } Range;
typedef struct View {
    int base, translation;
    unsigned sectors, count;
    Range ranges[1 + 1 + 2 * MAX_STAGES + SCREENS + RESULTS + CREDITS];
    U8 header[HEADER_SECTORS * SECTOR_BYTES];
} View;
static View s_game;

/* Matching step arguments alone would not catch reordered level slots. Screen
 * codes, too, identify which game event each picture belongs to. */
static int same_layout(const U8 *a, const U8 *b) {
    static const U8 counts[] = { STEPS, LEVEL_COUNT, MOVIES, SCREENS, CREDITS, RESULTS };
    static const U8 slots[] = { 0, MOVIES, CREDITS, LEVEL_COUNT, SCREENS, SCREENS, RESULTS };
    int i;
    if (memcmp(a + HEADER_STEPS, counts, sizeof(counts)) || memcmp(b + HEADER_STEPS, counts, sizeof(counts)) ||
        memcmp(a + HEADER_KINDS, b + HEADER_KINDS, STEPS) || memcmp(a + HEADER_ARGS, b + HEADER_ARGS, STEPS) ||
        memcmp(a + LEVEL_ID, "MENU", 5) || a[LEVEL_STAGES] != MAX_STAGES) return 0;
    for (i = 0; i < STEPS; i++) {
        unsigned kind = a[HEADER_KINDS + i];
        if (kind >= sizeof(slots) || a[HEADER_ARGS + i] >= slots[kind]) return 0;
    }
    for (i = 0; i < LEVEL_COUNT; i++) {
        const U8 *p = a + i * LEVEL_BYTES, *q = b + i * LEVEL_BYTES;
        if (!p[LEVEL_STAGES] || p[LEVEL_STAGES] > MAX_STAGES || memcmp(p + LEVEL_INDEX, q + LEVEL_INDEX, 3) ||
            memcmp(p + LEVEL_ID, q + LEVEL_ID, 5)) return 0;
    }
    for (i = 0; i < SCREENS; i++) {
        int offset = HEADER_SCREENS + i * SCREEN_BYTES;
        if (a[offset + 4] != b[offset + 4] || memcmp(a + offset + 7, b + offset + 7, 5)) return 0;
    }
    for (i = 0; i < CREDITS; i++) {
        int offset = HEADER_CREDITS + i * CREDIT_BYTES + 4;
        if (memcmp(a + offset, b + offset, 8)) return 0;
    }
    return 1;
}

/* The two stage reads reuse the same buffer, at secondOffset. */
static int valid_level(const U8 *level, unsigned sectors) {
    unsigned size = get32(level + 4), offset = get32(level + 8);
    unsigned first = get16(level), count = get16(level + 2);
    int i;
    if (first < HEADER_SECTORS || !count || first + count > sectors || count * SECTOR_BYTES > size || offset >= size) return 0;
    for (i = 0; i < level[LEVEL_STAGES] * 2; i += 2) {
        unsigned tile = get16(level + LEVEL_TILE_SECTOR + i), tiles = get16(level + LEVEL_TILE_SECTORS + i);
        unsigned map = get16(level + LEVEL_MAP_SECTOR + i), maps = get16(level + LEVEL_MAP_SECTORS + i);
        if (tile < HEADER_SECTORS || !tiles || tile + tiles > sectors || tiles * SECTOR_BYTES > size - offset ||
            map < HEADER_SECTORS || !maps || map + maps > sectors || maps * SECTOR_BYTES > size - offset) return 0;
    }
    return 1;
}

static int append(View *v, U8 *field, unsigned count, unsigned limit) {
    unsigned source = get16(field);
    Range *range;
    if (source < HEADER_SECTORS || !count || source + count > limit || v->sectors + count > MAX_SECTORS) return 0;
    range = &v->ranges[v->count++];
    range->source = source;
    field[0] = (U8)v->sectors;
    field[1] = (U8)(v->sectors >> 8);
    v->sectors += count;
    range->end = v->sectors;
    return 1;
}

static int compose(View *v, int base, int translation) {
    const LibraryRelease *a = library_get(base), *b = library_get(translation);
    U8 donor[sizeof(v->header)], *h = v->header;
    int i;
    if (!a || !b || !a->playable || !b->playable || a->blb_sectors < HEADER_SECTORS ||
        a->blb_sectors > MAX_SECTORS || b->blb_sectors > MAX_SECTORS) return 0;
    v->base = base;
    v->translation = translation;
    v->sectors = a->blb_sectors;
    v->count = 1;
    v->ranges[0] = (Range){ 0, v->sectors };
    if (base == translation) return 1;   /* including a playable disc of unknown language */
    if (a->language == LIB_UNKNOWN || b->language == LIB_UNKNOWN ||
        !library_read(base, 0, HEADER_SECTORS, h) || !library_read(translation, 0, HEADER_SECTORS, donor) ||
        !same_layout(h, donor)) return 0;
    for (i = 0; i < LEVEL_COUNT; i++) {
        if (!valid_level(h + i * LEVEL_BYTES, a->blb_sectors) ||
            !valid_level(donor + i * LEVEL_BYTES, b->blb_sectors)) return 0;
    }

    /* Level zero is the menu. Its allocation sizes and offsets travel with it. */
    memcpy(h, donor, LEVEL_BYTES);
    if (!append(v, h, get16(h + 2), b->blb_sectors)) return 0;
    for (i = 0; i < h[LEVEL_STAGES] * 2; i += 2) {
        if (!append(v, h + LEVEL_TILE_SECTOR + i, get16(h + LEVEL_TILE_SECTORS + i), b->blb_sectors) ||
            !append(v, h + LEVEL_MAP_SECTOR + i, get16(h + LEVEL_MAP_SECTORS + i), b->blb_sectors)) return 0;
    }
    /* Preserve the base's timing, screen identifiers, credits names and steps. */
    for (i = HEADER_SCREENS; i < HEADER_STEPS; ) {
        int stride = i < HEADER_RESULTS ? SCREEN_BYTES : i < HEADER_CREDITS ? RESULT_BYTES : CREDIT_BYTES;
        if (i == HEADER_RESULTS + RESULTS * RESULT_BYTES) {
            i = HEADER_CREDITS;          /* skip the two unused result slots */
            continue;
        }
        memcpy(h + i, donor + i, 4);
        if (!append(v, h + i, get16(h + i + 2), b->blb_sectors)) return 0;
        i += stride;
    }
    return 1;
}

int language_compatible(int base, int translation) {
    /* Options cycles providers for one base. Indices stay fixed; invalidate the
     * answers after an import. Mount always checks the original headers anew. */
    static int last_base = -1, entries;
    static signed char *answers;
    int count = library_count();
    if (base < 0 || base >= count || translation < 0 || translation >= count) return 0;
    if (base != last_base || count != entries) {
        free(answers);
        answers = calloc(count, sizeof(*answers));
        if (!answers) { entries = 0; return 0; }
        entries = count;
        last_base = base;
    }
    if (!answers[translation]) {
        View proposed;
        answers[translation] = compose(&proposed, base, translation) ? 1 : -1;
    }
    return answers[translation] > 0;
}

int language_mount(int base, int translation) {
    if (!compose(&s_game, base, translation)) s_game.sectors = 0;
    return (int)s_game.sectors;
}

int language_read(unsigned sector, unsigned count, void *dst) {
    U8 *out = dst;
    unsigned i, first = 0;
    if (!out || !count || sector >= s_game.sectors || count > s_game.sectors - sector) return 0;
    if (s_game.base != s_game.translation && sector < HEADER_SECTORS) {
        unsigned n = HEADER_SECTORS - sector;
        if (n > count) n = count;
        memcpy(out, s_game.header + sector * SECTOR_BYTES, n * SECTOR_BYTES);
        out += n * SECTOR_BYTES;
        sector += n;
        count -= n;
    }
    for (i = 0; count && i < s_game.count; i++) {
        const Range *r = &s_game.ranges[i];
        if (sector < r->end) {
            unsigned n = r->end - sector;
            if (n > count) n = count;
            if (!library_read(i ? s_game.translation : s_game.base, r->source + sector - first, n, out)) return 0;
            out += n * SECTOR_BYTES;
            sector += n;
            count -= n;
        }
        first = r->end;
    }
    return count == 0;
}
