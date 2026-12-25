/* =============================================================================
 * gpu_gl.c  --  PC-port GPU replacement: PSX GPU -> OpenGL (TARGET_PC)
 * =============================================================================
 * Replaces the PlayStation GPU with an OpenGL 2.x (immediate-mode) backend:
 *   - VRAM is one 1024x512 16-bit framebuffer, held as a GL texture.
 *   - LoadImage/StoreImage/MoveImage are sub-rect VRAM transfers.
 *   - GetTPage/GetClut/LoadTPage/LoadClut compute PSX texture-page / CLUT
 *     addressing (exact bit-packing, so the game's tpage words decode right).
 *   - AddPrim/ClearOTag/DrawOTag manage the ordering table; DrawOTag walks it
 *     and translates each primitive (SPRT / POLY_FT4 / POLY_GT4 / TILE /
 *     POLY_F4 / DR_TPAGE / ...) into a GL quad. Primitive-decode dispatch is
 *     modelled on TOMB5's EMULATOR/LIBGPU.C ParsePrimitive.
 *
 * THE OT LINK FORMAT (PC-native): the PSX P_TAG packs the "next" pointer into
 * 24 bits, which cannot address host memory. But this port is built -m32, so a
 * host pointer is exactly 4 bytes -- we therefore store the FULL 32-bit
 * primitive pointer in the primitive's 4-byte `tag` word (the `code` byte lives
 * in a separate word and is untouched). AddPrim / ClearOTag / DrawOTag are all
 * ours and agree on this format; the game treats `tag` as opaque.
 *
 * Attribution: primitive opcode semantics adapted from TOMB5
 *   https://github.com/TOMB5/TOMB5  EMULATOR/LIBGPU.C
 *   MIT License, Copyright (c) 2017 Gh0stBlade & zdimension.
 *
 * Phase 1 brings up the plumbing + addressing + OT walk + decode dispatch, with
 * solid-colour primitives exact and textured primitives sampling the VRAM
 * texture directly (CLUT/4-bit expansion is refined in Phase 2 against emulator
 * traces). See docs/plans/pc-port.md CP-1.1.
 * ========================================================================== */
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "psyq_pc.h"
#include "port_runtime.h"
#include "port_hal.h"
#include "host_options.h"
#include "surface.h"
#include "view.h"
#include "port_hooks.h"
#include "lag.h"
#include <time.h>
#include <math.h>

#if defined(PORT_HAVE_SDL2)
#  include <SDL2/SDL.h>
#  include <SDL2/SDL_opengl.h>
#  define GPU_USE_GL 1
#else
#  define GPU_USE_GL 0
#endif

/* PSX VRAM geometry + display. */
#define VRAM_W 1024
/* The console has 512 rows. The page and palette words have a bit to spare for
 * twice that; the game itself never uses the lower half. */
#define VRAM_H 1024
#define DISP_W VIEW_W
#define DISP_H VIEW_H

/* PSX GPU primitive command codes (the `code` byte of each primitive). */
enum {
    GP_POLY_F3 = 0x20, GP_POLY_FT3 = 0x24, GP_POLY_F4 = 0x28, GP_POLY_FT4 = 0x2C,
    GP_POLY_G3 = 0x30, GP_POLY_GT3 = 0x34, GP_POLY_G4 = 0x38, GP_POLY_GT4 = 0x3C,
    GP_LINE_F2 = 0x40, GP_LINE_G2 = 0x50,
    GP_TILE = 0x60, GP_SPRT = 0x64, GP_TILE_1 = 0x68, GP_TILE_8 = 0x70,
    GP_SPRT_8 = 0x74, GP_TILE_16 = 0x78, GP_SPRT_16 = 0x7C,
    GP_DR_TPAGE = 0xE1, GP_DR_AREA = 0xE3, GP_DR_OFFSET = 0xE5,
    GP_REPEAT = 0xF1,       /* the port's own: SetRepeat in view.h */
    GP_SURFACE = 0xF2,      /* and surface.h */
    GP_MESH = 0xF4,         /* with the flags of a polygon */
    GP_NET = 0xF8
};

/* OT terminator: a tag value that ends a primitive chain. */
#define OT_TERM 0u

#if GPU_USE_GL
static SDL_Window *s_window;
static GLuint      s_vram_tex;
/* Host-side shadow of VRAM as 16-bit PSX pixels (mask + BGR555). Uploaded to
 * s_vram_tex when dirty. */
static unsigned short s_vram[VRAM_W * VRAM_H];
static int s_vram_dirty;
static int s_margin;        /* g_viewMargin of the frame being drawn */
static int s_margin_y;      /* and g_viewMarginY                    */
#define SHOWN_W (DISP_W + 2 * s_margin)
#define SHOWN_H (DISP_H + 2 * s_margin_y)
static int s_view_x, s_view_y, s_view_w, s_view_h;   /* the picture in the window */
/* Where the primitives are drawn: a whole multiple of 320x240. At any other
 * size the samples on a quad's edge fall outside its texture and show as thin
 * lines. The finished picture is then scaled to the view in one piece. */
static int s_draw_x, s_draw_y, s_draw_w, s_draw_h;
static GLuint s_fbo, s_fbo_tex;
static int s_fbo_w, s_fbo_h;
static u_int *s_last_ot;
static int s_screenshot;
static unsigned s_cur_tpage;   /* current DR_TPAGE selection */
static short    s_draw_off_x;  /* current DR_OFFSET draw origin (X) */
static short    s_draw_off_y;  /* current DR_OFFSET draw origin (Y) */
static int      s_area_w = DISP_W;  /* current DR_AREA clip size; wider than */
static int      s_area_h = DISP_H;  /* the display => drawing into raw VRAM  */
/* A picture between two steps of the game (port_gpu_draw_between): how much of the last step
 * is still to come, and where that puts the packet being drawn. */
static int   s_between;
static float s_back;
static float s_shown_part = 1.0f;       /* for the lag log */
static float s_move_x, s_move_y;        /* the whole packet */
static float s_point_x[4], s_point_y[4]; /* each point, in the packet's order */

/* ---- GL 2.x shader plumbing (loaded via SDL_GL_GetProcAddress) -------------
 * PSX sprites are 4-/8-bit CLUT-indexed textures; sampling the raw 16-bit VRAM
 * as colour yields garbage. A fragment shader reads the packed index from the
 * VRAM integer texture and looks up the CLUT, reproducing the GPU's texel path.
 */
#ifndef GL_FRAGMENT_SHADER
#  define GL_FRAGMENT_SHADER 0x8B30
#endif
#ifndef GL_VERTEX_SHADER
#  define GL_VERTEX_SHADER 0x8B31
#endif
#ifndef GL_COMPILE_STATUS
#  define GL_COMPILE_STATUS 0x8B81
#endif
#ifndef GL_LINK_STATUS
#  define GL_LINK_STATUS 0x8B82
#endif
#ifndef GL_R16UI
#  define GL_R16UI 0x8234
#endif
#ifndef GL_RED_INTEGER
#  define GL_RED_INTEGER 0x8D94
#endif

typedef unsigned int  GL_uint;
typedef int           GL_int;
typedef char          GL_char;
typedef GL_uint (*PFNglCreateShader)(GLenum);
typedef void   (*PFNglShaderSource)(GL_uint, GL_int, const GL_char *const *, const GL_int *);
typedef void   (*PFNglCompileShader)(GL_uint);
typedef void   (*PFNglGetShaderiv)(GL_uint, GLenum, GL_int *);
typedef void   (*PFNglGetShaderInfoLog)(GL_uint, GL_int, GL_int *, GL_char *);
typedef void   (*PFNglDeleteShader)(GL_uint);
typedef GL_uint (*PFNglCreateProgram)(void);
typedef void   (*PFNglAttachShader)(GL_uint, GL_uint);
typedef void   (*PFNglLinkProgram)(GL_uint);
typedef void   (*PFNglGetProgramiv)(GL_uint, GLenum, GL_int *);
typedef void   (*PFNglGetProgramInfoLog)(GL_uint, GL_int, GL_int *, GL_char *);
typedef void   (*PFNglUseProgram)(GL_uint);
typedef GL_int (*PFNglGetUniformLocation)(GL_uint, const GL_char *);
typedef void   (*PFNglUniform1i)(GL_int, GL_int);
typedef void   (*PFNglUniform2i)(GL_int, GL_int, GL_int);
typedef void   (*PFNglBlendEquation)(GLenum);
typedef void   (*PFNglBlendColor)(GLfloat, GLfloat, GLfloat, GLfloat);

static PFNglCreateShader        pglCreateShader;
static PFNglShaderSource        pglShaderSource;
static PFNglCompileShader       pglCompileShader;
static PFNglGetShaderiv         pglGetShaderiv;
static PFNglGetShaderInfoLog    pglGetShaderInfoLog;
static PFNglDeleteShader        pglDeleteShader;
static PFNglCreateProgram       pglCreateProgram;
static PFNglAttachShader        pglAttachShader;
static PFNglLinkProgram         pglLinkProgram;
static PFNglGetProgramiv        pglGetProgramiv;
static PFNglGetProgramInfoLog   pglGetProgramInfoLog;
static PFNglUseProgram          pglUseProgram;
static PFNglGetUniformLocation  pglGetUniformLocation;
static PFNglUniform1i           pglUniform1i;
static PFNglUniform2i           pglUniform2i;
static PFNglBlendEquation       pglBlendEquation;
static PFNglBlendColor          pglBlendColor;

/* Framebuffer objects (GL 3.0, which the GLSL 130 shader needs as well). */
#ifndef GL_FRAMEBUFFER
#  define GL_FRAMEBUFFER 0x8D40
#endif
#ifndef GL_READ_FRAMEBUFFER
#  define GL_READ_FRAMEBUFFER 0x8CA8
#endif
#ifndef GL_COLOR_ATTACHMENT0
#  define GL_COLOR_ATTACHMENT0 0x8CE0
#endif
#ifndef GL_FRAMEBUFFER_COMPLETE
#  define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#endif
typedef void   (*PFNglGenFramebuffers)(GLsizei, GL_uint *);
typedef void   (*PFNglBindFramebuffer)(GLenum, GL_uint);
typedef void   (*PFNglFramebufferTexture2D)(GLenum, GLenum, GLenum, GL_uint, GL_int);
typedef GLenum (*PFNglCheckFramebufferStatus)(GLenum);
typedef void   (*PFNglBlitFramebuffer)(GL_int, GL_int, GL_int, GL_int, GL_int, GL_int, GL_int, GL_int,
                                       GLbitfield, GLenum);
static PFNglGenFramebuffers        pglGenFramebuffers;
static PFNglBindFramebuffer        pglBindFramebuffer;
static PFNglFramebufferTexture2D   pglFramebufferTexture2D;
static PFNglCheckFramebufferStatus pglCheckFramebufferStatus;
static PFNglBlitFramebuffer        pglBlitFramebuffer;
static int s_have_fbo;

/* Blend-equation / constant-colour constants (GL 1.4 / ARB_imaging). */
#define GL_FUNC_ADD_COMPAT                 0x8006
#define GL_FUNC_REVERSE_SUBTRACT_COMPAT    0x800B
#define GL_CONSTANT_ALPHA_COMPAT           0x8003
#define GL_ONE_MINUS_CONSTANT_ALPHA_COMPAT 0x8004

static void glBlendEquation_compat(GLenum eq) {
    if (pglBlendEquation) {
        pglBlendEquation(eq);
    }
}

static GLuint s_clut_prog;          /* CLUT-expansion shader program */
static GLuint s_tiles_prog;         /* the same for a batch of tiles, or 0 */
static int    s_have_shader;        /* 1 once the program links */
static GL_int s_u_bitdepth, s_u_pagebase, s_u_clutbase, s_u_vram, s_u_debugtransp, s_u_stpmode, s_u_smooth, s_u_first, s_u_last;
#endif

void port_gpu_set_window(void *sdl_window) {
#if GPU_USE_GL
    s_window = (SDL_Window *)sdl_window;
#else
    (void)sdl_window;
#endif
}

/* =============================================================================
 * Texture-page / CLUT addressing (pure PSX bit-packing -- exact, unit-testable)
 * ========================================================================== */
long GetTPage(int tp, int abr, int x, int y) {
    return ((tp & 3) << 7) | ((abr & 3) << 5)
         | ((y & 0x100) >> 4) | ((x & 0x3FF) >> 6) | ((y & 0x200) << 2);
}

u_short GetClut(int x, int y) {
    return (u_short)(((y & 0x3FF) << 6) | ((x >> 4) & 0x3F));
}

/* =============================================================================
 * VRAM transfers
 * ========================================================================== */
#if GPU_USE_GL
/* Dirty rectangle: the region of s_vram to (re)upload. Per-frame writers (the
 * grid-distortion capture) only touch a small scratch area; re-uploading the
 * whole 1024x512 texture every frame costs real time. */
static int s_dirty_x0, s_dirty_y0, s_dirty_x1, s_dirty_y1;

static void cap_invalidate(int x0, int y0, int x1, int y1);

static void vram_mark_dirty(int x0, int y0, int x1, int y1) {
    cap_invalidate(x0, y0, x1, y1);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > VRAM_W) x1 = VRAM_W;
    if (y1 > VRAM_H) y1 = VRAM_H;
    if (x0 >= x1 || y0 >= y1) return;
    if (!s_vram_dirty) {
        s_dirty_x0 = x0; s_dirty_y0 = y0; s_dirty_x1 = x1; s_dirty_y1 = y1;
        s_vram_dirty = 1;
        return;
    }
    if (x0 < s_dirty_x0) s_dirty_x0 = x0;
    if (y0 < s_dirty_y0) s_dirty_y0 = y0;
    if (x1 > s_dirty_x1) s_dirty_x1 = x1;
    if (y1 > s_dirty_y1) s_dirty_y1 = y1;
}

static void vram_upload(void) {
    if (!s_vram_dirty) {
        return;
    }
    glBindTexture(GL_TEXTURE_2D, s_vram_tex);
    /* Upload as a single-channel 16-bit integer texture so the shader can read
     * back the exact packed word (indices / BGR555) with texelFetch. Only the
     * dirty rect is sent; GL_UNPACK_ROW_LENGTH keeps the source stride. */
    glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, VRAM_W);
    glTexSubImage2D(GL_TEXTURE_2D, 0, s_dirty_x0, s_dirty_y0,
                    s_dirty_x1 - s_dirty_x0, s_dirty_y1 - s_dirty_y0,
                    GL_RED_INTEGER, GL_UNSIGNED_SHORT,
                    s_vram + s_dirty_y0 * VRAM_W + s_dirty_x0);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    s_vram_dirty = 0;
}
#endif

