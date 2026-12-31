# Final Fantasy VI on the native engine: the design and the standard

The record is `src/ff6` (certified C) and `asm/ff6`; they are never edited. The native game is `native/ff6`: ordinary typed C on
the nativeshvc engine, whose contract is `../nativeshvc/docs/api.md`. It is one game, in English and in Japanese, and changes
from one to the other while it is played (section 9).

**Native end to end.** The game is a nativeshvc game: its picture is the engine's layers, sprites, windows and blends, its sound its own
synthesizer through the engine's `mix`, its input, saves and frame the engine's. Nothing of the console is imitated anywhere: no
processor, no video or sound registers, no transfers, no console format read by the running game. Art is a byte a dot, maps are
cells, samples are 16-bit sound, and scripts are read as commands; the converter makes them so. The one exception is the two movies
of the PlayStation version, which are played from that disc's own data (section 11).

**In one line:** the game's behaviour is the record's, but for the original's bugs, which are fixed (section 5, item 9); its form is a native C game's, with no processor, no address, no
register, no imitated hardware, and no byte that stands for part of a value.

## 1. How it is laid out

| Where | What | Owner |
|---|---|---|
| `src/system` | types, the frame, `flow.h` (routines that wait), `game.h` (the saved game and what the parts hand each other) | shared |
| `src/input`, `src/video`, `src/data` (`data.h`) | pads; the picture; the game's data | shared |
| `src/<area>` | `field`, `world`, `battle`, `btlgfx`, `menu`, `cutscene`, `sound`, as in the record | the area's writers |
| `src/movie` | the PlayStation version's two movies and their decoder (section 11) | shared |
| `src/data/<part>_tables.{h,c}` | a part's tables, typed | its writer |
| `tools/convert/<part>.py` | how each of them is made from the cartridge | its writer |

File names and routine names are the record's. A record file becomes one native file of the same name; a file left with nothing (an
unpacker, a transfer) has none, and its routines are listed (section 6).

