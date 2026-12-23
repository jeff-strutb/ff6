/* chests_doors.c: chests the party opens with the A button, and doors that open as it walks at them. */
#include <string.h>

#include "data/bonus_tables.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "input/pads.h"

u8 treasure_battle_group;

/* The doors that stand open on this map, for drawing them again after a battle or the menu: the TilePatchNumber of the
   open door at the place of the door itself, NO_DOOR everywhere else. */
enum { NO_DOOR = 0 };
_Static_assert(PATCH_DOOR_A_OPEN != NO_DOOR && PATCH_DOOR_B_OPEN != NO_DOOR && PATCH_DOOR_WIDE_OPEN != NO_DOOR,
               "the patch of a door");
u8 open_doors[LAYOUT_ROWS][LAYOUT_COLUMNS];     /* $1129 */

/* The shut doors, by their lower half. */
enum { TILE_DOOR_A = 0x15, TILE_DOOR_B = 0x17, TILE_DOOR_WIDE = 0x1C };

/* Part of FieldOpenMap: on a new map all doors are shut. */
void FieldForgetOpenDoors(void)
{
    memset(open_doors, NO_DOOR, sizeof open_doors);
}

/* A door that an event has just shut again is no longer to be drawn open. */
void FieldForgetShutDoors(void)
{
    for (unsigned row = 0; row < LAYOUT_ROWS; row++) {
        for (unsigned column = 0; column < LAYOUT_COLUMNS; column++) {
            u8 tile = layer_layouts[LAYER_1][row][column];

            if (tile == TILE_DOOR_A || tile == TILE_DOOR_B || tile == TILE_DOOR_WIDE) {
                open_doors[row][column] = NO_DOOR;
            }
        }
    }
}

static void put_patch(TilePatchNumber number, MapPlace at)
{
    const TilePatch *patch = &tile_patches[number];

    MapPutTileBlock(LAYER_1, at, patch->width, patch->height, patch->tiles);
}

/* The chest of this map at a place, NULL for none. */
static const Chest *chest_at(MapPlace place)
{
    for (unsigned n = chest_starts[map_number]; n < chest_starts[map_number + 1]; n++) {
        if (chests[n].at.x == place.x && chests[n].at.y == place.y) {
            return &chests[n];
        }
    }
    return NULL;
}

/*
 * @routine C0:02E5 FieldMoneyToDigits
 * WHAT IT DOES: Gives the party the money found, and the dialogue the amount to tell of.
 * HOW: The original works the amount out here as decimal digits; the dialogue does that when it shows the number.
 */
static void find_money(u8 hundreds)
{
    enum { MONEY_MOST = 9999999 };
    u32 found = hundreds * 100u;

    game.money += found;
    if (game.money > MONEY_MOST) {
        game.money = MONEY_MOST;
    }
    dialog_number = found;
}

static void find_item(u16 item)
{
    dialog_item = item;
    FieldAddItem(item);
}

/* Hands out what a chest holds, and gives the script that tells of it. */
static u32 take_contents(const Chest *chest)
{
    enum { SCRIPT_ITEM = 0x0008, SCRIPT_MONEY = 0x0010, SCRIPT_EMPTY = 0x0014, SCRIPT_MONSTERS = 0x0040 };

    switch ((ChestKind)chest->kind) {
    case CHEST_MONEY:
        find_money(chest->contents);
        return SCRIPT_MONEY;
    case CHEST_ITEM:
        find_item(chest->contents);
        return SCRIPT_ITEM;
    case CHEST_NEW_ITEM:
        find_item(FIRST_NEW_ITEM + chest->contents);
        return SCRIPT_ITEM;
    case CHEST_MONSTERS:
        treasure_battle_group = chest->contents;
        return SCRIPT_MONSTERS;
    case CHEST_EMPTY:
        break;
    }
    return SCRIPT_EMPTY;
}

enum { TILE_CHEST_CLOSED = 0x13 };

/* The full chest before the leader and its place, NULL for none that he can open. */
static const Chest *find_chest_ahead(MapPlace *ahead)
{
    const Object *leader = leader_object();
    TileStep step = direction_steps[leader->facing + DIRECTION_UP];
    const Chest *chest;

    if ((leader_tile_floors & FLOOR_BRIDGE) != 0 && party_level == FLOOR_LOWER) {
        return NULL;
    }
    *ahead = (MapPlace){ (u8)(leader->tile.x + step.x) & layer1_mask_x, (u8)(leader->tile.y + step.y) & layer1_mask_y };
    if (object_on_tile[ahead->y][ahead->x] != TILE_FREE) {
        return NULL;
    }
    chest = chest_at(*ahead);
    return chest != NULL && !bit_get(game.chests, chest->flag) ? chest : NULL;
}