int LoadImage(RECT *rect, u_int *data) {
#if GPU_USE_GL
    int x, y;
    const unsigned short *src = (const unsigned short *)data;
    if (!rect || !data) {
        return 0;
    }
    if (getenv("PORT_GPU_DEBUG") && rect->h == 1 && rect->w <= 256) {
        port_log("LoadImage(clut?) @(%d,%d) %dx%d first8: %04x %04x %04x %04x %04x %04x %04x %04x",
                 rect->x, rect->y, rect->w, rect->h,
                 src[0], src[1], src[2], src[3], src[4], src[5], src[6], src[7]);
    }
    for (y = 0; y < rect->h; y++) {
        int dy = rect->y + y;
        if (dy < 0 || dy >= VRAM_H) continue;
        for (x = 0; x < rect->w; x++) {
            int dx = rect->x + x;
            if (dx < 0 || dx >= VRAM_W) continue;
            s_vram[dy * VRAM_W + dx] = src[y * rect->w + x];
        }
    }
    vram_mark_dirty(rect->x, rect->y, rect->x + rect->w, rect->y + rect->h);
#else
    (void)rect; (void)data;
#endif
    return 0;
}

int StoreImage(RECT *rect, u_int *data) {
#if GPU_USE_GL
    int x, y;
    unsigned short *dst = (unsigned short *)data;
    if (!rect || !data) {
        return 0;
    }
    for (y = 0; y < rect->h; y++) {
        int sy = rect->y + y;
        for (x = 0; x < rect->w; x++) {
            int sx = rect->x + x;
            dst[y * rect->w + x] =
                (sy >= 0 && sy < VRAM_H && sx >= 0 && sx < VRAM_W)
                    ? s_vram[sy * VRAM_W + sx] : 0;
        }
    }
#else
    (void)rect; (void)data;
#endif
    return 0;
}

int MoveImage(RECT *rect, int x, int y) {
#if GPU_USE_GL
    int row, col;
    if (!rect) {
        return 0;
    }
    for (row = 0; row < rect->h; row++) {
        for (col = 0; col < rect->w; col++) {
            int sx = rect->x + col, sy = rect->y + row;
            int dx = x + col, dy = y + row;
            if (sx >= 0 && sx < VRAM_W && sy >= 0 && sy < VRAM_H &&
                dx >= 0 && dx < VRAM_W && dy >= 0 && dy < VRAM_H) {
                s_vram[dy * VRAM_W + dx] = s_vram[sy * VRAM_W + sx];
            }
        }
    }
    vram_mark_dirty(x, y, x + rect->w, y + rect->h);
#else
    (void)rect; (void)x; (void)y;
#endif
    return 0;
}

int LoadTPage(RECT *rect, int tp, int abr, int x, int y, int w, int h) {
    (void)rect; (void)w; (void)h;
    return (int)(GetTPage(tp, abr, x, y) & 0xFFFF);
}

int LoadClut(u_int *clut, int x, int y) {
    RECT r;
    r.x = (short)x; r.y = (short)y; r.w = 256; r.h = 1;
    if (getenv("PORT_GPU_DEBUG")) {
        unsigned short *p = (unsigned short *)clut;
        port_log("LoadClut @(%d,%d) w=256  first8: %04x %04x %04x %04x %04x %04x %04x %04x",
                 x, y, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7]);
    }
    LoadImage(&r, clut);
    return GetClut(x, y);
}

/* =============================================================================
 * Ordering table (PC-native 32-bit tag scheme)
 * ========================================================================== */
void ClearOTag(u_int *ot, int n) {
    int i;
    if (!ot) {
        return;
    }
    for (i = 0; i < n; i++) {
        ot[i] = OT_TERM;   /* every slot starts as an empty list */
    }
}

void AddPrim(u_char *ot, u_char *prim) {
    /* Prepend prim to the list headed by *ot (PSX AddPrim semantics), using the
     * full 32-bit tag word as the next-pointer. */
    if (!ot || !prim) {
        return;
    }
    *(u_int *)prim = *(u_int *)ot;              /* prim->next = *ot */
    *(u_int *)ot = (u_int)(uintptr_t)prim;      /* *ot = prim       */
    if (g_portHooks.packet) g_portHooks.packet(prim);
}

#if GPU_USE_GL
/* Resolve a tpage word to its VRAM pixel base (X in 64px units, Y in 256px)
 * and colour-mode bit depth (0=4bit, 1=8bit, 2=16bit). */
static void tpage_decode(unsigned tpage, int *bx, int *by, int *bitdepth) {
    *bx = (int)((tpage & 0x0F) << 6);
    *by = (int)(((tpage >> 4) & 1) << 8 | ((tpage >> 11) & 1) << 9);
    *bitdepth = (int)((tpage >> 7) & 3);
}

/* Resolve a clut word to its VRAM pixel base (X in 16px units, Y in 1px). */
static void clut_base(unsigned clut, int *cx, int *cy) {
    *cx = (int)((clut & 0x3F) << 4);
    *cy = (int)((clut >> 6) & 0x3FF);
}

static void blend_for_abe(int abe, unsigned tpage);

/* Framebuffer-capture regions (see vram_grab_framebuffer below): maps a VRAM
 * dest rect the game "wrote" to a GPU-side snapshot texture of the back
 * buffer. quad_tex_ex diverts 16-bit-depth quads that sample a live region. */
#define CAP_MAX 4
static struct cap_region {
    int valid;
    int vx, vy, vw, vh;   /* dest rect in VRAM coords */
    GLuint tex;
    int tw, th;           /* allocated texture size (window-scaled) */
} s_cap[CAP_MAX];

static struct cap_region *cap_lookup(int x0, int y0, int x1, int y1) {
    int i;
    for (i = 0; i < CAP_MAX; i++) {
        if (s_cap[i].valid &&
            x0 < s_cap[i].vx + s_cap[i].vw && x1 > s_cap[i].vx &&
            y0 < s_cap[i].vy + s_cap[i].vh && y1 > s_cap[i].vy) {
            return &s_cap[i];
        }
    }
    return NULL;
}

/* Any CPU write into VRAM over a live capture region invalidates it (the TILE
 * pre-clear of the scratch does this every frame; the SPRT re-captures right
 * after). */
static void cap_invalidate(int x0, int y0, int x1, int y1) {
    int i;
    for (i = 0; i < CAP_MAX; i++) {
        if (s_cap[i].valid &&
            x0 < s_cap[i].vx + s_cap[i].vw && x1 > s_cap[i].vx &&
            y0 < s_cap[i].vy + s_cap[i].vh && y1 > s_cap[i].vy) {
            s_cap[i].valid = 0;
        }
    }
}

static void quad_tex_captured(struct cap_region *c,
                              short px[4], short py[4], int pu[4], int pv[4],
                              int bx, int by, unsigned tpage,
                              u_char r, u_char g, u_char b, int rawTex, int abe);

/* The last picture, for TurnedFrame: the console still has it, in the buffer that is
 * shown. It is only kept while something asks for it. */
static struct cap_region s_last[2];
static int s_last_turn, s_last_asked;

static struct cap_region *last_picture(void) {
    struct cap_region *c = &s_last[s_last_turn];
    s_last_asked = 1;
    return c->valid ? c : NULL;
}

static void last_picture_keep(void) {
    struct cap_region *c;
    if (!s_last_asked) {
        s_last[0].valid = s_last[1].valid = 0;
        return;
    }
    s_last_asked = 0;
    s_last_turn ^= 1;               /* the other one is still needed for pictures between two steps */
    c = &s_last[s_last_turn];
    if (!c->tex) glGenTextures(1, &c->tex);
    glBindTexture(GL_TEXTURE_2D, c->tex);
    if (c->tw != s_draw_w || c->th != s_draw_h) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, s_draw_w, s_draw_h, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
        c->tw = s_draw_w;
        c->th = s_draw_h;
    }
    glReadBuffer(s_have_fbo ? GL_COLOR_ATTACHMENT0 : GL_BACK);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, s_draw_x, s_draw_y, s_draw_w, s_draw_h);
    c->valid = 1;
    c->vx = -s_margin;              /* where in the 320 x 240 picture it begins */
    c->vy = -s_margin_y;
    c->vw = SHOWN_W;
    c->vh = SHOWN_H;
}

/* Emit one textured quad through the CLUT-expansion shader. Texcoords are
 * page-local texel coordinates (0..w within the texture page); the shader adds
 * the page base and does the index/CLUT lookup. rawTex!=0 draws the texture
 * un-modulated (PSX "texture, no shading"); otherwise it modulates by the
 * primitive colour (0x80 = neutral). */
struct quad_corners { u_char rgb[4][3]; float depth; };     /* TL, TR, BL, BR */

/* A shaded quad: as the console does it, in two triangles; or with a depth (see
 * port_hooks.h) as a grid fine enough that neither the picture nor the shading
 * bends along a diagonal. */
static void quad_shaded(const short px[4], const short py[4], const int pu[4], const int pv[4],
                        const struct quad_corners *q, int rawTex) {
    static const int order[4] = {0, 1, 3, 2};
    const int across = q->depth > 0 ? 6 : 1, down = q->depth > 0 ? 8 : 1;
    float at[4][7];                 /* x, y, u, v, r, g, b */
    int i, j, k, n;
    for (i = 0; i < 4; i++) {
        k = order[i];
        at[i][0] = px[k] + s_draw_off_x + s_point_x[i];
        at[i][1] = py[k] + s_draw_off_y + s_point_y[i];
        at[i][2] = (float)pu[k];
        at[i][3] = (float)pv[k];
        for (n = 0; n < 3; n++) at[i][4 + n] = rawTex ? 1.0f : q->rgb[i][n] / 128.0f;
    }
    for (j = 0; j < down; j++) {
        glBegin(GL_TRIANGLE_STRIP);
        for (i = 0; i <= across; i++) for (k = 0; k < 2; k++) {
            float s = (float)i / across, t = (float)(j + k) / down, c[7];
            /* Going away from the eye: the far end shows more of the picture in the same space. */
            float in = q->depth > 0 ? t / (t + (1 - t) * q->depth) : t;
            for (n = 0; n < 7; n++) {
                float w = n == 3 ? in : t;
                c[n] = (at[0][n] * (1 - s) + at[1][n] * s) * (1 - w) + (at[2][n] * (1 - s) + at[3][n] * s) * w;
            }
            glColor4f(c[4], c[5], c[6], 1.0f);
            glTexCoord2f(c[2], c[3]);
            glVertex2f(c[0], c[1]);
        }
        glEnd();
    }
}

static void quad_tex_ex(short px[4], short py[4], int pu[4], int pv[4],
                        unsigned tpage, unsigned clut,
                        u_char r, u_char g, u_char b, const struct quad_corners *corners, int rawTex, int abe) {
    static int debug = -1, showTransp;
    int bx, by, bd, cx, cy, i;
    if (debug < 0) {
        debug = getenv("PORT_GPU_DEBUG") != NULL;
        showTransp = getenv("PORT_SHOW_TRANSP") != NULL;
    }
    tpage_decode(tpage, &bx, &by, &bd);
    clut_base(clut, &cx, &cy);

    if (bd == 2) {
        /* 16-bit direct quads may be re-drawing a framebuffer capture (the
         * grid-distortion effect); those sample the snapshot texture. */
        int minu = pu[0], maxu = pu[0], minv = pv[0], maxv = pv[0];
        struct cap_region *c;
        for (i = 1; i < 4; i++) {
            if (pu[i] < minu) minu = pu[i];
            if (pu[i] > maxu) maxu = pu[i];
            if (pv[i] < minv) minv = pv[i];
            if (pv[i] > maxv) maxv = pv[i];
        }
        c = cap_lookup(bx + minu, by + minv, bx + maxu, by + maxv);
        if (c) {
            quad_tex_captured(c, px, py, pu, pv, bx, by, tpage,
                              r, g, b, rawTex, abe);
            return;
        }
        if (bx + maxu < DISP_W && by < 512) {
            c = last_picture();
            if (c && g_portHooks.whole_echo && g_portHooks.whole_echo() && pu[1] != pu[0] && pv[3] != pv[0]) {
                /* The same turn and size, for the whole picture. */
                const int l = -s_margin, right = DISP_W + s_margin, t = -s_margin_y, low = DISP_H + s_margin_y;
                int wu[4] = { l, right, right, l }, wv[4] = { t, t, low, low };
                short wx[4], wy[4];
                for (i = 0; i < 4; i++) {
                    float a = (float)(wu[i] - bx - pu[0]) / (float)(pu[1] - pu[0]);
                    float d = (float)(wv[i] - pv[0]) / (float)(pv[3] - pv[0]);
                    wx[i] = (short)lrintf(px[0] + a * (px[1] - px[0]) + d * (px[3] - px[0]));
                    wy[i] = (short)lrintf(py[0] + a * (py[1] - py[0]) + d * (py[3] - py[0]));
                }
                quad_tex_captured(c, wx, wy, wu, wv, 0, 0, tpage, r, g, b, rawTex, abe);
                return;
            }
            if (c) quad_tex_captured(c, px, py, pu, pv, bx, 0, tpage, r, g, b, rawTex, abe);
            return;
        }
    }

    if (debug) {
        static int n = 0;
        if (n++ < 16) {
            port_log("tex#%d bd=%d page=(%d,%d) clut=(%d,%d) tint=(%d,%d,%d) raw=%d pos=(%d,%d..%d,%d) uv=(%d,%d)",
                     n, bd, bx, by, cx, cy, r, g, b, rawTex,
                     px[0], py[0], px[2], py[2], pu[0], pv[0]);
        }
    }

    if (s_have_shader) {
        pglUseProgram(s_clut_prog);
        pglUniform1i(s_u_vram, 0);
        pglUniform1i(s_u_bitdepth, bd);
        pglUniform2i(s_u_pagebase, bx, by);
        pglUniform2i(s_u_clutbase, cx, cy);
        pglUniform1i(s_u_debugtransp, showTransp);
        pglUniform1i(s_u_smooth, corners && corners->depth > 0);
        pglUniform2i(s_u_last, pu[1] > pu[0] ? pu[1] : pu[0], pv[2] > pv[1] ? pv[2] : pv[1]);
        pglUniform2i(s_u_first, pu[1] > pu[0] ? pu[0] : pu[1], pv[2] > pv[1] ? pv[1] : pv[2]);
    }
    vram_upload();   /* flush mid-walk writes (grid-distortion capture) */
    glBindTexture(GL_TEXTURE_2D, s_vram_tex);
    if (rawTex) {
        glColor4f(1, 1, 1, 1);
    } else {
        glColor4f(r / 128.0f, g / 128.0f, b / 128.0f, 1.0f);
    }
    /* PSX STP rule: with ABE set only texels whose STP bit (VRAM bit 15) is set
     * are blended; STP=0 texels draw opaque. Two passes: opaque texels first,
     * then the STP texels with the tpage's blend rate. Without ABE everything
     * non-zero is opaque. */
    { int pass, npass = (abe && s_have_shader) ? 2 : 1;
      for (pass = 0; pass < npass; pass++) {
        if (s_have_shader) {
            pglUniform1i(s_u_stpmode, npass == 1 ? 0 : (pass == 0 ? 1 : 2));
        }
        if (npass == 2 && pass == 0) {
            glBlendFunc(GL_ONE, GL_ZERO);            /* opaque texels */
        } else if (npass == 2) {
            blend_for_abe(1, tpage);                 /* STP texels */
        } else {
            blend_for_abe(abe && !s_have_shader, tpage);
        }
        if (corners) {
            quad_shaded(px, py, pu, pv, corners, rawTex);
            continue;
        }
        glBegin(GL_TRIANGLE_STRIP);
        /* strip order: 0,1,2,3 = TL,TR,BL,BR */
        { const int order[4] = {0, 1, 3, 2};
          for (i = 0; i < 4; i++) {
            int k = order[i];
            glTexCoord2i(pu[k], pv[k]);
            glVertex2f(px[k] + s_draw_off_x + s_point_x[i], py[k] + s_draw_off_y + s_point_y[i]);
          } }
        glEnd();
      } }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBlendEquation_compat(GL_FUNC_ADD_COMPAT);
    if (s_have_shader) {
        pglUseProgram(0);
    }
}

