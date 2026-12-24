/* map_scroll_setup.c: a map's properties, and the scrolling and sizes that follow from them. */
#include <string.h>

#include "field/field_map.h"

MapProperties map_properties;
MapLayer map_layers[MAP_LAYERS];
CameraLimits camera_limits;

/*
 * @routine C0:166D MapLoadLayerSpeeds
 * WHAT IT DOES: Sets how layers 2 and 3 move by themselves and how far they follow the party.
 */
void MapLoadLayerSpeeds(void)
{
    for (unsigned layer = LAYER_2; layer <= LAYER_3; layer++) {
        const LayerMovement *movement = &layer_movements[map_properties.movement][layer - LAYER_2];

        pan_speed[layer] = (LayerSpeed){ movement->pan_x, movement->pan_y };
        map_layers[layer].share_x = movement->share_x;
        map_layers[layer].share_y = movement->share_y;
    }
}

/*
 * @routine C0:1729 MapResetScroll
 * WHAT IT DOES: Clears all the scrolling before a new map, then works out the layers' sizes and the first camera place.
 */
void MapResetScroll(void)
{
    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        map_layers[layer].x = 0;
        map_layers[layer].y = 0;
        map_layers[layer].row = STRIP_NONE;
        map_layers[layer].column = STRIP_NONE;
        scroll_speed[layer] = (LayerSpeed){ 0, 0 };
        pan_speed[layer] = (LayerSpeed){ 0, 0 };
    }
    MapLoadLayerSizes();
    MapPlaceCamera();
}

/* Holds one coordinate of the camera between two bounds. */
static u8 held_between(u8 place, u8 least, u8 most)
{
    if (place <= least) {
        return least;
    }
    return place > most ? most : place;
}

/*
 * @routine C0:177F MapPlaceCamera
 * WHAT IT DOES: Puts the camera on the party's place, but not so near the map's edge that what lies outside would show.
 */
void MapPlaceCamera(void)
{
    MapPlace edges = map_properties.edges;

    if (edges.x == 0 && edges.y == 0) {
        camera_limits = (CameraLimits){ .left = 0, .right = 0xFF, .top = 0, .bottom = 0xFF };
    } else {
        camera_limits = (CameraLimits){
            .left = 8, .right = (u8)(edges.x - 7),
            .top = 7, .bottom = (u8)(edges.y - 7)
        };
    }
    game.camera_place.x = held_between(game.arrival.x, camera_limits.left, camera_limits.right);
    game.camera_place.y = held_between(game.arrival.y, camera_limits.top, camera_limits.bottom);
}

/*
 * @routine C0:17E7 MapLoadLayerSizes
 * WHAT IT DOES: Takes over the width and height of the three layers.
 */
void MapLoadLayerSizes(void)
{
    layer1_mask_x = map_properties.layers[LAYER_1].last_column;
    layer1_mask_y = map_properties.layers[LAYER_1].last_row;
    for (unsigned layer = LAYER_2; layer <= LAYER_3; layer++) {
        map_layers[layer].last_column = map_properties.layers[layer].last_column;
        map_layers[layer].last_row = map_properties.layers[layer].last_row;
    }
}

enum { HALF_SCREEN = 7 };               /* tiles from the screen's edge to its middle */

/* A scroll of so many dots; the part of a dot stays as it was. */
static s32 scrolled_to(s32 place, int dots)
{
    return (s32)(s16)dots * 256 | (place & 0xFF);
}

/* A coordinate of a layer that follows layer 1 by its share, from a tile of its own: gives the scroll in dots, and the
   tile in the middle of the screen. */
static int following_scroll(u8 start, u8 share, u8 camera, u8 last, u8 *middle)
{
    int dots = start * 16 + share * camera;

    *middle = (u8)(dots >> 4) & last;
    return (dots - HALF_SCREEN * 16) & (last * 16 + 15);
}

/*
 * @routine C0:1B7B MapPlaceLayers
 * WHAT IT DOES: Sets the scroll of all three layers for the camera's place.
 * HOW: Layer 1 stands half a screen before the camera's tile. Layers 2 and 3 start at tiles the map gives and add the
 * camera's tile times their share, where 16 is as fast as layer 1.
 */
void MapPlaceLayers(void)
{
    MapPlace camera = map_layers[LAYER_1].middle;

    map_layers[LAYER_1].x = scrolled_to(map_layers[LAYER_1].x, (camera.x - HALF_SCREEN) * 16);
    map_layers[LAYER_1].y = scrolled_to(map_layers[LAYER_1].y, (camera.y - HALF_SCREEN) * 16);
    for (unsigned n = LAYER_2; n <= LAYER_3; n++) {
        MapLayer *layer = &map_layers[n];
        MapPlace start = map_properties.layers[n].start;
        int across = following_scroll(start.x, layer->share_x, camera.x, layer->last_column, &layer->middle.x);
        int down = following_scroll(start.y, layer->share_y, camera.y, layer->last_row, &layer->middle.y);

        layer->x = scrolled_to(layer->x, across);
        layer->y = scrolled_to(layer->y, down);
    }
}

/*
 * @routine C0:1CAD MapLoadProperties
 * WHAT IT DOES: Fetches the map's property record.
 */
void MapLoadProperties(void)
{
    map_properties = map_property_records[map_number];
    castle_dive_set_size();
}

/*
 * @routine C0:1CCE MapUnpackTileProperties
 * WHAT IT DOES: Takes over the properties of the map's kinds of tile: what can be walked on and how.
 */
void MapUnpackTileProperties(void)
{
    const TileProperties *properties = &map_tile_properties[map_properties.tile_properties];

    memcpy(tile_floors, properties->floors, sizeof tile_floors);
    memcpy(tile_exit_bits, properties->exits, sizeof tile_exit_bits);
}
