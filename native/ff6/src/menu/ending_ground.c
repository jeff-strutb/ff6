/*
 * ending_ground.c: the ending's turning ground, the sprites' pictures that go
 * with it, and the backdrop some of its scenes have above it.
 */
#include "data/world_ground_tables.h"
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"

enum { BACKDROP_TILES = 209, BACKDROP_SIDE = 32, BACKDROP_ROWS = 16 };

static TileSet ending_ground_tiles = TILES(256, ENDING_GROUND_TILES);
TileMap ending_ground_map = MAP(ENDING_GROUND_SIDE, ENDING_GROUND_SIDE);
static TileSet ending_backdrop_tiles = TILES(16, BACKDROP_TILES);
static TileMap ending_backdrop_map = SCENE_MAP(BACKDROP_SIDE, BACKDROP_SIDE, ALL_PALETTES);

void ending_ground_picture(void)
{
    const GroundScene scene = {
        .ground = &ending_ground_tiles, .backdrop = &ending_backdrop_tiles, .sprites = &menu_sprites,
        .ground_map = &ending_ground_map, .backdrop_map = &ending_backdrop_map
    };

    EndingGroundSceneRegisters(&scene);
}

/*
 * @routine C3:D706 EndingMapLayOut
 * WHAT IT DOES: Lays one of the grounds: its set of tiles, and its map, whose lower half is the upper one again.
 */
static void lay_ground(EndingGround ground, TileSet *tiles, TileMap *map)
{
    unsigned set = ground <= GROUND_RECEDE ? GROUND_TILES_SMALLER : GROUND_TILES_LARGER;

    tiles_write(tiles, 0, ending_ground_art[set], ENDING_GROUND_TILES);
    for (unsigned y = 0; y < ENDING_GROUND_SIDE; y++) {
        const u8 *row = ending_ground_maps[ground][y % ENDING_GROUND_ROWS];

        for (unsigned x = 0; x < ENDING_GROUND_SIDE; x++) {
            *map_at(map, x, y) = (Cell){ .tile = row[x] };
        }
    }
    map_changed(map, 0, ENDING_GROUND_SIDE);
}

/*
 * @routine C3:D439 EndingSendLetters
 * WHAT IT DOES: Puts the credits' letters among the sprites, as they are and once more with an empty tile behind each,
 * and some small letters of the menus.
 */
static void EndingSendLetters(void)
{
    tiles_write(&menu_sprites, ENDING_SPRITES_LETTERS, ending_letter_art, CREDIT_LETTERS);
    tiles_write(&menu_sprites, ENDING_SPRITES_SPREAD, credit_spread_art, CREDIT_SPREAD_TILES);
    tiles_write(&menu_sprites, ENDING_SPRITES_SMALL, ending_small_art, ENDING_SMALL_TILES);
}

/* A ground, the letters, and the pictures of what flies over it. */
static void lay_scene(EndingGround ground)
{
    EndingSendLetters();
    tiles_write(&menu_sprites, ENDING_SPRITES_FIGURES, ending_sprite_art, ENDING_SPRITE_TILES);
    lay_ground(ground, &ending_ground_tiles, &ending_ground_map);
}

/*
 * @routine C3:D40C EndingGroundProducer
 * WHAT IT DOES: Lays the ground of the producer's scene, which has the credits alone over it.
 */
void EndingGroundProducer(void)
{
    EndingSendLetters();
    lay_ground(GROUND_PRODUCER, &ending_ground_tiles, &ending_ground_map);
}

/*
 * @routine C3:D522 EndingGroundDirector
 * WHAT IT DOES: Lays the ground of the director's scene and the two short flights.
 */
void EndingGroundDirector(void)
{
    lay_scene(GROUND_DIRECTOR);
}

/*
 * @routine C3:D573 EndingGroundSea
 * WHAT IT DOES: Lays the ground that the engineers' scene and those after it share.
 */
void EndingGroundSea(void)
{
    lay_scene(GROUND_SEA);
}

/*
 * @routine C3:D5AA EndingGroundField
 * WHAT IT DOES: Lays the ground of the field planners' scene.
 */
void EndingGroundField(void)
{
    lay_scene(GROUND_FIELD);
}

/*
 * @routine C3:D5DA EndingGroundDesigners
 * WHAT IT DOES: Lays the ground of the designers' scene.
 */
void EndingGroundDesigners(void)
{
    lay_scene(GROUND_DESIGNERS);
}

/*
 * @routine C3:D60A EndingGroundRecede
 * WHAT IT DOES: Lays the ground of the receding scene; nothing is over it.
 */
void EndingGroundRecede(void)
{
    lay_ground(GROUND_RECEDE, &ending_ground_tiles, &ending_ground_map);
}

/*
 * @routine C3:D57F EndingGroundForWorld
 * WHAT IT DOES: Lays the ground of the engineers' scene without letters and sprites, for the world map.
 */
void EndingGroundForWorld(TileSet *tiles, TileMap *map)
{
    lay_ground(GROUND_SEA, tiles, map);
}

/*
 * @routine C3:D144 EndingSendExtraSprites
 * WHAT IT DOES: Puts the pictures among the sprites that only the last names' scene has.
 */
void EndingSendExtraSprites(void)
{
    tiles_write(&menu_sprites, ENDING_SPRITES_EXTRA, ending_extra_art, ENDING_EXTRA_TILES);
}

/*
 * @routine C3:D4D3 EndingSendBackdrop
 * WHAT IT DOES: Puts up the backdrop above the ground: half of the world map's sky, in front of the sprites behind it.
 */
void EndingSendBackdrop(void)
{
    enum { CELLS = BACKDROP_SIDE * BACKDROP_ROWS };

    tiles_write(&ending_backdrop_tiles, 0, world_sky_art.tiles, BACKDROP_TILES);
    map_fill(&ending_backdrop_map, 0, BACKDROP_ROWS, BACKDROP_SIDE, BACKDROP_SIDE - BACKDROP_ROWS, (Cell){ 0 });
    for (unsigned n = 0; n < CELLS; n++) {
        Cell cell = world_sky_cells[n];

        cell.priority = 1;
        *map_at(&ending_backdrop_map, n % BACKDROP_SIDE, n / BACKDROP_SIDE) = cell;
    }
    map_changed(&ending_backdrop_map, 0, BACKDROP_ROWS);
}