/* Axis-aligned textured rect helper (SPRT / SPRT_16). */
static void quad_tex(short x0, short y0, short x1, short y1,
                     int u0, int v0, int u1, int v1,
                     unsigned tpage, unsigned clut,
                     u_char r, u_char g, u_char b, int rawTex, int abe) {
    short px[4] = { x0, x1, x1, x0 };   /* TL, TR, BR, BL */
    short py[4] = { y0, y0, y1, y1 };
    int   pu[4] = { u0, u1, u1, u0 };
    int   pv[4] = { v0, v0, v1, v1 };
    quad_tex_ex(px, py, pu, pv, tpage, clut, r, g, b, NULL, rawTex, abe);
}

static void quad_solid(short x0, short y0, short x1, short y1,
                       u_char r, u_char g, u_char b) {
    x0 = (short)(x0 + s_draw_off_x); x1 = (short)(x1 + s_draw_off_x);
    y0 = (short)(y0 + s_draw_off_y); y1 = (short)(y1 + s_draw_off_y);
    if (x0 <= 0 && x1 >= DISP_W) {      /* a flash or a shade over the whole picture */
        x0 = (short)(x0 - s_margin);
        x1 = (short)(x1 + s_margin);
        if (y0 <= 0 && y1 >= DISP_H) {
            y0 = (short)(y0 - s_margin_y);
            y1 = (short)(y1 + s_margin_y);
        }
    }
    if (s_have_shader) {
        pglUseProgram(0);
    }
    glDisable(GL_TEXTURE_2D);
    glColor4f(r / 255.0f, g / 255.0f, b / 255.0f, 1.0f);
    glBegin(GL_TRIANGLE_STRIP);
    glVertex2f(x0 + s_point_x[0], y0 + s_point_y[0]); glVertex2f(x1 + s_point_x[1], y0 + s_point_y[1]);
    glVertex2f(x0 + s_point_x[2], y1 + s_point_y[2]); glVertex2f(x1 + s_point_x[3], y1 + s_point_y[3]);
    glEnd();
}

/* PORT_OT_LOG=N: log every primitive of OT-pass N (1-based) to stderr. */
static int s_ot_log_active;

static void ot_log_prim(u_char *p, u_char code) {
    switch (code & 0xFC) {
    case GP_SPRT: case GP_SPRT_8: case GP_SPRT_16: {
        SPRT *s = (SPRT *)p;
        port_log("ot: code=%02x SPRT xy=(%d,%d) wh=(%d,%d) uv=(%d,%d) clut=%04x tpage=%04x rgb=(%d,%d,%d)",
                 code, s->x0, s->y0,
                 (code & 0xFC) == GP_SPRT ? s->w : ((code & 0xFC) == GP_SPRT_8 ? 8 : 16),
                 (code & 0xFC) == GP_SPRT ? s->h : ((code & 0xFC) == GP_SPRT_8 ? 8 : 16),
                 s->u0, s->v0, s->clut, s_cur_tpage, s->r0, s->g0, s->b0);
        break;
    }
    case GP_POLY_FT4: {
        POLY_FT4 *q = (POLY_FT4 *)p;
        port_log("ot: code=%02x FT4 xy0=(%d,%d) xy3=(%d,%d) uv0=(%d,%d) uv3=(%d,%d) clut=%04x tpage=%04x rgb=(%d,%d,%d)",
                 code, q->x0, q->y0, q->x3, q->y3, q->u0, q->v0, q->u3, q->v3,
                 q->clut, q->tpage, q->r0, q->g0, q->b0);
        break;
    }
    case GP_POLY_GT4: {
        POLY_GT4 *q = (POLY_GT4 *)p;
        port_log("ot: code=%02x GT4 xy0=(%d,%d) xy3=(%d,%d) uv0=(%d,%d) clut=%04x tpage=%04x rgb=(%d,%d,%d)",
                 code, q->x0, q->y0, q->x3, q->y3, q->u0, q->v0,
                 q->clut, q->tpage, q->r0, q->g0, q->b0);
        break;
    }
    case GP_TILE: {
        TILE *t = (TILE *)p;
        port_log("ot: code=%02x TILE xy=(%d,%d) wh=(%d,%d) rgb=(%d,%d,%d)",
                 code, t->x0, t->y0, t->w, t->h, t->r0, t->g0, t->b0);
        break;
    }
    case GP_POLY_F4: {
        POLY_F4 *q = (POLY_F4 *)p;
        port_log("ot: code=%02x F4 xy0=(%d,%d) xy3=(%d,%d) rgb=(%d,%d,%d)",
                 code, q->x0, q->y0, q->x3, q->y3, q->r0, q->g0, q->b0);
        break;
    }
    default:
        if (code == GP_DR_TPAGE) {
            port_log("ot: code=%02x DR_TPAGE tpage=%04x", code, ((u_short *)p)[2]);
        } else if (code == GP_DR_OFFSET) {
            port_log("ot: code=%02x DR_OFFSET ofs=(%d,%d)", code, ((short *)p)[2], ((short *)p)[4]);
        } else if (code == GP_DR_AREA) {
            u_int w1 = ((u_int *)p)[1], w2 = ((u_int *)p)[2];
            port_log("ot: code=%02x DR_AREA tl=(%d,%d) br=(%d,%d)", code,
                     (int)(w1 & 0x3FF), (int)((w1 >> 10) & 0x1FF),
                     (int)(w2 & 0x3FF), (int)((w2 >> 10) & 0x1FF));
        } else {
            port_log("ot: code=%02x (unhandled) @%p bytes=%02x%02x%02x%02x %02x%02x%02x%02x %02x%02x%02x%02x",
                     code, (void *)p, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7],
                     p[8], p[9], p[10], p[11]);
        }
        break;
    }
}

/* PSX semi-transparency (ABE): pick the GL blend for the tpage's ABR rate.
 * 0: B/2+F/2  1: B+F  2: B-F  3: B+F/4. Rate 0 is approximated with constant
 * 50% alpha; rate 3 by pre-scaling the source in the tint. */
static void blend_for_abe(int abe, unsigned tpage) {
    if (!abe) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBlendEquation_compat(GL_FUNC_ADD_COMPAT);
        return;
    }
    switch ((tpage >> 5) & 3) {
    case 0:
        glBlendFunc(GL_CONSTANT_ALPHA_COMPAT, GL_ONE_MINUS_CONSTANT_ALPHA_COMPAT);
        glBlendEquation_compat(GL_FUNC_ADD_COMPAT);
        break;
    case 1:
        glBlendFunc(GL_ONE, GL_ONE);
        glBlendEquation_compat(GL_FUNC_ADD_COMPAT);
        break;
    case 2:
        glBlendFunc(GL_ONE, GL_ONE);
        glBlendEquation_compat(GL_FUNC_REVERSE_SUBTRACT_COMPAT);
        break;
    default:
        glBlendFunc(GL_ONE, GL_ONE);   /* + F/4 approximated as additive */
        glBlendEquation_compat(GL_FUNC_ADD_COMPAT);
        break;
    }
}

/* ---- draw-into-VRAM software path -----------------------------------------
 * WarpedGrid_Draw points the draw area at raw VRAM (DR_AREA
 * 0,0,1024,512) to capture the framebuffer region under the effect into a
 * scratch texture, then re-draws it as a distorted FT4 grid. The GL backend
 * renders to a window, not to VRAM, so while such an area is active TILE and
 * SPRT are executed in software against the s_vram shadow; a SPRT whose
 * source tpage lies inside the display framebuffer reads the pixels back from
 * the GL back buffer (what the OT walk has drawn so far -- same ordering
 * semantics as the PSX GPU). */
static int area_targets_vram(void) {
    return s_area_w > 512;
}

static void vram_fill_rect(int x, int y, int w, int h, unsigned short val) {
    int i, j;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > VRAM_W) w = VRAM_W - x;
    if (y + h > VRAM_H) h = VRAM_H - y;
    for (j = 0; j < h; j++) {
        for (i = 0; i < w; i++) {
            s_vram[(y + j) * VRAM_W + (x + i)] = val;
        }
    }
    vram_mark_dirty(x, y, x + w, y + h);
}

/* Framebuffer-capture regions: instead of reading window pixels back into
 * s_vram (a glReadPixels forces a full pipeline sync -- ~0.5s/frame on some
 * driver/compositor stacks), the captured region stays ON the GPU: a
 * glCopyTexSubImage2D snapshots the back buffer into a per-region texture,
 * and quad_tex_ex diverts 16-bit-depth quads whose sample rect intersects a
 * live region to that texture. The table maps the VRAM dest rect (what the
 * game thinks it wrote) to the capture texture. */
static void vram_grab_framebuffer(int sx, int sy, int dx, int dy, int w, int h) {
    int win_w = s_draw_w, win_h = s_draw_h;
    int rx0, rx1, ry0, ry1, rw, rh, i, slot = -1;
    struct cap_region *c;
    if (!s_window) return;
    if (win_w <= 0 || win_h <= 0) return;
    /* Clamp the source rect to the picture. Its x counts from the left edge that
     * is shown, not from the left of the 320 pixels. */
    if (sx < 0) { w += sx; dx -= sx; sx = 0; }
    if (sy < 0) { h += sy; dy -= sy; sy = 0; }
    if (sx + w > SHOWN_W) w = SHOWN_W - sx;
    if (sy + h > SHOWN_H) h = SHOWN_H - sy;
    if (w <= 0 || h <= 0) return;
    /* Covering rect inside the picture (GL rows run bottom-up). */
    rx0 = (sx * win_w) / SHOWN_W;
    rx1 = ((sx + w) * win_w + SHOWN_W - 1) / SHOWN_W;
    ry0 = win_h - ((sy + h) * win_h + SHOWN_H - 1) / SHOWN_H;
    ry1 = win_h - (sy * win_h) / SHOWN_H;
    if (rx0 < 0) rx0 = 0;
    if (ry0 < 0) ry0 = 0;
    if (rx1 > win_w) rx1 = win_w;
    if (ry1 > win_h) ry1 = win_h;
    rw = rx1 - rx0;
    rh = ry1 - ry0;
    if (rw <= 0 || rh <= 0) return;
    /* Pick a region slot: same dest rect first, then a free one, then 0. */
    for (i = 0; i < CAP_MAX; i++) {
        if (s_cap[i].tex && s_cap[i].vx == dx && s_cap[i].vy == dy) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        for (i = 0; i < CAP_MAX; i++) {
            if (!s_cap[i].valid) { slot = i; break; }
        }
    }
    if (slot < 0) slot = 0;
    c = &s_cap[slot];
    if (!c->tex) {
        glGenTextures(1, &c->tex);
    }
    glBindTexture(GL_TEXTURE_2D, c->tex);
    if (c->tw != rw || c->th != rh) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, rw, rh, 0,
                     GL_RGB, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
        c->tw = rw;
        c->th = rh;
    }
    glReadBuffer(s_have_fbo ? GL_COLOR_ATTACHMENT0 : GL_BACK);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, s_draw_x + rx0, s_draw_y + ry0, rw, rh);
    c->valid = 1;
    c->vx = dx;
    c->vy = dy;
    c->vw = w;
    c->vh = h;
}

/* Draw a textured quad from a capture region (page-local texel coords -> the
 * region's window-scale texture). Fixed-function path; the capture is already
 * resolved RGB, no CLUT expansion needed. GL copies rows bottom-up, so t runs
 * inverted relative to PSX v-down coordinates. */
static void quad_tex_captured(struct cap_region *c,
                              short px[4], short py[4], int pu[4], int pv[4],
                              int bx, int by, unsigned tpage,
                              u_char r, u_char g, u_char b, int rawTex, int abe) {
    static const int order[4] = {0, 1, 3, 2};   /* strip: TL,TR,BL,BR */
    int i;
    if (s_have_shader) {
        pglUseProgram(0);
    }
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, c->tex);
    if (rawTex) {
        glColor4f(1, 1, 1, 1);
    } else {
        glColor4f(r / 128.0f, g / 128.0f, b / 128.0f, 1.0f);
    }
    blend_for_abe(abe, tpage);
    glBegin(GL_TRIANGLE_STRIP);
    for (i = 0; i < 4; i++) {
        int k = order[i];
        float s = (float)(bx + pu[k] - c->vx) / (float)c->vw;
        float t = (float)(c->vy + c->vh - (by + pv[k])) / (float)c->vh;
        glTexCoord2f(s, t);
        glVertex2f(px[k] + s_draw_off_x + s_point_x[i], py[k] + s_draw_off_y + s_point_y[i]);
    }
    glEnd();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBlendEquation_compat(GL_FUNC_ADD_COMPAT);
}

