# atmosphere

FREE FALL, the last map in Custom Game: so high that its top is in space. Klaymen starts there, past
the moon, turning over slowly; glows where the air begins; drops through the clouds; and lands hard
among the towers of YNT at night. It takes about 24 seconds, and he can be steered all the way.

- **Nothing is stored here.** The map is put together in memory from the player's own disc
  (`pc/atmosphere_stage.c`): Soar Head's moon, Monk Rushmore's clouds, the ground and towers of
  YNT Weeds. The sky, the stars and the streaks of air are drawn there.
- **What is at which height** is in `include/atmosphere.h`. The map, the speed of the fall, the fire
  and the sound all go by it, so a height is changed in one place.
- Far things are on layers that move by less than the camera. `row_when(y, scroll)` says where on its
  layer a thing has to be so that he passes it at height y.
- **Speed**: a quarter of his weight in space, then up to 9.4 pixels a step; the camera can do 10.
- **Sound**: muffled and with an echo in space (`muffle` of evil-engine), clear below. The wind and the
  rumble of the fire are made in `pc/atmosphere_pc.c`.
- A run here never counts as an official one.

`PORT_LEVEL=30` starts it directly; with `PORT_FAST=1` a test of the whole fall takes a second or two.
Changes made with the editor are kept in `FALL-1.txt`.
