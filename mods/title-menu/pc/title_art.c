/* title_art.c  --  the title menu's letters and logo, cut from the disc. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "Game/asset_ids.h"
#include "game_files.h"
#include "library.h"
#include "native_art.h"
#include "title.h"

/* Tight cuts from SKULLMONKEY BRAND HOT DOG FACTORY and the counters
 * underneath. The last number is the width at the menu's cap height. */
static const struct { char c; Box box; int width; } k_pen[] = {
    { 'A', { 125, 18, 135, 31 }, 9 }, { 'B', { 183, 2, 193, 15 }, 9 },
    { 'C', { 135, 20, 143, 30 }, 8 }, { 'D', { 81, 18, 91, 31 }, 9 },
    { 'E', { 236, 18, 244, 30 }, 8 }, { 'F', { 116, 17, 126, 31 }, 8 },
    { 'G', { 99, 18, 109, 32 }, 9 },  { 'H', { 48, 18, 57, 31 }, 9 },
    { 'I', { 37, 79, 39, 89 }, 2 },   { 'K', { 85, 5, 93, 16 }, 8 },
    { 'L', { 102, 5, 110, 16 }, 8 },  { 'M', { 120, 3, 131, 15 }, 11 },
    { 'N', { 140, 4, 149, 13 }, 9 },  { 'O', { 198, 18, 205, 29 }, 8 },
    { 'P', { 219, 17, 227, 29 }, 8 }, { 'R', { 162, 19, 173, 30 }, 10 },
    { 'S', { 74, 5, 84, 17 }, 10 },   { 'T', { 143, 19, 152, 30 }, 9 },
    { 'U', { 235, 119, 242, 128 }, 8 }, { 'V', { 40, 79, 48, 89 }, 8 },
    { 'Y', { 173, 18, 182, 32 }, 9 },
};

enum { CAP = 12, WIDEST = 11, DIGIT = 8 };
static struct { int w; U8 ink[WIDEST * TITLE_LETTER_H]; } s_letters['Z' + 1];

/* The box in which anything is darker than `dark`. */
static Box dark_box(const Image *image, int dark) {
    Box b = { image->w, image->h, 0, 0 };
    int x, y;
    for (y = 0; y < image->h; y++) for (x = 0; x < image->w; x++) {
        if (at(image, x, y)[0] <= dark) continue;
        if (x < b.l) b.l = x;
        if (y < b.t) b.t = y;
        if (x >= b.r) b.r = x + 1;
        if (y >= b.b) b.b = y + 1;
    }
    return b;
}

/* Scale the whole stroke to the same cap line, not by the size of the
 * surrounding tile. Only the tail of Q goes below the baseline. */
static void keep_letter(int c, const Image *from, Box box, int width) {
    U8 pixels[WIDEST * (CAP + 1) * 4];
    int height = CAP + (c == 'Q'), digit = c >= '0' && c <= '9';
    int w = digit ? DIGIT : width, left = (w - width) / 2, x, y;
    /* Z is the N turned clockwise. Scale before turning it. */
    Image scaled = { c == 'Z' ? height : width, c == 'Z' ? width : height, pixels };
    if (box.r <= box.l || box.b <= box.t || !from->px) return;
    memset(pixels, 0, sizeof(pixels));
    art_paste(&scaled, 0, 0, from, box, (double)scaled.w / (box.r - box.l), (double)scaled.h / (box.b - box.t));
    for (y = 0; y < height; y++) for (x = 0; x < width; x++) {
        int ink = c == 'Z' ? at(&scaled, y, width - 1 - x)[0] : at(&scaled, x, y)[0];
        /* In FACTORY the F and A share a corner and the T overhangs both neighbours. */
        if (c == 'F' && x >= 5 && y >= 6) continue;
        if (c == 'A' && !x && !y) continue;
        if (c == 'T' && y >= 3 && (x < 2 || x >= 7)) continue;
        /* Suppress the faint fringe but keep the pen's soft edges. */
        if (ink <= 32) continue;
        ink = (ink - 32) * 3 / 2;
        s_letters[c].ink[(TITLE_LINE - CAP + y) * w + left + x] = ink > 255 ? 255 : (U8)ink;
        s_letters[c].w = w;
    }
}

