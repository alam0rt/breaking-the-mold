"""What the port changes in the game's own C++ while translating it.

src/cxx stays as the original was. Each entry is (file, old text, new text,
how often the old text occurs); translate.py stops if a count is wrong, so an
edit in src/cxx cannot silently undo a change here.

A wider picture (see port/include/view.h): the game keeps its 320 pixels, and
g_viewMargin more are shown on each side. With a margin of 0 every line below
does what the original does.
"""
M = 'g_viewMargin'
PATCHES = [
    # The camera stays that much further from the ends of the level.
    ('world.cc', 'if (limitLeft && toX < 0) toX = 0;', f'if (limitLeft && toX < {M}) toX = {M};', 1),
    ('world.cc', 'if (toX > levelRight - SCREEN->w) toX = levelRight - SCREEN->w;\n        if (toX < 0) toX = 0;',
     f'if (toX > levelRight - SCREEN->w - {M}) toX = levelRight - SCREEN->w - {M};\n        if (toX < {M}) toX = {M};', 1),
    ('world.cc', 'if (limitLeft && camX < 0) camX = 0;', f'if (limitLeft && camX < {M}) camX = {M};', 2),
    ('world.cc', 'if (camX > levelRight - SCREEN->w) camX = levelRight - SCREEN->w;\n        if (camX < 0) camX = 0;',
     f'if (camX > levelRight - SCREEN->w - {M}) camX = levelRight - SCREEN->w - {M};\n        if (camX < {M}) camX = {M};', 2),
    # Things are made, kept and drawn as far as the picture goes.
    ('world.cc', 'SetRect(&r, camX - 16, camY - 16, camX + SCREEN->w + 16, camY + SCREEN->h + 16);',
     f'SetRect(&r, camX - 16 - {M}, camY - 16, camX + SCREEN->w + 16 + {M}, camY + SCREEN->h + 16);', 1),
    ('world.cc', 'if (box->r < camX - 16 || camX + SCREEN->w + 16 < box->l',
     f'if (box->r < camX - 16 - {M} || camX + SCREEN->w + 16 + {M} < box->l', 1),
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
    # The counters keep to the sides of the picture; what is in the middle stays there.
    ('hud.cc', 'HudItem::HudItem(s16 px, s16 inY',
     'struct HudSide : Placed { s16 SideX(s16 v) { return v + g_pWorld->camX + (v < 120 ? -g_viewMargin : v > 200'
     ' ? g_viewMargin : 0); } }; HudItem::HudItem(s16 px, s16 inY', 1),
    ('hud.cc', 'SetTick((TickFn)&HudItem::Tick);\n    SetXform(&Placed::FixedX);',
     'SetTick((TickFn)&HudItem::Tick);\n    SetXform((CoordFn)&HudSide::SideX);', 1),
    # The layers tell the port how they repeat; see port_view_note_layer.
    ('world.cc', 'l->SetScrollX(def->scrollX);',
     'l->SetScrollX(def->scrollX); port_view_note_layer(l->grid, def->area.l, def->area.r, w, h, wrapX, wrapY,'
     ' def->scrollX, def->speedX, levelRight);', 3),
    # A pixel read back from the picture: counted from the left edge that is shown.
    ('effects.cc', 'u8 u = px & 0x3F;', f'u8 u = (px + {M}) & 0x3F;', 1),
    ('effects.cc', 'if (px >= 0 && px < SCREEN->w && py >= 0',
     f'if (px >= -{M} && px < SCREEN->w + {M} && py >= 0', 1),
    ('effects.cc', 'GetTPage(2, 0, Wide(px) & ~0x3F, Wide(sy) & ~0xFF)',
     f'GetTPage(2, 0, Wide(px + {M}) & ~0x3F, Wide(sy) & ~0xFF)', 1),
]


def apply(name, text):
    for file, old, new, count in PATCHES:
        if file != name:
            continue
        if text.count(old) != count:
            raise ValueError(f'port/cxx/patches.py: expected {count} of {old!r}, found {text.count(old)}')
        text = text.replace(old, new)
    return text
