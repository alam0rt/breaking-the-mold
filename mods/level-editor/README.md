# Level editor

F8 opens the stage you are in, where you are. The game waits meanwhile.

| | |
|---|---|
| 1 Tiles | Left paints, right (or a right-drag for a block) picks up. Drag over the tiles at the side for a block too. "+Ground" copies the ground with the tiles. |
| 2 Ground | What can be stood on, walls, pits, poles and what hurts. Left paints, right picks up. |
| 3 Things | Enemies, platforms, pickups and sounds. Choose one at the side and click to add it. Drag to move, Del, Ctrl+D copies. |
| 4 Zones | Exits, wind, camera, secrets and the player's colour. Drag; the yellow corner changes the size. |
| 5 Start | Where the stage starts. |
| Wheel, middle-drag, arrows or WASD | Zoom and move. |
| G, H, L, E | Show the ground, the things, a grid; erase. |
| Ctrl+Z, Ctrl+Y, Ctrl+S | Undo, redo, save. |
| F5 / F6 | Play from the mouse / from the start of the stage. |
| F8, Esc | Back to the game, with the changes. |

The numbers at the side change with - and + or the wheel: Shift by 10, Ctrl by 100.

Ctrl+S writes `stages/PHRO-1.txt` beside the settings. It is text and says only what is different
from the disc, so it holds none of the game's art and can be shared. The port uses it
whenever that stage is loaded; delete it for the original. Changes that were not saved when the
program ended are in `PHRO-1.unsaved.txt`.

It cannot draw new tiles, make a stage bigger or change paths. A new thing that follows a path
or belongs to a switch copies its number from one already in the stage.
