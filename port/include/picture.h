/* =============================================================================
 * picture.h  --  a picture made on the PC, drawn in the game's own order
 * =============================================================================
 * The picture is a packet like the game's, so what is in front of it stays there.
 * ========================================================================== */
#ifndef PORT_PICTURE_H
#define PORT_PICTURE_H
#ifdef __cplusplus
extern "C" {
#endif

typedef struct PortPicture {
    unsigned texture;                   /* 0 at first; the renderer's               */
    int      w, h;
    const unsigned char *rgba;          /* a = 0 is clear                           */
    int      changed;                   /* set it when rgba has new contents        */
} PortPicture;

typedef struct PicturePacket {
    unsigned tag;
    short x; unsigned char pad, code;
    short y, pad1;
    PortPicture *picture;
    unsigned char r, g, b, pad2;        /* 128 = as it is                           */
} PicturePacket;

void SetPicture(PicturePacket *p, PortPicture *picture, int x, int y, int r, int g, int b);

#ifdef __cplusplus
}
#endif
#endif
