"""What was drawn for what, see include/smooth.h.
"""

def layer(kind, before):
    """The rest of a pixel that Scroll cuts off. MidLayer and SmallLayer have moved the
    drift on already when they get here."""
    old = f'void {kind}::Scroll() {{\n    u16 pos;\n'
    return ('entity.cc', old, f'''void {kind}::Scroll() {{
    LayerWay wayX = {{ g_pWorld->camX, g_viewEdge, g_pWorld->levelRight - SCREEN->w - g_viewEdge, scrollX, fromRight, driftX, wrapX ? speedX : 0 }};
    LayerWay wayY = {{ g_pWorld->camY, 5 + g_viewMarginY, g_pWorld->levelBottom - SCREEN->h - 5 - g_viewMarginY, scrollY, fromBottom, driftY, wrapY ? speedY : 0 }};
    port_smooth_layer(grid, &wayX, &wayY, {before});
    u16 pos;
''', 1)


HEADERS = ['smooth.h', 'view.h']
PATCHES = [
    layer('BigLayer', 0), layer('MidLayer', 1), layer('SmallLayer', 1),
    ('world.cc', 'for (DrawNode *l = drawing; l; l = l->next) l->item->Draw();',
     'port_smooth_begin();\n    for (DrawNode *l = drawing; l; l = l->next) { port_smooth_owner(l->item); l->item->Draw(); }\n'
     '    port_smooth_owner(0);', 1),
    ('drawable.cc', 'Drawable::Drawable(s16 depthKey) {\n', 'Drawable::Drawable(s16 depthKey) {\n    port_smooth_forget(this);\n', 1),
    ('entity.cc', '    if (!ctx) return;\n    s16 cx = ScrollX(this);\n    s16 cy = ScrollY(this);\n',
     '    if (!ctx) return;\n    s16 cx = ScrollX(this);\n    s16 cy = ScrollY(this);\n'
     '    port_smooth_anchor(ctx, WorldX() - cx, WorldY() - cy);\n', 1),
    ('entity.cc', '    s16 cx = ScrollX(this);\n    s16 cy = ScrollY(this);\n    if (!ctx) return;\n',
     '    s16 cx = ScrollX(this);\n    s16 cy = ScrollY(this);\n    if (!ctx) return;\n'
     '    port_smooth_anchor(ctx, WorldX() - cx, WorldY() - cy);\n', 1),
    ('entity.cc', '            ctx->drawX = x + box.l;\n', '            port_smooth_anchor(ctx, x, y);\n            ctx->drawX = x + box.l;\n', 1),
    ('entity.cc', '            ctx->drawY = box.t + (y - cy);\n',
     '            ctx->drawY = box.t + (y - cy);\n            port_smooth_anchor(ctx, x - cx, y - cy);\n', 1),
    ('gamestate.cc', 'void GameState::AddPolygon(PolyGT4 *p) {\n', 'void GameState::AddPolygon(PolyGT4 *p) {\n    port_smooth_tag(p);\n', 1),
]
