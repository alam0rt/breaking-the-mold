# Replays

Every run through a stage is recorded as the buttons that were pressed. The quickest one of each stage
is kept, next to its time in `skullmonkeys.records`: choose it in the Hall of Records to watch it.
`replays = 0` turns it off.

- The game does the same again from the same start with the same buttons. The start is what Klaymen
  had, the seed of the random numbers, the settings of the mods, and how much of the level is shown.
  All of that is in the file (`include/replay.h`), and changes on the way too.
- The settings of the recording count while it is shown; the player's own come back after it. A
  window smaller than the recorded view shows less, a larger one no more.
- Pauses are left out. Start pauses a replay, for the menu.
- Every 50 steps the file has three check sums of the game: Klaymen, the other things, and chance.
  If they differ while it is shown, the game says so: it was recorded by another version.
- A run with a cheat code is not kept: codes are not in the buttons.
- Nothing is counted while one is shown (`EvilEvent.watched`), and nothing saved.
- Files are in `replays/` beside the settings, `LEVEL-STAGE-RULES.replay`, as text, about 40 KB for a minute.
- F5 starts a stage once more, from exactly the same start, chance included. Only in a custom
  game: in the others a lost life would come back.

## Ghost

`ghost = 1`: the quickest run under the same rules is there too, pale, and a line at the top says how
far he is ahead of it or behind, by when it was at the same place. How Klaymen looked in each step is in
the file, and is drawn over the finished picture. So the ghost touches nothing and nothing is
different with it. It is in front of everything, and only Klaymen: no shots, no Phart Head.
A test takes `PORT_GHOST=<file>`.

## What a mod has to do

Nothing, as long as it goes by the state of the game, the pad and its settings (with `.play`). Not by
the clock, by what is drawn, or by what it remembers of the stage before. `rand()` is the game's: what
draws from it for looks alone changes the game, though it does so again in a replay.
What decides by the size of the picture uses `g_playMargin` and its two companions (`port/include/view.h`).

## Tests

`PORT_RECORD=<file>` writes the run when it ends, `PORT_REPLAY=<file>` plays one and logs whether
it was the same. `tools/check_replays.py` does both for many levels.
