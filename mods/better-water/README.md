# Better water

- **Reflections** (`better_water`): the game's flat upside-down pieces become a surface with
  waves. `include/water.h`, `pc/water_sim.c`, `game/water.cc`.
- **The canals** (`canal_water`, off until it is tuned): water where Klaymen swims with Finn; the game draws none there.
  `include/canal.h`, `pc/canal_sim.c`, `game/canal.cc`.
- **The lava lamp and the slime falls** (`smooth_bends`) bend without kinks.

## The canals

All canals of a level are one sheet of shallow water: a height and a current for each cell of
4 x 4 pixels. Slopes drive the current, the current carries the water, itself and the foam.
What one cell loses the next one gets, so the amount never changes, and walls let nothing
through: waves come back, meet and slosh.

Everything acts through the current. Finn takes the water around him with him, and his tail
throws it back; that is his wake. Clayballs, lives and mines go down the slopes and along with
the current, and drag on it themselves. Mines hang on a chain. What follows a path of its own
stays on it, and only stirs the water. `canal_push` = it moves Klaymen too.

The surface is drawn as a net of points in space, with the eye where it is for the walls.

Nothing of the movement is in the shader, which only adds light. So the same could run on
the console: whole numbers, cells of 16 pixels around the picture only, and shaded
half-transparent polygons instead of the net. Nobody has tried that.

`PORT_WATER=n` in tests: 1 reflections, 2 bends, 4 canals, 8 canals push Klaymen.
`PORT_TRACE_WATER=1` logs the amount of water, how rough it is, the time it takes and what floats.
