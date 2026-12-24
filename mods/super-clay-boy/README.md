# Super Clay Boy

`super = 1` in the settings, or F9 at any time, makes Klaymen move like Super Meat Boy.
It is for the levels on foot; Finn, Runn, Soar and Glide play as before, and so do demos.

- He runs at 5.5 pixels a frame instead of 4, and stops and turns almost at once, on the
  ground and in the air.
- He takes off as soon as jump is pressed. A held jump is as high as the original's; let go
  for a lower one. It also works up to 6 frames after running off an edge.
- Hold towards a wall in the air to slide down it, and press jump to leap off.
- The next try starts half a second after dying, at the last checkpoint. No life is lost.

The levels were not made for this: walls can be climbed that were meant to end the level.
The numbers are at the top of `game/super.cc`.
