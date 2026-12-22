/* cutscene_tables.c: the cutscenes' data bound to its sections (cutscene_tables.h). */
#include "data/cutscene_tables.h"

const Tile *title_picture_tiles;
const Cell (*title_picture_map)[TITLE_MAP_SIDE];
const Cell (*title_next_rows)[SCENE_MAP_SIDE];
const Cell (*title_far_cells)[SCENE_MAP_SIDE];
const Cell (*title_near_cells)[SCENE_MAP_SIDE];
const Tile *title_far_art, *title_near_art, *title_sprite_art;
#if JP
const Cell *title_revealed_cells;
#endif

const Tile *march_ground_art;
const Cell (*march_ground_cells)[MARCH_GROUND_SIDE];
const Tile *march_sky_art, *march_sprite_art, *credits_art;
const Cell (*march_sky_cells)[SCENE_MAP_SIDE];
const u16 *march_shades;

const Tile *shrink_art;
const Cell (*shrink_cells)[SCENE_MAP_SIDE];
const Tile *split_art, *split_sprite_art;
const Cell (*split_cells)[SCENE_MAP_SIDE];

const u16 (*cutscene_palettes)[SCENE_COLOURS];
const ScenePiece *picture_pieces;
const ScenePicture *sprite_pictures;
const u16 *cutscene_list_starts;
const SceneListEntry *cutscene_list_entries;

const WalkerPiece *walker_pieces;
const CreditsPage *credits_pages;
const PlacedLetter *credits_letters_placed;

const ScreenPlace *crack_places;
const ScreenPlace *burst_places;

void data_bind_cutscene(void)
{
    DATA_BIND(title_picture_tiles, "title_picture_tiles", TITLE_TILES);
    DATA_BIND(title_picture_map, "title_picture_map", TITLE_MAP_SIDE);
    DATA_BIND(title_next_rows, "title_next_rows", TITLE_NEXT_ROWS);
    DATA_BIND(title_far_cells, "title_far_cells", TITLE_WAVE_ROWS);
    DATA_BIND(title_near_cells, "title_near_cells", TITLE_WAVE_ROWS);
    DATA_BIND(title_far_art, "title_far_art", TITLE_FAR_TILES);
    DATA_BIND(title_near_art, "title_near_art", TITLE_NEAR_TILES);
    DATA_BIND(title_sprite_art, "title_sprite_art", TITLE_SPRITE_TILES);
#if JP
    DATA_BIND(title_revealed_cells, "title_revealed_cells", SCENE_MAP_SIDE);
#endif

    DATA_BIND(march_ground_art, "march_ground_art", MARCH_GROUND_TILES);
    DATA_BIND(march_ground_cells, "march_ground_cells", MARCH_GROUND_SIDE);
    DATA_BIND(march_sky_art, "march_sky_art", MARCH_SKY_TILES);
    DATA_BIND(march_sprite_art, "march_sprite_art", MARCH_SPRITE_TILES);
    DATA_BIND(credits_art, "credits_art", CREDITS_TILES);
    DATA_BIND(march_sky_cells, "march_sky_cells", MARCH_SKY_ROWS);
    DATA_BIND(march_shades, "march_shades", SCREEN_LINES);

    DATA_BIND(shrink_art, "shrink_art", SHRINK_TILES);
    DATA_BIND(shrink_cells, "shrink_cells", SHRINK_ROWS);
    DATA_BIND(split_art, "split_art", SPLIT_TILES);
    DATA_BIND(split_sprite_art, "split_sprite_art", SPLIT_SPRITE_TILES);
    DATA_BIND(split_cells, "split_cells", SPLIT_ROWS);

    DATA_BIND(cutscene_palettes, "cutscene_palettes", CUTSCENE_PALETTES);
    DATA_BIND(picture_pieces, "scene_picture_pieces", 0);
    DATA_BIND(sprite_pictures, "scene_pictures", 0);
    DATA_BIND(cutscene_list_starts, "cutscene_list_starts", CUTSCENE_LISTS);
    DATA_BIND(cutscene_list_entries, "cutscene_list_entries", 0);

    DATA_BIND(walker_pieces, "walker_pieces", WALKER_PIECES);
    DATA_BIND(credits_pages, "credits_pages", 0);
    DATA_BIND(credits_letters_placed, "credits_letters_placed", 0);

    DATA_BIND(crack_places, "crack_places", CRACK_PLACES);
    DATA_BIND(burst_places, "burst_places", BURST_PLACES);
}
