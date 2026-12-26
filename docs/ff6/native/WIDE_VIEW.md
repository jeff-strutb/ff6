# The wide view

The window's shape sets how much of the game is seen, and every screen fills it. At 4:3 the picture is the original's 256
columns by 224 lines. A wider window keeps the 224 lines and shows more columns: about 341 at 16:9, about 450 at 21:9. One
narrower than 4:3 keeps the 256 columns and shows more rows above and below, down to 8:7, where there are 19 more of each. That
is the narrowest picture: in a window narrower still it stands in the middle, with black above and below it. Phones and tablets
always have the game on its side. Dots keep their size and shape: nothing is stretched, and all that is added is the game's own
art.

The shape may change at any time, by a window that is drawn larger: the next picture has
the new one, in the middle of a battle, a scene or a menu, and under the pause screen as well (`src/system/main.c`). Whatever
is worked out from the shape is worked out in every frame.

The original kept its outermost columns and lines black on most screens. They are filled too, at every shape.

The game's own screen stays columns 0 to 255 and lines 0 to 223, in the middle of the picture. Rules, scripts and the
places of figures count as they always did; columns left of the screen and lines above it are below 0, the others go on
from 256 and 224 (`src/video/view.h`, `src/video/picture.h`). A screen says that it has something there (`picture.wide`,
`picture.tall`, or `picture.side_ground` for the menus); else it is black.

| Where | What a window of another shape shows |
|---|---|
| Towns and dungeons | More of the map, to the sides or above and below. Black only past the edge of a map that has edges, is smaller than the picture and is not in the list of `src/field/map_sides.c`, or where a map without edges would show a second time. Near an edge, and near the two ends of a map without edges, the picture stops there; a backdrop with a speed of its own stops at its own ends (`src/field/field_view.c`). Beside 69 small maps, most of them one screen wide, the woods, rocks, water, walls or the dark round a room go on: the map's last few columns to and fro as in a mirror, so few that no house or well is seen twice, or what its layout holds there. Nobody walks there, and the camera stops where it did. A small map without edges has sides only while the camera stands at its middle. Beside the opera's castle, which is scenery on a stage, hangs the opera house's own curtain, before everybody who leaves the stage; it takes the scene's light and scrolls with the castle down to its gold hem (`src/field/map_sides.c`). Where Figaro Castle draws in its wings and dives, it is whole from edge to edge (`src/field/castle_dive.c`). The far mountains and the far sky behind some maps go on without an end or a break (`far_column`). Rooms next door that the original never showed from where the party can walk are left dark, and nobody in them is drawn; one that the original did show is there whole. They come into sight when a script takes the screen there (`src/field/map_rooms.c`). Dialogue windows stay in the middle |
| World map, flying and on foot | More of the real map. The ground layer grows to 128 or all 256 squares when the far ground needs it (`src/world/ground_tiles.c`). The sky, the leaning horizon and its haze go on to the sides and are shown in step with the screen's own while the airship takes off and lands, the sky upwards and the ground downwards; the small map stands in the picture's right corner |
| Battles | The background goes on at both sides: 17 of the 56 repeat without a seam, and most others are mirrored at the edges (`src/btlgfx/wide_layers.c`). The colosseum is neither: it is one arena, and its stands, rail and wall go on along the same oval at both sides, with sand before them and the battlements above (`src/menu/arena_sides.c`). What a mirror would show twice though it is there once is left out: beside the lone tree in the field are only the hills, and beside the last battle's three statues the lights and clouds of their own pictures. The town with the rock has the rock at both sides. In the town's street, by night and by day, the staircase at the right comes down to the ground, made of its own tiles, before the brick wall (`staircase_to_right`). Seventeen more, that street among them, go on as the place they are, laid cell by cell from their own tiles: house fronts with more bays, the hall with its pillars and its slanting wall but no second picture frame, cliffs and cave walls with more rock, the bastion's wall, the arcade in the cave, planks in another order, the rampart without a second tower (`src/btlgfx/ground_sides.c`). Something that the edge cut through, such as the raft, a rock or the claw over the snakes, gets its other half. Below the river with the raft, the hall with the slanting wall and the slanting boards the ground is laid, as in a tall picture. Beside the airship is its own sky from the map of clouds, and where the screen cut the ship off at the right it goes on as it is in the picture that has the whole of it; below, its deck goes on as in a tall picture (`ground_beside_ship`). The ghost train goes on to the picture's edge and beyond, with the rest of the locomotive and its coaches from the field's map of the train, in the monster's colours. Poltergeist's picture ends in a straight line through his haunch and foot, and they are rounded off with ten columns of his own dots, turned round and one shade darker. Both are drawn with the figure and move, turn and fade with it, and a touch on the longer train counts (`src/btlgfx/enemy_beside.c`). Large enemies that the screen cut off at the right while the party is between them are whole while an attack has them on a layer (`enemies_cut_on_layer`). An effect that fills the screen goes on too, one that was cut off at an edge of the screen goes on there as in a mirror, and one that slides in or out does so past the picture's edge (`wide_layer_part`). Round windows, such as Ultima's dome, keep their own edge past the old one; only a line that is opened from edge to edge fills the picture (`edges_in_picture`). The background fills the picture and the menu windows lie over it, where they always were: beside and below them it goes on as in a mirror, from a row chosen for each background, and the two skies go round. In a window narrower than 4:3 the menu windows are at its foot, the background begins at its head, and the figures stand in the middle of the room between (`wide_layers_stand`, `picture.lowered_by`). The ground down to the foot is laid from the background's own floor tiles, each chosen by how well its edges go on from its neighbours', so that nothing is mirrored and no band comes back (`src/btlgfx/laid_ground.c`). At a place that is drawn the battle stands right above the touch controls, the picture is shown once, and above it is more of what is there: over the airship the map of clouds that its picture was made from, over the opera's stage, the rafters, the mine cart and the last battle's statues the dark, over the last of its backgrounds the rays the other way up. The raft on the river and the rails before the ghost train go with the figures too, but the landscape behind them stays at the picture's head, and more water or dark ground is laid between the two |
| Menus | The original's screen in the middle, and the ground of the player's window pattern all round it (`picture.side_ground`), shaded once from top to bottom. The saved games' windows are shaded each for itself, the ground round them is not (`src/menu/line_table_channels.c`). Where one saved game is asked about, the ground is that game's own pattern. When two pages slide, the pattern beside them slides along. On the colosseum's screen with the two fighters the arena itself goes on round the windows, as in the battle (`src/menu/colosseum_backdrop.c`) |
| Title, the march with the credits, the two scenes of the breaking world | All of it: sky, clouds, mountains, ground and snow go on to the edges, the logo and the credits stay in the middle. The title's lightning strikes anywhere across the picture |
| Rides and scenes of the world map | Beside the mine cart's tunnel more of the machines of its walls go by (`trench_walls_beside`); the original had black bands above and below it, which are filled. The beams and rays reach the edges, and the row of blasts begins one blast further right (`src/world/blast_scenes.c`) |
| Ending | The ground, sky and backdrops go on to the edges; the credits and names stay in the middle. The table of the cast scenes goes on at both sides, and the light on it falls off aslant there as it does on the old screen (`cell_of_light`). What comes in from the side begins past the picture's edge, early enough to be on the old screen when it always was. The airship that hangs in from above stays at the top. The stars of THE END fly to the edges |

