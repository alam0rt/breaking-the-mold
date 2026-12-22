# Functions nothing calls

A scan of the whole ROM (direct calls, address loads, data pointers) finds that 320 of the
1,898 game functions are never reached. PSY-Q library code is not counted.

## Nearly all are leftovers of inlining

`-O3` inlines a small function into its callers and still emits a copy. 215 of the 320 are
64 bytes or less, and most are the classes' own getters and setters. They are useful: they
show which fields a class exposed, and with which types.

- **GameState** has 36 in a row at `8002576C`, now in `src/blb.c`. They cover the camera,
  its limits, the player, the spawn point, the frame counter and the layer tints. Two of
  them only store 20 or 29 in the screen-shake countdown (`+0x11A`).
- **Tile layers** have three equal sets at `800200E8`, one per layer class. They were named
  as `Entity` callbacks and markers. `InitLayersAndTileState` shows what they are: scroll
  factors, auto-scroll speeds and reverse flags, copied from the level's `LayerEntry`.
- **SetGameStateInput** (`80081C34`) was called `SetPlayerVehicleSpeed`. It hands a
  controller to the player and the HUD.

## Features that were probably removed

These helpers are used only by a constructor that is itself never used, so no inlined copy
can explain them:

| Unused constructor | Its helpers | What it does |
|---|---|---|
| `InitCLUTColorLerpEffect` `80019F88` | `CLUTColorLerpTickCallback` | Cycles a palette through a list of colours, blending between them |
| `InitHomingProjectileEntity` `80052278` | `EntityTickWithAutoDestroy`, `ProjectileApplyVelocity` | A shot that destroys itself |
| `EntityBroadcastBoxCollision` `8001B508` | `BroadcastBoxCollision` | Sends an event to everything inside a box |
| `EntityBroadcastPointCollision` `8001B72C` | `BroadcastPointCollision` | The same for a point |

`LineSegmentIntersectsRect` (`8003A394`) and `LoadLevelByWorldIndex` / `LoadLevelByWorldId`
(`8007A880`, `8007A90C`) are also unused and too large to be accessors. Whether they were
inlined somewhere has not been settled.

## Not unused after all

The Swirly Q, Hamster and Clayball spawners looked dead because each had been cut in two.
`SpawnPathDecor1Entity`, `SpawnPathDecor2Entity` and `SpawnRandomColorDecorEntity` were the
second halves of `EntityType070_SwirlyQ_Init`, `EntityType081_Hamster_Init` and
`EntityType007_Clayball_Init`.

## Full-screen rectangles

The 16 bytes of `.sdata` at `800A5D10` are two pointers to ready-made `POLY_F4` packets at
`8009C270` (white) and `8009C2A8` (black), both 320 x 256. The death and boss effects use the
white one. Only the Universe Enema uses the black one, together with the white. They sit
between the shots `END2` and the first `Player` constant, so they probably belong to
the player file.
