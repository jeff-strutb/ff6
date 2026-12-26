# Final Fantasy VI Remastered

The whole of *Final Fantasy VI* as a native game for Mac, Windows, Linux, Steam
Deck, iPhone, iPad and Android. It is ordinary typed C, written from this
repository's bit-exact decompilation, on the
[nativeshvc](https://github.com/jeff-strutb/nativeshvc) engine. There is no
emulator in it.

| ![Two wolves and the party on a plain that fills the wide picture](../docs/ff6/native/shots/wide-battle.png) | ![Terra among the houses and cliffs of Narshe](../docs/ff6/native/shots/wide-narshe.png) |
|---|---|

## Features

### The original, restored

- **Rebuilt from a bit-exact decompilation.** The game follows the original's
  own code, routine by routine.
- **433 old bugs fixed.** Evasion works, Vanish and Doom no longer beats
  everything, and Sketch no longer wrecks the game.
  [Every fix is listed](../docs/ff6/native/ORIGINAL_BUGS.md).
- **The original art, uncensored.** What was covered up or changed for America
  is back as it was drawn, in both languages.
- **The original sound.** The game plays its music and effects itself, by the
  rules of the original's sound program and from its own samples.
- **English and Japanese in one game.** Switch on the pause screen whenever you
  like, even in a dialogue or a battle.

### Picture

- **True widescreen.** A wider window shows more of the towns, the world and the
  battlefield. Nothing is stretched, and what fills the sides is the game's own
  art. At 4:3 the picture is the original's
  ([how each screen does it](../docs/ff6/native/WIDE_VIEW.md)).
- **Taller windows too,** down to 8:7, with more to see above and below.
- **A sharp world map.** The ground under the airship is drawn at your screen's
  own resolution.

### Play

- **Dash from the start.** Hold Cancel to move twice as fast in towns and
  dungeons. No Sprint Shoes needed.
- **Quick save anywhere,** in a battle or in the middle of a scene, and go on
  from the very same frame.
- **Including runahead for instant gameplay.** The one to three frames that the
  original took to show an answer are gone (not on Windows yet).
- **No waiting for the console.** Work that the original had to spread over
  several frames is done at once.
- **A pause screen** that stops the game anywhere, made of the game's own
  windows.
- **Save after the ending** and carry on from the airship, before the last
  tower.

### Controls

- **Keyboard and controllers,** for one player or two, with every button yours to
  change.
- **Touch controls made for phones and tablets.** Touch the menus, commands and
  enemies themselves, drag to rearrange, swipe between members, and pick a Blitz
  by name. The buttons show the game's own pictures: whoever leads, whoever you
  face, the airship, the light of a save point.
- **Names typed on your keyboard,** or on your phone's own.

### Bonus content

With your own ROMs of *Final Fantasy VI Advance* the game also has what that
version added:

- **Four more espers:** Leviathan, Cactuar, Gilgamesh and Diabolos
- **The Dragon's Den,** with the Kaiser Dragon at its end
- **The Soul Shrine,** 128 battles in a row
- **Three spells,** Flood, Valor and Gravija, and fifteen new weapons and other
  gear

### The movies

With your own disc of the PlayStation version, a build from source also has its two
movies: the opening before the title and the ending after THE END. They are
played from the disc's own data by the game's own decoder, in full width and
drawn larger and cleaner for a modern screen as they play.

## Getting it

No game data is included. [Final Fantasy VI Builder](../builder/README.md) makes
the game from your own ROMs, on Mac, Windows or Linux, with nothing else to
install. To build it from source, see
[the main README](../README.md#building-it-from-source).

The game is new, and much of it has not been played through yet:
[what is still untested](../README.md#not-done).
[PLAN.md](../docs/ff6/native/PLAN.md) has the design, the controls and every
feature in detail.
