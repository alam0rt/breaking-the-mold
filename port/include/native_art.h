/* native_art.h  --  reading pictures from the disc, to make new ones of them. */
#ifndef NATIVE_ART_H
#define NATIVE_ART_H

typedef unsigned char  U8;
typedef unsigned short U16;
typedef unsigned int   U32;

static inline U16 get16(const U8 *p) { return (U16)(p[0] | p[1] << 8); }
static inline U32 get32(const U8 *p) { return get16(p) | (U32)get16(p + 2) << 16; }

/* The parts of the header that are used here (src/cxx/level_data.hh). */
enum {
    LEVEL_BYTES = 0x70, LEVEL_COUNT = 26, LEVEL_INDEX = 0x0C, LEVEL_STAGE_SIZE = 0x10,
    LEVEL_TILE_SECTOR = 0x1E, LEVEL_TILE_SECTORS = 0x2C, LEVEL_MAP_SECTOR = 0x3A, LEVEL_MAP_SECTORS = 0x48,
    HEADER_SCREENS = 0xCCC, HEADER_RESULTS = 0xECC, HEADER_STEPS = 0xF30, HEADER_KINDS = 0xF36, HEADER_ARGS = 0xF92,
    STEP_IS_LEVEL = 3, STEP_IS_SCREEN = 4
};
enum { ASSET_HEADER = 100, ASSET_MAPS = 200, ASSET_LAYERS = 201, ASSET_PIXELS = 300, ASSET_TILE_PALETTES = 301,
       ASSET_PALETTES = 400, ASSET_SPRITES = 600, ASSET_SAMPLES = 601, ASSET_SAMPLE_SETTINGS = 602 };

typedef struct Image { int w, h; U8 *px; } Image;       /* RGBA */
typedef struct Box { int l, t, r, b; } Box;

static inline U8 *at(const Image *image, int x, int y) { return image->px + (y * image->w + x) * 4; }
static inline int inside(const Image *image, int x, int y) { return x >= 0 && y >= 0 && x < image->w && y < image->h; }

/* Scaled by sx and sy; the pictures are to be dropped afterwards. */
Image art_new_image(int w, int h);
void art_drop_image(Image *image);
/* The picture shown while a level loads, 320x256; px = 0: it has none. */
Image art_loading_picture(int level);
void art_paste(Image *to, int left, int top, const Image *from, Box box, double sx, double sy);
Image art_draw_layer(const U8 *tiles, const U8 *maps, int layer);
/* Uncached reads from one installed release, or from the running game for -1. */
U8 *art_read_source(int release, unsigned sector, unsigned count);
Image art_read_menu_layer(int release, const U8 *level, int stage, int layer);
const Image *art_menu_layer(int stage, int layer);
void art_drop_layers(void);
U8 *art_read_sectors(unsigned sector, unsigned count);
const U8 *art_disc_header(void);
const U8 *art_item(const U8 *list, U32 number, U32 *size, int *index);
U8 *art_copy_sprite(unsigned sector, unsigned sectors, U32 id, U32 new_id);

#endif
