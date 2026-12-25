"""The editor's stage instead of the one on the disc, and which sprite an object looks up.
"""
HEADERS = ['stage_hook.h', 'own_stage.h']
PATCHES = [
    ('level_data.cc', '        case 700: demo = data; demoSize = size; break;\n        }\n    }\n}',
     '        case 700: demo = data; demoSize = size; break;\n        }\n    }\n    port_stage_loaded(this);\n}', 1),
    ('entity.cc', 'void Entity::SetSprite(u32 sprite, u16 flags) {\n', 'extern "C" u32 g_lastSprite;\nvoid Entity::SetSprite(u32 sprite, u16 flags) {\n    if (!g_lastSprite) g_lastSprite = sprite;\n', 1),
    ('sprite_ref.cc', 's32 SpriteRef::Load(u32 id) {\n', 'extern "C" u32 g_lastSprite;\ns32 SpriteRef::Load(u32 id) {\n    if (!g_lastSprite) g_lastSprite = id;\n', 1),
    # Maps that are not on the disc: include/own_stage.h.
    ('level_data.cc', 'void LevelData::SeekLevel(u8 level, u8 oneBack, u8 withMovie) {\n',
     'void LevelData::SeekLevel(u8 level, u8 oneBack, u8 withMovie) {\n    own_seek(&level, &oneBack, &withMovie);\n', 1),
    ('level_data.cc', 'if (header->stepKind[step] == STEP_LEVEL) return header->levels[header->stepArg[step]].index;',
     'if (header->stepKind[step] == STEP_LEVEL) return own_level(header->levels[header->stepArg[step]].index);', 1),
    ('level_data.cc', '    if (header->stepKind[step] != STEP_LEVEL) return 0;\n    return header->levels[header->stepArg[step]].id;',
     '    if (header->stepKind[step] != STEP_LEVEL) return 0;\n    return own_id(header->levels[header->stepArg[step]].index, header->levels[header->stepArg[step]].id);', 1),
    # Before the editor's own, which may change it further.
    ('level_data.cc', '    port_stage_loaded(this);\n', '    own_loaded(this);\n    port_stage_loaded(this);\n', 1),
    ('world.cc', '}\nvoid World::LoadTileKinds() {\n', '    own_begun();\n}\nvoid World::LoadTileKinds() {\n', 1),
    ('sound.cc', '    s32 n = stage - 1;\n    if (level < 26', '    own_song(&level, &stage);\n    s32 n = stage - 1;\n    if (level < 26', 1),
]
