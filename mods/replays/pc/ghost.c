/* ghost.c  --  draws Klaymen as he was in another run, over the finished picture. */
#include <stdlib.h>

#include "port_hal.h"
#include "replay.h"
#include "title.h"
#include "view.h"

#if defined(PORT_HAVE_SDL2)
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>

/* The pictures that were needed so far. He has a few hundred. */
enum { PICTURES = 1024 };
typedef struct Picture { unsigned sprite; int frame, w, h, left, top; GLuint tex; } Picture;
static Picture s_pictures[PICTURES];

static const Picture *picture_of(unsigned sprite, int frame) {
    unsigned at = (sprite ^ sprite >> 13 ^ (unsigned)frame * 31) % PICTURES, n;
    const unsigned char *file;
    unsigned char *px;
    Picture *p = 0;
    for (n = 0; n < PICTURES; n++) {
        p = &s_pictures[(at + n) % PICTURES];
        if (!p->sprite || (p->sprite == sprite && p->frame == frame)) break;
    }
    if (n == PICTURES) return 0;
    if (p->sprite) return p;
    if (!(file = replay_sprite(sprite)) || !(px = port_art_picture(file, frame, &p->w, &p->h, &p->left, &p->top))) return 0;
    glGenTextures(1, &p->tex);
    glBindTexture(GL_TEXTURE_2D, p->tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, p->w, p->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    free(px);
    p->sprite = sprite;
    p->frame = frame;
    return p;
}

void ghost_draw(const ReplayLook *look) {
    int w, h, viewX, viewY, viewW, viewH, camX, camY;
    const Picture *p;
    double unit, scale, x, y, x1, y1;
    if (!look->sprite || !port_gpu_direct_begin(&w, &h)) return;
    if (port_gpu_view(&viewX, &viewY, &viewW, &viewH) && (p = picture_of(look->sprite, look->frame))) {
        unit = (double)viewW / (VIEW_W + 2 * g_viewMargin);
        scale = look->scale / 65536.0;
        replay_camera(&camX, &camY);
        x = look->x + (look->flip & 1 ? -p->left - p->w : p->left) * scale;
        y = look->y + (look->flip & 2 ? -p->top - p->h : p->top) * scale;
        x = viewX + (x - camX + g_viewMargin) * unit;
        y = viewY + (y - camY + g_viewMarginY) * unit;
        x1 = x + p->w * scale * unit;
        y1 = y + p->h * scale * unit;
        glEnable(GL_SCISSOR_TEST);
        glScissor(viewX, h - viewY - viewH, viewW, viewH);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, p->tex);
        glColor4f(0.65f, 0.85f, 1, 0.45f);
        glBegin(GL_QUADS);
        glTexCoord2i((look->flip & 1), look->flip >> 1); glVertex2d(x, y);
        glTexCoord2i(!(look->flip & 1), look->flip >> 1); glVertex2d(x1, y);
        glTexCoord2i(!(look->flip & 1), !(look->flip >> 1)); glVertex2d(x1, y1);
        glTexCoord2i((look->flip & 1), !(look->flip >> 1)); glVertex2d(x, y1);
        glEnd();
    }
    port_gpu_direct_end();
}
#else
void ghost_draw(const ReplayLook *look) { (void)look; }
#endif