/* One picture of a sprite file, and where its corner is from the sprite's own place. */
static Image sprite_picture(const U8 *file, int number, int *left, int *top) {
    const U8 *frame = file + get16(file + 2) + number * 36, *runs, *pixels, *palette;
    Image image = art_new_image(get16(frame + 10), get16(frame + 12));
    int x = 0, y = 0, n;
    *left = (short)get16(frame + 6);
    *top = (short)get16(frame + 8);
    runs = file + get32(file + 4) + get32(frame + 32);
    pixels = runs + 2 + 2 * get16(runs);
    palette = file + get32(file + 8);
    for (n = 0; n < get16(runs); n++) {
        unsigned run = get16(runs + 2 + 2 * n), k;
        if (run & 0x8000) { x = 0; y++; }
        x += run >> 8 & 127;
        for (k = 0; k < (run & 255); k++, x++, pixels++) {
            int colour = get16(palette + *pixels * 2);
            U8 *q;
            if (!inside(&image, x, y) || !*pixels || !colour) continue;
            q = at(&image, x, y);
            q[0] = (U8)((colour & 31) * 255 / 31);
            q[1] = (U8)((colour >> 5 & 31) * 255 / 31);
            q[2] = (U8)((colour >> 10 & 31) * 255 / 31);
            q[3] = 255;
        }
    }
    return image;
}

unsigned char *port_art_picture(const unsigned char *file, int number, int *w, int *h, int *left, int *top) {
    Image image;
    if (number < 0 || number >= get16(file + 16)) return 0;
    image = sprite_picture(file, number, left, top);
    *w = image.w;
    *h = image.h;
    return image.px;
}

/* Every cut, including QUIT in a playable level, must use the same original
 * GAME.BLB. The running view can have an English menu but a French pause page. */
static int pen_source(void) {
    int active = library_active_translation(), i;
    if (active >= 0 && library_active_language() != LIB_ENGLISH) {
        for (i = 0; i < library_count(); i++) {
            if (library_get(i)->language == LIB_ENGLISH && language_compatible(active, i)) return i;
        }
    }
    return active;
}

static void menu_letter(int source, const U8 *header, int stage, int c, Box box, int width) {
    Image layer = art_read_menu_layer(source, header, stage, 2);
    keep_letter(c, &layer, box, width);
    art_drop_image(&layer);
}