/* A captured region on a fine net (surface.h). */
static void mesh_draw(const MeshPacket *p, int raw, int abe) {
    int bx = (p->tpage & 0xF) * 64, by = ((p->tpage >> 4) & 1) * 256 + ((p->tpage >> 11) & 1) * 512, i, j, k;
    const MeshPoint *m = p->points, *end;
    struct cap_region *c;
    if (!m || p->cols < 2 || p->rows < 2) return;
    end = m + p->cols * p->rows - 1;
    c = cap_lookup(bx + (int)m->u, by + (int)m->v, bx + (int)end->u, by + (int)end->v);
    if (!c) return;
    if (s_have_shader) pglUseProgram(0);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, c->tex);
    if (raw) glColor4f(1, 1, 1, 1);
    else glColor4f(p->r / 128.0f, p->g / 128.0f, p->b / 128.0f, 1.0f);
    blend_for_abe(abe, p->tpage);
    for (j = 0; j < p->rows - 1; j++) {
        glBegin(GL_TRIANGLE_STRIP);
        for (i = 0; i < p->cols; i++) for (k = 0; k < 2; k++) {
            const MeshPoint *q = &m[(j + k) * p->cols + i];
            glTexCoord2f((bx + q->u - c->vx) / c->vw, (c->vy + c->vh - (by + q->v)) / c->vh);
            glVertex2f(q->x, q->y);
        }
        glEnd();
    }
    blend_for_abe(0, 0);
}

/* What has been drawn so far, upside down and bent (surface.h). */
typedef void (*PFNglUniform4f)(GL_int, GLfloat, GLfloat, GLfloat, GLfloat);
typedef void (*PFNglActiveTexture)(GLenum);
static GLuint surface_program(void);

static void surface_draw(SurfacePacket *p) {
    static GLuint s_scene;
    static int s_scene_w, s_scene_h;
    static PFNglUniform4f uniform4f;
    static PFNglActiveTexture activeTexture;
    static GLuint prog;
    static int tried;
    SurfaceTable *t = p->table;
    float x0 = p->x, y0 = p->y, x1 = x0 + p->w, y1 = y0 + p->h;
    int fresh = 0;
    if (!tried) {
        tried = 1;
        uniform4f = (PFNglUniform4f)SDL_GL_GetProcAddress("glUniform4f");
        activeTexture = (PFNglActiveTexture)SDL_GL_GetProcAddress("glActiveTexture");
        if (s_have_shader && uniform4f && activeTexture) prog = surface_program();
    }
    if (!prog || !t || !t->bend || s_draw_w <= 0 || s_draw_h <= 0) return;
    if (!s_scene) { glGenTextures(1, &s_scene); fresh = 1; }
    glBindTexture(GL_TEXTURE_2D, s_scene);
    if (fresh || s_scene_w != s_draw_w || s_scene_h != s_draw_h) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, s_draw_w, s_draw_h, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F);     /* to the edge */
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
        s_scene_w = s_draw_w;
        s_scene_h = s_draw_h;
    }
    glReadBuffer(s_have_fbo ? GL_COLOR_ATTACHMENT0 : GL_BACK);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, s_draw_x, s_draw_y, s_draw_w, s_draw_h);

    activeTexture(0x84C1);                                  /* the second one */
    fresh = !t->texture;
    if (fresh) glGenTextures(1, &t->texture);
    glBindTexture(GL_TEXTURE_2D, t->texture);
    if (fresh || t->changed) {
        glTexImage2D(GL_TEXTURE_2D, 0, 0x881A, t->w, t->h, 0, GL_RGBA, GL_FLOAT, t->bend);  /* RGBA16F */
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
        t->changed = 0;
    }
    activeTexture(0x84C0);

    pglUseProgram(prog);
    pglUniform1i(pglGetUniformLocation(prog, "uScene"), 0);
    pglUniform1i(pglGetUniformLocation(prog, "uBend"), 1);
    uniform4f(pglGetUniformLocation(prog, "uShown"), (float)s_margin, (float)s_margin_y, (float)SHOWN_W, (float)SHOWN_H);
    uniform4f(pglGetUniformLocation(prog, "uFrom"), y0, (float)p->line, (float)p->high / (float)p->h, p->glow);
    uniform4f(pglGetUniformLocation(prog, "uTint"), p->tint[0] / 128.0f, p->tint[1] / 128.0f, p->tint[2] / 128.0f, 1.0f);
    uniform4f(pglGetUniformLocation(prog, "uLight"), p->light[0] / 255.0f, p->light[1] / 255.0f, p->light[2] / 255.0f, 1.0f);
    blend_for_abe(0, 0);
    glColor4f(1, 1, 1, 1);
    glBegin(GL_TRIANGLE_STRIP);
    glTexCoord4f(0, 0, x0, y0); glVertex2f(x0, y0);
    glTexCoord4f(1, 0, x1, y0); glVertex2f(x1, y0);
    glTexCoord4f(0, 1, x0, y1); glVertex2f(x0, y1);
    glTexCoord4f(1, 1, x1, y1); glVertex2f(x1, y1);
    glEnd();
    pglUseProgram(0);
}

static GLuint net_program(void);

/* A net of water (surface.h). */
static void net_draw(const NetPacket *p) {
    static GLuint scene, map, prog;
    static int sceneW, sceneH, number, tried;
    static PFNglUniform4f uniform4f;
    static PFNglActiveTexture activeTexture;
    const NetPoint *at = p->points;
    if (!tried) {
        tried = 1;
        uniform4f = (PFNglUniform4f)SDL_GL_GetProcAddress("glUniform4f");
        activeTexture = (PFNglActiveTexture)SDL_GL_GetProcAddress("glActiveTexture");
        if (s_have_shader && uniform4f && activeTexture) prog = net_program();
        glGenTextures(1, &scene);
        glGenTextures(1, &map);
    }
    if (!prog || p->count < 3 || !p->map || s_draw_w <= 0 || s_draw_h <= 0) return;
    glBindTexture(GL_TEXTURE_2D, scene);
    if (sceneW != s_draw_w || sceneH != s_draw_h) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, s_draw_w, s_draw_h, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F);     /* to the edge */
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
        sceneW = s_draw_w;
        sceneH = s_draw_h;
    }
    glReadBuffer(s_have_fbo ? GL_COLOR_ATTACHMENT0 : GL_BACK);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, s_draw_x, s_draw_y, s_draw_w, s_draw_h);
    activeTexture(0x84C1);
    glBindTexture(GL_TEXTURE_2D, map);
    if (number != p->mapNumber) {
        number = p->mapNumber;
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, p->mapW, p->mapH, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, p->map);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
    }
    activeTexture(0x84C0);
    pglUseProgram(prog);
    pglUniform1i(pglGetUniformLocation(prog, "uScene"), 0);
    pglUniform1i(pglGetUniformLocation(prog, "uMap"), 1);
    uniform4f(pglGetUniformLocation(prog, "uShown"), (float)s_margin, (float)s_margin_y, (float)SHOWN_W, (float)SHOWN_H);
    uniform4f(pglGetUniformLocation(prog, "uSize"), (float)p->mapW, (float)p->mapH, s_move_x, s_move_y);
    blend_for_abe(0, 0);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glVertexPointer(2, GL_FLOAT, sizeof(*at), &at->x);
    glTexCoordPointer(4, GL_FLOAT, sizeof(*at), &at->mapX);
    glNormalPointer(GL_FLOAT, sizeof(*at), &at->slopeX);
    glDrawElements(GL_TRIANGLES, p->count, GL_UNSIGNED_INT, p->index);
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    pglUseProgram(0);
}

/* Repeated layers (SetRepeat in view.h). The packets between two draw offsets
 * are walked once for each copy, with the copies told apart by the GL matrix. */
enum { REPEAT_OFF, REPEAT_ASKED, REPEATING };
static struct {
    int   state, stepX, stepY, mirror;
    float size, moveX, moveY;           /* SetRepeatSize */
    int   kx, ky, firstX, lastX, lastY;
    u_int first;
} s_repeat;

static int floor_div(int a, int b) {
    return a >= 0 ? a / b : -((b - 1 - a) / b);
}

static void repeat_place(void) {
    int moveX = s_repeat.kx * s_repeat.stepX, moveY = s_repeat.ky * s_repeat.stepY;
    int turnX = (s_repeat.mirror & REPEAT_MIRROR_X) && (s_repeat.kx & 1);
    int turnY = (s_repeat.mirror & REPEAT_MIRROR_Y) && (s_repeat.ky & 1);
    glLoadIdentity();
    if (s_repeat.size != 1.0f) {            /* the corner stays where the draw offset puts it */
        float size = s_repeat.size, x = s_draw_off_x + s_move_x, y = s_draw_off_y + s_move_y;
        glTranslatef(x + s_repeat.moveX + size * (moveX - x), y + s_repeat.moveY + size * (moveY - y), 0.0f);
        glScalef(size, size, 1.0f);
        return;
    }
    glTranslatef(turnX ? 2 * (s_draw_off_x + s_move_x) + (float)(moveX + s_repeat.stepX) : (float)moveX,
                 turnY ? 2 * (s_draw_off_y + s_move_y) + (float)(moveY + s_repeat.stepY) : (float)moveY, 0.0f);
    if (turnX || turnY) glScalef(turnX ? -1.0f : 1.0f, turnY ? -1.0f : 1.0f, 1.0f);
}

static void repeat_begin(u_int first) {
    int stepX = s_repeat.stepX, stepY = s_repeat.stepY;
    /* Whole pixels on both sides of where it is. */
    int left = s_draw_off_x + (int)floorf(s_move_x), right = s_draw_off_x + (int)ceilf(s_move_x);
    int top = s_draw_off_y + (int)floorf(s_move_y), bottom = s_draw_off_y + (int)ceilf(s_move_y);
    if (s_repeat.size != 1.0f) {            /* as seen from the layer */
        float size = s_repeat.size;
        left = (int)floorf((left + s_repeat.moveX + s_margin) / size) - (int)(s_margin);
        right = left + 1;
        top = (int)floorf((top + s_repeat.moveY + s_margin_y) / size) - (int)(s_margin_y);
        bottom = top + 1;
    }
    s_repeat.first = first;
    s_repeat.firstX = s_repeat.lastX = s_repeat.ky = s_repeat.lastY = 0;
    if (stepX > 0) {
        s_repeat.firstX = floor_div(-s_margin - right, stepX);
        s_repeat.lastX = floor_div(DISP_W + s_margin - 1 - left, stepX);
        /* Something may stick out of its own copy into the next. */
        if (!(s_repeat.mirror & REPEAT_MIRROR_X)) s_repeat.firstX--;
    }
    if (stepY > 0) {
        s_repeat.ky = floor_div(-s_margin_y - bottom, stepY);
        s_repeat.lastY = floor_div(DISP_H + s_margin_y - 1 - top, stepY);
    }
    s_repeat.kx = s_repeat.firstX;
    s_repeat.state = REPEATING;
    repeat_place();
}

/* 0 when the last copy has been drawn. */
static int repeat_next(void) {
    if (++s_repeat.kx > s_repeat.lastX) {
        s_repeat.kx = s_repeat.firstX;
        if (++s_repeat.ky > s_repeat.lastY) {
            s_repeat.state = REPEAT_OFF;
            glLoadIdentity();
            return 0;
        }
    }
    repeat_place();
    return 1;
}

/* Move the packet back towards where it was a step ago; in the picture of the step itself
 * by what the game cuts off. A tile of a layer has no
 * place of its own and goes with the draw offset before it. */
static void place_between(u_char *p) {
    float scale = (float)s_draw_h / SHOWN_H;
    PacketMove m;
    int i;
    if (!g_portHooks.packet_move || !g_portHooks.packet_move(p, s_between ? s_back : -1.0f, &m)) return;
    /* To whole pixels of the output: in between, a tile shows its neighbour's edge. */
    s_move_x = floorf(m.x * scale + 0.5f) / scale;
    s_move_y = floorf(m.y * scale + 0.5f) / scale;
    for (i = 0; i < 4; i++) {
        s_point_x[i] = i < m.points ? m.px[i] : s_move_x;
        s_point_y[i] = i < m.points ? m.py[i] : s_move_y;
    }
}

/* The tiles of one layer are drawn together: they do not cover each other, so
 * the see-through parts can all come after the solid ones. */
struct tile_corner { float x, y, u, v, tpage, clut, r, g, b; };
#define TILES_MAX 4096
static struct tile_corner s_tiles[TILES_MAX * 4], s_glass[TILES_MAX * 4];
static int s_tile_count, s_glass_count, s_glass_rate;

static void tiles_draw(const struct tile_corner *c, int count) {
    glVertexPointer(2, GL_FLOAT, sizeof(*c), &c->x);
    glTexCoordPointer(4, GL_FLOAT, sizeof(*c), &c->u);
    glColorPointer(3, GL_FLOAT, sizeof(*c), &c->r);
    glDrawArrays(GL_QUADS, 0, count * 4);
}

static void tiles_flush(void) {
    if (!s_tile_count) return;
    vram_upload();
    glBindTexture(GL_TEXTURE_2D, s_vram_tex);
    pglUseProgram(s_tiles_prog);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    blend_for_abe(0, 0);
    tiles_draw(s_tiles, s_tile_count);
    if (s_glass_count) {
        blend_for_abe(1, (unsigned)s_glass_rate << 5);
        tiles_draw(s_glass, s_glass_count);
        blend_for_abe(0, 0);
    }
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    pglUseProgram(0);
    s_tile_count = s_glass_count = 0;
}

static void tile_add(const SPRT_16 *s, int raw, int abe) {
    int rate = (int)(s_cur_tpage >> 5) & 3, i;
    float x = s->x0 + s_draw_off_x + s_move_x, y = s->y0 + s_draw_off_y + s_move_y;
    /* Made bigger, a pixel of the output can lie just on the edge, where the next picture begins. */
    float in = s_repeat.state == REPEATING && s_repeat.size != 1.0f ? 0.02f : 0.0f;
    struct tile_corner *c;
    if (s_tile_count == TILES_MAX || (abe && s_glass_count && rate != s_glass_rate)) tiles_flush();
    c = &s_tiles[s_tile_count++ * 4];
    for (i = 0; i < 4; i++) {
        int right = i == 1 || i == 2, low = i >= 2;
        c[i].x = x + 16 * right;
        c[i].y = y + 16 * low;
        c[i].u = s->u0 + (right ? 16 - in : in);
        c[i].v = s->v0 + (low ? 16 - in : in);
        c[i].tpage = (float)((s_cur_tpage & 0xFFF) | (abe ? 0x1000 : 0));
        c[i].clut = (float)s->clut;
        c[i].r = raw ? 1.0f : s->r0 / 128.0f;
        c[i].g = raw ? 1.0f : s->g0 / 128.0f;
        c[i].b = raw ? 1.0f : s->b0 / 128.0f;
    }
    if (abe) {
        struct tile_corner *g = &s_glass[s_glass_count++ * 4];
        memcpy(g, c, 4 * sizeof(*c));
        for (i = 0; i < 4; i++) g[i].tpage += 0x1000;
        s_glass_rate = rate;
    }
}

/* A 16x16 tile that no part of the picture shows. */
static int tile_hidden(const SPRT_16 *s) {
    int x = s->x0 + s_draw_off_x, y = s->y0 + s_draw_off_y;
    if (s_repeat.state == REPEATING) return 0;
    return x + s_move_x + 16 <= -s_margin || x + s_move_x >= DISP_W + s_margin ||
           y + s_move_y + 16 <= -s_margin_y || y + s_move_y >= DISP_H + s_margin_y;
}