Known limits:

- Rooms that lie side by side on one map can be seen from each other where the original showed them so too, from some place
  in the room.
- A script that takes the screen over the dark to another room has that room appear at once, as its first tile comes to the
  original's edge.
- When two pages of a menu slide, the windows come and go at the edge of the original's screen, not of the picture.
- A layer of an attack in small tiles that moves more than 120 dots goes round as in the original.
- In a window wider than about 16:9 a map or backdrop may be narrower than the picture: the ends of a backdrop then show as a
  seam, and a small map has black beside it, but for those in `src/field/map_sides.c`. Map 275 and map 414 are not in it:
  entered by themselves they do not show their real picture, so what belongs beside them is open.
- Somebody a script puts beside the old screen waits unseen until they move. On a wide picture they may then appear at the
  side at once, and one who walks out may vanish there.
- On Windows a picture under the pause screen takes a new shape without being drawn anew, as there is no run-ahead there: what
  comes into view is right once the game goes on.
- In a very wide window (seen at 21:9) the leaning horizon goes level far out on its lower side, with a faint line in the sky
  above it.
- An effect in battle that scatters sprites over the old screen's width does so in the middle only.
- In a window wider than 32:9 a large effect in battle can be seen a second time far out at the side.

The ground beyond 1024 dots needs nativeshvc 6.26 (`nshvc_mode7.whole_map`).

The game runs at 60 updates a second, as the original did.
