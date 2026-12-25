# Title menu
The title page is a menu over a camera ride through the levels, without enemies or pickups; it
starts at the Monkey Shrines. The chosen level is shown while you browse Level Select, where every
level is open. The view distance of `wide-view` counts here too: the Monkey Shrines are no higher than
the original's picture, so from further back the ride goes through SNO, Science Center and Skullmonkey
Gate. New Game starts at Science Center, as the original's does. Load Game lists
the saves, newest first. With `passwords = 1` Level Select ends with Enter Password, which uses
the original's page. `menu = 0` in the settings brings the original title page back.

The skull in the logo screeches every few seconds. The dancing figure marks the current choice,
and the small dots mark the other choices. The sound follows the Effects setting.

Pausing in a level (Escape, or Start on a controller) opens the same menu over it: Resume, Load
Game, Level Select, Options, Main Menu and Quit Game. The last two have to be chosen twice, because
the level is not saved. The counters are shown and the cheat codes work as in the original's pause
menu, which `menu = 0` brings back.

- Options changes most settings while you watch. Help lines name your own keys, or the buttons
  of the controller if one is plugged in. Escape goes back; Delete erases a saved game.
- By default the menu uses the pen lettering cut from the disc (`menu_font = 0`).
  Turn on Plain Letters (`menu_font = 1`) for the debug menu font. French and German
  discs use plain letters because their pages have different text.
- `menu_song` is what it plays: the title song, the shown level's own, or another of the game's.

Code: `include/title.h` says what is where. For tests, `PORT_MENU=1` shows the menu in scripted
runs, `PORT_TITLE_SCENE=level,stage,x,y,dx,dy` chooses the view, `PORT_TITLE_BARE=1` leaves out the menu
and `PORT_PAD_NAMES=1` pretends that a controller is there.