/* Where a copy from the picture comes from, see view.h. */
static struct { void *packet; int x, y; } s_source[64];

static int find_source(void *packet, int *x, int *y) {
    int i;
    for (i = 0; i < 64; i++) {
        if (s_source[i].packet != packet) continue;
        *x = s_source[i].x;
        *y = s_source[i].y;
        return 1;
    }
    return 0;
}

/* Decode + render one primitive; returns the next-pointer (its tag word).
 * The low two bits of poly/rect code bytes are the TGE (raw-texture) and ABE
 * (semi-transparent) flags -- dispatch on the code with them masked off, so
 * e.g. 0x66 (SPRT|ABE) and 0x7e (SPRT_16|ABE) decode as their base type. */
static u_int render_prim(u_char *p) {
    u_int next = *(u_int *)p;
    u_char rawcode = p[7];            /* code byte (TAG_FIELDS offset 7) */
    u_char code = rawcode;
    int abe = 0;
    if (rawcode >= 0x20 && rawcode < 0x80) {
        code = (u_char)(rawcode & ~0x03);
        abe = (rawcode & 0x02) != 0;
    }
    if (s_ot_log_active) {
        ot_log_prim(p, rawcode);
    }
    if (s_tile_count && code != GP_SPRT_16 && code != GP_DR_TPAGE) tiles_flush();
    place_between(p);
    switch (code) {
    case GP_SPRT: {
        SPRT *s = (SPRT *)p;
        int raw = (p[7] & 0x01) != 0;
        if (area_targets_vram()) {
            /* VRAM-capture pass: blit into the shadow instead of the window. */
            int bx = (int)(s_cur_tpage & 0xF) * 64;
            int by = (int)((s_cur_tpage >> 4) & 1) * 256;
            int depth = (int)(s_cur_tpage >> 7) & 3;
            int sx = bx + s->u0, sy = by + s->v0;
            int dx = s->x0 + s_draw_off_x, dy = s->y0 + s_draw_off_y;
            if (s_between && s->w == 1 && s->h == 1) break;  /* the game reads this one */
            if (depth == 2 && (find_source(p, &sx, &sy) || (sx < SHOWN_W && sy < SHOWN_H))) {
                vram_grab_framebuffer(sx, sy, dx, dy, s->w, s->h);
            } else if (depth == 2) {
                int i, j;
                for (j = 0; j < s->h; j++) {
                    for (i = 0; i < s->w; i++) {
                        int Sx = sx + i, Sy = sy + j, Dx = dx + i, Dy = dy + j;
                        if (Sx >= 0 && Sx < VRAM_W && Sy >= 0 && Sy < VRAM_H &&
                            Dx >= 0 && Dx < VRAM_W && Dy >= 0 && Dy < VRAM_H) {
                            s_vram[Dy * VRAM_W + Dx] = s_vram[Sy * VRAM_W + Sx];
                        }
                    }
                }
                vram_mark_dirty(dx, dy, dx + s->w, dy + s->h);
            }
            break;
        }
        quad_tex(s->x0, s->y0, (short)(s->x0 + s->w), (short)(s->y0 + s->h),
                 s->u0, s->v0, s->u0 + s->w, s->v0 + s->h,
                 s_cur_tpage, s->clut, s->r0, s->g0, s->b0, raw, abe);
        break;
    }
    case GP_SPRT_8: {
        SPRT_8 *s = (SPRT_8 *)p;
        int raw = (p[7] & 0x01) != 0;
        quad_tex(s->x0, s->y0, (short)(s->x0 + 8), (short)(s->y0 + 8),
                 s->u0, s->v0, s->u0 + 8, s->v0 + 8,
                 s_cur_tpage, s->clut, s->r0, s->g0, s->b0, raw, abe);
        break;
    }
    case GP_SPRT_16: {
        SPRT_16 *s = (SPRT_16 *)p;
        int raw = (p[7] & 0x01) != 0;
        /* TEMP DEBUG: PORT_TILE_DEBUG=1 draws every SPRT_16 as solid magenta
         * to localize invisible tile layers (texture vs placement issues). */
        static int s_tile_dbg = -1;
        if (tile_hidden(s)) break;
        if (s_tile_dbg < 0) s_tile_dbg = getenv("PORT_TILE_DEBUG") != 0;
        if (s_tile_dbg) {
            quad_solid(s->x0, s->y0, (short)(s->x0 + 16), (short)(s->y0 + 16),
                       255, 0, 255);
            break;
        }
        if (s_tiles_prog && ((s_cur_tpage >> 7) & 3) != 2) {
            tile_add(s, raw, abe);
            break;
        }
        tiles_flush();
        quad_tex(s->x0, s->y0, (short)(s->x0 + 16), (short)(s->y0 + 16),
                 s->u0, s->v0, s->u0 + 16, s->v0 + 16,
                 s_cur_tpage, s->clut, s->r0, s->g0, s->b0, raw, abe);
        break;
    }
    case GP_TILE_1: {
        TILE_1 *t = (TILE_1 *)p;
        if (area_targets_vram()) {
            if (s_between) break;
            vram_fill_rect(t->x0 + s_draw_off_x, t->y0 + s_draw_off_y, 1, 1,
                           (unsigned short)(((t->b0 >> 3) << 10) |
                                            ((t->g0 >> 3) << 5) |
                                            (t->r0 >> 3)));
            break;
        }
        blend_for_abe(abe, s_cur_tpage);
        quad_solid(t->x0, t->y0, (short)(t->x0 + 1), (short)(t->y0 + 1),
                   t->r0, t->g0, t->b0);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBlendEquation_compat(GL_FUNC_ADD_COMPAT);
        break;
    }
    case GP_TILE: {
        TILE *t = (TILE *)p;
        if (area_targets_vram()) {
            vram_fill_rect(t->x0 + s_draw_off_x, t->y0 + s_draw_off_y,
                           t->w, t->h,
                           (unsigned short)(((t->b0 >> 3) << 10) |
                                            ((t->g0 >> 3) << 5) |
                                            (t->r0 >> 3)));
            break;
        }
        blend_for_abe(abe, s_cur_tpage);
        quad_solid(t->x0, t->y0, (short)(t->x0 + t->w), (short)(t->y0 + t->h),
                   t->r0, t->g0, t->b0);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBlendEquation_compat(GL_FUNC_ADD_COMPAT);
        break;
    }
    case GP_POLY_F4: {
        POLY_F4 *q = (POLY_F4 *)p;
        blend_for_abe(abe, s_cur_tpage);
        quad_solid(q->x0, q->y0, q->x3, q->y3, q->r0, q->g0, q->b0);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBlendEquation_compat(GL_FUNC_ADD_COMPAT);
        break;
    }
    case GP_POLY_G3: {
        POLY_G3 *q = (POLY_G3 *)p;
        blend_for_abe(abe, s_cur_tpage);
        if (s_have_shader) {
            pglUseProgram(0);
        }
        glDisable(GL_TEXTURE_2D);
        glBegin(GL_TRIANGLES);
        glColor4f(q->r0 / 255.0f, q->g0 / 255.0f, q->b0 / 255.0f, 1.0f);
        glVertex2f(q->x0 + s_draw_off_x + s_point_x[0], q->y0 + s_draw_off_y + s_point_y[0]);
        glColor4f(q->r1 / 255.0f, q->g1 / 255.0f, q->b1 / 255.0f, 1.0f);
        glVertex2f(q->x1 + s_draw_off_x + s_point_x[1], q->y1 + s_draw_off_y + s_point_y[1]);
        glColor4f(q->r2 / 255.0f, q->g2 / 255.0f, q->b2 / 255.0f, 1.0f);
        glVertex2f(q->x2 + s_draw_off_x + s_point_x[2], q->y2 + s_draw_off_y + s_point_y[2]);
        glEnd();
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBlendEquation_compat(GL_FUNC_ADD_COMPAT);
        break;
    }
    case GP_POLY_FT4: {
        POLY_FT4 *q = (POLY_FT4 *)p;
        int raw = (p[7] & 0x01) != 0;
        short px[4] = { q->x0, q->x1, q->x3, q->x2 };   /* TL,TR,BR,BL */
        short py[4] = { q->y0, q->y1, q->y3, q->y2 };
        int   pu[4] = { q->u0, q->u1, q->u3, q->u2 };
        int   pv[4] = { q->v0, q->v1, q->v3, q->v2 };
        quad_tex_ex(px, py, pu, pv, q->tpage, q->clut, q->r0, q->g0, q->b0, NULL, raw, abe);
        break;
    }
    case GP_POLY_G4: {
        POLY_G4 *q = (POLY_G4 *)p;
        blend_for_abe(abe, s_cur_tpage);
        if (s_have_shader) {
            pglUseProgram(0);
        }
        glDisable(GL_TEXTURE_2D);
        glBegin(GL_TRIANGLE_STRIP);
        glColor4f(q->r0 / 255.0f, q->g0 / 255.0f, q->b0 / 255.0f, 1.0f);
        glVertex2f(q->x0 + s_draw_off_x + s_point_x[0], q->y0 + s_draw_off_y + s_point_y[0]);
        glColor4f(q->r1 / 255.0f, q->g1 / 255.0f, q->b1 / 255.0f, 1.0f);
        glVertex2f(q->x1 + s_draw_off_x + s_point_x[1], q->y1 + s_draw_off_y + s_point_y[1]);
        glColor4f(q->r2 / 255.0f, q->g2 / 255.0f, q->b2 / 255.0f, 1.0f);
        glVertex2f(q->x2 + s_draw_off_x + s_point_x[2], q->y2 + s_draw_off_y + s_point_y[2]);
        glColor4f(q->r3 / 255.0f, q->g3 / 255.0f, q->b3 / 255.0f, 1.0f);
        glVertex2f(q->x3 + s_draw_off_x + s_point_x[3], q->y3 + s_draw_off_y + s_point_y[3]);
        glEnd();
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBlendEquation_compat(GL_FUNC_ADD_COMPAT);
        break;
    }
    case GP_POLY_GT4: {
        POLY_GT4 *q = (POLY_GT4 *)p;
        int raw = (p[7] & 0x01) != 0;
        short px[4] = { q->x0, q->x1, q->x3, q->x2 };
        short py[4] = { q->y0, q->y1, q->y3, q->y2 };
        int   pu[4] = { q->u0, q->u1, q->u3, q->u2 };
        int   pv[4] = { q->v0, q->v1, q->v3, q->v2 };
        struct quad_corners c = { { { q->r0, q->g0, q->b0 }, { q->r1, q->g1, q->b1 },
                                    { q->r2, q->g2, q->b2 }, { q->r3, q->g3, q->b3 } }, 0 };
        if (g_portHooks.quad_depth) c.depth = g_portHooks.quad_depth(p);
        quad_tex_ex(px, py, pu, pv, q->tpage, q->clut, q->r0, q->g0, q->b0, &c, raw, abe);
        break;
    }
    case GP_DR_TPAGE: {
        s_cur_tpage = ((u_short *)p)[2];   /* tpage in the low half-word */
        break;
    }
    case GP_DR_AREA: {
        /* SetDrawArea packet: word1 = E3|clipTL, word2 = E4|clipBR (PSX GPU
         * encoding). Only the SIZE matters here: wider than 512 flags the
         * draw-into-VRAM capture pass (see area_targets_vram). */
        u_int w1 = ((u_int *)p)[1];
        u_int w2 = ((u_int *)p)[2];
        int x0 = (int)(w1 & 0x3FF), y0 = (int)((w1 >> 10) & 0x1FF);
        int x1 = (int)(w2 & 0x3FF), y1 = (int)((w2 >> 10) & 0x1FF);
        s_area_w = x1 - x0 + 1;
        s_area_h = y1 - y0 + 1;
        break;
    }
    case GP_DR_OFFSET: {
        /* SetDrawOffset packet: signed draw-origin translation applied to every
         * subsequent primitive until the next DR_OFFSET. Layout: x s16 @+4,
         * code @+7, y s16 @+8 (the packet slots are 12 bytes everywhere -- the
         * PSX game reserves buf*12 strides -- so +8 is safe; y CANNOT live at
         * +6 because its high byte would overwrite the code byte at +7, which
         * silently killed every draw offset before this layout). Used by the
         * tilemap layers to shift a pre-built SPRT chain for scrolling. */
        if (s_repeat.state == REPEATING) {      /* the end of one copy */
            if (repeat_next()) return s_repeat.first;
        }
        s_draw_off_x = ((short *)p)[2];
        s_draw_off_y = ((short *)p)[4];
        if (s_repeat.state == REPEAT_ASKED) repeat_begin(next);
        break;
    }
    case GP_MESH: case GP_MESH | 1: case GP_MESH | 2: case GP_MESH | 3:
        mesh_draw((MeshPacket *)p, rawcode & 1, (rawcode & 2) != 0);
        break;
    case GP_NET:
        net_draw((NetPacket *)p);
        break;
    case GP_SURFACE:
        surface_draw((SurfacePacket *)p);
        break;
    case GP_REPEAT: {
        s_repeat.stepX = ((short *)p)[2];
        s_repeat.stepY = ((short *)p)[4];
        s_repeat.mirror = ((short *)p)[5];
        s_repeat.size = ((float *)p)[3];
        s_repeat.moveX = ((float *)p)[4];
        s_repeat.moveY = ((float *)p)[5];
        s_repeat.state = REPEAT_ASKED;
        break;
    }
    default:
        /* Unhandled primitive type: skip (Phase 2 adds remaining decoders). */
        break;
    }
    return next;
}
#endif /* GPU_USE_GL */

void DrawOTag(u_int *ot) {
#if GPU_USE_GL
    u_int p;
    int guard = 0;
    if (!ot) {
        return;
    }
    s_last_ot = ot;
    {
        /* PORT_OT_LOG=N: dump the Nth (1-based) OT pass primitive-by-primitive. */
        static long s_ot_pass = 0;
        const char *ol = getenv("PORT_OT_LOG");
        s_ot_pass++;
        s_ot_log_active = (ol && atol(ol) == s_ot_pass);
        if (s_ot_log_active) {
            port_log("ot: ---- pass %ld ----", s_ot_pass);
        }
    }
    vram_upload();
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-s_margin, DISP_W + s_margin, DISP_H + s_margin_y, -s_margin_y, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    s_repeat.state = REPEAT_OFF;
    s_draw_off_x = 0;   /* draw origin resets each OT pass */
    s_draw_off_y = 0;
    s_area_w = DISP_W;  /* clip resets to the display area each OT pass */
    s_area_h = DISP_H;
    s_move_x = s_move_y = 0;
    memset(s_point_x, 0, sizeof(s_point_x));
    memset(s_point_y, 0, sizeof(s_point_y));
    if (!s_between && g_portHooks.packets_ready) g_portHooks.packets_ready();
    p = *ot;
    while (p != OT_TERM && guard++ < 2000000) {
        p = render_prim((u_char *)(uintptr_t)p);
    }
    tiles_flush();
    if (!s_between) last_picture_keep();
#else
    (void)ot;
#endif
}

