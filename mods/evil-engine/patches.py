"""Going straight to the menu, see include/intro.h.
"""
HEADERS = ['intro.h']
PATCHES = [
    ('gamestate.cc', '        stage = 1;\n        u8 mode;\n        do {\n',
     '        stage = 1;\n        u8 mode;\n        evil_skip_intro(&level);\n        do {\n', 1),
]
