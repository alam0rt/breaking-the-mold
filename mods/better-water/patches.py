"""Water is made where the game makes its own reflections, see include/water.h.
"""
HEADERS = ['water.h']
PATCHES = [
    ('effects.cc', '    ctx = new WarpedGrid(z, mesh, n);\n',
     '    ctx = (SpriteContext *)water_grid(z, mesh, n);\n    if (!ctx) ctx = new WarpedGrid(z, mesh, n);\n', 1),
]
