"""Where a step begins and ends, see include/replay.h."""
HEADERS = ['replay.h']
PATCHES = [
    ('gamestate.cc', 'u8 GameState::LoadLevel(u8 stage) {\n', 'u8 GameState::LoadLevel(u8 stage) {\n    replay_load();\n', 1),
    ('gamestate.cc', '    if (evil_holds()) return;\n', '    if (evil_holds()) return;\n    replay_tick();\n', 1),
    ('gamestate.cc', '    if (!frozen && !paused) evil_happened(EVIL_STEP, 0, 0);\n',
     '    if (!frozen && !paused) evil_happened(EVIL_STEP, 0, 0);\n    if (!frozen && !paused) replay_stepped();\n', 1),
    ('gamestate.cc', 'void GameState::Pause() {\n', 'void GameState::Pause() {\n    replay_pause(1);\n', 1),
    ('gamestate.cc', '    frame = pausedFrame;\n', '    frame = pausedFrame;\n    replay_pause(0);\n', 1),
]
