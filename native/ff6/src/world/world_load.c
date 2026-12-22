/* Loading the two large world maps for the airship, the chocobo and the walking party. */
#include "data/field_objects_tables.h"
#include "field/field.h"
#include "sound/sound.h"
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

#include <string.h>

WorldViewMode world_view_mode;
s16 world_centre_screen_x;
u8 world_map[WORLD_SIDE][WORLD_SIDE];
SkyEnemyPlace sky_enemy_places[SKY_ENEMY_PLACES];

/* Where the parts of the sprites' art go. Each is loaded over the end of the one before. */
enum { ART_COMMON = 0, ART_PARTY = 64, ART_WORLD = 256, ART_TRAVEL = 320 };

/* The song: the one that plays if the script holds it, the marked ground's if that was landed on, otherwise one of
   four, by world and by an event flag. */
static void start_song(unsigned travel)
{
    enum { SONG_MARKED_GROUND = 0x19 };

    if (!event_flag(FLAG_SONG_HELD)) {
        if (event_flag(FLAG_ON_MARKED_GROUND)) {
            game.song = SONG_MARKED_GROUND;
        } else {
            game.song = world_songs[travel][game.map][event_flag(FLAG_OTHER_WORLD_SONG)];
        }
    }
    SoundRequest(SOUND_SONG, game.song, SOUND_FULL, 0);
}

/* The colours of the world: the ground's, then the sprites'. */
static void load_colours(void)
{
    memcpy(&picture.colours[0], world_color_sets[WORLD_COLOURS_GROUND_1 + game.map], sizeof world_color_sets[0]);
    memcpy(&picture.colours[WORLD_SPRITE_COLOURS], world_color_sets[WORLD_COLOURS_SPRITES_1 + game.map],
           sizeof world_color_sets[0]);
}

/* The sky above the horizon, for those who see one. */
static void load_backdrop(void)
{
    WorldSendLayerGraphics(&world_sky_art);
    WorldSendLayerMaps(world_sky_cells);
}

/* The party's sprites, and what goes with the way it travels. */
static void load_sprites(const WorldArt *party, const WorldArt *travel)
{
    WorldSendSpriteGraphics(ART_COMMON, &world_common_sprites);
    WorldSendSpriteGraphics(ART_PARTY, party);
    WorldSendSpriteGraphics(ART_WORLD, &world_sprites_of[game.map]);
    WorldApplyColourChange();
    WorldSendSpriteGraphics(ART_TRAVEL, travel);
}

/* The same for the airship and on foot, which have their sprites in common. */
static void load_party_sprites(void)
{
    WorldArt party = {
        game.map == WORLD_OF_BALANCE ? world_party_sprites_1 : world_party_sprites_2, WORLD_PARTY_SPRITE_TILES
    };
    WorldArt travel = { world_more_sprites, WORLD_MORE_SPRITE_TILES };

    load_sprites(&party, &travel);
}

/* The ground's tiles and the map, each left alone once if it is still there from before; then the part of the map
   round the party is laid. */
static void load_ground(void)
{
    if (map_change.world_flags & WORLD_TILES_KEPT) {
        map_change.world_flags &= (u8)~WORLD_TILES_KEPT;
    } else {
        WorldGroundTilesSend(&world_ground_sets[game.map]);
        WorldFetchSea();
    }
    if (map_change.world_flags & WORLD_MAP_KEPT) {
        map_change.world_flags &= (u8)~WORLD_MAP_KEPT;
    } else {
        memcpy(world_map, world_maps[game.map], sizeof world_map);
        WorldApplyMapChanges();
    }
    WorldGroundLayLarge();
}

/* The view's place, from the party's square; `within` is how many dots into the square it lies. */
static void place_on_square(u32 within)
{
    world_place_x = game.world_place.x * WORLD_SQUARE + within * WORLD_DOT;
    world_place_y = game.world_place.y * WORLD_SQUARE + within * WORLD_DOT;
}

/* Where on the screen the middle of the view lies: low down for a ride, a little above the middle on foot. */
enum { RIDE_CENTRE_DOWN = 0xD0, WALK_CENTRE_DOWN = 0x70 };
static void centre_view(u16 down)
{
    world_centre_screen_x = 0x80;
    world_view.centre_y = down;
}

/* Four places for the enemies that roam the sky, out of the table of chances. A place begins with the number the one
   before ended on, so that its column goes with the other's row. */
