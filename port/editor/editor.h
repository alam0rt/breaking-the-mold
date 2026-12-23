/* editor.h  --  the level editor inside the port (F8). See port/README.md. */
#ifndef PORT_EDITOR_H
#define PORT_EDITOR_H
#ifdef __cplusplus
extern "C" {
#endif

/* editor.c: runs until the player goes back to the game or closes the window. */
void port_editor_run(void);
/* Keeps changes that were not saved when the program ends. */
void port_editor_rescue(void);

/* port/cxx/extra/editor_game.cc */
int  port_editor_where(char *id, int *stage, int *x, int *y);
void port_editor_start(int number, int stage);
int  port_editor_slope(int kind, int x);        /* how high the ground is in a tile */
void port_list_objects(void);

/* gpu_gl.c: draw straight to the window, one unit a pixel. */
int  port_gpu_direct_begin(int *w, int *h);     /* 0 = no window */
void port_gpu_direct_end(void);
/* pad_sdl.c */
int  port_pad_take_editor(void);                /* F8 was pressed */
void port_pad_request_quit(void);

/* object_list.c, made by tools/gen_object_catalog.py */
typedef struct ObjectKind {
    unsigned short type;
    unsigned char layer, channel;
    int group;                                  /* -1 = any */
    unsigned sprite;                            /* 0 = none seen */
    short l, t, r, b;                           /* where it is made, about its position */
    const char *name;
} ObjectKind;
extern const ObjectKind g_objectKinds[];
extern const int g_objectKindCount;

#ifdef __cplusplus
}
#endif
#endif