static void make_letters(int source) {
    enum { RESULT_DIGITS = (int)0xE4AC9451, QUIT = (int)0x68C0F413, FIRST_LEVEL = 1, HOT_DOG = 4 };
    U8 original[4096], *block;
    const U8 *header, *level, *entry, *file;
    Image page;
    int i, x, y;

    if (source < 0) header = art_disc_header();
    else {
        if (!library_read(source, 0, 2, original)) return;
        header = original;
    }
    if (!header) return;
    entry = header + HEADER_RESULTS + HOT_DOG * 4;
    block = art_read_source(source, get16(entry), get16(entry + 2));
    if (!block) return;
    page = art_draw_layer(block, block, 4);
    free(block);
    /* The French and German pages are 288 pixels wide, with different words. */
    if (page.w != 320) {
        art_drop_image(&page);
        return;
    }
    for (i = 0; i < (int)(sizeof(k_pen) / sizeof(k_pen[0])); i++) {
        keep_letter(k_pen[i].c, &page, k_pen[i].box, k_pen[i].width);
        if (k_pen[i].c == 'N') keep_letter('Z', &page, k_pen[i].box, 9);
    }
    art_drop_image(&page);
    menu_letter(source, header, 4, 'J', (Box){ 193, 109, 200, 119 }, 7);   /* ADJUST */
    menu_letter(source, header, 2, 'W', (Box){ 120, 169, 132, 184 }, 11);  /* PASSWORD */
    menu_letter(source, header, 3, 'X', (Box){ 58, 66, 64, 79 }, 7);       /* PHOENIX */
    block = art_read_source(source, get16(header + HEADER_RESULTS), get16(header + HEADER_RESULTS + 2));
    file = art_item(art_item(block, ASSET_SPRITES, NULL, NULL), RESULT_DIGITS, NULL, NULL);
    for (i = 0; file && i < 10; i++) {
        Image digit = sprite_picture(file, i, &x, &y);
        keep_letter('0' + i, &digit, dark_box(&digit, 60), i == 1 ? 5 : i == 4 ? 8 : 7);
        art_drop_image(&digit);
    }
    free(block);
    /* The only Q is that of QUIT in the pause menu, which every level has. */
    level = header + FIRST_LEVEL * LEVEL_BYTES;
    block = art_read_source(source, get16(level), get16(level + 2));
    file = art_item(art_item(block, ASSET_SPRITES, NULL, NULL), QUIT, NULL, NULL);
    if (file) {
        Image quit = sprite_picture(file, 0, &x, &y);
        keep_letter('Q', &quit, (Box){ 0, 1, 9, quit.h }, 9);
        art_drop_image(&quit);
    }
    free(block);
}

const unsigned char *port_art_letter(int c, int *w) {
    static int active = -2, releases;
    if (active != library_active_translation() || releases != library_count()) {
        active = library_active_translation();
        releases = library_count();
        memset(s_letters, 0, sizeof(s_letters));
        make_letters(pen_source());
    }
    if (c < 0 || c > 'Z' || !s_letters[c].w) return NULL;
    *w = s_letters[c].w;
    return s_letters[c].ink;
}

/* The font that the game's debug menu prints with (FntLoad): 16 letters in a row, 8x8, four
 * bits to a point, after a palette of 512 bytes. It is part of the program itself, so with GAME.BLB
 * alone, or a disc whose program is another one, the port's own letters stand in. */
static int has_debug_font(const U8 *pixels) {
    enum { BYTES = 2048 };
    static int has = -1;
    if (has < 0) {
        unsigned sum = 0;
        int i;
        for (i = 0; i < BYTES; i++) sum = sum * 31 + pixels[i];
        has = sum == 0x73FC9674u;
    }
    return has;
}

const unsigned char *port_art_debug_letter(int c) {
    enum { FONT = 0x8009F630, ACROSS = 16 };
    static unsigned char ink[64];
    const U8 *pixels = (const U8 *)(uintptr_t)FONT + 512;
    int x, y;
    if (c <= ' ' || c >= 96) return NULL;
    if (!has_debug_font(pixels)) {
        const unsigned char *plain = port_plain_letter(c);
        for (y = 0; y < 64; y++) ink[y] = plain[y / 8] >> (7 - y % 8) & 1 ? 255 : 0;
        return ink;
    }
    c -= ' ';
    for (y = 0; y < 8; y++) {
        const U8 *row = pixels + (c / ACROSS * 8 + y) * ACROSS * 4 + c % ACROSS * 4;
        for (x = 0; x < 8; x++) ink[y * 8 + x] = (row[x / 2] >> (x & 1) * 4) & 15 ? 255 : 0;
    }
    return ink;
}

/* Read the frame holds and anchors even when several frames use the same
 * pixels. The dance has 36 frames but only seven different pictures. */
