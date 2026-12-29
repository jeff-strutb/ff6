/*
 * scenery.h: new scenery beside a picture that ends at the original's screen.
 *
 * A wide window shows more of a place than was drawn. The picture over again, or as in a mirror, is seen through at
 * once. So the rest is composed as an artist would: pieces of the picture's own art, from here and there in it, turned
 * or not, each laid over the last with an overlap. In the overlap the two are cut along the line where they differ
 * least, so that no straight edge is left.
 *
 * Which pieces are laid where is in tables, those of each picture with its own part of the game.
 *
 * Places at a side are counted outward: `out` 0 is the first column past the edge. A piece's source goes the same way,
 * from its column nearest the picture's middle: rightward at the right side and leftward at the left one, or the other
 * way round when the piece is `turned`.
 */
#ifndef FF6_SCENERY_H
#define FF6_SCENERY_H

#include "video/picture.h"

/* A dot: its colour's number in its palette, and 16 times the palette. */
enum { SCENERY_WIDTH_MOST = 256, SCENERY_ART_WIDTH_MOST = 256, SCENERY_HEIGHT_MOST = 768 };
typedef struct SceneryArt {
    const u8 *dots;                     /* row by row */
    int width, height;
    int rows_seen;                      /* the first ones are the picture; below them is more art, seen elsewhere */
    u16 palettes;                       /* a bit for each that its tiles can have */
    const u16 *colours;                 /* by a dot's value */
} SceneryArt;

typedef enum PieceKind {
    PIECE_JOINED,                       /* cut into what is there where the two differ least */
    PIECE_SET,                          /* the same on its far side and below too: a thing that stands alone */
    PIECE_PLACED,                       /* with straight edges: the shadow of a wall */
    PIECE_OVER,                         /* as it is, but for the dots that are like its first one: a cloud in the sky */
    PIECE_PLAIN,                        /* its first dot alone, all over: the dark */
    PIECE_LIGHTER                       /* its dots that are lighter than what is there: a cloud in the dark */
} PieceKind;

typedef struct SceneryPiece {
    u8 kind;
    bool turned, upside_down;
    s16 out, top;                       /* where its nearest column and its first row are */
    s16 wide, high;
    s16 from_x, from_y;                 /* the same two in the art */
} SceneryPiece;

typedef enum ScenerySide { SCENERY_LEFT, SCENERY_RIGHT } ScenerySide;

/* The art of the next side to be composed, put together from cells: of one palette each, with the colours by a dot's
   value. There is one, for whoever is composing; all of it is the picture and every palette can be had, until told
   otherwise. */
SceneryArt *scenery_art(int columns, int rows, const u16 *colours);
void scenery_art_cell(int row, int column, Cell cell, const Tile *tile);

/* Composes `columns` cells of a side, from the edge outward, in so many rows: more than the art has where the picture
   goes on below it. */
void scenery_compose(const SceneryArt *art, ScenerySide side, const SceneryPiece *pieces, u32 count, int columns,
                     int rows);
/* Lays more pieces over it, so many rows further down than their table says. */
void scenery_compose_more(const SceneryPiece *pieces, u32 count, int down);

/* A cell of what was composed last, as it is seen on the screen, and its palette. */
u8 scenery_tile(int row, int past, Tile *tile);

#endif
