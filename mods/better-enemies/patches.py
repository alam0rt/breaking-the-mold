"""Changes to the game's code (src/cxx), see include/better_enemies.h. All do nothing when it is off."""
HEADERS = ['better_enemies.h']
PATCHES = [
    # TimedShot::Move and BadDog::Chase.
    ('shots.cc', 'if (Abs(o) < Abs(d)) d = -o;', 'if (Abs(o) < Abs(d)) d = better_enemies_way(o, better_enemies_wanted() && !g_pGameState->demo);', 2),
]
