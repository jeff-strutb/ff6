/* game.c: the game's shared state (game.h). */
#include "system/game.h"

Game game;
WornStats worn;
BattleRequest battle_request;
MapChange map_change;
Colosseum colosseum;
MenuRequest menu_request;
u8 last_saved_place;
u8 saved_random_start;
