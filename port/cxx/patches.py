"""What the port needs different in the game's own C++ to run on a PC.

src/cxx stays as the original was, and what a mod changes is in that mod's own
patches.py (see mods/README.md). Each entry is (file, old text, new text, how often
the old text occurs); translate.py stops if a count is wrong, so an edit in
src/cxx cannot silently undo a change.
"""
HEADERS = ['view.h', 'port_saves.h']
PATCHES = [
    # The layers tell the port how they repeat; see port_view_note_layer. Without it the renderer
    # leaves out the copies of those that do.
    ('world.cc', 'l->SetScrollX(def->scrollX);',
     'l->SetScrollX(def->scrollX); port_view_note_layer(l->grid, def->area.l, def->area.r, w, h, wrapX, wrapY,'
     ' def->scrollX, def->speedX, levelRight); port_view_note_rows(l->grid, def->area.t, def->area.b, wrapY,'
     ' def->scrollY, def->speedY, levelBottom);', 3),
    # The game is saved, so there may be no need for a password; see port_saves.h.
    ('menu.cc', '    if (!ending) g_pPlayerState->LevelDone();\n',
     '    if (!ending) g_pPlayerState->LevelDone();\n    if (!ending && port_saved_instead()) letterCount = 0;\n', 1),
    # Reads through an empty pointer, which do no harm on a PlayStation: a rope that has just left
    # the picture, and a sprite that the level does not have.
    ('effects.cc', '    Entity::Place();\n    s16 sx, sy;\n    if (def->backParallaxX', '    Entity::Place();\n    if (!def) return;\n    s16 sx, sy;\n    if (def->backParallaxX', 1),
    ('entity.cc', '    if (!pixels) return;\n    if (!drawAlways && IsOffScreen()) return;', '    if (!pixels || !sprite.frames) return;\n    if (!drawAlways && IsOffScreen()) return;', 1),
    # The PlayStation draws in two halves of its memory in turn, 256 lines apart, and these put the
    # origin back to theirs. Here there is one picture: all that is drawn after it was that much too
    # low in every second step. The layers and the water have port/decomp for it.
    ('effects.cc', '        at.x = 0;\n        at.y = page << 8;\n', '        at.x = 0;\n        at.y = 0;\n', 1),
    ('drawable.cc', '        at.x = 0;\n        at.y = page << 8;\n', '        at.x = 0;\n        at.y = 0;\n', 1),
    ('drawable.cc', '        u32 down = buffer << 8;\n', '        u32 down = 0;\n', 1),
    # Glenn Yntis standing idle: a result that nothing sets. On a PlayStation it is what register t0
    # holds, and all that send events call the handler through t0: its own address, so never 0. So
    # he takes no notice of anything but shots.
    ('bosses.cc', '    s32 result;\n    Point pos;\n    if (ev == EV_SHOT) {\n        pos.x = from->x;\n        pos.y = from->Y();\n        if (y - pos.y < 40) {\n            SetState((TickFn)&GlennYntis::ShotLow);',
     '    s32 result = 1;\n    Point pos;\n    if (ev == EV_SHOT) {\n        pos.x = from->x;\n        pos.y = from->Y();\n        if (y - pos.y < 40) {\n            SetState((TickFn)&GlennYntis::ShotLow);', 1),
    # A platform that follows a path, in a stage without any.
    ('clayball.cc', 'Point *path, s16 count, s16 ticks) {\n', 'Point *path, s16 count, s16 ticks) {\n    if (count <= 0) { out->x = 0; out->y = 0; return; }\n', 1),
]


def apply(name, text, changes, where):
    for file, old, new, count in changes:
        if file != name:
            continue
        if text.count(old) != count:
            raise ValueError(f'{where}: expected {count} of {old!r} in {name}, found {text.count(old)}')
        text = text.replace(old, new)
    return text
