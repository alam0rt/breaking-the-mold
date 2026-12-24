"""Water is made where the game makes its own reflections, see include/water.h.
"""
HEADERS = ['water.h', 'canal.h']
PATCHES = [
    ('glide.cc', 'void Glide::Die() {\n    Point pos;', 'void Glide::Die() {\n    canal_splash(x, y, 70, 3.0f);\n    Point pos;', 1),
    ('glide.cc', 'if (!touching) Play(FX_KLAY_SUB_BUMP);',
     'if (!touching) {\n            Play(FX_KLAY_SUB_BUMP);\n            canal_splash(x, y, 26, 0.7f);\n        }', 1),
    ('effects.cc', '    ctx = new WarpedGrid(z, mesh, n);\n',
     '    ctx = (SpriteContext *)water_grid(z, mesh, n);\n    if (!ctx) ctx = new WarpedGrid(z, mesh, n);\n', 1),
]