static void load_clip(TitleClip *clip, const U8 *sprites, U32 id, TitleTexture upload) {
    const U8 *file = art_item(sprites, id, NULL, NULL), *frames;
    int i, j;
    if (!file) return;
    frames = file + get16(file + 2);
    clip->frames = calloc(get16(file + 16), sizeof(TitleFrame));
    if (!clip->frames) return;
    clip->count = get16(file + 16);
    for (i = 0; i < clip->count; i++) {
        const U8 *f = frames + 36 * i;
        TitleFrame *p = &clip->frames[i];
        p->ticks = get16(f + 4);
        p->scream = get32(f) == FX_MENU_SKULL_SCREAM;
        p->x = (short)get16(f + 6);
        p->y = (short)get16(f + 8);
        p->w = get16(f + 10);
        p->h = get16(f + 12);
        for (j = 0; j < i; j++) {
            if (get32(frames + 36 * j + 32) == get32(f + 32)) break;
        }
        if (j < i) p->tex = clip->frames[j].tex;
        else {
            Image image = sprite_picture(file, i, &p->x, &p->y);
            if (image.px) p->tex = upload(image.w, image.h, image.px);
            art_drop_image(&image);
        }
    }
}

/* The menu's samples live with its tiles. Keep just the scream, at the
 * volume and pitch used by UploadAudioToSPU and PlaySoundEffect. */
static void load_scream(TitleArt *art, const U8 *tiles) {
    const U8 *bank = art_item(tiles, ASSET_SAMPLES, NULL, NULL);
    const U8 *settings = art_item(tiles, ASSET_SAMPLE_SETTINGS, NULL, NULL);
    int index;
    const U8 *sample = art_item(bank, FX_MENU_SKULL_SCREAM, &art->bytes, &index);
    if (!sample || !settings) return;
    art->volume = get16(settings + 4 * index);
    art->pitch = get16(settings + 4 * index + 2) & 1 ? 0x800 : 0x400;
    art->sample = malloc(art->bytes);
    if (art->sample) memcpy(art->sample, sample, art->bytes);
}

void port_art_menu(TitleArt *art, TitleTexture upload) {
    enum { LETTERING = 4, BOTTOM = 64, PASSWORD = 2 };  /* the stage of the password page */
    const U8 *level = art_disc_header(), *sprites;
    U8 *shared, *tiles, *maps;
    if (!level) return;
    shared = art_read_sectors(get16(level), get16(level + 2));
    sprites = art_item(shared, ASSET_SPRITES, NULL, NULL);
    load_clip(&art->rest, sprites, SPR_MENU_HIGHLIGHT_IDLE, upload);
    load_clip(&art->dance, sprites, SPR_MENU_HIGHLIGHT_IDLE_ALT, upload);
    load_clip(&art->ball, sprites, SPR_OBJECT_BALL_COLLECT_ONE, upload);
    free(shared);

    tiles = art_read_sectors(get16(level + LEVEL_TILE_SECTOR), get16(level + LEVEL_TILE_SECTORS));
    maps = art_read_sectors(get16(level + LEVEL_MAP_SECTOR), get16(level + LEVEL_MAP_SECTORS));
    if (tiles && maps) {
        Image page = art_draw_layer(tiles, maps, LETTERING);
        if (page.h >= BOTTOM) {
            art->logo.w = page.w;
            art->logo.h = BOTTOM;
            art->logo.tex = upload(page.w, BOTTOM, page.px);
        }
        art_drop_image(&page);
        sprites = art_item(maps, ASSET_SPRITES, NULL, NULL);
        load_clip(&art->idle, sprites, SPR_OPTION_MONKEY_IDLE, upload);
        load_clip(&art->screech, sprites, SPR_OPTION_MONKEY_SCREECH, upload);
        load_scream(art, tiles);
    }
    free(maps);
    free(tiles);
    maps = art_read_sectors(get16(level + LEVEL_MAP_SECTOR + 2 * (PASSWORD - 1)), get16(level + LEVEL_MAP_SECTORS + 2 * (PASSWORD - 1)));
    load_clip(&art->buttons, maps ? art_item(maps, ASSET_SPRITES, NULL, NULL) : NULL, SPR_OPTION_PASSWORD_BUTTONS, upload);
    free(maps);
}