/* =============================================================================
 * Primitive initialisers (Set*): stamp the code byte; game fills the rest.
 * (len is not stored -- the OT walk follows 32-bit pointers, not len.)
 * ========================================================================== */
static void set_code(void *p, u_char code) {
    if (p) {
        ((u_char *)p)[7] = code;
    }
}

void SetPolyF4(POLY_F4 *p)   { set_code(p, GP_POLY_F4); }
void SetPolyFT4(POLY_FT4 *p) { set_code(p, GP_POLY_FT4); }
void SetPolyG3(POLY_G3 *p)   { set_code(p, GP_POLY_G3); }
void SetPolyG4(POLY_G4 *p)   { set_code(p, GP_POLY_G4); }
void SetPolyGT4(POLY_GT4 *p) { set_code(p, GP_POLY_GT4); }
void SetSprt(SPRT *p)        { set_code(p, GP_SPRT); }
void SetSprt8(SPRT_8 *p)     { set_code(p, GP_SPRT_8); }
void SetSprt16(SPRT_16 *p)   { set_code(p, GP_SPRT_16); }
void SetTile(TILE *p)        { set_code(p, GP_TILE); }
void SetTile1(TILE_1 *p)     { set_code(p, GP_TILE_1); }

void SetSemiTrans(void *p, int abe) {
    if (p) {
        if (abe) ((u_char *)p)[7] |= 0x02; else ((u_char *)p)[7] &= ~0x02;
    }
}

void SetShadeTex(void *p, int tge) {
    if (p) {
        if (tge) ((u_char *)p)[7] |= 0x01; else ((u_char *)p)[7] &= ~0x01;
    }
}

DR_TPAGE *SetDrawTPage(DR_TPAGE *p, int dfe, int dtd, int tpage) {
    (void)dfe; (void)dtd;
    if (p) {
        /* Do NOT touch p->tag: the PSY-Q macro only sets the tag's len byte,
         * never the next-pointer. BigGrid_Fill calls this AFTER
         * CatPrim-chaining the packet -- zeroing the tag here severed the
         * SPRT_16 chain at every occupied tile (the level-1 scrambled-tiles
         * bug: stale s_cur_tpage for nearly every tile). */
        ((u_char *)p)[7] = GP_DR_TPAGE;
        ((u_short *)p)[2] = (u_short)tpage;
    }
    return p;
}

/* SetDrawOffset(p, ofs): build a DR_OFFSET packet holding a signed draw-origin
 * translation (ofs[0]=X, ofs[1]=Y as shorts). render_prim applies it to every
 * subsequent primitive until the next DR_OFFSET. Stores the two shorts right
 * after the tag word (offset 4/6) to match the GP_DR_OFFSET decoder. */
void SetRepeat(void *p, int stepX, int stepY, int mirror) {
    set_code(p, GP_REPEAT);
    ((short *)p)[2] = (short)stepX;
    ((short *)p)[4] = (short)stepY;
    ((short *)p)[5] = (short)mirror;
    SetRepeatSize(p, 1.0f, 0.0f, 0.0f);
}

void SetRepeatSize(void *p, float size, float moveX, float moveY) {
    ((float *)p)[3] = size;
    ((float *)p)[4] = moveX;
    ((float *)p)[5] = moveY;
}

void SetSurface(SurfacePacket *p) { set_code(p, GP_SURFACE); }
void SetNet(NetPacket *p) { set_code(p, GP_NET); }

void SetMesh(MeshPacket *p, int raw, int seeThrough) {
    set_code(p, (u_char)(GP_MESH | (raw ? 1 : 0) | (seeThrough ? 2 : 0)));
}

void SetDrawOffset(void *p, u_short *ofs) {
    if (p) {
        /* Leave the tag/next-pointer alone (same rule as SetDrawTPage): the
         * packet may already be CatPrim-chained; AddPrim (re)links it.
         * Layout: x @+4, code @+7, y @+8 -- see the GP_DR_OFFSET decoder.
         * (Writing y at +6 clobbers the code byte at +7 with y's high byte,
         * which made every DR_OFFSET packet decode as 0x00/0xFF garbage.) */
        ((u_char *)p)[7] = GP_DR_OFFSET;
        if (ofs) {
            ((short *)p)[2] = (short)ofs[0];
            ((short *)p)[4] = (short)ofs[1];
        } else {
            ((short *)p)[2] = 0;
            ((short *)p)[4] = 0;
        }
    }
}

/* SetDrawArea(p, r): build a DR_AREA packet from r = {x,y,w,h} shorts,
 * PSX-packed into the 12-byte slot: word1 = E3|clipTL, word2 = E4|clipBR.
 * The code byte lands at +7 (0xE3) like every other packet. render_prim uses
 * it to detect the draw-into-VRAM capture pass. */
void SetDrawArea(void *p, u_short *r) {
    if (p) {
        u_int x0 = r ? (u_int)(r[0] & 0x3FF) : 0;
        u_int y0 = r ? (u_int)(r[1] & 0x1FF) : 0;
        u_int x1 = r ? (u_int)((r[0] + r[2] - 1) & 0x3FF) : 0;
        u_int y1 = r ? (u_int)((r[1] + r[3] - 1) & 0x1FF) : 0;
        ((u_int *)p)[1] = 0xE3000000u | (y0 << 10) | x0;
        ((u_int *)p)[2] = 0xE4000000u | (y1 << 10) | x1;
    }
}

/* AddPrims(ot, head, tail): prepend a pre-linked primitive chain (head..tail)
 * to the OT list headed by *ot. The chain's internal next-pointers are already
 * set; only the tail's next and the OT head are updated. */
void AddPrims(u_char *ot, u_char *head, u_char *tail) {
    if (!ot || !head || !tail) {
        return;
    }
    *(u_int *)tail = *(u_int *)ot;              /* tail->next = *ot */
    *(u_int *)ot = (u_int)(uintptr_t)head;      /* *ot = head       */
}


/* CatPrim(p0, p1): concatenate primitive p1 after p0 (PSX libgpu semantics).
 * In the port's OT model the 4-byte tag word (offset 0-3) is the full 32-bit
 * next-pointer that DrawOTag/render_prim follow, and the code byte lives at
 * offset 7 (a separate word), so linking is just setting p0's tag to p1. The
 * code byte and payload of both primitives are preserved. Returns p1 so callers
 * can keep a running tail. */
void *CatPrim(void *p0, void *p1) {
    if (p0) {
        *(u_int *)p0 = (u_int)(uintptr_t)p1;
    }
    return p1;
}

/* =============================================================================
 * Draw / display environment + frame sync
 * ========================================================================== */
static DRAWENV s_draw_env;
static DISPENV s_disp_env;

DRAWENV *SetDefDrawEnv(DRAWENV *env, int x, int y, int w, int h) {
    if (!env) return env;
    memset(env, 0, sizeof(*env));
    env->clip.x = (short)x; env->clip.y = (short)y;
    env->clip.w = (short)w; env->clip.h = (short)h;
    env->ofs[0] = (short)x; env->ofs[1] = (short)y;
    env->dtd = 1;
    return env;
}

DISPENV *SetDefDispEnv(DISPENV *env, int x, int y, int w, int h) {
    if (!env) return env;
    memset(env, 0, sizeof(*env));
    env->disp.x = (short)x; env->disp.y = (short)y;
    env->disp.w = (short)w; env->disp.h = (short)h;
    return env;
}

/* PutDrawEnv with isbg set clears the draw area to (r0,g0,b0) on real hardware.
 * The game relies on this for the level backdrop: World_Render pokes the
 * level's backdrop RGB straight into both DRAWENVs, and Screen_Swap
 * calls PutDrawEnv immediately before DrawOTag. Doing the clear here (rather
 * than in port_gpu_begin_frame) keeps it in the right place in the frame and
 * picks up the current frame's colour with no lag. */
void PutDrawEnv(DRAWENV *env) {
    if (!env) return;
    s_draw_env = *env;
#if GPU_USE_GL
    if (env->isbg) {
        static int last = -1;
        int rgb = (env->r0 << 16) | (env->g0 << 8) | env->b0;
        if (getenv("PORT_LOG_BG") && rgb != last) {
            port_log("gpu: backdrop -> #%02x%02x%02x", env->r0, env->g0, env->b0);
            last = rgb;
        }
        glClearColor(env->r0 / 255.0f, env->g0 / 255.0f, env->b0 / 255.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }
#endif
}
void PutDispEnv(DISPENV *env) { if (env) s_disp_env = *env; }

int SetDispMask(int mask) { (void)mask; return 0; }
void ResetGraph(int mode) { (void)mode; }
int SetVideoMode(int mode) { (void)mode; return 0; }
int GetVideoMode(void) { return 1; }   /* 1 = PAL */

/* DrawSync(0): wait for the GPU. On PC the OT is rendered synchronously in
 * DrawOTag, so there is nothing to wait for. */
void DrawSync(int mode) { (void)mode; }

/* =============================================================================
 * Debug font (Fnt) -- minimal: accepted, no glyphs yet (Phase 2 overlay).
 * ========================================================================== */
void FntLoad(int x, int y) { (void)x; (void)y; }
int  FntOpen(int x, int y, int w, int h, int isbg, int n) {
    (void)x; (void)y; (void)w; (void)h; (void)isbg; (void)n; return 0;
}
int  FntPrint(int id, const char *fmt, ...) { (void)id; (void)fmt; return 0; }
u_int *FntFlush(int id) { (void)id; return 0; }
void SetDumpFnt(int id) { (void)id; }

/* =============================================================================
 * Backend lifecycle + frame present (port_hal.h)
 * ========================================================================== */
#if GPU_USE_GL
/* GLSL 130 CLUT-expansion shader: reads the packed VRAM word via texelFetch on
 * the R16UI integer texture, extracts the 4-/8-/16-bit texel, resolves the CLUT
 * colour, discards fully-transparent (0x0000) texels, and modulates by the
 * primitive tint. Uses compatibility built-ins (gl_Vertex / gl_MultiTexCoord0 /
 * gl_Color) so the fixed-function immediate-mode draw path still feeds it. */
static const char *k_vs_src =
    "#version 130\n"
    "out vec2 vTexel;\n"
    "out vec4 vTint;\n"
    "void main(){\n"
    "  gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;\n"
    "  vTexel = gl_MultiTexCoord0.xy;\n"
    "  vTint = gl_Color;\n"
    "}\n";
#define FS_BODY \
    "in vec2 vTexel;\n" \
    "in vec4 vTint;\n" \
    "out vec4 oColor;\n" \
    "int vramAt(int x,int y){ return int(texelFetch(uVram, ivec2(x,y), 0).r); }\n" \
    /* The nudge: a point just on the edge of a texel must not depend on rounding, which
 * differs with the place of the picture in VRAM. */ \
    "int colorAt(vec2 at){\n" \
    "  int u = int(floor(at.x + 0.001));\n" \
    "  int v = int(floor(at.y + 0.001));\n" \
    "  if (uBitDepth == 2) return vramAt(uPageBase.x + u, uPageBase.y + v);\n" \
    "  if (uBitDepth == 1) {\n" \
    "    int w = vramAt(uPageBase.x + (u >> 1), uPageBase.y + v);\n" \
    "    int idx = ((u & 1) != 0) ? ((w >> 8) & 0xFF) : (w & 0xFF);\n" \
    "    return vramAt(uClutBase.x + idx, uClutBase.y);\n" \
    "  }\n" \
    "  int w = vramAt(uPageBase.x + (u >> 2), uPageBase.y + v);\n" \
    "  int idx = (w >> ((u & 3) * 4)) & 0xF;\n" \
    "  return vramAt(uClutBase.x + idx, uClutBase.y);\n" \
    "}\n" \
    "vec3 rgbOf(int color){\n" \
    "  return vec3(float(color & 0x1F), float((color >> 5) & 0x1F), float((color >> 10) & 0x1F)) / 31.0;\n" \
    "}\n" \
    "void main(){\n" \
    SMOOTH_BODY \
    "  int color = colorAt(vTexel);\n" \
    "  if (color == 0) { if (uDebugTransp != 0) { oColor = vec4(1.0,0.0,1.0,1.0); return; } discard; }\n" \
    "  int stp = (color >> 15) & 1;\n" \
    "  if (uStpMode == 1 && stp != 0) discard;\n"   /* opaque pass: skip STP texels */ \
    "  if (uStpMode == 2 && stp == 0) discard;\n"   /* blend pass: only STP texels */ \
    "  oColor = vec4(rgbOf(color) * vTint.rgb, 1.0);\n" \
    "}\n"
/* The mean of what one pixel of the output covers: no crawling where the picture
 * is squeezed, and clean edges between texels where it is stretched. */
#define SMOOTH_BODY \
    "  if (uSmooth != 0 && uStpMode == 0) {\n" \
    "    vec2 dx = dFdx(vTexel), dy = dFdy(vTexel);\n" \
    "    vec3 sum = vec3(0.0); float n = 0.0;\n" \
    "    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) {\n" \
    "      vec2 at = vTexel + dx * (float(i) - 1.5) / 4.0 + dy * (float(j) - 1.5) / 4.0;\n" \
    "      int c = colorAt(clamp(at, vec2(uFirst), vec2(uLast) - 0.01));\n" \
    "      if (c != 0) { sum += rgbOf(c); n += 1.0; }\n" \
    "    }\n" \
    "    if (n < 8.0) discard;\n" \
    "    oColor = vec4(sum / n * vTint.rgb, 1.0);\n" \
    "    return;\n" \
    "  }\n"

/* The same for many tiles at once: each corner says where the texture is, as
 * the tpage and clut words, with the STP mode in bits 12-13 of the tpage. */
static const char *k_tiles_vs_src =
    "#version 130\n"
    "out vec2 vTexel;\n"
    "out vec4 vTint;\n"
    "flat out ivec4 vWhere;\n"
    "flat out ivec2 vModes;\n"
    "void main(){\n"
    "  int tpage = int(gl_MultiTexCoord0.z), clut = int(gl_MultiTexCoord0.w);\n"
    "  gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;\n"
    "  vTexel = gl_MultiTexCoord0.xy;\n"
    "  vTint = gl_Color;\n"
    "  vWhere = ivec4((tpage & 15) << 6, ((tpage >> 4) & 1) << 8 | ((tpage >> 11) & 1) << 9, (clut & 63) << 4, (clut >> 6) & 1023);\n"
    "  vModes = ivec2((tpage >> 7) & 3, (tpage >> 12) & 3);\n"
    "}\n";
#define FS_HEAD \
    "#version 130\n" \
    "uniform usampler2D uVram;\n" \
    "uniform int   uDebugTransp;\n"
static const char *k_fs_src =
    FS_HEAD
    "uniform int   uBitDepth;\n"
    "uniform ivec2 uPageBase;\n"
    "uniform ivec2 uClutBase;\n"
    "uniform int   uStpMode;\n"   /* 0=all, 1=only STP==0, 2=only STP==1 */
    "uniform int   uSmooth;\n"
    "uniform ivec2 uFirst, uLast;\n"     /* smooth: the part of the page that is this picture */
    FS_BODY;
static const char *k_tiles_fs_src =
    FS_HEAD
    "flat in ivec4 vWhere;\n"
    "flat in ivec2 vModes;\n"
    "const int uSmooth = 0;\n"
    "const ivec2 uFirst = ivec2(0), uLast = ivec2(0);\n"
    "#define uBitDepth vModes.x\n"
    "#define uStpMode vModes.y\n"
    "#define uPageBase vWhere.xy\n"
    "#define uClutBase vWhere.zw\n"
    FS_BODY;

static GLuint compile_shader(GLenum type, const char *src) {
    GLuint sh = pglCreateShader(type);
    GL_int ok = 0;
    pglShaderSource(sh, 1, &src, NULL);
    pglCompileShader(sh);
    pglGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        pglGetShaderInfoLog(sh, sizeof(log), NULL, log);
        port_log("gpu: shader compile failed: %s", log);
        pglDeleteShader(sh);
        return 0;
    }
    return sh;
}

