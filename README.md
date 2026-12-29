# Final Fantasy VI: bit-exact decompilation

**Started and completed December 21, 2026:** every routine the code map finds
in *Final Fantasy III* (US, Rev 1), in *Final Fantasy VI* (Japan) and in the
sound driver they share is filed as assembly and typed C. M1 and M2 stand at
100%. One C and one assembly tree build both versions. The native game,
**Final Fantasy VI Remastered**, is built on nativeshvc and has both versions
in one, in English and in Japanese; it is new, and most of it has not been
played yet ([below](#the-native-game-final-fantasy-vi-remastered)). The game
is decompiled twice, to one standard:

| | Decompilation | Exact when |
|---|---|---|
| **ASM** | symbolic, commented 65816 and SPC700 assembly | it reassembles to the original: both ROMs rebuilt with 0 differing bytes |
| **C** | readable C per routine, documented, over named RAM and typed records | it does exactly what the assembly does |

It is done when every routine of the original's code is decompiled to
both, code nothing reaches included ([the standard](docs/ff6/STANDARD.md)).

**Maintainer:** Jeffrey Wilbur, Strut B, LLC\
**Contact:** [retro@strutb.com](mailto:retro@strutb.com)

## License, and no claim to the game

**I claim no ownership whatsoever of the decompiled source code.**
*Final Fantasy VI*, its code and its assets belong to its rights holders.
The assembly and C in this repository are a reconstruction of their work,
recovered so that they rebuild the original bytes. It is not mine to own,
license or give away, and nothing here says otherwise. No game data ships
in this repository: every build starts from your own copies of the ROMs.

This project exists for preservation and for love of this game, so that
the game Square made for the Super NES in 1994 can still be read, studied,
built and played long after the cartridges and hardware it shipped on are
gone.

The work that is my own (the tools) is dedicated to the public domain under
[CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/).
Anyone may use it for any purpose, with no permission or credit needed.

**Why CC0.** A preservation project should claim as little as possible.
CC0 asserts nothing over the reconstructed game, and it gives everything
that is mine to the public domain, with a fallback licence for countries
where copyright cannot be waived outright. That fallback is why CC0 was
chosen over the Unlicense, which has the same intent but no fallback.

Two small parts of the native game's movie player come from others' work under
the MIT license, with their notices in the files: the numbers of the small net
that draws the movies larger (`native/ff6/src/movie/movie_net_weights.h`), which
began as [ArtCNN](https://github.com/Artoriuz/ArtCNN) by João Chrisóstomo and
were taught on from there by the example of
[Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN), and the method of AMD's
FidelityFX Super Resolution 1.0 (`native/ff6/shaders/movie.shade`).

## The native game: Final Fantasy VI Remastered

`native/ff6` is the whole game on
[nativeshvc](https://github.com/jeff-strutb/nativeshvc), a native engine for
SNES games: field, events, world map, battles, menus, cutscenes, ending and
sound, as ordinary typed C written from the certified decompilation. It is
one game in two languages: *Final Fantasy III* (US, Rev 1) and *Final Fantasy
VI* (Japan), changed from one to the other on the pause screen.
Each `update` is one 60 Hz frame of the original's work; `draw` describes the
picture from the game's state. The game's C reaches the engine only through
its calls (`nshvc_*`): no processor instructions run, there is no imitated
video, sound chip or bus, and no console format is read while the game runs,
but for the PlayStation version's two movies, which have a decoder here.
The design is in [docs/ff6/native/PLAN.md](docs/ff6/native/PLAN.md).

| ![The title and its emblem over storm clouds](docs/ff6/native/shots/title-jp.png)<br>The title, *Final Fantasy VI* as in Japan, in both languages | ![Three suits of Magitek armour on a snowy cliff above Narshe](docs/ff6/native/shots/cliff.png)<br>The opening: Magitek armour on the cliffs above Narshe |
|---|---|
| ![Two guards stop the party in the streets of Narshe](docs/ff6/native/shots/narshe.png)<br>The guards in the streets of Narshe | ![A red Fire Beam strikes a guard in the US version](docs/ff6/native/shots/battle-us.png)<br>The first battle: Fire Beam |
| ![The same battle in the Japanese version](docs/ff6/native/shots/battle-jp.png)<br>The same battle in the Japanese version | ![The airship over a coast, with the map in the corner](docs/ff6/native/shots/airship.png)<br>The airship over the World of Balance |
| ![The main menu with Terra, Locke, Edgar and Sabin](docs/ff6/native/shots/menu.png)<br>The main menu |  |

*Pictures the native game drew at 1024 x 768 on Metal, run without a window on
December 22, 2026. The first five are from the game played from power on; the
airship and the menu were started at their scene by a test entry to the same code.*

The window's shape sets how much of the game is seen. These are 16:9, and the
last is 21:9:

| ![Two wolves and the party on a plain that fills the wide picture](docs/ff6/native/shots/wide-battle.png)<br>A battle, its background going on at both sides | ![Terra among the houses and cliffs of Narshe](docs/ff6/native/shots/wide-narshe.png)<br>Narshe, with more of the town in view |
|---|---|
| ![Terra on the world map between mountains and the sea](docs/ff6/native/shots/wide-world.png)<br>On foot in the World of Balance | ![The airship flying toward the horizon](docs/ff6/native/shots/wide-airship.png)<br>The airship |

![The airship turning, on a very wide picture](docs/ff6/native/shots/ultrawide-airship.png)

*Drawn the same way from the US version, each started at its scene by the test entry.*

### What it adds

- **The original's bugs are fixed.** All 433 that were found: evasion counts
  against blows, Vanish no longer opens the way for a deadly spell, a failed
  Sketch draws nothing out of nowhere. Each is listed with what the original
  did and what happens now, beside the oddities left alone because they may
  have been meant ([ORIGINAL_BUGS.md](docs/ff6/native/ORIGINAL_BUGS.md)). The
  decompilation keeps every one of them, because it is exact.
- **The world map at the window's resolution.** The ground under the airship
  is drawn at the window's own pixels, not at 256 x 224.
- **A picture of the window's shape.** At 4:3 it is the original's; a wider
  or a taller window shows more of the maps, the world and the battlefield, not
  stretched and with no new art. The title, the opening, the menus, the rides
  and the ending fill it too
  ([WIDE_VIEW.md](docs/ff6/native/WIDE_VIEW.md)).
- **Buttons answered sooner.** The original shows an answer one to three frames
  after it has worked it out. The picture here is of the game run ahead by
  just that much, 3 frames in a battle and 1 on the maps, and the game itself
  is unchanged by it ([PLAN.md](docs/ff6/native/PLAN.md), section 2).
- **No waiting for the console.** Work the original spread over frames only
  because it could not send or unpack it in one is done at once.
- **The art as it was drawn.** What was censored in America is the Japanese
  version's in both languages: Siren, Starlet, Chadarnook, the Goddess, the last
  battle's figures and a few other enemies, and the signs that say PUB, not CAFE
  ([PLAN.md](docs/ff6/native/PLAN.md), section 9).
- **English and Japanese in one game.** The pause screen changes the language
  while the game is played, in a dialogue, a menu or a battle too, and the game
  goes on where it was. Each character has a name in each language, and one you
  give stays with the language you gave it in
  ([PLAN.md](docs/ff6/native/PLAN.md), section 9).
- **The bonus content of the Game Boy Advance version**, when you supply that
  version's two ROMs as well ([below](#reference-roms-you-supply-not-tracked-in-git)):
  the Dragon's Den, the Soul Shrine, the espers Leviathan, Cactuar, Diabolos and
  Gilgamesh with what leads to them, the spells Flood, Valor and Gravija, and
  fifteen new weapons and other gear, in each language with that version's own
  words ([PLAN.md](docs/ff6/native/PLAN.md), section 10).
- **The movies of the PlayStation version**, when you supply that version's disc
  as well ([below](#reference-roms-you-supply-not-tracked-in-git)): the opening
  before the title and the ending after THE END, as there. The game decodes them
  itself from the disc's own data, with nothing converted, and draws them larger
  and cleaner for a modern screen as they play, under a faint grain as of film
  ([PLAN.md](docs/ff6/native/PLAN.md), section 11).
- **Saving after the ending.** Behind THE END the game asks whether to save, and
  goes on from there on the airship, before the last tower.
- **Keyboard and controllers, for two players.** Each player has keys and a
  controller of his own, and the left stick works as the d-pad.
- **Dash instead of Sprint Shoes.** The party walks twice as fast on the maps
  while the cancel button is held (Z, the controller's right button, or Dash on
  a touch screen). The world map keeps its pace. The Sprint Shoes are gone from
  the shops, the chest and the messages that had them, and from older saved
  games.
- **A pause screen.** Escape, Return or the controller's menu button stops the
  game anywhere. There both players' controls can be changed, each named by what
  it does (on a phone or a tablet a controller's, while there is one), and the game switched between full screen and a window, taken back to
  the title or closed ([PLAN.md](docs/ff6/native/PLAN.md), section 8).
- **A quick save.** The pause screen keeps one, made anywhere, in a battle or in
  the middle of a scene too, and loading it goes on from that very frame. After
  a new build of the game only one made while the party walked free still loads.
  Before it is written over or loaded it is shown as the
  game's own save menu shows a saved game, with the party, levels, HP and MP,
  time, steps and money.
- **Touch controls.** On phones and tablets a stick moves the party, with a
  button for each thing that can be done just then: talk, dash, menu, save,
  board the airship. Talk and Open show over a person who has something to say and over a
  shut chest. A dialogue goes on with a touch or with the arrow that shows while
  it waits, and an answer is chosen by touching it. In the menus one touch does what is touched, a finger held down shows it
  first, lists are dragged, members and items are dragged to change places, a
  swipe goes to the next member, and Back, Done and the like stand beside the
  menu. In a battle commands, lists and whoever is aimed at are touched
  themselves, and Blitzes are chosen by name. The airship and the chocobo have
  the stick and buttons that say what they do. None is a button of a pad, and the
  messages that name one say what to touch instead.
  All of them are made of the game's own windows, letters and hand.
- **Phones and tablets on their side.** The game is always in landscape there.
  The narrowest picture is 8:7; a window narrower than that has black above and
  below it.
- **Names typed on a keyboard**, on a computer, a phone or a tablet, beside the
  game's own table of letters. A phone's own keyboard comes with the button Type.
- **A builder.** An app for macOS, Windows and Linux that makes the game from
  your own ROMs, with no developer tools
  ([below](#final-fantasy-vi-builder)).

### Not done

- **The change of language** has not been tried at all: the game with both
  languages in it builds, and has not been run.
- **The bonus content and saving after the ending** have not been played at
  all. The game with them builds, its data loads in both languages, and every
  new event script was followed through by a program for commands and messages that
  are not there; how it looks, sounds and plays has not been seen.
- **The movies:** every frame of both was unpacked, and a sample of them and of the
  sound compared with another decoder's. Parts of the opening have been seen on
  Windows, Linux, an Android emulator and an iPad simulator. Neither has been watched
  through, and the ending's has not been reached by playing.
- **Testing.** Before both languages were in one game each version had been
  played from power on through the opening and the first battle, won, and the
  airship and the main menu have been seen running. The rest of the game has
  not been played through, and most of the bug fixes have not been seen in
  play.
- **Wide windows, and those narrower than 4:3,** have been looked at only in still pictures: the
  title, the opening, a first battle, two menus, the world map, its rides and
  scenes, and the ending. Large spells, most dungeons and later story scenes
  have not been seen in them, nor has the Japanese version.
- **Sound**, its driver's rules as C over the game's own synthesizer, has been
  compared by measurement with the original's program for every song and effect
  ([sound.md](docs/ff6/native/areas/sound.md)), but not tested in play.
- **Run-ahead** has passed the engine's own check of it in the US version, from
  power on through the opening and into the first battle's menus: 18,115 updates
  compared, none different. The world map, the main menu and the Japanese
  version have not been checked, and it has not been seen in play.
- **Platforms:** built for macOS, Windows, Linux, iOS and Android, but run only
  on macOS (Metal) and, for a short while, an iPhone. The touch controls of most
  menus, of battles and of the rides, and the typing of names, have been tried
  only with replayed touches and keys on a pretended phone's screen. The
  phone's own keyboard and a real controller have not been tried.
- **Turning a phone or a tablet** has been compiled but not yet run, on a device or a
  simulator.
- **The builder** has made each of its builds on macOS, on Windows 11 and on
  Ubuntu for x86-64. Of those builds, the Android one for ARM has been started in
  an emulator, and the Linux one for x86-64 and the Windows one on such a PC. The
  Linux builder for ARM, and the builds for Linux on ARM and Android on x86-64,
  have not been run, and the iPhone build has not been installed.
- **Run-ahead on Windows:** there is none, so the game there answers buttons as
  late as the original.
- **The quick save** has been tried on macOS in the US version: made on the
  title, in a dialogue of the opening and in the first battle, and loaded in a
  new run, where the next ten seconds or so of pictures were the same. It has not
  been tried in the Japanese version, in menus, on the world map or on other
  systems.
- **The arrow in dialogues** on a touch screen has been tried with a replayed
  touch on a pretended phone's screen, in the opening; not on a phone, and not
  for a battle's messages or a menu's notice.
- **Enhancements:** no frame rate above 60.

### Final Fantasy VI Builder

[`builder/`](builder/README.md) is an app that builds the native game from your
own copies of its two cartridges, the American one for English and the Japanese
one for Japanese, with nothing else to install. It checks your ROMs by their
MD5s, converts the data in them and puts that into the game it carries, which
has none of it. With the two ROMs of Final Fantasy VI Advance in the folder of
the American ROM the bonus content goes in as well, and with the disc of the
PlayStation version there its two movies.

| The builder on | builds for |
|---|---|
| macOS | the Mac, iPhone and iPad, Android on ARM or x86-64 |
| Windows | Windows, Android on ARM or x86-64 |
| Linux, x86-64 or ARM | Linux on either processor (the Steam Deck too), Android on ARM or x86-64 |

`builder/build.sh` makes the four downloads on a Mac.

### Building it from source

The build expects nativeshvc's checkout, 6.38 or later, beside this one
(`../nativeshvc`) and both ROMs in `references/` ([below](#reference-roms-you-supply-not-tracked-in-git)):

```bash
python3 native/ff6/tools/convert.py     # writes native/ff6/assets, the game's data from your ROMs; never committed
cmake -S native/ff6 -B native/ff6/build && cmake --build native/ff6/build
```

On a Mac the game is `native/ff6/build/ff6.app`. The keys: arrows, X for A, Z
for B, S for X, A for Y, Q and W for L and R, Return for Start, Shift for
Select.

### Checks

Every routine of the decompilation is either in the native game, tagged with
its original address, or listed in
[docs/ff6/native/areas](docs/ff6/native/areas) with why it has no native form.
The engine's own flags run the game without a window and repeat a run exactly:

```bash
native/ff6/build/ff6.app/Contents/MacOS/ff6 --headless --updates 2600 --shots DIR --sound FILE
```

## The Decompilation Standard

The purpose of a decompilation, as opposed to a recompilation, is
preservation: recovering the game itself, as written, in a form that
outlives the original hardware and media. Playability and portability are
welcome side effects, not the direct goal. With a bit-exact decompilation,
every function, built with the original compiler, must reproduce the
original machine code byte for byte. This game was written by hand in
assembly, so there is no original compiler to match, and the standard has
two proofs instead: the symbolic assembly must rebuild both ROMs byte for
byte, and every routine's C must do what its assembly does. A bit-exact
match is 100% reliability that the source is accurate to the original,
ensuring preservation for future generations.

## Project Purpose

A decompilation of *Final Fantasy VI* (Super Famicom, 1994) and of its
American version, *Final Fantasy III*, in two forms. In assembly, every
routine symbolic and commented, and both ROMs rebuilt from it byte for
byte. In C, every routine rewritten as proper C, documented with what it
does and how, filed by what it is for, and doing what the assembly does.
Playability is a consequence, never a reason to reorder the work.

## Game background

Square released *Final Fantasy VI* in Japan in April 1994, and in North
America that October as *Final Fantasy III*, since only two of the five
before it had come out there. It is the last numbered *Final Fantasy* made for
the Super NES. Square brought it to the PlayStation in 1999 and to the Game
Boy Advance in 2006.

Both cartridges are 3 MB HiROM FastROM with 8 KB of battery backed RAM for
the saved games and no coprocessor. Two processors run the game: the SNES
CPU (a 65816) runs everything but the sound, and the SPC700 sound CPU runs a
driver the main CPU uploads at reset
([docs/ff6/SOUND_DRIVER.md](docs/ff6/SOUND_DRIVER.md)). The ROMs have no
compiler footprint: both programs were written in assembly. One part of the
code is not in the ROM as it runs: the cutscene program is packed, and is
unpacked into work RAM and run there.

### Bank map

Addresses are the US version's; the Japanese ones differ by small shifts
that the tools work out.

| Where | What |
|---|---|
| `C0` | Field and events |
| `C1` | Battle graphics |
| `C2:0000` to `C2:6468` | Battle logic |
| `C2:686C` | Cutscene program, LZSS packed; it is unpacked to `$7E:5000` and runs there |
| `C2:A88F` on | Battle graphics, part 2 |
| `C3` | Menus, shops, endings |
| `C5:0000` to `C5:06B8` | Sound, the S-CPU's side |
| `C5:070E` | SPC700 sound driver, the same bytes in both versions |
| `D4:CA1D`, `E5:F400` | Small pieces of menu and ending code |
| `EE` | World map |

Everything else is data. It stays in your ROM: the assembly includes it
from there.

## Two decompilations, one game

When a game was compiled from C, the right C fed to the original compiler
gives back the original bytes, so one source carries both proofs. No
compiler produced these bytes, so no C can rebuild them. Each routine
therefore has two decompilations, as in the Aladdin, Stunt Race FX and
Rondo of Blood decomps:

- **ASM, byte exact.** Symbolic, commented assembly that reassembles to both
  ROMs byte for byte: every address a name, every routine with the same
  header as its C. Where the two disagree, the assembly and the original
  ROM are right.
- **C, behaviour exact.** Readable, documented, typed C per routine that does
  what its assembly does: every write to memory and to the hardware in its
  order and number, and the registers and flags a caller really reads. It
  runs no original code and is not written instruction by instruction. It
  states no instruction time: behaviour exact is not cycle exact. An
  original bug that would wreck the machine is documented rather than
  reproduced.

**Two versions, one source.** Most routines are the same in both. Where the
versions differ, both readings stand side by side under a version condition,
in the C and in the assembly, so the source shows what changed between Japan
and America.

## Current Status

**M1** is the code in routines whose C is written and certified by the
equivalence check. **M2** is the part of it whose assembly is also byte
exact and symbolic. Both are measured in bytes, never in routines, over
every code byte of the game. The numbers and pictures below are a snapshot
of December 21, 2026; regenerate them in one step with
`python3 tools/ff6/progress.py`: do not hand-edit them.

<!-- progress:start -->
**M1 100.0%, M2 100.0%** of 498,310 B of code: both versions, the sound driver they share counted once, and code nothing reaches included.

```
M1  C written and certified by the equivalence check
    US  ████████████████████████████████████████  100.0%   250,630 / 250,630 B
    JP  ████████████████████████████████████████  100.0%   253,183 / 253,183 B
M2  assembly byte exact and symbolic as well
    US  ████████████████████████████████████████  100.0%   250,630 / 250,630 B
    JP  ████████████████████████████████████████  100.0%   253,183 / 253,183 B
```

![Progress of each version by part of the game](docs/ff6/progress.svg)

![Every routine by part of the game, coloured by status](docs/ff6/progress-map.svg)

Every box is one routine, sized by its code bytes (the US version's where it has the routine) and grouped by part of the game: blue M2, light blue M1 only, amber C written but not certified, grey to do. A routine both versions have is drawn once, with the lower status of the two. Hover a box for its name and place.

| | US | Japan |
|---|---|---|
| ROM image rebuilt from source | 0 differing bytes | 0 differing bytes |
| Routines certified | 5,029 of 5,029, and 127 of 127 in the sound driver | 5,100 of 5,100, and 127 of 127 in the sound driver |
| Instructions the check ran, sound driver aside | 112,183 of 112,670; 31 routines have some that never ran | 113,187 of 113,839; 39 routines have some that never ran |

A routine counts in M1 with all its bytes once every state tried agrees, those of instructions no state reached included. Percentages are rounded down. Written C counts in neither M1 nor M2 until it is certified. Generated by `tools/ff6/progress.py`.
<!-- progress:end -->

Query the tree; do not trust a number in this file.

## More

- [docs/ff6/STANDARD.md](docs/ff6/STANDARD.md): the standard: what each
  decompilation must do, and how the C is certified.
- [docs/ff6/WRITING.md](docs/ff6/WRITING.md): how a routine is read, written,
  named, filed and checked.
- [docs/ff6/SOUND_DRIVER.md](docs/ff6/SOUND_DRIVER.md): the SPC700 sound
  driver: its memory, its commands and how its C is proven.
- [docs/ff6/native/PLAN.md](docs/ff6/native/PLAN.md): the native game: its
  design, the standard for its code and how to build it.
- [builder/README.md](builder/README.md): the builder: how it makes a game from
  a ROM, and how it is built itself.
- [docs/ff6/native/WIDE_VIEW.md](docs/ff6/native/WIDE_VIEW.md): what a window
  of another shape than 4:3 shows in each part of the game.
- [docs/ff6/native/ORIGINAL_BUGS.md](docs/ff6/native/ORIGINAL_BUGS.md): the
  original's bugs, and what the native game does instead.

## Final Fantasy VI decompilation

**What the bars measure.** Bytes of code, not routines. The denominator is
every code byte of the game the code map finds by following calls, jumps,
tables and handler pointers, with the code nothing is known to reach. The
numerator is the bytes of the routines whose C is certified, for M1, and of
those whose assembly is byte exact and symbolic too, for M2.

<!-- progress-detail:start -->
**Final Fantasy III (US, Rev 1)**

| Part | Code | Written, not certified | M1 | M2 |
|---|--:|--:|---|---|
| Field and events | 46,075 B | 0.0%: 0 B | `████████████` 100.0%: 46,075 B | `████████████` 100.0%: 46,075 B |
| Battle graphics | 76,027 B | 0.0%: 0 B | `████████████` 100.0%: 76,027 B | `████████████` 100.0%: 76,027 B |
| Battle logic | 24,398 B | 0.0%: 0 B | `████████████` 100.0%: 24,398 B | `████████████` 100.0%: 24,398 B |
| Menus, shops, endings | 56,283 B | 0.0%: 0 B | `████████████` 100.0%: 56,283 B | `████████████` 100.0%: 56,283 B |
| World map | 33,143 B | 0.0%: 0 B | `████████████` 100.0%: 33,143 B | `████████████` 100.0%: 33,143 B |
| Cutscene program | 7,526 B | 0.0%: 0 B | `████████████` 100.0%: 7,526 B | `████████████` 100.0%: 7,526 B |
| Sound, S-CPU side | 1,675 B | 0.0%: 0 B | `████████████` 100.0%: 1,675 B | `████████████` 100.0%: 1,675 B |
| Sound driver (SPC700) | 5,503 B | 0.0%: 0 B | `████████████` 100.0%: 5,503 B | `████████████` 100.0%: 5,503 B |
| **All** | 250,630 B | 0.0%: 0 B | `████████████` 100.0%: 250,630 B | `████████████` 100.0%: 250,630 B |

**Final Fantasy VI (Japan)**

| Part | Code | Written, not certified | M1 | M2 |
|---|--:|--:|---|---|
| Field and events | 45,869 B | 0.0%: 0 B | `████████████` 100.0%: 45,869 B | `████████████` 100.0%: 45,869 B |
| Battle graphics | 75,975 B | 0.0%: 0 B | `████████████` 100.0%: 75,975 B | `████████████` 100.0%: 75,975 B |
| Battle logic | 24,374 B | 0.0%: 0 B | `████████████` 100.0%: 24,374 B | `████████████` 100.0%: 24,374 B |
| Menus, shops, endings | 59,157 B | 0.0%: 0 B | `████████████` 100.0%: 59,157 B | `████████████` 100.0%: 59,157 B |
| World map | 33,134 B | 0.0%: 0 B | `████████████` 100.0%: 33,134 B | `████████████` 100.0%: 33,134 B |
| Cutscene program | 7,496 B | 0.0%: 0 B | `████████████` 100.0%: 7,496 B | `████████████` 100.0%: 7,496 B |
| Sound, S-CPU side | 1,675 B | 0.0%: 0 B | `████████████` 100.0%: 1,675 B | `████████████` 100.0%: 1,675 B |
| Sound driver (SPC700) | 5,503 B | 0.0%: 0 B | `████████████` 100.0%: 5,503 B | `████████████` 100.0%: 5,503 B |
| **All** | 253,183 B | 0.0%: 0 B | `████████████` 100.0%: 253,183 B | `████████████` 100.0%: 253,183 B |
<!-- progress-detail:end -->

```bash
python3 tools/ff6/build.py          # both images assembled from source and compared with the ROMs
python3 tools/ff6/equiv.py          # the C certified against the assembly, each routine alone
python3 tools/ff6/equiv.py --linked # the same with the C calling C
python3 tools/ff6/equiv.py --plant 200  # break 200 routines on purpose; the check must notice
python3 tools/ff6/ccheck.py all     # every C file compiles for both versions and is filed
python3 tools/ff6/spcbuild.py       # the sound driver assembled and compared
python3 tools/ff6/spcequiv.py       # the sound driver's C certified
python3 tools/ff6/progress.py       # the blocks and pictures here, from what the runs measured
```

### How the C is verified

"Behaviour exact" means same input, same output, against the original's own
code. For each routine and each version, `equiv.py` runs the original's
bytes in a 65816 interpreter and the C from the same made-up state, many
states each, and compares:

- every write to memory and to the hardware, in its order;
- all of memory at the end;
- the registers and flags a caller reads.

Any difference fails the routine. It does so twice: with each routine
**alone**, calling the original's code, and **linked**, C calling C. The
sound driver has a check of its own on the same plan (`spcequiv.py`), in
which every instruction runs.

It is a test over many states, not a proof over all of them. Reads are not
compared one by one, some instructions are never reached by any state (the
table above counts them), and a small part of the faults planted by
`--plant` goes unnoticed. The states are made up, not recorded from play.
[The standard](docs/ff6/STANDARD.md), section 6, has the whole of it.

### Keeping it that way

A routine is not done until it says what it does and how, and lives in the
file for what it is for. The pre-commit hook refuses an `@routine` without
its full header, a file named for an address, a raw address in the assembly
and any ROM data. Every commit and commit message also passes the
provenance check.

### Architecture

    src/ff6/                the C decompilation, behaviour exact, by area: field, btlgfx, battle,
                            menu, world, cutscene, sound, and the headers in include/
    asm/ff6/                the ASM decompilation, byte exact, same areas
    config/ff6/             names of RAM and ROM tables, jump tables, entries, places that are not code
    native/ff6/             the native game on nativeshvc, same areas, and the converters for its data
    tools/ff6/              ROM reader, code map, version match, generators, build, checks, progress
    tools/common/           the commit checks
    .githooks/              the hooks that run them
    docs/ff6/               the standard, how to write and check a routine, the sound driver, the pictures
    references/             your ROMs (not tracked)
    build/                  everything generated (not tracked)

### Building & Setup

- **`./setup.sh`**: checks both ROMs, fetches asar 1.91 at its pinned commit
  and builds it into `build/ff6/asar`, installs the git hooks and generates
  the C headers and assembly includes. Nothing is installed on the host.
  `./setup.sh roms`, `asar`, `hooks` or `generate` runs one part. It needs
  Python 3, a C++ compiler and git; the checks of the C need clang.
- **`python3 tools/ff6/build.py`**: assembles both images. Data is included
  from your ROMs at build time, so the tree carries none of it.

### Reference ROMs (you supply; not tracked in git)

```
references/Final Fantasy III (USA) (Rev 1).sfc
    SHA-1  057ada1c641e3e0b3ca34e6e4f4eb1b05a87143a     3,145,728 bytes
    MD5    544311e104805e926083acf29ec664da
references/Final Fantasy VI (Japan).sfc
    SHA-1  1c6a6dd90d3463f4532202199885a2c0e9a485f6     3,145,728 bytes
    MD5    97bf78e916b80f47cf35edf502be34dc
```

Neither has a copier header. Every tool checks the SHA-1 and refuses any
other dump.

For the bonus content in the native game, these two as well. They are optional:
without them the game is made without it.

```
references/Final Fantasy VI Advance (USA).gba
    SHA-1  e9a2a58bc56ace26cb56d0cf5cdad1a10aa5dedf     8,388,608 bytes
    MD5    d1c3d1798a3f347fbab41f151c99dece
references/Final Fantasy VI Advance (Japan).gba
    SHA-1  1850fedde7305c4baf42e0594aaabe17c549d7e2     8,388,608 bytes
    MD5    09daf6531ded19b7921367084e439b2f
```

For the two movies, the disc of the PlayStation version, as optional. Its `.bin`
may lie in `references/` or in a folder there under any name; the movies in it
are what is checked:

```
references/Final Fantasy Anthology - Final Fantasy VI (USA) (Rev 1)/Final Fantasy Anthology - Final Fantasy VI (USA) (Rev 1).bin
    SHA-1  baaa0c064bf2c05ebe706a948cb83078d71848bd   268,668,960 bytes
    MD5    5f5b379fb4e313923b89f8863c9d08a2
```
