/* =============================================================================
 * surface.h  --  a part of the picture, seen in something that is not flat
 * =============================================================================
 * A packet like the game's own: it takes what has been drawn before it, turns it
 * upside down along a line and bends it by a table. What comes after it is in
 * front, and not in it.
 * ========================================================================== */
#ifndef PORT_SURFACE_H
#define PORT_SURFACE_H
#ifdef __cplusplus
extern "C" {
#endif

typedef struct SurfaceTable {
    unsigned texture;                   /* 0 at first; the renderer's               */
    int      w, h;
    const float *bend;                  /* w * h times: to the right and down in pixels, light, how much (0 to 1) */
    int      changed;                   /* set it when bend has new contents        */
} SurfaceTable;

typedef struct SurfacePacket {
    unsigned tag;
    short x; unsigned char pad, code;
    short y, w, h;
    short line;                         /* the lowest line that is mirrored, at the top of this */
    short high;                         /* so many lines above it are, down to the bottom       */
    unsigned char tint[4];              /* 128 = as it is                           */
    unsigned char light[4];             /* the colour of the light in the table     */
    SurfaceTable *table;
    float glow;                         /* bright things get longer: 0 = not        */
} SurfacePacket;

void SetSurface(SurfacePacket *p);

/* A copy of the picture (WarpedGrid) on a net with places between the pixels. The
 * points go from left to right, then down. */
typedef struct MeshPoint { float x, y, u, v; } MeshPoint;
typedef struct MeshPacket {
    unsigned tag;
    unsigned char r, g, b, code;        /* 128 = as it is; the last bits are the game's */
    unsigned short tpage;
    short cols, rows;                   /* points                                   */
    const MeshPoint *points;
} MeshPacket;

void SetMesh(MeshPacket *p, int raw, int seeThrough);

/* Water as a net of points in space, already where the eye sees them. What is below it
 * is seen through it. */
typedef struct NetPoint {
    float x, y;                         /* in the picture                           */
    float mapX, mapY, height, foam;
    float slopeX, slopeY, zero;
} NetPoint;
typedef struct NetPacket {
    unsigned tag;
    unsigned char pad[3], code;
    const NetPoint *points;
    const unsigned *index;              /* three for each triangle                  */
    int   count;
    const unsigned char *map;           /* 0 = no water here, whatever the net says */
    int   mapW, mapH, mapNumber;        /* another number: the map has changed      */
} NetPacket;

void SetNet(NetPacket *p);

#ifdef __cplusplus
}
#endif
#endif
