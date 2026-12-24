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
| Towns and dungeons | More of the map, to the sides or above and below. Black only past the edge of a map that has edges, is smaller than the picture and is not in the list of `src/field/map_sides.c`, or where a map without edges would show a second time. Near an edge, and near the two ends of a map without edges, the picture stops there; a backdrop with a speed of its own stops at its own ends (`src/field/field_view.c`). Beside 66 small maps, most of them one screen wide, the woods, rocks, water, walls or the dark round a room go on: the map's last few columns to and fro as in a mirror, so few that no house or well is seen twice, or what its layout holds there. Nobody walks there, and the camera stops where it did. A small map without edges has sides only while the camera stands at its middle. Beside the opera's castle, which is scenery on a stage, hangs the opera house's own curtain, before everybody who leaves the stage; it takes the scene's light and scrolls with the castle down to its gold hem (`src/field/map_sides.c`). Where Figaro Castle draws in its wings and dives, it is whole from edge to edge (`src/field/castle_dive.c`). Dialogue windows stay in the middle |
| World map, flying and on foot | More of the real map. The ground layer grows to 128 or all 256 squares when the far ground needs it (`src/world/ground_tiles.c`). The sky, the leaning horizon and its haze go on to the sides and are shown in step with the screen's own while the airship takes off and lands, the sky upwards and the ground downwards; the small map stands in the picture's right corner |
| Battles | The background goes on at both sides: 18 of the 56 repeat without a seam, and most others are mirrored at the edges (`src/btlgfx/wide_layers.c`). What a mirror would show twice though it is there once is left out: beside the lone tree in the field are only the hills, and beside the last battle's three statues the lights and clouds of their own pictures. The town with the rock has the rock at both sides. In the town's street, by night and by day, the staircase at the right comes down to the ground, made of its own tiles, before the brick wall (`staircase_to_right`). Below the beach with steps and the hall with the slanting wall the ground is laid, as in a tall picture. Beside the airship is its own sky from the map of clouds, and where the screen cut the ship off at the right it goes on as it is in the picture that has the whole of it; below, its deck goes on as in a tall picture (`ground_beside_ship`). The ghost train goes on to the picture's edge and beyond, with the rest of the locomotive and its coaches from the field's map of the train, in the monster's colours. Poltergeist's picture ends in a straight line through his haunch and foot, and they are rounded off with ten columns of his own dots, turned round and one shade darker. Both are drawn with the figure and move, turn and fade with it, and a touch on the longer train counts (`src/btlgfx/enemy_beside.c`). An effect that fills the screen goes on too, and round windows, such as Ultima's dome, keep their own edge past the old one; only a line that is opened from edge to edge fills the picture (`edges_in_picture`). The background fills the picture and the menu windows lie over it, where they always were: beside and below them it goes on as in a mirror, from a row chosen for each background, and the two skies go round. In a window narrower than 4:3 the menu windows are at its foot, the background begins at its head, and the figures stand in the middle of the room between (`wide_layers_stand`, `picture.lowered_by`). The ground down to the foot is laid from the background's own floor tiles, each chosen by how well its edges go on from its neighbours', so that nothing is mirrored and no band comes back (`src/btlgfx/laid_ground.c`). At a place that is drawn the battle stands right above the touch controls, the picture is shown once, and above it is more of what is there: over the airship the map of clouds that its picture was made from, over the opera's stage, the rafters, the mine cart and the last battle's statues the dark, over the last of its backgrounds the rays the other way up. The raft on the river and the rails before the ghost train go with the figures too, but the landscape behind them stays at the picture's head, and more water or dark ground is laid between the two |
| Menus | The original's screen in the middle, and the ground of the player's window pattern all round it (`picture.side_ground`), shaded once from top to bottom. The saved games' windows are shaded each for itself, the ground round them is not (`src/menu/line_table_channels.c`) |
| Title, the march with the credits, the two scenes of the breaking world | All of it: sky, clouds, mountains, ground and snow go on to the edges, the logo and the credits stay in the middle |
| Rides and scenes of the world map | The mine cart's tunnel fills the picture; the original had black bands above and below it. The beams, rays and blasts reach the edges |
| Ending | The ground, sky and backdrops go on to the edges; the credits and names stay in the middle. The table of the cast scenes goes on at both sides, and the light on it falls off aslant there as it does on the old screen (`cell_of_light`). What comes in from the side begins past the picture's edge, early enough to be on the old screen when it always was. The airship that hangs in from above stays at the top. The stars of THE END fly to the edges |

Known limits:

- Some battle backgrounds that are mirrored show a large thing doubled at the edge: the corner of the room with the
  paintings (32) with a second, empty frame, the roofs of 4 and 43, which come to a point, the buildings of 8, 19, 30 and
  39, and the stairs of 13. The far ends of the two cliffs (11) and the walls of 22, 26, 40, 45 and 55 are in pairs too, but
  have no seam.
- Rooms that lie side by side on one map can be seen from each other.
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