static const char k_surface_fs[] =
    "#version 120\n"
    "uniform sampler2D uScene, uBend;\n"
    "uniform vec4 uShown, uFrom, uTint, uLight;\n"
    "vec3 seen(vec2 at) {\n"
    "  at.y = min(at.y, uFrom.y - 0.5);\n"
    "  vec2 t = (at + uShown.xy) / uShown.zw;\n"
    "  return texture2D(uScene, vec2(abs(t.x), 1.0 - abs(t.y))).rgb;\n"
    "}\n"
    "void main() {\n"
    "  vec4 b = texture2D(uBend, gl_TexCoord[0].xy);\n"
    "  float down = gl_TexCoord[0].w - uFrom.x;\n"
    "  vec2 at = vec2(gl_TexCoord[0].z + b.x, uFrom.y - down * uFrom.z + b.y);\n"
    "  vec3 c = seen(at);\n"
    "  if (uFrom.w > 0.0) {\n"            /* rough water draws a warm light out into a column */
    "    vec3 sum = vec3(0.0);\n"
    "    for (int i = 1; i <= 10; i++) {\n"
    "      vec3 s = seen(vec2(at.x + b.x * 0.8, uFrom.y - float(i) * 9.0 + b.y));\n"
    "      sum += s * smoothstep(0.12, 0.42, dot(s, vec3(0.6, 0.6, -0.2)));\n"
    "    }\n"
    "    c += sum * uFrom.w * (0.25 + 1.5 * smoothstep(-0.5, 2.5, b.y));\n"
    "  }\n"
    "  gl_FragColor = vec4(c * uTint.rgb + uLight.rgb * b.z, b.w);\n"
    "}\n";
static const char k_surface_vs[] =
    "#version 120\n"
    "void main() { gl_TexCoord[0] = gl_MultiTexCoord0; gl_Position = ftransform(); }\n";

static GLuint surface_program(void) {
    GLuint vs = compile_shader(GL_VERTEX_SHADER, k_surface_vs), fs = compile_shader(GL_FRAGMENT_SHADER, k_surface_fs), prog;
    GL_int ok = 0;
    if (!vs || !fs) return 0;
    prog = pglCreateProgram();
    pglAttachShader(prog, vs);
    pglAttachShader(prog, fs);
    pglLinkProgram(prog);
    pglGetProgramiv(prog, GL_LINK_STATUS, &ok);
    return ok ? prog : 0;
}

/* Light on a net: what it shows of the walls below, how the slopes catch the light, foam. */
static const char k_net_vs[] =
    "#version 120\n"
    "uniform vec4 uSize;\n"
    "varying vec4 vMap; varying vec2 vSlope, vAt;\n"
    "void main() {\n"
    "  vMap = gl_MultiTexCoord0; vSlope = gl_Normal.xy; vAt = gl_Vertex.xy + uSize.zw;\n"
    "  gl_Position = gl_ModelViewProjectionMatrix * vec4(vAt, 0.0, 1.0);\n"
    "}\n";
static const char k_net_fs[] =
    "#version 120\n"
    "uniform sampler2D uScene, uMap;\n"
    "uniform vec4 uShown, uSize;\n"
    "varying vec4 vMap; varying vec2 vSlope, vAt;\n"
    "float open(vec2 p) { return texture2D(uMap, p / uSize.xy).r; }\n"
    "vec3 seen(vec2 p) { vec2 t = (p + uShown.xy) / uShown.zw; return texture2D(uScene, vec2(t.x, 1.0 - t.y)).rgb; }\n"
    "float hash(vec2 p) { return fract(sin(dot(p, vec2(12.99, 78.23))) * 43758.5); }\n"
    "float grain(vec2 p) {\n"
    "  vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);\n"
    "  return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);\n"
    "}\n"
    "void main() {\n"
    "  if (open(vMap.xy) < 0.5) discard;\n"
    "  vec3 n = normalize(vec3(-vSlope * 5.0, 1.0));\n"
    "  vec3 l = normalize(vec3(-0.55, -0.65, 0.75));\n"
    "  vec3 under = seen(vAt + n.xy * 14.0);\n"
    "  float light = dot(n, l) - l.z;\n"
    "  vec3 c = under * vec3(0.55, 0.78, 0.72) + vec3(0.015, 0.115, 0.125);\n"
    "  c += vec3(0.14, 0.40, 0.38) * max(light, 0.0) + vec3(0.03, 0.15, 0.16) * max(min(light, 0.0), -0.42);\n"
    "  c += vec3(0.02, 0.10, 0.09) * clamp(vMap.z / 5.0, -0.6, 1.0);\n"
    "  float shine = max(dot(reflect(-l, n), vec3(0.0, 0.0, 1.0)), 0.0);\n"
    "  c += vec3(0.85, 0.80, 0.60) * pow(shine, 26.0) * 0.55;\n"
    "  float shore = 1.0 - 0.25 * (open(vMap.xy + vec2(3, 0)) + open(vMap.xy - vec2(3, 0)) + open(vMap.xy + vec2(0, 3)) + open(vMap.xy - vec2(0, 3)));\n"
    "  float foam = vMap.w * 1.1 + shore * (0.30 + 0.10 * vMap.z);\n"
    "  float g = grain(vMap.xy * 0.45) * 0.65 + grain(vMap.xy * 1.1) * 0.35;\n"
    "  c = mix(c, vec3(0.62, 0.74, 0.68), smoothstep(0.15 + g * 0.7, 0.55 + g * 0.8, foam) * 0.7);\n"
    "  gl_FragColor = vec4(max(c, 0.0), 1.0);\n"
    "}\n";
static GLuint net_program(void) {
    GLuint vs = compile_shader(GL_VERTEX_SHADER, k_net_vs), fs = compile_shader(GL_FRAGMENT_SHADER, k_net_fs), prog;
    GL_int ok = 0;
    if (!vs || !fs) return 0;
    prog = pglCreateProgram();
    pglAttachShader(prog, vs);
    pglAttachShader(prog, fs);
    pglLinkProgram(prog);
    pglGetProgramiv(prog, GL_LINK_STATUS, &ok);
    return ok ? prog : 0;
}

/* Load the GL 2.x entry points and build the CLUT shader. Returns 1 on success;
 * on failure the backend falls back to the (garbled) direct-sample path. */
static int gpu_init_shader(void) {
    GLuint vs, fs;
    GL_int ok = 0;

    pglCreateShader       = (PFNglCreateShader)      SDL_GL_GetProcAddress("glCreateShader");
    pglShaderSource       = (PFNglShaderSource)      SDL_GL_GetProcAddress("glShaderSource");
    pglCompileShader      = (PFNglCompileShader)     SDL_GL_GetProcAddress("glCompileShader");
    pglGetShaderiv        = (PFNglGetShaderiv)       SDL_GL_GetProcAddress("glGetShaderiv");
    pglGetShaderInfoLog   = (PFNglGetShaderInfoLog)  SDL_GL_GetProcAddress("glGetShaderInfoLog");
    pglDeleteShader       = (PFNglDeleteShader)      SDL_GL_GetProcAddress("glDeleteShader");
    pglCreateProgram      = (PFNglCreateProgram)     SDL_GL_GetProcAddress("glCreateProgram");
    pglAttachShader       = (PFNglAttachShader)      SDL_GL_GetProcAddress("glAttachShader");
    pglLinkProgram        = (PFNglLinkProgram)       SDL_GL_GetProcAddress("glLinkProgram");
    pglGetProgramiv       = (PFNglGetProgramiv)      SDL_GL_GetProcAddress("glGetProgramiv");
    pglGetProgramInfoLog  = (PFNglGetProgramInfoLog) SDL_GL_GetProcAddress("glGetProgramInfoLog");
    pglUseProgram         = (PFNglUseProgram)        SDL_GL_GetProcAddress("glUseProgram");
    pglGetUniformLocation = (PFNglGetUniformLocation)SDL_GL_GetProcAddress("glGetUniformLocation");
    pglUniform1i          = (PFNglUniform1i)         SDL_GL_GetProcAddress("glUniform1i");
    pglUniform2i          = (PFNglUniform2i)         SDL_GL_GetProcAddress("glUniform2i");
    pglBlendEquation      = (PFNglBlendEquation)     SDL_GL_GetProcAddress("glBlendEquation");
    pglBlendColor         = (PFNglBlendColor)        SDL_GL_GetProcAddress("glBlendColor");
    if (pglBlendColor) {
        pglBlendColor(0.f, 0.f, 0.f, 0.5f);   /* ABE rate 0: B/2 + F/2 */
    }

    if (!pglCreateShader || !pglShaderSource || !pglCompileShader || !pglGetShaderiv ||
        !pglCreateProgram || !pglAttachShader || !pglLinkProgram || !pglGetProgramiv ||
        !pglUseProgram || !pglGetUniformLocation || !pglUniform1i || !pglUniform2i) {
        port_log("gpu: GL 2.x shader entry points unavailable; CLUT expansion off");
        return 0;
    }

    vs = compile_shader(GL_VERTEX_SHADER, k_tiles_vs_src);
    fs = compile_shader(GL_FRAGMENT_SHADER, k_tiles_fs_src);
    if (vs && fs) {
        s_tiles_prog = pglCreateProgram();
        pglAttachShader(s_tiles_prog, vs);
        pglAttachShader(s_tiles_prog, fs);
        pglLinkProgram(s_tiles_prog);
        pglGetProgramiv(s_tiles_prog, GL_LINK_STATUS, &ok);
        if (ok) {
            pglUseProgram(s_tiles_prog);
            pglUniform1i(pglGetUniformLocation(s_tiles_prog, "uVram"), 0);
            pglUniform1i(pglGetUniformLocation(s_tiles_prog, "uDebugTransp"), getenv("PORT_SHOW_TRANSP") != NULL);
            pglUseProgram(0);
        } else {
            port_log("gpu: tiles are drawn one by one");
            s_tiles_prog = 0;
        }
    }

    vs = compile_shader(GL_VERTEX_SHADER, k_vs_src);
    fs = compile_shader(GL_FRAGMENT_SHADER, k_fs_src);
    if (!vs || !fs) {
        return 0;
    }
    s_clut_prog = pglCreateProgram();
    pglAttachShader(s_clut_prog, vs);
    pglAttachShader(s_clut_prog, fs);
    pglLinkProgram(s_clut_prog);
    pglGetProgramiv(s_clut_prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512];
        pglGetProgramInfoLog(s_clut_prog, sizeof(log), NULL, log);
        port_log("gpu: shader link failed: %s", log);
        return 0;
    }
    s_u_vram     = pglGetUniformLocation(s_clut_prog, "uVram");
    s_u_bitdepth = pglGetUniformLocation(s_clut_prog, "uBitDepth");
    s_u_pagebase = pglGetUniformLocation(s_clut_prog, "uPageBase");
    s_u_clutbase = pglGetUniformLocation(s_clut_prog, "uClutBase");
    s_u_debugtransp = pglGetUniformLocation(s_clut_prog, "uDebugTransp");
    s_u_stpmode     = pglGetUniformLocation(s_clut_prog, "uStpMode");
    s_u_smooth      = pglGetUniformLocation(s_clut_prog, "uSmooth");
    s_u_first       = pglGetUniformLocation(s_clut_prog, "uFirst");
    s_u_last        = pglGetUniformLocation(s_clut_prog, "uLast");
    port_log("gpu: CLUT-expansion shader ready");
    return 1;
}
#endif

int port_gpu_init(void) {
#if GPU_USE_GL
    if (!s_window) {
        port_log("gpu: no window; GL disabled");
        return -1;
    }
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glGenTextures(1, &s_vram_tex);
    glBindTexture(GL_TEXTURE_2D, s_vram_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R16UI, VRAM_W, VRAM_H, 0,
                 GL_RED_INTEGER, GL_UNSIGNED_SHORT, s_vram);
    s_vram_dirty = 0;

    s_have_shader = gpu_init_shader();

    pglGenFramebuffers        = (PFNglGenFramebuffers)       SDL_GL_GetProcAddress("glGenFramebuffers");
    pglBindFramebuffer        = (PFNglBindFramebuffer)       SDL_GL_GetProcAddress("glBindFramebuffer");
    pglFramebufferTexture2D   = (PFNglFramebufferTexture2D)  SDL_GL_GetProcAddress("glFramebufferTexture2D");
    pglCheckFramebufferStatus = (PFNglCheckFramebufferStatus)SDL_GL_GetProcAddress("glCheckFramebufferStatus");
    pglBlitFramebuffer        = (PFNglBlitFramebuffer)       SDL_GL_GetProcAddress("glBlitFramebuffer");
    s_have_fbo = pglGenFramebuffers && pglBindFramebuffer && pglFramebufferTexture2D &&
                 pglCheckFramebufferStatus && pglBlitFramebuffer;
    if (!s_have_fbo) port_log("gpu: no framebuffer objects; the picture keeps to whole multiples");

    port_log("gpu: GL backend up (%s), VRAM %dx%d tex, CLUT-shader=%s",
             (const char *)glGetString(GL_VERSION), VRAM_W, VRAM_H,
             s_have_shader ? "on" : "off");
    return 0;
#else
    return 0;
#endif
}

