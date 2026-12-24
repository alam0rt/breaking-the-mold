/* hd_pack.h  --  better pictures from the player's HD pack, see hd_pack.c */
#ifndef HD_PACK_H
#define HD_PACK_H

/* The picture that stands for this compressed one, in RGBA, to be freed; or
 * NULL when there is none. */
unsigned char *hd_picture(const unsigned char *data, unsigned size, int *w, int *h);

/* The fine colour of a sprite frame, which the game uploads as w x h indices,
 * maybe mirrored and with clear edges. Writes to fine, h rows of row bytes,
 * four for each dot: how far red, green and blue are from the palette's colour,
 * plus 128, and 255; dots it leaves alone keep what is there. 0 = not known. */
int hd_sprite(const unsigned char *pixels, int w, int h, unsigned char *fine, int row);

/* The same for a tile of a level: its indices as on the disc (256 bytes, or 128
 * with 16 colours) and its 256 colours. Gives red, green and blue of 16 x 16
 * dots, plus 128, or NULL. */
const unsigned char *hd_tile(const unsigned char *pixels, int bytes, const unsigned short *palette);

/* A film of the pack: "MVWIN.STR". 0 = there is none. One is open at a time. */
int  hd_film_open(const char *name);
void hd_film_close(void);
/* The picture for a frame (they count from 1), good until the next call; or
 * NULL when the pack has none for this very frame. */
const unsigned char *hd_film_frame(int number, const unsigned char *data, unsigned size, int *w, int *h);

/* jpeg.c. Returns 0 if it is not a w x h picture that it can read. */
int jpeg_picture(const unsigned char *data, unsigned size, int w, int h, unsigned char *rgba);

#endif
