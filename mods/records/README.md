# Records

Counts what happens in each stage: time (without pauses), deaths, jumps, bounces, hurts,
clayballs, enemies beaten, shots, secrets and distance. `records = 0` turns it off.

- A visit goes on through deaths, and ends when the stage is finished or given up. It is then
  added to the stage's totals. The quickest finished visit is kept, with all its counts.
- It is in `skullmonkeys.records`, beside the settings, as text. It is written when a stage
  ends and when the game is closed, so a crash loses the present visit at most. A file of a
  later version is left alone.
- Not in demos, the menus and the pages with results. In tests only with `PORT_RECORDS=<file>`.
- It changes nothing in the game: it listens to `evil-engine/include/events.h`.
- In the levels with a vehicle only time, distance, deaths and pickups are counted.
