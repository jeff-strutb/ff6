/* picture_handles.c: the engine's copies of the tile sets and maps (picture_handles.h). */
#include <stdlib.h>

#include "video/picture_handles.h"

static struct { const TileSet *of; nshvc_tiles handle; } sets[SETS_MOST];
static struct { const TileMap *of; nshvc_map handle; } maps[MAPS_MOST];
static unsigned set_count, map_count;

nshvc_tiles picture_tiles_handle(const TileSet *set)
{
    for (unsigned i = 0; i < set_count; i++) {
        if (sets[i].of == set) {
            return sets[i].handle;
        }
    }
    if (set_count == SETS_MOST) {
        abort();
    }
    sets[set_count].of = set;
    sets[set_count].handle = nshvc_tiles_create(set->colours == 4 ? 2 : set->colours == 16 ? 4 : 8, set->count, 1);
    return sets[set_count++].handle;
}

nshvc_map picture_map_handle(const TileMap *map)
{
    for (unsigned i = 0; i < map_count; i++) {
        if (maps[i].of == map) {
            return maps[i].handle;
        }
    }
    if (map_count == MAPS_MOST) {
        abort();
    }
    maps[map_count].of = map;
    maps[map_count].handle = nshvc_map_create(map->width, map->height);
    return maps[map_count++].handle;
}
