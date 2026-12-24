# Clay physics

`clay_physics = 1` in the settings, or F4 while playing, makes clayballs things in the world
instead of points that hang in the air. It is for the levels on foot; in the others, and in
demos, they are as before. Balls that are already there when it is switched on change when they
are next made.

- Clay is a material, not balls: thousands of particles on a grid (MLS-MPM, `pc/clay_sim.c`). It
  gives a little, and beyond that keeps the shape it was pressed into. So it is squashed, smeared
  and torn, sticks to walls and to other clay, and piles up into lumps.
- The level's own balls hang where they always did, until fast clay or a blast knocks them loose.
- Touch clay to collect it, also a part of a lump. The counter is what you have, and goes on past
  100 (up to 999); what is less than a ball is kept for the next. Each new hundred is still an
  extra life, but not again for clay that was thrown and collected.
- Shoot throws a ball, as long as there are no green bullets, which go first. Hold it to go on
  throwing. Up throws high, down throws low.
- Enough fast clay against an enemy throws it back and then it goes down, and the blast throws the
  clay around it about. Bosses are hurt but stay where they are.
- Platforms carry clay, up, down and sideways.
- No clay is made or lost. It stays where it comes to rest, also when he dies; only what falls out
  of the level is gone.
- Clay at rest sleeps and costs next to nothing.
- They have all colours (`clay_colours = 0`: the original's).

A saved game keeps no more than 255 of them. The numbers are at the top of
`game/clay.cc` and `pc/clay_sim.c`.

For tests: `PORT_CLAY=n` starts with n balls, `PORT_CLAY_RAIN=n` lets n fall next to him, and
`PORT_TRACE_PLAYER=1` logs how much of the clay is awake and any change in how much clay there is in all.
