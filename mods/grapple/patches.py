"""The rope, see include/rope.h. All of these do nothing when it is off.
"""
HEADERS = ['rope.h']
PATCHES = [
    ('player.cc', '    if (input) (this->*(input))();\n    Update();', '    rope_tick(this);\n    if (input) (this->*(input))();\n    Update();', 1),
    ('world.cc', '    for (TickNode *n = ticking; n; n = n->next) n->item->Place();\n',
     '    for (TickNode *n = ticking; n; n = n->next) n->item->Place();\n    rope_place();\n', 1),
    ('drawable.cc', 'void SpriteContext::Draw() {\n', 'void SpriteContext::Draw() {\n    if (rope_draw(this)) return;\n', 1),
    ('sprite_lookup.cc', '    if (!commonSprites) return 0;\n    return FindCommon(commonSprites, id);\n',
     '    return rope_sprite(id, commonSprites ? FindCommon(commonSprites, id) : 0);\n', 1),
]
