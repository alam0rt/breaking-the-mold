/* hd_pack.h  --  better pictures from the player's HD pack, see hd_pack.c */
#ifndef HD_PACK_H
#define HD_PACK_H

/* The picture that stands for this compressed one, in RGBA, to be freed; or
 * NULL when there is none. */
unsigned char *hd_picture(const unsigned char *data, unsigned size, int *w, int *h);

#endif