**Headers of an area.** Each part of an area (a writer's files) has one header `src/<area>/<part>.h` with its typed state
(`extern`, defined in one of its files) and the prototype of every routine other files call. `src/<area>/<area>.h` holds only what
other areas call and see.

## 2. The frame and waits

Each update: pads, the frame work of the program that has the screen, then the main program to its next wait
(`system/system.h`). A routine that waits is a `Flow` routine by the rules in `system/flow.h`; read them whole. A wait is an explicit,
named step. No coroutines, threads, `goto`, or macros that hide a step.

Not waits, and gone: waiting for a part of a line, for the multiplier, for the sound program's answer, for a transfer to finish. A
wait for the vertical blank, or for a number of frames, is a wait. Work the record spreads over frames only because the console could
not send or unpack it in one is done at once, unless something is seen or timed by it (a fade that runs meanwhile, a window that
opens in steps): then the frames stay.

Interrupt work that belongs to the game (counters, fades, scrolls, timers, moving tiles) is in the area's frame work routine. Handlers
as such, register shadows and transfer queues are gone: a change to a tile set, a map, the colours or the sprites is made where the
record queues it, or where it is sent if the game depends on the frame it appears in.

**Run-ahead.** As in the record, most programs show in one frame what they worked out in the frame before, so a button's answer is
seen late. The engine (6.28) makes that good: after each update the game is run on with the same buttons held, that world is
drawn, and all of it is put back before the next real update. How far is each program's own number, given with its frame work
(`FrameWork.frames_late`, `system/system.h`):

| Program | Updates ahead |
|---|---|
| Battle | 3 |
| Field, world map | 1 |
| Menus | 0 to 2, by what is under way (`answer_late`, `menu/menu_run.c`) |
| Cutscenes, the ending, the ride through the Serpent Trench | 0: they answer in the frame that reads the button |

The menus show most answers in the frame that reads the button: the hand on its next place, a choice, another page. But a fade to
another screen is seen 2 frames after the button, and a list or a page that slides 1 frame after it. So they say after each update
how late the answer under way is (`FrameWork.late_now`), and never go past the last frame in which no new button counts: ahead of
that, a direction that is held would move the hand and have it jump back when it is let go. The fades keep their length.

It is never more than the program is late, so that the picture does not guess at what no button has decided yet. The game itself,
its sound and its saves are the same with it and without.

For this the engine keeps the whole state of the game (`system/state.h`). Every variable is in it by itself, by the file it is
declared in; `NOT_STATE` in `CMakeLists.txt` names the files whose variables are not: the pause screen, the drawing of the picture,
the data. Two groups lie apart: what belongs to this run of the program (keys, fingers, settings, the window), and the sound
program. The quick save (section 8) is the first group and the sound program's, in a file. So:

- memory that an update makes comes from `state_room`, never from `malloc`, and is not given back;
- a pointer in the state has a `STATE_LINK` line under its variable, and no record of `flow.h` and no union holds one
  (`tools/check_state.py` finds those that are forgotten);
- `draw` changes nothing of the game or of its tiles and maps, which are sent at the end of the update (`picture_send`);
- an update goes by nothing but the state and the pads (what the sound program answers is the one exception, as it was).

Clang lays the groups together for Apple's systems, Linux and Android. For Windows it is GCC, which cannot; there the build links the
files group by group with a mark between, which is enough for the quick save, and the game never runs ahead.

## 3. The picture

`video/picture.h` is all of it. An area says what is shown by setting `picture`, writing its own named `TileSet`s and `TileMap`s, and
filling `picture_lines` for what changes by line. Each block of video memory the record uses becomes a named set or map; there
is no table from video addresses to them. A place in a map is a column and a row, never an offset. Sprites are `Sprite`s, not
bytes. Per-line tables are values a line, not runs with counts. A cell is a `Cell`; a colour is one 15-bit number.
A tile is a `Tile`, 64 dots; a routine that makes or changes art (letters, water, a picture that melts) works on dots, never on bit
planes. No packed map word is taken apart or put together in the game: the converter gives cells (`tools/convert/pictures.py`).

Registers map to fields: INIDISP `brightness`, `off`; TM, TS `main`, `sub`; BGnSC, BGnNBA `layer[n]`; W12SEL and the rest
`window_use` with `NSHVC_WIN` bits; CGWSEL `math_black`, `math_off`, `math_with_sub`; CGADSUB `math_subtract`, `math_half`,
`math_layers`; COLDATA `fixed_colour`; M7SEL `mode7.outside`, flips.

**Skies, haze and windows without bands.** The original's shades go by the console's 32 steps, a line at a time or in rows of
dots that take turns, and lie in bands. The game keeps its steps; only the drawing goes smoothly from one to the next, at the
window's size (`src/video/shades.c`). Painted art, as clouds and hills, stays as drawn. There are four ways:

- Windows (the dialogue box, all menus, the battle's windows and messages) and everything else that goes by a few steps from line to
  line in the fixed colour, as a battle's light and its opening: the engine finds these shades itself and keeps their edges
  (`nshvc_shades_smooth`, asked for in `src/system/main.c`; nativeshvc 6.39). The pause screen's windows are drawn by the game, with
  the same shade worked out for each line (`src/pause/pause_art.c`).
- Haze or darkness in the fixed colour of each line, with larger steps between them (the march through the snow, the
  grounds of the ending, the flight seen from afar, the swinging beams): `picture_shade_smooth` says on which lines, and
  `draw_smooth_shade` in `picture_draw.c` hands them to `nshvc_fixed_fade`.
- On the world map, flying, on a chocobo and under the sea, `picture.haze` says where the haze's art lies and how the horizon leans,
  and `haze_draw.c` draws it as one leaning gradient, together with the plain rows of the sky above it. In a wide picture that leans,
  the ground has more lines above its first (`WorldGroundView.lines_over`), so that it reaches the horizon past the screen's side.
- Skies in the tiles of a flat layer (the ending, battles, field maps): `layer_shades.c` finds the gradients in the layer's map, and
  the lines that show one have a draw list in the layer's place, with the rest of the row over it. A map says in `scenery` which of
  its palettes may have them; a map of windows alone has none.

**The windows' corners.** Where a window's border is rounded, what is outside it is see-through. `data/window_art.c` cuts the
corners of the designs as they are read, so all windows have them, the pause screen's and the touch controls' too. The lines of
a dialogue or of the battle's windows show the window's cells alone in the middle, so `video/window_corners.c` finds the corners
once a picture, and there the line has what it has at its sides. It looks for them in the tiles that a set names as `frames`
(`FRAME_TILES`): art of another window must be named there. A window over another on the same layer has joined tiles at its
corners, with the lower one's dots in them (`window_corner_over`).

**Width and height.** The game's screen is columns 0 to 255 and lines 0 to 223 in the middle of the picture; a wide window has more
beside it, one narrower than 4:3 more above and below, down to 8:7. What each part shows there is in [WIDE_VIEW.md](WIDE_VIEW.md).

**Sound.** The rules of the sound program (tracks, notes, slides, fades, effects taking voices) are native C on the audio thread
that drive the game's own synthesizer: 16-bit samples, envelopes, noise, echo, mixed by `nshvc_music.mix`. The engine's console
voices (`nshvc_voice_*`, `nshvc_echo`) and packed samples are not used, and there are no ports, registers or sound memory.

## 4. The game's data

Tables are structs with named fields, read as `table[n].field`, from `data/<part>_tables.h`; the converter makes each from the
cartridge (`tools/convert/pack.py`, `cartridge.py`). A record of 14 bytes with four meanings is a struct of named fields. A
packed block is unpacked by the converter. A pointer in the data becomes an index or an offset into its section, made by
the converter. A short table that is the program's own (a few masks, steps, places) is a `static const` array in the file that
uses it, written out with its values' meaning only when it is program logic and not the game's art, text or balance: when in doubt
it comes from the cartridge. No game data is committed.

## 5. The standard (a closed list)

1. No `rd8`, `wr8`, `rd16`, `AT`, `DP`, `W(`, `HI(`, `LO(`, `PTR`, `BANK` or anything like them under another name; no byte array
   that stands for work RAM; no address, bank or register anywhere but the `@routine` tag and the comments beside state fields.
2. No register habits: no `acc` or `left` passed through because an accumulator held it, no `struct r_...` results, no carry or
   zero flag as a parameter or a result, no high byte of nothing. A routine takes what it needs, named, and gives back what it
   finds, as a value, a `bool`, or through a pointer.
3. One value, one variable of its true type. No `_low` and `_high`, no halves joined by hand, a signed value is signed, a yes or no is
   `bool`, a choice is an `enum`. Fractions are fixed point held whole, with the form in the comment.
4. Records are structs in arrays. An index is a number of a thing, never a byte offset (no `* 37`, no `* 41`). "None" is a named value.
5. A flag set the game really tests bit by bit may stay a bit set, with named bits.
6. Scratch places are locals. A variable one file uses is `static` there. A place the record uses for two things is two variables.
7. Wrapping is written only where the original can really reach it and it shows; then a comment says so in game terms.
8. Jump tables are arrays of functions or a `switch` on a named number.
9. A bug of the original is fixed, not kept: the game does what was meant. Every one is listed in
   `docs/ff6/native/ORIGINAL_BUGS.md` with what the original did, what happens now, where, and that it is resolved. An odd rule
   that was meant (balance, an item's drawback, a difference between the versions) stays. What comes from the machine alone and
   changes nothing is dropped.
10. Every routine keeps its header: `@routine BB:AAAA Name` (every one it stands for when several are merged) and
    `WHAT IT DOES:`, with `HOW:` where the code does not say it. No `Entry`, `Exit` or `WAITS` lines, no opcodes, registers or
    addresses in the text. Where the original's versions differ both readings are kept, side by side: `VER(english, japanese)` for
    a value, `if (JP)` for the rest. Both are asked as the game runs, so neither can size an array or stand in a `static` table:
    such a table is there twice, `x_english` and `x_japanese`.
11. Warnings clean at `-Wall -Wextra`. C11. Four spaces, braces on every body, lines up to 120 columns. No em or en dashes.
12. No console format at run time: no bit planes, packed map words, packed samples, unpackers, port or register values. The movies
    are read as their disc has them (`src/movie/`, section 11), and the player's own recordings as they are (section 12).
13. No stub, no "later", no silent default. A routine that is missing is an error at link, never a stand-in.

## 6. What is not converted

Each part lists, in `docs/ff6/native/areas/<part>.md`, every `@routine` of its files that has no native form or is merged into another,
one line each: the tag, the name, and why (hardware only, merged into X, nothing reaches it, the converter does it). A routine
nothing reaches (the record's header says so) is left out and listed.

## 7. Building

From the repository's root, with both cartridges in `references/`, those of the Game Boy Advance version too if the bonus content is
wanted (section 10), and nativeshvc beside this repository:

    python3 native/ff6/tools/convert.py
    cmake -S native/ff6 -B native/ff6/build && cmake --build native/ff6/build

On a Mac the game is `native/ff6/build/ff6.app`.

`-DFF6_DATA=OFF` builds the game without its data, as the downloads are ([release/](../../../release/README.md)), for all five
systems, Linux and Android on both x86-64 and ARM. On its first launch such a game asks for the player's own copies and makes the
data of them in its own process (`native/ff6/setup/`, explained in `setup.h`), with `convert.py` written again in C
(`setup/convert/`). A change to what `convert.py` makes is made there too: `release/data.sh` stops when the two differ, without the
bonus content or with it. As long as a file that adds something was not given, the pause screen has Add Files, which has it asked
for at the next start.

## 8. Controls and the pause screen

Each player has keys and a controller of his own. These are the usual ones; the pause screen changes them.

| What it does | Player 1's key | Player 2's key | Controller |
| --- | --- | --- | --- |
| Move | arrows | R, F, D, G | d-pad (the left stick always moves) |
| Confirm / talk | X | J | bottom button |
| Cancel / get off / dash (held on a map) | Z | K | right button |
| Main menu (in a battle the next member) | S | U | top button |
| Switch party (in a battle the member before) | A | I | left button |
| Previous page / flee, next page / flee (both held to flee) | Q, W | Y, O | left and right shoulder |
| Mini-map / finish | Tab | L | View, Create, - |
| Pause | Return | P | Menu, Options, + |

Escape always pauses too. The first controller connected is player 1's, the second player 2's, and each stays with its
player until it is disconnected. Player 2 steers members in battles once Config, Controller is set to Multiple in the main
menu; until then every controller is player 1's.

**Dash.** On a map, but not on the world map, the party goes twice as fast while the button that cancels is held. It is the
speed the original's Sprint Shoes gave, and they are gone: the converter leaves them out (`tools/convert/left_out.py`) of seven
shops, a chest, which has their price of 1500 in their place, one character's first gear and two messages, and a saved game
that still has any loses them as it is read (`game_without_shoes`). The scenes that kept the shoes from working keep the dash
from it too (event flag 0x1C1), and then the button for it is not on a touch screen either (`field_may_dash`). Dash alone keeps
its finger, as the stick does, through doors and scenes.

On a phone or a tablet there are controls to see and to change only while a controller is connected, and only its buttons: the
pause screen has no page of them otherwise, and Config's lines about buttons and controllers are grey (`controls_can_change`).

**While a name is given the keys are letters** (`src/input/typing.c`), in every version and on every system, and none of them is a
control. The game's own table of letters stays, and both ways can be mixed.

- Backspace erases, Return ends the name, Escape pauses. The arrows lead the hand in the table, Space takes the letter it is on, and
  Tab turns the page of the Japanese table. Shift and Caps Lock make capitals. What is not in the table does nothing.
- A phone or a tablet without a keyboard has a button, Type, that brings up the system's own and puts it away; so does a touch on the
  name. Small letters, capitals, figures and signs come as they were typed (the engine's `nshvc_text_typed`), so a name can be typed
  wholly on it.
- In Japanese the kana are typed as they sound (`menu/name_spelling.c`): "kya", "tte", "nn", and "xa" for a small one, in hiragana or
  katakana by the page that is shown. For the name of a sword technique, which is made of 111 kanji, what is typed is how one is
  read: it leads the hand to the first that is read so, and Space takes it (`menu/sword_names.c`).

The pause screen (`src/pause/`) stops the game anywhere: its updates do not run, the sound holds, and the picture stays as it is
under it, neither dimmed nor blurred; only a window that takes another shape has it drawn anew in
that shape. It is one of the game's own menus to look at, on the screen of 256 by 224 dots, of the game's
own tiles (`pause_art.c`): windows in the design and colours the player has set, shaded as the menus are, the menus' letters in
the player's colour, blue for the name of a thing whose value is beside it, grey for what cannot be chosen, and the hand. It is in the language that is chosen on
it. It has three windows, laid out as Chrono Trigger's pause screen is (`pause_panel.c`):

| Window | What is in it |
| --- | --- |
| Left | in three groups: Resume, Quick Save, Quick Load; Screen, Language, Filter, Music where there can be a folder for it (section 12), and with the movies there Cinematics (section 11); To Title (not on the title), Quit Game |
| Right | Player, whose controls are shown, 1 or 2; the twelve actions, each with its key, or with its button on the controller that was used last; Defaults, the usual controls of that player |
| Foot | what the item under the hand does. Of a setting how it stands: Full Screen or Windowed, English or にほんご (section 9), Off, Cathode or Cathode (Beam Scan), Original or Recorded music, and for Cinematics Off, Original or Restored. Of a key that its row has no room for, the whole name |

An item is one line and at most ten letters. Choosing a setting goes on to its next value. Up and down go round a window, left and
right go over to the other. The two that quit ask to be chosen twice. Without controls to change, on a phone or a tablet, the left
window's list is there alone, in the middle, each item as high as a finger needs.

Cathode is the engine's simulated television (`nshvc_picture_shader_set`), over everything that is shown, the pause screen too; it is
off until it is chosen. Beam Scan is the same filter with one setting on (`nshvc_cathode_beam_scan`, nativeshvc 6.44): it draws the
picture from the top down as a tube's beam does. What moves is sharper with it, but some displays flicker. It needs a
display at 120 Hz or more. On any other, choosing it brings up "120hz+ Display Required" in one of the game's windows, and after two
and a half seconds, or a press, the filter is Cathode again. The next press goes on to Off. Once chosen, it reads Cathode on a slower display and is back when the window is. On the pause screen the arrows, Return and Escape, and a controller's d-pad, stick, bottom and right buttons always
work, whatever the controls are; so does the mouse. A key belongs to one action of one player: given to another, the two change
places. The battle's own pause on Start is gone.

There is one quick save (`src/system/quick_save.c`), kept in `quick.sav` beside the saved games. It is made and loaded anywhere: in a
battle, a menu, a dialogue, the middle of a scene, on the title. The game goes on from the very frame, and the song from the
middle of its bar.

- **What is in it:** the game's whole state (section 2), and the sound program's, which puts a copy of itself aside as the pause
  begins (`src/sound/sound_state.c`). Pointers are written as places in the program, in the data or in `state_room`'s memory.
- **What is not:** the player's settings and controls, and the three saved games, which stay as they are now. A defeat goes back to the
  last saved game, not to the quick save.
- **After a new build** of the game that state is of no use, and the file knows it (`print.c`). So it also has a record of the saved
  game and of the place, as long as the party stood free on a map or on the world map (`FieldQuickAllowed`, `WorldQuickAllowed`).
  Another build loads that: the map opens again as after the menu, with its people, doors and lamp as they were, and random
  numbers start anew. One that was made in a battle, a menu or a scene it cannot load, and the pause screen says so. Files from before
  there was a state load by their record too.
- **What is asked:** saving over an older one, and loading, show it first as the menu shows a saved game that it asks about
  (`pause_saved.c`): portraits, names, levels, HP and MP, what ails them, time, steps and money, in that game's own window design
  and colours, with the menu's question and Yes and No. The first save asks nothing. A new one is shown the same way when it is made.

On a touch screen player 1 has controls over the picture (`src/input/touch.c`, `touch_draw.c`), and which there are goes by what the
game is doing. The field, the world map, the menus and the battles say so themselves, each update (`field_touch.c`,
`world_touch.c`, `menu_touch.c`, `battle_touch.c`, by `touch_game.h`). None of them is a button of a pad or is called by one's letter,
anywhere.

| What goes on | Controls |
| --- | --- |
| On a map | A stick at the lower left. At the lower right the hand (talk, look, open), Menu where it may be opened, Save on a save point, Party where there is more than one, and Dash (held) beside the hand |
| The world map on foot | The stick, Menu, Board on the airship's square. A touch on the small map puts it away, and Map brings it back |
| A dialogue | At the lower right an arrow while the text waits to be read, which goes on, as a touch anywhere else does. An answer is chosen by touching it |
| An event or a scene | None. A touch anywhere is the A button |
| A menu | What is on it is touched itself. Beside it Back at the left, and at the right what else there is just then: Done, All or One, MP, or more and less of a number; a notice has the arrow of a dialogue |
| A battle | Commands, lists, members and whoever is aimed at are touched themselves. Beside the windows, or in one row above them in a picture narrower than 4:3, Run (held) where one may run, Row and Def., and what else there is just then: Back, All or One, Esper, Hands, Strike, Stop, and the arrow of a dialogue while a message waits |
| The airship | The stick, Fly and Slide (held), Deck, and Land where the ground allows it |
| A chocobo | The stick, Ride (held; the stick's upper side does it too) and Get Off |
| A ride that asks for left or right | The half of the screen that is touched |

- **The stick** begins where the thumb comes down on the left of the screen and comes along when the thumb goes further than it
  reaches. It points one of four ways, as the party goes, and keeps the way it has near the slanting lines between them.
- **A tap is kept in mind** for up to two thirds of a second, since the party answers only when it stands square on a tile. For
  Menu, Save, Party and Board it stops there meanwhile. Save opens the saved games at once and leads back to the map.
- **They do what they say** whatever button layout Config has: it is for the buttons of a pad or a keyboard (`input/pads.h`).
- **Two prompts** stand on the picture itself, Talk over somebody to speak to and Open over a shut chest, while the party stands
  before them, also at a counter. They hang below when the leader looks down. A touch on one does what the hand does. Talk is only
  for people who have something to say: a script that ends at once, or begins a battle without a word, has none, and neither has
  a thing (`field_person_ahead`, by its set of pictures).
- **In a menu a finger does what the hand does** (`menu/menu_touch.c`). It leads the hand to the place it is on, and as it is
  lifted there A is pressed for it, so every step stays as it is. The hand's own places, which every screen gives it, say where
  that is. Lifted beside all of them it chooses nothing.
  - One touch chooses. A finger that is held down takes the hand along and shows what is under it, as the figures a weapon would
    give; lifted there it chooses, and moved off it does not. An item of the bag is used with one touch as well.
  - Lists that scroll go along with the finger, and the mark beside one can be dragged. A swipe sideways is L or R: the next
    member, or the next page.
  - What changes places is dragged onto the other: members in the main menu and in Order, characters where parties are formed,
    commands in Arrange, and items of the bag, which are held for a moment first. Let go beside all places it goes back.
  - What is to be seen but belongs to another step is touched all the same (`find_way`): the words above the bag's list and the
    list below them, the slots of the equipment and the relics, another member's commands, the window with a spell's cost, the
    arrow to Config's other page. The buttons that lead there are pressed, and the touch counts once its step has come.
  - In Config a value is touched itself, and the colour bars follow the finger. A value that is chosen already opens its
    screen, if it has one (Short, Multiple). A swipe up or down turns the page.
  - In the main menu a member can be touched at once, which is Order. While a member is to be chosen, another line of the menu
    can be touched all the same.
- **No black in a menu.** Where a screen has no window, the windows' pattern goes on from the sides, and the hand is seen whole at
  the windows' edge (`video/picture_draw.c`). Order stands 8 dots further left than in the original, so that the members' window
  has its right edge.
- **In a battle** (`btlgfx/battle_touch.c`) one touch on a command opens it or does it, and one on a line of a list takes it.
  - Aiming: a finger that comes down on somebody has the hand there, takes it along from one to the next, and does it as it is
    lifted; lifted beside all, nothing is done. The party can be aimed at by their names as well. All and One are there only for
    what can be done to either.
  - A member who is ready takes his turn when his name or he himself is touched.
  - Blitzes are chosen from a list by name, as the dances are, and their names are in Skills in place of the buttons. With keys or a
    controller they are entered as ever.
  - Strike takes the sword technique the bar has reached, and Stop halts the next reel of Slot, whose result Done takes.
  - An item that is held for a moment is carried to another line, or into a hand after Hands.
- **On a ride** the stick points two ways at once: left and right steer, up and down climb and sink. All the way to a side is the quick
  turn of L and R.
- **Messages that name a button** say what is on the screen instead (`field/touch_messages.c`): twelve in English, ten in
  Japanese.
- **Nothing tells of a hidden treasure:** the hand is always there on a map, and finds it as the A button does.
- **They are drawn** as small windows of the game's own, in the player's design and colours, with the menus' letters, arrows and
  hand, and let the picture through while they are not held. They keep to what the screen's corners and camera leave free, and a dot
  of them is as large as fits, up to a fingertip's size. While they are there the small map is in the upper corner, on foot and on
  a ride.

On a phone or a tablet the game is always on its side, either way round (`AndroidManifest.xml`, `ios-Info.plist`). Where the
system gives it a window of another size, as beside another app, the controls are at once where that has them, and a finger that
stayed on the screen does not count until it is lifted. The Pause button is always in the upper left corner of the screen.

A phone or a tablet has them from the start, any other screen from the first touch; a key or a controller's button puts them away
until the next touch. Where there is no button to touch but Pause, that one is still there. On the pause screen a touch chooses
what it is on.

The controls, full screen, the filter and the language are kept in `settings.sav`, beside the saved games. The game opens in full screen
until a window is chosen.

## 9. The two languages

The original's American and Japanese versions are one game here. `game.dat` has the data of both cartridges: a section that is the
same in both is there once, any other once for each (`tools/convert/pack.py`). `language_japanese` says which the game is in, `JP`
and `VER` ask it, and `data_language` binds every table's pointer to its section of that language. All of the file stays in memory,
so a pointer taken before a change still leads to what it did.

The player chooses on the pause screen, which shows the choice at once. `settings.sav` keeps it, and the first time it is English.
What else is different between the versions goes with the language: the layout of the screens, the small rules, and the player's own
button layout, which only the Japanese Config has. The title does not: it is the Japanese version's, *Final Fantasy VI*, in both.

Nor does the art that was censored for America: it is the Japanese version's in both (`SHARED_JAPANESE` in `pack.py` and in the
setup's `convert.c`). Of all the art the two cartridges have, only this differs beside letters and words:

| Art | In America |
| --- | --- |
| Dahling, Madam, Barb-e and L.90 Magic, who share one picture; Critic; Chadarnook; the Goddess; the espers Siren and Starlet | covered more |
| Two of the last battle's backgrounds, which hold its figures | covered more |
| The signs of the pubs, on the maps and behind the battles in Zozo | CAFE, or a cup, where Japan has PUB |
| The sword on a sign in Vector | drawn a little differently |

The sign that Mute shows is a word in each language and stays with the language.

The language is of the game's state, so a quick save has it. The wish is of the settings, and is not in it. Where the two are not
the same the game changes as soon as what is on the screen can be put into the other words (`system/language.c`), in an update of
its own and never in one that is run ahead:

| What goes on | When, and how |
| --- | --- |
| On a map | At once: the tiles, the message window, the timer's figures (`field/field_language.c`). An open message begins again, the map's name stays for the rest of its time |
| The world map and its rides | At once: nothing is written there |
| A menu | Between two frames of a screen, which opens anew (`menu/menu_language.c` has the step for each). A screen that fades, slides or tells something for a while first ends that. What was chosen first is chosen again; the order for the last battle and the parties that are being formed stay |
| Naming a sword technique | When it is done, since it is there in Japanese alone |
| A battle | Once no window moves and no message is being read. An open command menu closes, the windows are drawn anew, and it opens again for the same member (`btlgfx/battle_language.c`); the reels of Slot are first played out. The names of enemies and attacks are found anew each time they are written |
| The title | It begins again |
| The opening and the ending | When they are over |

The cursors that the game keeps from menu to menu are forgotten, since the lists are not as wide in both.

**Names.** The Japanese cartridge has no small Latin letters and the American one no kana, so a name cannot be shown in the other
language. `Game` therefore has each character's name twice: the one in use, and the other's (`other_names`), and says which
language the one in use is in (`names_japanese`). A change exchanges them. A name that is not there yet is the game's own for that
character. One that the player has given stays with the language it was given in. The names of the sword techniques are seen in
Japanese alone and are there once.

`Game` has had four forms: without these two, with them, with room for the bonus content (section 10), and with the formations met of
that content too, for the Veldt. A saved game or a quick save of an earlier form is made into today's as it is read
(`system/older_game.h`); one without the names is taken to be English. The saves are in the folder of the American version
(`ff6-us`); those of a Japanese build of its own (`ff6-jp`) are not looked for.

## 10. The bonus content

The Game Boy Advance version of 2006 added to the game. The converter takes that from the version's own two cartridges, the
American and the Japanese one, when both are in `references/` (`tools/convert/bonus.py`): the maps, monsters, items, scripts,
pictures, animations, the song and the words. That version is the original's program made anew for another machine, so most of its
tables have the original's forms and are read by the same functions from other places (`tools/convert/advance.py`). Its program is
not used: what it does is C here, as everything else is.

Without them the same game is made with empty entries in those places. `bonus_places` says which it is, and nothing leads
to what is not there. The numbers of all that is new are in `src/data/bonus_tables.h`, and are that version's.

| What | How one comes to it |
| --- | --- |
| Leviathan (Flood) | in the World of Ruin, on the ferry between Nikeah and South Figaro, whose harbours tell of a shadow in the sea |
| Cactuar | ten Cactrots felled in the desert; then a large one comes there. Once it is felled the magicite is there |
| Gilgamesh (Valor) | the Excalipoor is sold at Jidoor's auction for 500,000, and wagered in the colosseum it brings him |
| Dragon's Den | far in the north west, open from the airship once the eight dragons are beaten and Crusader is there: three parties, the dragons once more, and the Kaiser Dragon, who leaves Diabolos (Gravija) |
| Soul Shrine | on an island west of Mobliz, open from the airship once the Kaiser Dragon is beaten: 128 battles, one after the other |
| Fifteen weapons and other gear | in the Den, in the Shrine, and for what is wagered in the colosseum |

- **More than 256.** Items, attacks and monsters have numbers past a byte now, so an item is a `u16` in the bag, the gear and the
  shops. Items 256 to 270 are new, monsters 384 to 422 and battles 576 to 644.
- **Scripts.** Its event scripts are followed from where they begin, and what is reached is moved to behind the original's
  (`tools/convert/bonus_scripts.py`). The few commands that the original has not got are in `field/event_run.c`: one that gives a new
  item, one that goes to the title, and the flags of the bonus content.
- **The words** are that version's in each language (`tools/convert/bonus_words.py`). The original's English lists have less room
  than its names need: those that are too long are shortened as the original's own were (ZwillXblade, KaiserDrgn), and two
  explanations of things are a few words shorter. In Japanese every name and text fits.
- **Pictures.** That machine shows sixteen colours where the original has eight or four. They are kept, but for Leviathan's
  waterfall, which is on the layer of four colours.
- **Gilgamesh's song** has eleven tracks there, of up to nine notes at a time, and here the eight that every song has, with one note
  each. The notes are dealt out to them; a voice that only doubles the bass is left out where all eight are busy
  (`tools/convert/bonus_music.py`).
- **Rules of the port's own.** That version gives no magic points for the new battles and does not bring them to the Veldt. Here they
  give 10, or 5 where only monsters of the original's are met (`battle/victory_rewards.c`). Those with one of the first 256 monsters
  in them are met again on the Veldt. The four new espers are among those that Slot and a Magicite call by chance.
- **Left out:** that version's changed rules, menus and looks, but for what the new things need.

**Saving the game that was won.** After the last picture of the ending, THE END, where the original stays for ever, a button, a touch or
half a minute goes on to a question: whether to save. Yes opens the screen of saved games; No asks once more. Either way the title
comes next, after the ending's movie where there is one (section 11). What is saved stands on the airship before the last tower, with what the party had at the end and is a saved game as any
other. It is there with the bonus content and without (`menu/the_end_screen.c`,
`tools/convert/after_the_end.py`). A quick save can be made anywhere, the ending too.

## 11. The movies

The PlayStation version of 1999 added two movies, and they are shown here where it shows them. They are taken from the player's own
disc, *Final Fantasy Anthology - Final Fantasy VI (USA) (Rev 1)*, when its `.bin` is in `references/` or in a folder there
(`tools/convert/movies.py`): `assets/opening.str` and `assets/ending.str`, 69 and 75 MB, sector for sector as on the disc.
Without them nothing is shown and nothing else changes. They are not in `game.dat`. The first launch of a
download takes them from the disc as well (`setup/convert/movies.c`), when the player chooses it there.

| Movie | When | What ends it |
| --- | --- | --- |
| The opening, 3:16 | before the title, each time the game begins | its end, or the A button or a touch: then picture and sound fade out in half a second, and the title begins |
| The ending, 3:32 | after THE END and the question whether to save | its end; as in that version no button skips it, but the pause screen goes to the title |

- **What is different from that version.** It shows THE END and the ending's movie in turn for ever. Here the title follows, as it
  did after the question. A title that begins again because the language was changed has no movie before it.
- **The third movie** of the disc, for its bonus menu, is cut together from shots of these two and is left out.
- **The decoder** is the game's own, plain C, and nothing is converted beforehand. The frames, 320 by 240 at 15 a second, are packed much
  as in MPEG-1, each by itself (`movie_frame.c`); the sound is stereo at 37800 Hz in four bits a value (`movie_sound.c`). The disc's
  own data is what is played.
- **Drawn larger.** The pictures are of 320 by 160 dots, and are shown at six times that size and more. First what the
  packing's rounding left in them is taken out (`movie_smooth.c`): false waves beside every edge, and steps between the blocks. The
  frame says how coarse it was rounded (1 or 2 in most, up to 7 where much moves), so it is known how weak a wave has to be to be
  no more than that. This takes about 1 ms. Then a neural net draws the frame anew at four times the size (`movie_net.c`). From
  there the GPU makes the picture as large as the window, along its edges (`shaders/movie.shade`, after the first pass of AMD's
  FidelityFX Super Resolution 1.0), and sharpens it a little (`sharper` in `movie_draw.c`).
- **The player's choice.** The pause screen has Cinematics among its settings, wherever the game is: Off, and the movies do not
  play; Original, the disc's picture as it is, without net or grain; or Restored, as above. Turned off while a movie shows, that
  one is over when the pause screen closes. Until something is chosen there, the game tries at each start, before the first
  movie, whether the device keeps up with the net, on seven of the opening's frames: a frame may take 50 ms of the 67 it shows, and
  two may be late. If it does, the movies are Restored, else Original. Only a choice is kept, in `cinematic.sav`
  (`movie_quality.c`), and then nothing is tried. A device whose GPU cannot run the net at all has no Restored to choose. A frame that
  the GPU fails to draw is shown as the disc has it, but smoothed.
- **What the net sees** (after the native Chrono Trigger's, whose movies are packed alike). Seven layers of 96
  numbers a dot get 48 for each: its brightness as it was unpacked, the same smoothed, and its colour; the same of the two frames before
  and the two after, each laid over this one along its motion (`movie_motion.c`, to a quarter of a dot); the picture drawn last,
  laid over it too; and how many frames that one stands for. What the packing did to one frame alone is outvoted by the others.
  What shows is the mean of the picture just drawn and those before, up to sixteen, for as long as the place stays alike in
  the disc's frames (to about 4 of 255) and in the drawn ones (to about 6). So what stands does not shimmer, and where something changes
  the count begins again and nothing trails. It runs through Metal Performance Shaders Graph on Apple's systems and
  `compute/movie.hlsl` on Vulkan and Direct3D, and its numbers (`models/restored.bin`) are in the program.
- **What it has learnt.** It began as Chrono Trigger's, which had learnt drawn cartoons, and was taught on for films
  made on a computer. The kit is `tools/movies/`, and it was used once, beforehand: the game does none of it.
  `stills.py` makes 737 clean pictures of the two movies: about five neighbouring frames averaged along their motion, drawn four times
  as large from four sides by Real-ESRGAN's realesr-general-x4v3, with the disc's own tones kept. `lessons.c` makes
  little films of eight frames from them, whose true large pictures are therefore known, and packs them as the disc does. They have what these
  movies have: a camera and figures that move, the blur of an open shutter, soft focus, one scene melting into another, glow, white
  letters that come and go, snow and sparks. Three in twenty are the disc's own frames, for standing still; none of those is from
  the letters over pictures or the snowfall, since the large net garbles the one and the averaging thins the other. Both are
  taught by the made ones alone. Of 156 scenes 34 were never shown to it then, and those are what it was judged on
  (`judge.py`).
- **Its last lessons** were for detail (`train.py`). It was held closely to the light and the larger shapes of the taught shots,
  while of the finest detail it had to have most of the amount, not each line, and what stands had to stand; a second net that tells
  drawn from taught pictures (`critic.py`) looked on. `gained.py` measures the outcome.
  Asked only for an amount, it drew false lines beside sharp edges, plainest round white letters on black. So what is flat in a
  shot is now held to dot by dot, light and colour, and the pages of letters are among the lessons, as the net drew them before it was
  taught detail (`pages.py`).
- **Tried and left out.** A net of 160 numbers a dot took half as long again and drew no more true detail than this one, taught in
  the same way, longer, or from this one on. A net small enough for the processor (16 numbers a dot) was in the game before, for
  devices that this one is too much for; they have the disc's picture now.
- **The grain of film.** A picture drawn so much larger is too smooth, and looks smudged. So the grain of colour film lies over it
  (`movie_grain.c`), made when the first movie begins: clouds of dye by chance, of many sizes and overlapping, in three layers, of
  which the blue is the coarsest and the green the finest. It is strongest in the middle tones, weak in shadows and lights, and
  black and white have none, so the pages of text stay clean. It is another one 24 times a second, as in a cinema, and as large
  against the picture in every window that has 2600 pixels across, and a little larger in smaller ones. It is kept faint: one to
  two of 255 shades where it is strongest (`grain` in `movie_draw.c`).
- **What it costs.** On an M4 Pro, of the 67 ms that a frame shows, the net takes 17 to 23, from the disc's data to the finished
  picture. The engine's other threads and the GPU make it while the frame before it shows, and the game's own thread only
  fetches it.
- **The shape.** The picture is twice as wide as high. The disc's frames are 4:3 with 40 black rows above it and 40 below; those are
  not drawn (`movie_draw.c`), and the picture is as large as it fits the window with nothing cut off: at 16:9 it has the full
  width. Only the ending's last page, a line of text alone, stands lower in the frame, and for it the rows shown begin 40 further down.
- **Time.** The frame that shows goes by the game's updates, four to a frame, and the sound follows them. Only which movie shows
  and for how many updates is the game's state (`movie.c`), so the pause screen, a quick save and run-ahead need nothing of their own.

## 12. Recorded music

The player can have recordings in place of the songs: files of their own, in a folder `music` beside `saves` and `data`. The game
has none, brings none, and does not make the folder. Who chooses Music on the pause screen without having any is told there how it is
done. `README.md` says more, and so does `release/README.game.txt` in the downloads for Windows and Linux. On a phone or a tablet,
and in a build with the data inside, there can be no such folder, and there is no Music on the pause screen. Without files the sound
is the same as it would be without all this.

- **The files** are those of the MSU-1 packs for the cartridge: `.pcm`, 16-bit stereo at 44100 Hz, with the frame that the end goes back
  to. They may lie in folders of their own. The number at the end of a file's name, 1 to 255, is the song's; of two files for one song
  the first by name counts.
- **The song goes on unheard** (`sound/recording.c`), with its marks, jumps and end, since scenes go by them. Only its voices are
  silent; effects are heard as ever. A song without a file is heard itself.
- **The end.** A recording goes round if any track of its song does. For one that does not, a scene that waits for the song's end waits
  for the recording's (`RecordingEndsSong`). The ending does not: its scenes go by the songs' own time.
- **Songs whose files are numbered in another way:**

| Song | What is played |
| --- | --- |
| 32, the Phantom Train | the song's own sounds of the train first, then file 32 once the scene has it go on |
| 59, the last battle | files 101, 102 and 103, one for each stage |
| 82 and then 80, the last stage | file 82 goes on through both, unless there is a file 80 |
| 83 and then 84, the ending | file 83 goes on through both, unless there is a file 84 |

- **Two threads.** The game's reads the file into a ring of a second and a half, the audio thread plays from it and never touches a
  file. The audio thread asks for a stream, which is a file from some frame on, by a number. It plays only while the ring has the
  stream of that number.
- **A song that is put aside,** by a battle or in a quick save, has its place in the recording with it (`Recording` in the driver's
  `Song`), and goes on from there. Nothing else of it is in the game's state.
- **The player's choice.** Music on the pause screen has Recorded and Original, kept in `music.sav`. It is Recorded until something else
  is chosen, which without files is the original all the same. Chosen while there are no files, it looks for them again.
  Whichever is not heard keeps time, so that a change goes on as far into the song. It may not be the same bar, for a recording has
  a tempo of its own.