static void place_sky_enemies(void)
{
    u8 at;

    game.field_random += 3;
    at = game.field_random;
    for (unsigned i = 0; i < SKY_ENEMY_PLACES; i++) {
        sky_enemy_places[i].column = random_table[at] % 64;
        at++;
        sky_enemy_places[i].row = random_table[at] / 4;
    }
}

/*
 * @routine EE:8422 WorldLoadAirship
 * WHAT IT DOES: Loads the world map for flying over it.
 * HOW: After a battle that the flight met, place, view and script are as they were; otherwise the place is the party's
 * square. The marked ground's song can never play here, as its flag is cleared at the start.
 */
void WorldLoadAirship(void)
{
    bool goes_on = (map_change.world_flags & WORLD_BATTLE) != 0;

    WorldClearRegisters(goes_on);
    event_flag_set(FLAG_ON_MARKED_GROUND, false);
    if (!goes_on) {
        place_on_square(0);
        centre_view(RIDE_CENTRE_DOWN);
    }
    world_picture_routine = WORLD_PICTURE_AIRSHIP;
    world_view_mode = VIEW_AIRSHIP;
    world_beat.frames_left = 1;
    start_song(TRAVEL_AIRSHIP);
    load_colours();
    load_backdrop();
    load_party_sprites();
    load_ground();
    place_sky_enemies();
}

/* The leader's riding pictures, from his own set, and his colours. */
static void load_rider(void)
{
    enum { TILE_ABOVE = 0xAC, TILE_BELOW = 0xBC, PALETTE = 2 };
    enum { UPPER_HALF = 12, LOWER_HALF = 18 };  /* the first of two tiles each in a set of pictures */
    const Tile *set = &object_tiles[object_picture_sets[map_change.leader_pictures]];

    tiles_write(&world_sprite_tiles, TILE_ABOVE, &set[UPPER_HALF], 2);
    tiles_write(&world_sprite_tiles, TILE_BELOW, &set[LOWER_HALF], 2);
    memcpy(&picture.colours[WORLD_SPRITE_COLOURS + PALETTE * SET_COLOURS],
           object_colour_sets[map_change.leader_colours & 7], sizeof object_colour_sets[0]);
}

/*
 * @routine EE:86CC WorldLoadChocobo
 * WHAT IT DOES: Loads the world map for riding over it on a chocobo.
 * HOW: The party stands in the middle of its square, and the ride starts the way it faces. Headings go round to the
 * left, facings to the right. (The original took the way from the wrong place, and so knew only north and south.)
 */
void WorldLoadChocobo(void)
{
    enum { WAYS = 4, QUARTER_TURN = WORLD_WHOLE_TURN / WAYS, MIDDLE = 8 };

    WorldClearRegisters(false);
    start_song(TRAVEL_CHOCOBO);
    map_change.has_heading = true;
    map_change.heading = (u16)((WAYS - game.return_facing) % WAYS * QUARTER_TURN);
    map_change.height = 0;
    place_on_square(MIDDLE);
    load_colours();
    load_backdrop();
    load_sprites(&world_chocobo_sprites, &world_more_chocobo_sprites);
    load_ground();
    world_picture_routine = WORLD_PICTURE_CHOCOBO;
    world_view_mode = VIEW_CHOCOBO;
    centre_view(RIDE_CENTRE_DOWN);
    load_rider();
}

/*
 * @routine EE:89E0 WorldLoadWalking
 * WHAT IT DOES: Loads the world map for walking on it.
 * HOW: Like the other two without the sky. The sprites' first palette is their second too. The leader stands facing
 * the way the party came back to the map with.
 */
void WorldLoadWalking(void)
{
    WorldClearRegisters(false);
    start_song(TRAVEL_ON_FOOT);
    buttons.pressed = 0;
    world_party_place_x = (u16)(game.world_place.x * 256);
    world_party_place_y = (u16)(game.world_place.y * 256);
    ground_view_follow_party();
    load_colours();
    load_party_sprites();
    load_ground();
    memcpy(&picture.colours[WORLD_SPRITE_COLOURS + SET_COLOURS], &picture.colours[WORLD_SPRITE_COLOURS],
           SET_COLOURS * sizeof picture.colours[0]);

    world_next_map = game.map;
    world_next_map_flags = game.map_flags;
    world_party_facing = game.return_facing;
    world_leader_pose = world_walk_poses[world_party_facing][0];
    world_picture_routine = WORLD_PICTURE_ON_FOOT;
    world_view_mode = VIEW_ON_FOOT;
    centre_view(WALK_CENTRE_DOWN);
}
