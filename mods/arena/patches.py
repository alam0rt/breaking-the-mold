"""The arena instead of the first part of the Gate, see include/arena.h. Nothing changes elsewhere."""
HEADERS = ['arena.h']
PATCHES = [
    ('level_data.cc', 'void LevelData::SeekLevel(u8 level, u8 oneBack, u8 withMovie) {\n',
     'void LevelData::SeekLevel(u8 level, u8 oneBack, u8 withMovie) {\n    arena_seek(&level, &oneBack, &withMovie);\n', 1),
    ('level_data.cc', 'if (header->stepKind[step] == STEP_LEVEL) return header->levels[header->stepArg[step]].index;',
     'if (header->stepKind[step] == STEP_LEVEL) return arena_level(header->levels[header->stepArg[step]].index);', 1),
    ('level_data.cc', '    if (header->stepKind[step] != STEP_LEVEL) return 0;\n    return header->levels[header->stepArg[step]].id;',
     '    if (header->stepKind[step] != STEP_LEVEL) return 0;\n    return arena_id(header->levels[header->stepArg[step]].index, header->levels[header->stepArg[step]].id);', 1),
    # Before the level editor's own, which may change it further.
    ('level_data.cc', '    port_stage_loaded(this);\n', '    arena_loaded(this);\n    port_stage_loaded(this);\n', 1),
    ('world.cc', '}\nvoid World::LoadTileKinds() {\n', '    arena_layers(this);\n}\nvoid World::LoadTileKinds() {\n', 1),
    ('player.cc', '        fy += velY;\n    } else {\n        fy += driftY << 16;\n', '        velY = arena_fall(velY);\n        fy += velY;\n    } else {\n        fy += driftY << 16;\n', 1),
    # The song of the 1970's.
    ('sound.cc', '    s32 n = stage - 1;\n    if (level < 26', '    if (level == ARENA_LEVEL) { level = 17; stage = 1; }\n    s32 n = stage - 1;\n    if (level < 26', 1),
]
