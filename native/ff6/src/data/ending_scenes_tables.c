/* ending_scenes_tables.c: the sections of ending_scenes_tables.h. */
#include "data/ending_scenes_tables.h"

const Tile (*ending_ground_art)[ENDING_GROUND_TILES];
const u8 (*ending_ground_maps)[ENDING_GROUND_ROWS][ENDING_GROUND_SIDE];
const s16 *ending_sines;

const Tile *ending_sprite_art;
const Tile *ending_extra_art;
const Tile *ending_letter_art;
const Tile *credit_spread_art;
const Tile *ending_small_art;
const Tile *ending_common_figures, *ending_second_figures, *ending_gau_figures, *ending_shadow_figures;

MenuPictures ending_scene_pictures;
MenuPictures ending_moves;
MenuPictures ending_map_lists;

const Tile *ending_flat_art;
const Cell (*ending_flat_cells)[32];
const Cell (*ending_behind_cells)[32];
const Cell (*ending_part_cells)[32];
const Cell (*ending_pieces)[ENDING_PIECE_HEIGHT][ENDING_PIECE_WIDTH];

const u16 (*ending_colours)[16];

const Tile *the_end_art;
const u16 *the_end_colours;

void data_bind_ending_scenes(void)
{
    DATA_BIND(ending_ground_art, "ending_ground_art", GROUND_TILE_SETS);
    DATA_BIND(ending_ground_maps, "ending_ground_maps", ENDING_GROUNDS);
    DATA_BIND(ending_sines, "ending_sines", 256);

    DATA_BIND(ending_sprite_art, "ending_sprite_art", ENDING_SPRITE_TILES);
    DATA_BIND(ending_extra_art, "ending_extra_art", ENDING_EXTRA_TILES);
    DATA_BIND(ending_letter_art, "ending_letter_art", ENDING_NAME_TILES);
    DATA_BIND(credit_spread_art, "credit_spread_art", CREDIT_SPREAD_TILES);
    DATA_BIND(ending_small_art, "ending_small_art", ENDING_SMALL_TILES);
    DATA_BIND(ending_common_figures, "ending_common_figures", COMMON_FIGURE_TILES);
    DATA_BIND(ending_second_figures, "ending_second_figures", SECOND_FIGURE_TILES);
    DATA_BIND(ending_gau_figures, "ending_gau_figures", GAU_FIGURE_TILES);
    DATA_BIND(ending_shadow_figures, "ending_shadow_figures", SHADOW_FIGURE_TILES);

    menu_pictures_bind(&ending_scene_pictures, "ending_scene_pictures", SCENE_PICTURE_LISTS);
    DATA_BIND(ending_moves.lists, "ending_moves_lists", MOVES_LISTS);
    DATA_BIND(ending_moves.frames, "ending_moves_frames", 0);
    DATA_BIND(ending_map_lists.lists, "ending_map_lists_lists", PIECES_LISTS);
    DATA_BIND(ending_map_lists.frames, "ending_map_lists_frames", 0);

    DATA_BIND(ending_flat_art, "ending_flat_art", ENDING_FLAT_TILES);
    DATA_BIND(ending_flat_cells, "ending_flat_cells", ENDING_FLAT_ROWS);
    DATA_BIND(ending_behind_cells, "ending_behind_cells", ENDING_FLAT_ROWS);
    DATA_BIND(ending_part_cells, "ending_part_cells", ENDING_PART_ROWS);
    DATA_BIND(ending_pieces, "ending_pieces", ENDING_PIECES);

    DATA_BIND(ending_colours, "ending_colours", ENDING_SETS);

    DATA_BIND(the_end_art, "the_end_art", THE_END_TILES);
    DATA_BIND(the_end_colours, "the_end_colours", THE_END_COLOURS);
}
