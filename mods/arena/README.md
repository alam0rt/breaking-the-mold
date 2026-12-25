# arena

SPACE ARENA, the last map in Custom Game: the Skullmonkey Gate's stones, adrift among the stars. It
is a place to play around in, with the game's things and enemies, or with the level editor (F8).

- **Nothing is stored here.** The map is put together in memory from pictures on the player's own
  disc each time it is opened (`pc/arena_stage.c`): stones and statues from the Gate, stars and
  nebulae made of the Universe Enema's effects, moons cut from the Gate's wall.
- **Three lava lamps** with wax that melts together and comes apart. It is drawn anew while playing,
  one lamp per step.
- **The sky is dark on purpose.** A star burst (the Universe Enema's shock) comes every 5 to 12
  seconds, a comet every 18 to 42. How often is set in `Sky` in `game/arena.cc`.
- **Less gravity**, in the air only: jumps are as quick to start, but higher and longer.
- **Sound** is muffled and echoes (`pc/arena_pc.c`), by the hook `sound` of evil-engine. The music is
  that of the 1970's.
- It needs more sprite memory than the console has, and asks evil-engine for it
  (`mods/evil-engine/include/memory.h`).
- A run here never counts as an official one.

`PORT_LEVEL=31` starts it directly. Changes made with the editor are kept as for any other level, in
`ARNA-1.txt`.

Another map can be added in the same way: `own_stage_add` (level-editor, `own_stage.h`; `stage_make.h` has the tools) for its files and
`title_add_level` (title-menu, `title.h`) for its row in the list.
