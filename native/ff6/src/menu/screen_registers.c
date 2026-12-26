/* screen_registers.c: the picture as the menus and the two kinds of ending scenes have it. */
#include "menu/menu_core.h"

TileMap menu_maps[3] = { MAP(64, 64), MAP(64, 64), MAP(64, 64) };
TileSet menu_letters_1 = TILES(16, 256);
TileSet menu_windows = TILES(16, WINDOWS_TILES);
TileSet menu_letters_3 = TILES(4, 1024);
TileSet menu_sprites = TILES(16, 512);

enum { SMALL_SPRITE = 8, LARGE_SPRITE = 16, EDGE = 8 };
enum { CUT_BY_1 = NSHVC_WIN1 | NSHVC_WIN1_INVERT, CUT_BY_2 = NSHVC_WIN2 | NSHVC_WIN2_INVERT };

/* Both windows keep the 8 dots at each side of the picture apart. */
static void set_window_edges(void)
{
    for (unsigned i = 0; i < 2; i++) {
        picture.window[i] = (nshvc_window){ .left = EDGE, .right = SCREEN_WIDTH - 1 - EDGE };
    }
}

static void set_sprites(TileSet *tiles)
{
    picture.sprite_tiles = tiles;
    picture.sprite_small = SMALL_SPRITE;
    picture.sprite_large = LARGE_SPRITE;
}

/* What a layer shows, whole tiles from the set's first on. */
static void set_layer(unsigned layer, TileSet *tiles, TileMap *map)
{
    picture.layer[layer].tiles = tiles;
    picture.layer[layer].map = map;
    picture.layer[layer].first_tile = 0;
    picture.layer[layer].big_tiles = false;
}

/*
 * @routine D4:CD48 MenuScreenRegisters
 * WHAT IT DOES: Sets the picture up for the menus.
 */
void MenuScreenRegisters(void)
{
    enum { ALL_LAYERS = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_4 };

    picture.mode = 1;
    picture.layer_3_front = true;
    set_sprites(&menu_sprites);
    set_layer(LAYER_1, &menu_letters_1, &menu_maps[LAYER_1]);
    set_layer(LAYER_2, &menu_windows, &menu_maps[LAYER_2]);
    set_layer(LAYER_3, &menu_letters_3, &menu_maps[LAYER_3]);
    set_layer(LAYER_4, NULL, NULL);
    for (unsigned layer = 0; layer < LAYERS; layer++) {
        picture.layer[layer].mosaic = 0;
        picture.layer[layer].scroll_x = 0;
        picture.layer[layer].scroll_y = 0;
    }
    picture_lines_off_all();

    picture.window_use[LAYER_1] = CUT_BY_1 | CUT_BY_2;
    for (unsigned layer = LAYER_2; layer <= LAYER_BACKDROP; layer++) {
        picture.window_use[layer] = CUT_BY_1;
    }
    set_window_edges();
    picture.window_main = ALL_LAYERS;
    picture.window_sub = 0;
    picture.main = ALL_LAYERS | SHOW_SPRITES;
    picture.sub = ALL_LAYERS;
}

/*
 * @routine D4:CF22 EndingWindowRegisters
 * WHAT IT DOES: Opens the ending's layers over all of the picture. The original cut them off in the 8 dots at each
 * side.
 */
static void EndingWindowRegisters(void)
{
    for (unsigned layer = 0; layer < LAYERS; layer++) {
        picture.window_use[layer] = CUT_BY_1;
    }
    set_window_edges();
    picture.window[0] = (nshvc_window){ PICTURE_LEFT, PICTURE_RIGHT };
}

/* Outside the edges the main screen is black, and the second screen is taken from the first. */
static void take_away_second_screen(u8 layers, bool half)
{
    picture.math_black = REGION_INSIDE;
    picture.math_off = REGION_NEVER;
    picture.math_with_sub = true;
    picture.math_subtract = true;
    picture.math_half = half;
    picture.math_layers = layers;
    picture.fixed_colour = 0;
}

/*
 * @routine D4:CE8C EndingPlainSceneRegisters
 * WHAT IT DOES: Sets the picture up for the ending scenes with flat layers.
 */
void EndingPlainSceneRegisters(TileSet *pictures, TileSet *letters)
{
    picture.mode = 1;
    picture.layer_3_front = true;
    set_sprites(&menu_sprites);
    set_layer(LAYER_1, pictures, &menu_maps[LAYER_1]);
    set_layer(LAYER_2, pictures, &menu_maps[LAYER_2]);
    set_layer(LAYER_3, letters, &menu_maps[LAYER_3]);
    EndingWindowRegisters();
    picture.main = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
    picture.sub = SHOW_2;
    take_away_second_screen(SHOW_1 | SHOW_SPRITES, true);
}

/*
 * @routine D4:CED7 EndingGroundSceneRegisters
 * WHAT IT DOES: Sets the picture up for the ending scenes that show the turning ground.
 */
void EndingGroundSceneRegisters(const GroundScene *scene)
{
    picture.mode = 7;
    set_sprites(scene->sprites);
    picture.mode7.tiles = scene->ground;
    picture.mode7.map = scene->ground_map;
    picture.mode7.outside = 0;
    picture.mode7.flip_x = false;
    picture.mode7.flip_y = false;
    set_layer(LAYER_1, NULL, NULL);     /* the ground takes its place */
    set_layer(LAYER_2, scene->backdrop, scene->backdrop_map);
    picture.layer[LAYER_2].scroll_x = 0;
    set_layer(LAYER_3, NULL, NULL);
    EndingWindowRegisters();
    picture.main = SHOW_1 | SHOW_2 | SHOW_SPRITES;
    picture.sub = SHOW_SPRITES;
    take_away_second_screen(SHOW_1, false);
}
