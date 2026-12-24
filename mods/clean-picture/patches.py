"""Where the walls and the shadows are drawn, see include/clean.h.
"""
HEADERS = ['clean.h']
PATCHES = [
    ('player.cc', '        ctx->ghost = 0;\n        SetTint(savedR, savedG, savedB);\n    }\n    if (afterimages',
     '        ctx->ghost = 0;\n        SetTint(savedR, savedG, savedB);\n        clean_tint_player(this);\n    }\n    if (afterimages', 1),
    ('effects.cc', '    if (isRope) {\n        ((Rope *)ctx)->backX = ',
     '    clean_wall_place(ctx, def->parallaxX, def->backParallaxX);\n    if (isRope) {\n        ((Rope *)ctx)->backX = ', 1),
    ('effects.cc', '        g_pGameState->AddPolygon(p);\n',
     '        clean_wall_piece(this, p, i, count - 1, lit, backFar);\n        g_pGameState->AddPolygon(p);\n', 1),
    ('effects.cc', '        ADD(p);\n        phase = (phase + 1) & 0xF;\n',
     '        clean_wall_piece(this, p, i, count - 1, lit, backFar);\n        ADD(p);\n        phase = (phase + 1) & 0xF;\n', 1),
    ('world.cc', 'n->item->Place();\n}', 'n->item->Place();\n    clean_shadows_place(this);\n}', 1),
]
