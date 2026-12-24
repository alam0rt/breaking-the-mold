# Records

Counts what happens in each stage: time (without pauses), deaths, jumps, bounces, hurts,
clayballs, enemies beaten, shots, secrets and distance. `records = 0` turns it off.

- A visit goes on through deaths, and ends when the stage is finished or given up. It is then
  added to the stage's totals.
- When a stage is finished, a page shows time, deaths, clayballs and enemies, and the best time and
  fewest deaths so far. Any button goes on; time stands still. `records_page = 0` leaves it out.
  Level Select shows the best of each part.
- The best ones are kept apart by what changes the game: modern feel with its weight and double
  jump, better enemies, a changed stage (`EvilMod.rule`). If that changes on the way, or a cheat code
  is used, the visit only counts for the totals. Leaving for another level is not finishing.
- Clayballs have no best: after a death they can be picked up again, and are counted again.
- After the results that follow the last level, a page shows the same for the whole game, with the
  score. The counts go along with the saved game, and what was played after saving and then lost
  counts too. Only a game played from its first level is kept and compared. New Game shows the best.
- It is in `skullmonkeys.records`, beside the settings, as text. It is written when a stage
  ends and when the game is closed, so a crash loses the present visit at most. A file of a
  later version is left alone.
- Not in demos, the menus and the pages with results. In tests only with `PORT_RECORDS=<file>`.
- It changes nothing in the game: it listens to `evil-engine/include/events.h`.
- In the levels with a vehicle only time, distance, deaths and pickups are counted.
