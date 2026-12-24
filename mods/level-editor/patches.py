"""The editor's stage instead of the one on the disc, and which sprite an object looks up.
"""
HEADERS = ['stage_hook.h']
PATCHES = [
    ('level_data.cc', '        case 700: demo = data; demoSize = size; break;\n        }\n    }\n}',
     '        case 700: demo = data; demoSize = size; break;\n        }\n    }\n    port_stage_loaded(this);\n}', 1),
    ('entity.cc', 'void Entity::SetSprite(u32 sprite, u16 flags) {\n', 'extern "C" u32 g_lastSprite;\nvoid Entity::SetSprite(u32 sprite, u16 flags) {\n    if (!g_lastSprite) g_lastSprite = sprite;\n', 1),
    ('sprite_ref.cc', 's32 SpriteRef::Load(u32 id) {\n', 'extern "C" u32 g_lastSprite;\ns32 SpriteRef::Load(u32 id) {\n    if (!g_lastSprite) g_lastSprite = id;\n', 1),
]
