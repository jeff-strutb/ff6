# The wide view

The window's shape sets how much of the game is seen. The height is always the original's 224 lines; the width follows the
window, with no upper limit of the game's own. At 4:3 the picture is the original's 256 columns. A 16:9 window shows about 341,
a 21:9 one about 450. Dots keep their size and shape: nothing is stretched, and no art was made for it. A window narrower
than 4:3 shows the 4:3 picture with black above and below.

The game's own screen stays columns 0 to 255, in the middle of the picture. Rules, scripts and the places of figures count
as they always did; columns left of the screen are below 0, those right of it go on from 256 (`src/video/view.h`,
`src/video/picture.h`). A screen shows something beside the middle only if it says so (`picture.wide`); else the sides are black.

| Where | What a wide window shows |
|---|---|
| Towns and dungeons | More of the map, up to where the original's screen could have shown it with the party somewhere it can walk to from here. Other rooms on the same map stay black, and so does what lies past a map's edge. Near an edge the picture stops there (`src/field/field_view.c`). Dialogue windows stay in the middle |
| World map, flying and on foot | More of the real map. The ground layer grows to 128 or all 256 squares when the far ground needs it (`src/world/ground_tiles.c`). The sky, the leaning horizon and its haze go on to the sides; the small map stands in the picture's right corner |
| Battles | The background goes on at both sides: 28 of the 56 repeat without a seam, the other 28 are mirrored at the edges (`src/btlgfx/wide_layers.c`). An effect that fills the screen goes on too, and round windows are no longer cut at the old edges. The menu windows stay in the middle, with black beside them |
| Menus, title, story scenes on a screen of their own, ending, Serpent Trench, the scene of the swinging beams | The original's picture in the middle, with black sides |

Known limits:

- Somebody a script puts beside the old screen waits unseen until they move. On a wide picture they may then appear at the
  side at once, and one who walks out may vanish there.
- In a very wide window (seen at 21:9) the leaning horizon goes level far out on its lower side, with a faint line in the sky
  above it.
- An effect in battle that scatters sprites over the old screen's width does so in the middle only.
- In a window wider than 32:9 a large effect in battle can be seen a second time far out at the side.

The ground beyond 1024 dots needs nativeshvc 6.26 (`nshvc_mode7.whole_map`).

The game runs at 60 updates a second, as the original did.
