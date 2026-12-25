# Title menu
The title page is a menu over a camera ride through the levels, without enemies or pickups; it
starts at the Monkey Shrines. The view distance of `wide-view` counts here too: the Monkey Shrines are
no higher than the original's picture, so from further back the ride goes through SNO, Science Center
and Skullmonkey Gate. `menu = 0` in the settings brings the original title page back.

- **New Game** asks what it is to be. ReSkullpted has everything that makes the picture and the camera
  better, and boxes for what changes the play: modern feel, double jump, better enemies, water in
  the canals. Klassic is the game as on the PlayStation. The choice stays with that game and is in its
  saves (`evil-engine/include/play.h`); games saved before there was this go on with the settings as
  they are. It starts at Science Center, as the original's does. With `passwords = 1` the page ends with
  Enter Password.
- **Load Game** lists the saves, newest first.
- **Custom Game** is any part of any level by itself, with every mod on or off. The level is shown
  behind the list, with its loading picture. These settings are the ones in the settings file, so
  they are still there the next time; Reset All makes them as new. Lives do not run out. At the end
  there is Play Again, Next Part and Change Map.
- **Hall of Records** (`mods/records`) has the best of each part and kind of game, and finished whole
  games. Left and right choose the kind.

The skull in the logo screeches every few seconds. The dancing figure marks the current choice,
and the small dots mark the other choices. The sound follows the Effects setting.

Pausing in a level (Escape, or Start on a controller) opens the same menu over it: Resume, Load
Game, Custom Game, Options, Main Menu and Quit Game. Within a ReSkullpted or Klassic game there is no
Custom Game, and what belongs to the choice cannot be changed. The last two have to be chosen twice, because
the level is not saved. The counters are shown and the cheat codes work as in the original's pause
menu, which `menu = 0` brings back.

- Options changes most settings while you watch. Help lines name your own keys, or the buttons
  of the controller if one is plugged in. Escape goes back; Delete erases a saved game.
- By default the menu uses the pen lettering cut from the disc (`menu_font = 0`).
  Turn on Plain Letters (`menu_font = 1`) for the debug menu font. French and German
  discs use plain letters because their pages have different text.
- `ui_size` (UI Size, under UI in Options) is how large the menus are: window pixels to one of a
  letter, as many as fit. 0 is the size text usually has: 1 on an ordinary display (2 with plain
  letters), more on one with more pixels to the inch.
- `menu_song` is what it plays: the title song, the shown level's own, or another of the game's.

Code: `include/title.h` says what is where. For tests, `PORT_MENU=1` shows the menu in scripted
runs, `PORT_TITLE_SCENE=level,stage,x,y,dx,dy` chooses the view, `PORT_TITLE_BARE=1` leaves out the menu
and `PORT_PAD_NAMES=1` pretends that a controller is there.