void port_gpu_shutdown(void) {
#if GPU_USE_GL
    if (s_vram_tex) {
        glDeleteTextures(1, &s_vram_tex);
        s_vram_tex = 0;
    }
#endif
}

#if GPU_USE_GL
/* Bind an off-screen picture of w x h to draw into. */
static int bind_offscreen(int w, int h) {
    if (!s_have_fbo) return 0;
    if (!s_fbo) {
        pglGenFramebuffers(1, &s_fbo);
        glGenTextures(1, &s_fbo_tex);
    }
    pglBindFramebuffer(GL_FRAMEBUFFER, s_fbo);
    if (w == s_fbo_w && h == s_fbo_h) return 1;
    glBindTexture(GL_TEXTURE_2D, s_fbo_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    pglFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s_fbo_tex, 0);
    if (pglCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        port_log("gpu: no %dx%d framebuffer; drawing to the window", w, h);
        pglBindFramebuffer(GL_FRAMEBUFFER, 0);
        s_have_fbo = 0;
        return 0;
    }
    s_fbo_w = w;
    s_fbo_h = h;
    return 1;
}

/* Put the finished picture in the window, with black around it. */
static void show_offscreen(void) {
    if (!s_have_fbo || !s_fbo) return;
    pglBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    pglBindFramebuffer(GL_READ_FRAMEBUFFER, s_fbo);
    pglBlitFramebuffer(0, 0, s_draw_w, s_draw_h,
                       s_view_x, s_view_y, s_view_x + s_view_w, s_view_y + s_view_h,
                       GL_COLOR_BUFFER_BIT, s_draw_h == s_view_h ? GL_NEAREST : GL_LINEAR);
    pglBindFramebuffer(GL_FRAMEBUFFER, 0);
}
#endif

void port_gpu_begin_frame(void) {
#if GPU_USE_GL
    int w = 0, h = 0;
    if (!s_window) return;
    SDL_GL_GetDrawableSize(s_window, &w, &h);
    if (w <= 0 || h <= 0) return;
    /* 4:3 without a margin, like the TV; the rest of the window stays black. */
    s_margin = g_viewMargin;
    s_margin_y = g_viewMarginY;
    s_view_w = w;
    s_view_h = h;
    if ((g_host_options.integer_scale || !s_have_fbo) && w >= SHOWN_W && h >= SHOWN_H) {
        int n = w / SHOWN_W < h / SHOWN_H ? w / SHOWN_W : h / SHOWN_H;
        s_view_w = SHOWN_W * n;
        s_view_h = SHOWN_H * n;
    } else if (w * SHOWN_H > h * SHOWN_W) {
        s_view_w = h * SHOWN_W / SHOWN_H;
    } else {
        s_view_h = w * SHOWN_H / SHOWN_W;
    }
    s_view_x = (w - s_view_w) / 2;
    s_view_y = (h - s_view_h) / 2;

    {
        /* The next whole multiple up, so that scaling only ever shrinks it. */
        int n = (s_view_h + SHOWN_H - 1) / SHOWN_H;
        s_draw_x = s_draw_y = 0;
        s_draw_w = SHOWN_W * n;
        s_draw_h = SHOWN_H * n;
        if (!bind_offscreen(s_draw_w, s_draw_h)) {
            s_draw_x = s_view_x;
            s_draw_y = s_view_y;
            s_draw_w = s_view_w;
            s_draw_h = s_view_h;
        }
    }
    glViewport(s_draw_x, s_draw_y, s_draw_w, s_draw_h);
    glDisable(GL_SCISSOR_TEST);
    /* Black, not a tinted placeholder: the real background fill is the
     * DRAWENV isbg clear in PutDrawEnv. This only covers the frames before the
     * game has issued its first one. */
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glScissor(s_draw_x, s_draw_y, s_draw_w, s_draw_h);
    glEnable(GL_SCISSOR_TEST);
#endif
}

void port_gpu_note_source(void *packet, int x, int y) {
#if GPU_USE_GL
    static int next;
    int i;
    for (i = 0; i < 64 && s_source[i].packet != packet; i++) { }
    if (i == 64) i = next++ % 64;
    s_source[i].packet = packet;
    s_source[i].x = x;
    s_source[i].y = y;
#else
    (void)packet; (void)x; (void)y;
#endif
}

/* The window's size in its own pixels; 0 = there is none. */
int port_gpu_window_size(int *w, int *h) {
    *w = *h = 0;
#if GPU_USE_GL
    if (s_window) SDL_GL_GetDrawableSize(s_window, w, h);
#endif
    return *w > 0 && *h > 0;
}

/* 1 = a pixel of the game has to be a whole number of the window's. */
int port_gpu_whole_pixels(void) {
#if GPU_USE_GL
    return g_host_options.integer_scale || !s_have_fbo;
#else
    return 1;
#endif
}

/* While the game is frozen its last ordering table is still in memory, so the
 * picture can be drawn again after a resize. */
void port_gpu_redraw(void) {
#if GPU_USE_GL
    if (!s_last_ot) return;
    port_gpu_begin_frame();
    PutDrawEnv(&s_draw_env);
    DrawOTag(s_last_ot);
    port_gpu_present();
#endif
}

/* The last ordering table once more, with `back` (1 to 0) of the step before it
 * still to come. */
void port_gpu_draw_between(float back) {
#if GPU_USE_GL
    if (!s_last_ot) return;
    port_gpu_begin_frame();
    PutDrawEnv(&s_draw_env);
    s_between = 1;
    s_back = back;
    s_shown_part = 1.0f - back;
    DrawOTag(s_last_ot);
    s_between = 0;
#else
    (void)back;
#endif
}

/* Fill the picture with one image, for the films and stills. */
void port_gpu_show_picture(const unsigned char *rgba, int w, int h) {
#if GPU_USE_GL
    static GLuint tex;
    if (!s_window) return;
    g_viewMargin = g_viewMarginY = 0;
    port_gpu_begin_frame();
    if (!tex) glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 1, 1, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    if (s_have_shader) pglUseProgram(0);
    glEnable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    glColor4f(1, 1, 1, 1);
    glBegin(GL_TRIANGLE_STRIP);
    glTexCoord2f(0, 0); glVertex2f(0, 0);
    glTexCoord2f(1, 0); glVertex2f(1, 0);
    glTexCoord2f(0, 1); glVertex2f(0, 1);
    glTexCoord2f(1, 1); glVertex2f(1, 1);
    glEnd();
    glEnable(GL_BLEND);
    port_gpu_present();
#else
    (void)rgba; (void)w; (void)h;
#endif
}

/* For what is drawn over the picture: draw in the window's own pixels, from the top left. */
int port_gpu_view(int *x, int *y, int *w, int *h) {
#if GPU_USE_GL
    *x = s_view_x;
    *y = s_view_y;
    *w = s_view_w;
    *h = s_view_h;
    return s_window && s_view_w > 0 && s_view_h > 0;
#else
    (void)x; (void)y; (void)w; (void)h;
    return 0;
#endif
}

int port_gpu_direct_begin(int *w, int *h) {
#if GPU_USE_GL
    if (!s_window) return 0;
    SDL_GL_GetDrawableSize(s_window, w, h);
    if (*w <= 0 || *h <= 0) return 0;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, *w, *h, 0, -1, 1);
    if (s_have_fbo) pglBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (s_have_shader) pglUseProgram(0);
    glViewport(0, 0, *w, *h);
    glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    return 1;
#else
    (void)w; (void)h;
    return 0;
#endif
}
void port_gpu_direct_end(void) {
#if GPU_USE_GL
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glPopAttrib();
#endif
}

void port_gpu_request_screenshot(void) {
#if GPU_USE_GL
    s_screenshot = 1;
#endif
}

#if GPU_USE_GL
/* F12: the picture without the black bars, as a .bmp beside the settings. */
static void save_screenshot(void) {
    SDL_Surface *img = SDL_CreateRGBSurfaceWithFormat(0, s_view_w, s_view_h, 24, SDL_PIXELFORMAT_RGB24);
    char path[1200], when[32];
    time_t now = time(NULL);
    unsigned char *px;
    int y, row = s_view_w * 3;

    if (!img) return;
    px = (unsigned char *)malloc((size_t)row * s_view_h);
    if (px) {
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadBuffer(GL_BACK);
        glReadPixels(s_view_x, s_view_y, s_view_w, s_view_h, GL_RGB, GL_UNSIGNED_BYTE, px);
        for (y = 0; y < s_view_h; y++) {    /* GL's rows run from the bottom up */
            memcpy((unsigned char *)img->pixels + y * img->pitch, px + (size_t)(s_view_h - 1 - y) * row, (size_t)row);
        }
        strftime(when, sizeof(when), "%Y%m%d-%H%M%S", localtime(&now));
        snprintf(path, sizeof(path), "%sskullmonkeys-%s-%02u.bmp", host_options_dir(), when, SDL_GetTicks() / 10 % 100);
        if (SDL_SaveBMP(img, path) == 0) port_log("screenshot: %s", path);
        else port_log("screenshot failed: %s", SDL_GetError());
        free(px);
    }
    SDL_FreeSurface(img);
}
#endif

void port_gpu_present(void) {
#if GPU_USE_GL
    show_offscreen();
    if (g_portHooks.draw_over) g_portHooks.draw_over();
    /* Optional VRAM dump: PORT_VRAM_DUMP=path.ppm writes the full 1024x512 VRAM
     * (BGR555 -> RGB, mask bit ignored) once, so textures/CLUTs can be inspected. */
    {
        const char *vd = getenv("PORT_VRAM_DUMP");
        const char *vdf = getenv("PORT_VRAM_DUMP_FRAME");
        static int vdone = 0;
        static long vframe = 0;
        vframe++;
        if (vd && vdf && vframe < atol(vdf)) {
            vd = NULL;   /* wait for the requested frame */
        }
        if (vd && !vdone) {
            FILE *f = fopen(vd, "wb");
            if (f) {
                int x, y;
                fprintf(f, "P6\n%d %d\n255\n", VRAM_W, VRAM_H);
                for (y = 0; y < VRAM_H; y++) {
                    for (x = 0; x < VRAM_W; x++) {
                        unsigned short w = s_vram[y * VRAM_W + x];
                        unsigned char rgb[3];
                        rgb[0] = (unsigned char)(((w) & 0x1F) << 3);
                        rgb[1] = (unsigned char)(((w >> 5) & 0x1F) << 3);
                        rgb[2] = (unsigned char)(((w >> 10) & 0x1F) << 3);
                        fwrite(rgb, 1, 3, f);
                    }
                }
                fclose(f);
                port_log("gpu: VRAM dumped -> %s", vd);
            }
            {
                /* Also dump the raw 16-bit words (keeps the STP/mask bit). */
                char rawpath[512];
                snprintf(rawpath, sizeof(rawpath), "%s.bin", vd);
                FILE *rf = fopen(rawpath, "wb");
                if (rf) {
                    fwrite(s_vram, 2, VRAM_W * VRAM_H, rf);
                    fclose(rf);
                }
            }
            vdone = 1;
        }
    }
    /* Optional framebuffer capture: PORT_CAPTURE=path.ppm dumps the drawable to
     * a binary PPM once PORT_CAPTURE_FRAME (default: the last frame) is reached.
     * Lets a headless run be inspected without a live window. */
    const char *cap = getenv("PORT_CAPTURE");
    if (cap && s_window) {
        static long s_frame = 0;
        long want = -1;
        const char *wf = getenv("PORT_CAPTURE_FRAME");
        const char *ev = getenv("PORT_CAPTURE_EVERY");   /* capture every N frames */
        long every = ev ? atol(ev) : 0;
        if (wf) want = atol(wf);
        s_frame++;
        if ((want < 0 && every <= 0) || s_frame == want || (every > 0 && s_frame % every == 0)) {
            char pathbuf[512];
            if (strchr(cap, '%')) {   /* e.g. PORT_CAPTURE=frame_%04ld.ppm */
                snprintf(pathbuf, sizeof(pathbuf), cap, s_frame);
                cap = pathbuf;
            }
            int w = 0, h = 0;
            SDL_GL_GetDrawableSize(s_window, &w, &h);
            if (w > 0 && h > 0) {
                unsigned char *px = (unsigned char *)malloc((size_t)w * h * 3);
                if (px) {
                    FILE *f;
                    glPixelStorei(GL_PACK_ALIGNMENT, 1);
                    glReadBuffer(GL_BACK);
                    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, px);
                    f = fopen(cap, "wb");
                    if (f) {
                        int y;
                        fprintf(f, "P6\n%d %d\n255\n", w, h);
                        /* GL origin is bottom-left; flip to top-left for the PPM. */
                        for (y = h - 1; y >= 0; y--) {
                            fwrite(px + (size_t)y * w * 3, 1, (size_t)w * 3, f);
                        }
                        fclose(f);
                        port_log("gpu: captured frame %ld -> %s (%dx%d)", s_frame, cap, w, h);
                    }
                    free(px);
                }
            }
        }
    }
    if (s_screenshot && s_window) {
        s_screenshot = 0;
        save_screenshot();
    }
    if (s_window) SDL_GL_SwapWindow(s_window);
    if (lag_waits()) glFinish();
    lag_shown(s_shown_part);
    s_shown_part = 1.0f;
#endif
}

/* Synthetic smoke test (called from port_boot when PORT_GPU_SELFTEST set):
 * builds a 3-primitive OT by hand and walks it, exercising AddPrim -> DrawOTag
 * without any game code. */
void port_gpu_selftest(void) {
#if GPU_USE_GL
    static TILE a, b;
    static SPRT c;
    u_int ot = OT_TERM;
    memset(&a, 0, sizeof a); memset(&b, 0, sizeof b); memset(&c, 0, sizeof c);
    SetTile(&a); a.x0 = 10; a.y0 = 10; a.w = 40; a.h = 40; a.r0 = 200; a.g0 = 40; a.b0 = 40;
    SetTile(&b); b.x0 = 60; b.y0 = 60; b.w = 40; b.h = 40; b.r0 = 40; b.g0 = 200; b.b0 = 40;
    SetSprt(&c); c.x0 = 120; c.y0 = 20; c.w = 32; c.h = 32; c.u0 = 0; c.v0 = 0;
    AddPrim((u_char *)&ot, (u_char *)&a);
    AddPrim((u_char *)&ot, (u_char *)&b);
    AddPrim((u_char *)&ot, (u_char *)&c);
    DrawOTag(&ot);
    port_log("gpu: self-test walked 3-primitive OT ok");
#endif
}
