"""A tour of the levels instead of the title page, and the same menu in a level, see include/title.h.
"""
HEADERS = ['title.h']
PATCHES = [
    ('gamestate.cc', 'u8 GameState::StartLevel(u8 stage) {\n    StopAllSPUVoices();\n    StopCDStreaming();',
     'u8 GameState::StartLevel(u8 stage) {\n    stage = port_title_start(stage);\n    StopAllSPUVoices();\n    port_title_stop_song();', 1),
    ('gamestate.cc', '        level.LoadLevel(buffer);', '        stage = port_title_find(stage);\n        level.LoadLevel(buffer);', 1),
    ('gamestate.cc', 'StartCDAudioForLevel(level.Level(), level.Stage());', 'port_title_song(level.Level(), level.Stage());', 1),
    ('gamestate.cc', 'StartCDAudioForLevel(this->level.Level(), this->level.Stage());',
     'port_title_song(this->level.Level(), this->level.Stage());', 1),
    # Pausing in a level: the same menu, over the level.
    ('gamestate.cc', '    hud->PauseOn();\n', '    hud->PauseOn();\n    port_title_pause();\n', 1),
    ('gamestate.cc', '    if (pauseTimer) {\n        if (--pauseTimer == 0 && unpauseAtZero) Unpause();',
     '    if (paused && port_title_paused()) {\n    } else if (pauseTimer) {\n        if (--pauseTimer == 0 && unpauseAtZero) Unpause();', 1),
    ('gamestate.cc', '    Entity *e;\n    if (level.Flags() & LEVEL_FINN) {',
     '    Entity *e;\n    if (g_titleTouring) {\n        e = (Entity *)port_title_make_player(this);\n        player = e;\n'
     '    } else if (level.Flags() & LEVEL_FINN) {', 1),
    ('gamestate.cc', 'if (level.Level()) hud->Send(', 'if (level.Level() && !g_titleTouring) hud->Send(', 1),
    ('world.cc', '&& d->type < makerCount) {', '&& d->type < makerCount && !port_title_leaves_out(d->type)) {', 1),
    ('sound.cc', '    if (muted && !force) return -1;', '    if ((muted && !force) || port_title_hush(force)) return -1;', 1),
]
