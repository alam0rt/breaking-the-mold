"""A wider picture (see port/include/view.h): the game keeps its 320 pixels, and g_viewMargin more
are shown on each side, and g_viewMarginY above and below. With margins of 0 every line below
does what the original does.
"""
HEADERS = ['wide_view.h']
M = 'g_viewMargin'
MY = 'g_viewMarginY'
EDGE = 'g_viewEdge'
PATCHES = [
    # The camera stays that much further from the ends of the level.
    ('world.cc', 'if (limitLeft && toX < 0) toX = 0;', f'if (limitLeft && toX < {EDGE}) toX = {EDGE};', 1),
    ('world.cc', 'if (toX > levelRight - SCREEN->w) toX = levelRight - SCREEN->w;\n        if (toX < 0) toX = 0;',
     f'if (toX > levelRight - SCREEN->w - {EDGE}) toX = levelRight - SCREEN->w - {EDGE};\n        if (toX < {EDGE}) toX = {EDGE};', 1),
    ('world.cc', 'if (limitLeft && camX < 0) camX = 0;', f'if (limitLeft && camX < {EDGE}) camX = {EDGE};', 2),
    ('world.cc', 'if (camX > levelRight - SCREEN->w) camX = levelRight - SCREEN->w;\n        if (camX < 0) camX = 0;',
     f'if (camX > levelRight - SCREEN->w - {EDGE}) camX = levelRight - SCREEN->w - {EDGE};\n        if (camX < {EDGE}) camX = {EDGE};', 2),
    ('world.cc', 'if (limitTop && toY < 5) toY = 5;', f'if (limitTop && toY < 5 + {MY}) toY = 5 + {MY};', 1),
    ('world.cc', 'if (toY > levelBottom - SCREEN->h - 5) toY = levelBottom - SCREEN->h - 5;\n        if (toY < 0) toY = 0;',
     f'if (toY > levelBottom - SCREEN->h - 5 - {MY}) toY = levelBottom - SCREEN->h - 5 - {MY};\n        if (toY < {MY}) toY = {MY};', 1),
    ('world.cc', 'if (limitTop && camY < 5) camY = 5;', f'if (limitTop && camY < 5 + {MY}) camY = 5 + {MY};', 2),
    ('world.cc', 'if (camY > levelBottom - SCREEN->h - 5) camY = levelBottom - SCREEN->h - 5;\n        if (camY < 0) camY = 0;',
     f'if (camY > levelBottom - SCREEN->h - 5 - {MY}) camY = levelBottom - SCREEN->h - 5 - {MY};\n        if (camY < {MY}) camY = {MY};', 2),
    # Things are made, kept and drawn as far as the picture goes.
    ('world.cc', 'SetRect(&r, camX - 16, camY - 16, camX + SCREEN->w + 16, camY + SCREEN->h + 16);',
     f'SetRect(&r, camX - 16 - {M}, camY - 16 - {MY}, camX + SCREEN->w + 16 + {M}, camY + SCREEN->h + 16 + {MY});', 1),
    ('world.cc', 'if (box->r < camX - 16 || camX + SCREEN->w + 16 < box->l',
     f'if (box->r < camX - 16 - {M} || camX + SCREEN->w + 16 + {M} < box->l', 1),
    ('world.cc', 'box->b < camY - 16 || camY + SCREEN->h + 16 < box->t', f'box->b < camY - 16 - {MY} || camY + SCREEN->h + 16 + {MY} < box->t', 1),
    ('entity.cc', 'TransformY(r.b) - cy < -0x10 || TransformY(r.t) - cy > SCREEN->h + 0x10',
     f'TransformY(r.b) - cy < -0x10 - {MY} || TransformY(r.t) - cy > SCREEN->h + 0x10 + {MY}', 1),
    ('entity.cc', 'return TransformY(r.t) - cam > SCREEN->h + 0x10;', f'return TransformY(r.t) - cam > SCREEN->h + 0x10 + {MY};', 1),
    ('gamestate.cc', 'r.t = sy - 16;', f'r.t = sy - 16 - {MY};', 1),
    ('gamestate.cc', 'r.b = h + sy + 16;', f'r.b = h + sy + 16 + {MY};', 1),
    ('effects.cc', 'def->area.b < sy - 16 || sy + SCREEN->h + 16 < def->area.t', f'def->area.b < sy - 16 - {MY} || sy + SCREEN->h + 16 + {MY} < def->area.t', 1),
    ('drawable.cc', 'if (drawY > SCREEN->h) return;', f'if (drawY > SCREEN->h + {MY}) return;', 1),
    ('drawable.cc', 'if (drawY + height < 0) return;', f'if (drawY + height < -{MY}) return;', 1),
    ('drawable.cc', 'if (drawY - 0x200 > SCREEN->h) return;', f'if (drawY - 0x200 > SCREEN->h + {MY}) return;', 1),
    ('drawable.cc', 'if (drawY + h + 0x200 < 0) return;', f'if (drawY + h + 0x200 < -{MY}) return;', 1),
    # More sprites than the game has packets for.
    ('screen.cc', 'if (n == size) return 0; \\', 'if (n == size) return (T *)port_view_packet(sizeof(T)); \\', 1),
    ('entity.cc', 'TransformX(r.r) - cx < -0x10 || TransformX(r.l) - cx > SCREEN->w + 0x10',
     f'TransformX(r.r) - cx < -0x10 - {M} || TransformX(r.l) - cx > SCREEN->w + 0x10 + {M}', 1),
    ('entity.cc', 'return TransformX(r.r) - cam < -0x10;', f'return TransformX(r.r) - cam < -0x10 - {M};', 1),
    ('entity.cc', 'return TransformX(r.l) - cam > SCREEN->w + 0x10;',
     f'return TransformX(r.l) - cam > SCREEN->w + 0x10 + {M};', 1),
    ('enemies.cc', 'return TransformX(r.r) - cam < -0x140;', f'return TransformX(r.r) - cam < -0x140 - {M};', 1),
    ('gamestate.cc', 'r.l = sx - 16;', f'r.l = sx - 16 - {M};', 1),
    ('gamestate.cc', 'r.r = w + sx + 16;', f'r.r = w + sx + 16 + {M};', 1),
    ('effects.cc', 'def->area.r < sx - 16 || sx + SCREEN->w + 16 < def->area.l',
     f'def->area.r < sx - 16 - {M} || sx + SCREEN->w + 16 + {M} < def->area.l', 1),
    ('drawable.cc', 'if (drawX > SCREEN->w) return;', f'if (drawX > SCREEN->w + {M}) return;', 1),
    ('drawable.cc', 'if (drawX + width < 0) return;', f'if (drawX + width < -{M}) return;', 1),
    ('drawable.cc', 'if (drawX - 0x200 > SCREEN->w) return;', f'if (drawX - 0x200 > SCREEN->w + {M}) return;', 1),
    ('drawable.cc', 'if (drawX + w + 0x200 < 0) return;', f'if (drawX + w + 0x200 < -{M}) return;', 1),
    ('screen.cc', '        r->y = (u16)at.y * 16 + 256;\n        return 1;\n    }\n    return 0;',
     '        r->y = (u16)at.y * 16 + 256;\n        return 1;\n    }\n    if (port_more_take(&r->x, &r->y, r->w, h, depth)) return 1;\n    port_view_full(0);\n    return 0;', 1),
    # Sounds go from left to right over the whole picture, and fade out beyond it.
    ('sound.cc', 'void Volume::Set(s16 volume, s16 at) {\n', 'void Volume::Set(s16 volume, s16 at) {\n    at = port_view_pan(at);\n', 1),
    # The original's texture memory is full: the port has more (pc/more_vram.c).
    ('screen.cc', 'void Screen::FreeTexture(VramRect r) {\n', 'void Screen::FreeTexture(VramRect r) {\n    if (port_more_free(r.x, r.y)) return;\n', 1),
    ('screen.cc', '    return 0;\n}\nstatic inline void SetRect(', '    return port_more_take_palette(&at->x, &at->y, depth);\n}\nstatic inline void SetRect(', 1),
    ('screen.cc', 'void Screen::FreePalette(Point *at) {\n', 'void Screen::FreePalette(Point *at) {\n    if (port_more_free_palette(at->x, at->y)) return;\n', 1),
    ('screen.cc', 'void Screen::InitSlots() {\n', 'void Screen::InitSlots() {\n    port_more_reset();\n', 1),
    ('player.cc', 'if (SCREEN->HasRoom()) {', 'if (port_more_has_room(SCREEN->HasRoom(), SCREEN->unitsLeft)) {', 4),
    ('shots.cc', '&& SCREEN->HasRoom())', '&& port_more_has_room(SCREEN->HasRoom(), SCREEN->unitsLeft))', 1),
    ('screen.cc', '        at = heap->runs[at].next;\n    }\n    return 0;', '        at = heap->runs[at].next;\n    }\n    port_view_full(1);\n    return 0;', 1),
    # The counters keep to the sides of the picture; what is in the middle stays there.
    ('hud.cc', 'HudItem::HudItem(s16 px, s16 inY',
     'struct HudSide : Placed { s16 SideX(s16 v) { return v + g_pWorld->camX + (v < 120 ? -g_viewMargin : v > 200'
     ' ? g_viewMargin : 0); } s16 SideY(s16 v) { return v + g_pWorld->camY + (v < 120 ? -g_viewMarginY : g_viewMarginY); } }; HudItem::HudItem(s16 px, s16 inY', 1),
    ('hud.cc', 'SetTick((TickFn)&HudItem::Tick);\n    SetXform(&Placed::FixedX);\n    SetYform(&Placed::FixedY);',
     'SetTick((TickFn)&HudItem::Tick);\n    SetXform((CoordFn)&HudSide::SideX);\n    SetYform((CoordFn)&HudSide::SideY);', 1),
    # A pixel read back from the picture: counted from the left edge that is shown.
    ('effects.cc', 'u8 u = px & 0x3F;', f'u8 u = (px + {M}) & 0x3F; if (!page) port_gpu_note_source(&sprt[page], px + {M}, py + {MY});', 1),
    ('effects.cc', 'if (px >= 0 && px < SCREEN->w && py >= 0 && py < SCREEN->h',
     f'if (px >= -{M} && px < SCREEN->w + {M} && py >= -{MY} && py < SCREEN->h + {MY}', 1),
    ('effects.cc', 'GetTPage(2, 0, Wide(px) & ~0x3F, Wide(sy) & ~0xFF)',
     f'GetTPage(2, 0, Wide(px + {M}) & ~0x3F, Wide(sy) & ~0xFF)', 1),
]
