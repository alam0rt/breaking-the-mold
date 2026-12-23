#ifndef PAD_HH
#define PAD_HH
/* The controller's buttons, as Sony's LIBETC.H names them. (The PAD_ values in
 * Game/input_state.h have their two bytes the other way round.) */
#define PADLup    0x1000
#define PADLright 0x2000
#define PADLdown  0x4000
#define PADLleft  0x8000
#define PADRup    0x0010                    /* triangle */
#define PADRright 0x0020                    /* circle */
#define PADRdown  0x0040                    /* cross */
#define PADRleft  0x0080                    /* square */
#define PADRany   0x00F0                    /* ours: any of these four */
#define PADL1     0x0004
#define PADL2     0x0001
#define PADR1     0x0008
#define PADR2     0x0002
#define PADselect 0x0100
#define PADstart  0x0800
#endif
