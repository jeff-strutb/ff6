/*
 * field.h: the field, where the party walks about on a map: what other parts of
 * the game call, and what the parts of the field share.
 *
 *   field_frame.h     power on, the main loop and the frame work, the screen: fades, tints, light, scroll, the window
 *   field_map.h       the maps: loading, layers and their tiles, exits, chests, doors, the map's name
 *   field_objects.h   people and things on the map, the party's place and movement, their sprites
 *   field_events.h    the event script, its flags, timers and dialogue
 *
 * The picture. The sets and maps the field shows, in whose header each is, and who writes to it:
 *
 *   in the record   here                           whose           what is in it
 *   0000 to 2FFF    field_map_tiles                field_map       TILES(16, 768), layers 1 and 2:
 *                     tiles 0 to 735                 field_map       the map's art; 640 to 703 its moving tiles
 *                     from WINDOW_TILES_FIRST        field_frame     frame and background of the dialogue window
 *   3000 to 3FFF    field_layer3_tiles             field_map       TILES(4, 576), layer 3:
 *                     tiles 0 to 255                 field_map       the map's
 *                     from DIALOG_FIRST_TILE         field_events    up to five lines of dialogue text, 64 tiles a line
 *   4800, 4C00      map_layer_maps[LAYER_1][page]  field_map       MAP(32, 64):
 *                     rows 0 to 31                   field_map       the map
 *     4000            rows 32 to 63, both pages      field_frame     the dialogue window's frame
 *   5000, 5400      map_layer_maps[LAYER_2][page]  field_map       MAP(32, 64): the map in rows 0 to 31, the rest empty
 *   5800, 5C00      map_layer_maps[LAYER_3][page]  field_map       MAP(32, 64):
 *                     rows 0 to 31                   field_map       the map
 *     4400            rows 32 to 63, both pages      field_frame     the cells of the dialogue text
 *   6000 to 7FFF    field_sprite_tiles             field_objects   TILES(16, 576); its header has them by place:
 *                                                    field_objects   people, things, the portrait
 *                                                    field_map       what covers the party (overlays)
 *                     from SPRITE_TILES_TIMER        field_frame     the timer's digits, on maps that ask for them
 *   the sprites     field_sprites[SPRITES]         field_objects   made by the main program for the next frame
 *   the colours     field_colours[256]             field_map       made for the next frame; 128 up are the objects'
 *                   field_colours_kept[256]        field_events    as they should be, which effects go back to
 *
 * A layer has one map in a picture, and the dialogue window needs others on its lines: so window and text lie in the
 * same maps, under the map's 32 rows, and the scroll of each line says which half it shows. A map goes round at 32
 * columns and 32 rows: whoever writes its cells keeps the row below 32.
 *
 * What the main program makes in a frame is seen in the next one, all of it together: FieldVblank, the frame work,
 * takes the sprites, the colours and the layers' scroll over into `picture`, just as the record has them. In the field
 * nobody else writes picture.sprites, picture.colours or the scrolls.
 */
#ifndef FF6_FIELD_H
#define FF6_FIELD_H

#include "input/touch_game.h"
#include "system/flow.h"
#include "system/types.h"
#include "video/picture.h"

/* The game's main program, from power on. It never ends. */
Flow FieldPowerOn(void);

/* ---- what the world map, the battle and the menu ask of the field ---- */

/* One pose of the party's leader, by the pictures of map_change.leader_pictures: its six tiles go into `tiles` one
   after the other from first_tile on. */
void FieldDoorLeaderPicture(u8 pose, TileSet *tiles, u32 first_tile);
/* A step on the world map: whether a random battle comes. battle_request has it; its background is set either way. */
bool FieldDoorWorldEncounter(void);
/* What a step does to the party: poison takes hit points, a healing relic gives some. Sets map_change.mosaic_speed when
   it hurts. */
void FieldDoorStepEffects(void);
/* What can be done on the map now, for the touch controls. */
TouchGame FieldTouchGame(void);
/* The language is another one now, while the map is on the screen (system/language.h). */
void FieldLanguageChanged(void);
/* The four event timers run on for a frame, in a battle or a menu. */
void FieldDoorTimers(void);

/* ---- how maps are asked for ---- */

/* A number of a map, beside MAP_PARENT (data/field_map_tables.h, where the ENTER_ bits of game.map_flags are too) and
   the worlds below FIRST_FIELD_MAP (world/world.h): back to game.parent_map, on the very tile the party left it from.
   With MAP_PARENT it comes back one step further on. */
enum { MAP_PARENT_SAME_TILE = 0x1FE };

/* map_change.how when a field map opens. */
enum { OPEN_RUNS_SCRIPT = 0x80, OPEN_STAYS_DARK = 0x40, OPEN_KEEPS_SCROLL = 0x20 };

/* ---- the event script ---- */

/* Places in the event script that the program itself starts, with event_start. */
enum {
    SCRIPT_NEW_GAME = 0x0003,
    SCRIPT_RANDOM_BATTLE = 0x0018,
    SCRIPT_MENU_ANSWER_2 = 0x0034,      /* the menu's answer was 2 */
    SCRIPT_MENU_ANSWER_3 = 0x0039
};

/* Event flags the program itself reads or sets, beside those in system/game.h and field_events.h. */
enum {
    FLAG_SAVING_ALLOWED = 0x1BF,
    FLAG_NO_MENU = 0x1C2,
    FLAG_PORTRAIT = 0x1C6,              /* the next map shows a character's portrait */
    FLAG_SONG_HELD = 0x1CC,             /* the song goes on whatever the map's own is */
    FLAG_NO_RANDOM_BATTLES = 0x1CD,
    FLAG_PARTIES_CAN_SWITCH = 0x1CE,
    FLAG_BATTLE_KEEPS_SONG = 0x2BC,
    FLAG_TEXT_BELOW = 0x2C0             /* the picture ends early and dialogue stands under it on black */
};

#endif
