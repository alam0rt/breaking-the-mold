"""How fast Klaymen falls from space, see include/atmosphere.h. Nothing changes elsewhere."""
HEADERS = ['atmosphere.h']
PATCHES = [
    ('player.cc', '        fy += velY;\n    } else {\n        fy += driftY << 16;\n', '        velY = fall_speed(velY, WorldY());\n        fy += velY;\n    } else {\n        fy += driftY << 16;\n', 1),
]
