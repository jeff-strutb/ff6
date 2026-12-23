/*
 * picture_handles.h: the engine's own copies of the tile sets and maps, each made once in a run of the program.
 *
 * They are the run's own and not the game's (system/state.h): a set or map that comes out of a quick save gets the copy
 * that this run has of it. One that an update run ahead has made is forgotten with it, here as in the engine.
 */
#ifndef FF6_PICTURE_HANDLES_H
#define FF6_PICTURE_HANDLES_H

#include "video/picture.h"

/* More than the game has. */
enum { SETS_MOST = 64, MAPS_MOST = 64 };

nshvc_tiles picture_tiles_handle(const TileSet *set);
nshvc_map picture_map_handle(const TileMap *map);

#endif