bool field_chest_ahead(void)
{
    MapPlace ahead;

    return field_party_stands() && find_chest_ahead(&ahead) != NULL
        && layer_layouts[LAYER_1][ahead.y][ahead.x] == TILE_CHEST_CLOSED;
}

/*
 * @routine C0:4B83 FieldOpenChest
 * WHAT IT DOES: When the party faces a closed chest and A is pressed, opens it: gives the money or the item, or sets
 * the monsters, and starts the event that shows what was found.
 * HOW: Nothing happens while the dialogue window, the menu or another map is on its way, while an event runs, or from
 * under a bridge, nor when somebody stands on the chest's place. A chest that was opened before is empty.
 */
void FieldOpenChest(void)
{
    enum { EFFECT_CHEST = 0xA6, EFFECT_FOUND = 0x1B };
    Object *leader = leader_object();
    const Chest *chest;
    MapPlace ahead;

    if (dialog_window_state != DIALOG_WINDOW_NONE || field_menu_wanted || map_wanted || event_running()) {
        return;
    }
    if ((buttons.held & BUTTON_A) == 0) {
        return;
    }
    chest = find_chest_ahead(&ahead);
    if (chest == NULL) {
        return;
    }

    bit_put(game.chests, chest->flag, true);
    event_start(take_contents(chest));
    leader->movement_kept = leader->movement;
    leader->movement = (ObjectMovement){ .mover = MOVED_BY_EVENT };
    MapNameCloseWindow();

    if (layer_layouts[LAYER_1][ahead.y][ahead.x] == TILE_CHEST_CLOSED) {
        map_layers[LAYER_1].redraw = REDRAW_STEP_1;
        put_patch(PATCH_CHEST_OPEN, ahead);
        FieldPlayEffect(EFFECT_CHEST);
    } else {
        FieldPlayEffect(EFFECT_FOUND);
    }
}

/* Puts an open door into the map. It begins on the tile above the door, the wide one a column further left too. */
static void put_open_door(TilePatchNumber door, MapPlace at)
{
    MapPlace corner = { at.x, (u8)(at.y - 1) };

    if (door == PATCH_DOOR_WIDE_OPEN) {
        corner.x--;
    }
    put_patch(door, corner);
}

/*
 * @routine C0:4D17 FieldRedrawOpenDoors
 * WHAT IT DOES: Puts the open doors back into the map when it is loaded again, as after a battle.
 */
void FieldRedrawOpenDoors(void)
{
    for (unsigned row = 0; row < LAYOUT_ROWS; row++) {
        for (unsigned column = 0; column < LAYOUT_COLUMNS; column++) {
            if (open_doors[row][column] != NO_DOOR) {
                put_open_door((TilePatchNumber)open_doors[row][column], (MapPlace){ (u8)column, (u8)row });
            }
        }
    }
}

/*
 * @routine C0:4D51 FieldOpenDoorAhead
 * WHAT IT DOES: Opens a door the party walks up or down against. The step itself is not made this time.
 * HOW: Doors open only to a leader who faces up or down and is not under a bridge, and not when somebody stands in the
 * door.
 */
bool FieldOpenDoorAhead(void)
{
    enum { EFFECT_DOOR = 0x2C };
    const Object *leader = leader_object();
    MapPlace door = leader_tile;
    TilePatchNumber patch;
    u8 tile;

    if ((leader_tile_floors & FLOOR_BRIDGE) != 0 && party_level == FLOOR_LOWER) {
        return false;
    }
    if (leader->facing == FACING_UP) {
        door.y--;
        tile = tiles_round_leader[ROUND_ABOVE];
    } else if (leader->facing == FACING_DOWN) {
        door.y++;
        tile = tiles_round_leader[ROUND_BELOW];
    } else {
        return false;
    }

    switch (tile) {
    case TILE_DOOR_A:
        patch = PATCH_DOOR_A_OPEN;
        break;
    case TILE_DOOR_B:
        patch = PATCH_DOOR_B_OPEN;
        break;
    case TILE_DOOR_WIDE:
        patch = PATCH_DOOR_WIDE_OPEN;
        break;
    default:
        return false;
    }
    if (tile_floors[tile] == FLOOR_WALL || (tile_floors[tile] & FLOOR_DOOR) == 0) {
        return false;
    }
    if (object_on_tile[door.y][door.x] != TILE_FREE) {
        return false;
    }

    open_doors[door.y % LAYOUT_ROWS][door.x] = (u8)patch;
    map_layers[LAYER_1].redraw = REDRAW_STEP_1;
    put_open_door(patch, door);
    FieldPlayEffect(EFFECT_DOOR);
    return true;
}
