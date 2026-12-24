"""A calmer camera, see include/camera.h. Does nothing when it is off."""
HEADERS = ['camera.h']
PATCHES = [
    ('world.cc', '    s16 ahead = lookAhead;\n    if (player->flipX == 1) ahead = -ahead;\n    if (lookBehind) ahead = -ahead;\n'
     '    s16 down = camLow ? 0x60 : 0;\n    s16 toX',
     '    if (camera_move(this)) return;\n    s16 ahead = lookAhead;\n    if (player->flipX == 1) ahead = -ahead;\n    if (lookBehind) ahead = -ahead;\n'
     '    s16 down = camLow ? 0x60 : 0;\n    s16 toX', 1),
]
