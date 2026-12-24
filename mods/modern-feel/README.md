# Modern feel

`modern_feel = 1` in the settings, or F9 at any time, makes Klaymen move like in a modern
platformer. It is for the levels on foot; Finn, Runn, Soar and Glide play as before, and so
do demos.

- He speeds up and turns quickly, on the ground and in the air, and keeps his speed when he jumps.
- He takes off as soon as jump is pressed. Let go early for a lower jump.
- He hangs for a moment at the top while jump is held, and comes down faster.
- Jump still works up to 6 frames after running off an edge, and up to 6 before landing.
- Jump in the air for a second, slightly lower one, with the roll of the second bounce in a
  row, the shout of the third, and a puff of dust. Landing, a pole or bouncing off something
  gives it back. Pressed right as he bounces off an enemy, jump makes that bounce higher, as in the
  original; from then on it is the double jump. `double_jump = 0` turns it off.
- He has weight (`weight = 0`, 1 or 2; 1 is the default). He starts and jumps as quickly as ever, but
  slides to a stop, skids round when he turns, and keeps his speed in the air and through a landing.
  He falls faster, a landing presses him together and pushes the camera down, and a hard one costs
  some speed. Let go near an edge and he stops at it. On moving platforms he does not slide.
- He slips past a corner instead of hitting his head on the last few pixels of it.

The top speeds on the ground and the full height of a jump are the original's, so the levels
work as they were made; only the double jump reaches places that were not meant to be. Lives, bouncing off enemies, poles and the parachute are untouched.
The numbers are at the top of `game/feel.cc`.
