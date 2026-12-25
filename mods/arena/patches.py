"""Less gravity in the arena, see include/arena.h. Nothing changes elsewhere."""
HEADERS = ['arena.h']
PATCHES = [
    ('player.cc', '        fy += velY;\n    } else {\n        fy += driftY << 16;\n', '        velY = arena_fall(velY);\n        fy += velY;\n    } else {\n        fy += driftY << 16;\n', 1),
]
