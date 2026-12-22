/* The world map's script for a party on foot: walking the party, straight and aslant, and its speed. */
#include "ff6.h"

/*
 * A speed is how far the party goes in a frame, in 256ths of a tile, 16 bits
 * and signed: $E3 across, $E5 down. $F3 is the speed the script chose. A
 * backward speed's high byte is always $FF, so a chosen speed of 0 would run a
 * whole tile a frame up or left; the script's commands never choose 0.
 */
enum { CONTINUED = 0x04, HALF_HIDDEN = 0x0010 };
enum { FORWARD = 0x00, BACKWARD = 0xFF };
enum { UP, RIGHT, DOWN, LEFT };
enum { GROUND_HIDES = 0x0020 };

static void set_speed_across(u8 low, u8 high)
{
    wr8(world_party_speed_x, low);
    wr8(world_party_speed_x + 1, high);
}

static void set_speed_down(u8 low, u8 high)
{
    wr8(world_party_speed_y, low);
    wr8(world_party_speed_y + 1, high);
}

/* The high bytes of a walk up and to the left. */
static void both_backward(void)
{
    wr8(world_party_speed_x + 1, BACKWARD);
    wr8(world_party_speed_y + 1, BACKWARD);
}

static u8 negative(u8 speed)
{
    return (u8)-speed;
}

/* Looks at the tile the party walks to. If it does not hide the lower half of
   who stands in it, the party comes out in full at the step's first frame. */
static void look_ahead(s16 tiles_across, s16 tiles_down)
{
    u16 ground = WorldTileNearParty((u16)tiles_across, (u16)tiles_down);

    if (!(ground & GROUND_HIDES)) {
        clear16(world_party_state, HALF_HIDDEN);
    }
}

/*
 * @routine EE:7932 WorldWalkScriptWalk
 * WHAT IT DOES: Commands $80 to $9F: walks the party one to eight tiles up, right, down
 * or left.
 * HOW: The command's low two bits are the direction, the next three the number of tiles
 * less one. The first time $EF is loaded with the number and bit 2 of $E7 keeps the
 * command going; each time a tile's walk is begun, and after the last one bit 2 is
 * cleared. The movement itself is done by the caller of the script.
 * WAITS: no; the command lasts until all tiles are begun.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptWalk(void)
{
    s16 tiles_across = 0;
    s16 tiles_down = 0;

    if (rd8(world_script_count) == 0) {
        u8 command = rd8(world_script_command);
        wr8(world_script_count, (u8)((command >> 2 & 0x07) + 1));
        set8(world_party_state, CONTINUED);
    }

    switch (rd8(world_script_command) & 0x03) {
    case DOWN:
        set_speed_down(rd8(world_walk_speed), FORWARD);
        set_speed_across(0, 0);
        wr8(world_party_facing, DOWN);
        tiles_down = 1;
        break;
    case UP:
        set_speed_down(negative(rd8(world_walk_speed)), BACKWARD);
        set_speed_across(0, 0);
        wr8(world_party_facing, UP);
        tiles_down = -1;
        break;
    case LEFT:
        set_speed_across(negative(rd8(world_walk_speed)), BACKWARD);
        set_speed_down(0, 0);
        wr8(world_party_facing, LEFT);
        tiles_across = -1;
        break;
    default:
        set_speed_across(rd8(world_walk_speed), FORWARD);
        set_speed_down(0, 0);
        wr8(world_party_facing, RIGHT);
        tiles_across = 1;
        break;
    }

    look_ahead(tiles_across, tiles_down);
    if (dec8(world_script_count) == 0) {
        clear8(world_party_state, CONTINUED);
    }
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:79D5 WorldWalkScriptStepUpRight
 * WHAT IT DOES: Command $A0: one step aslant, a tile up and a tile right.
 * HOW: The same speed both ways; the party faces up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptStepUpRight(void)
{
    u8 speed = rd8(world_walk_speed);

    set_speed_across(speed, FORWARD);
    set_speed_down(negative(speed), BACKWARD);
    wr8(world_party_facing, UP);
    look_ahead(1, -1);
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7A04 WorldWalkScriptStepDownRight
 * WHAT IT DOES: Command $A1: one step aslant, a tile down and a tile right.
 * HOW: The same speed both ways; the party faces down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptStepDownRight(void)
{
    u8 speed = rd8(world_walk_speed);

    set_speed_across(speed, FORWARD);
    set_speed_down(speed, FORWARD);
    wr8(world_party_facing, DOWN);
    look_ahead(1, 1);
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7A2E WorldWalkScriptStepDownLeft
 * WHAT IT DOES: Command $A2: one step aslant, a tile down and a tile left.
 * HOW: The same speed both ways; the party faces down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptStepDownLeft(void)
{
    u8 speed = rd8(world_walk_speed);

    set_speed_down(speed, FORWARD);
    set_speed_across(negative(speed), BACKWARD);
    wr8(world_party_facing, DOWN);
    look_ahead(-1, 1);
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7A5D WorldWalkScriptStepUpLeft
 * WHAT IT DOES: Command $A3: one step aslant, a tile up and a tile left.
 * HOW: The same speed both ways; the party faces up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptStepUpLeft(void)
{
    u8 speed = negative(rd8(world_walk_speed));

    wr8(world_party_speed_x, speed);
    wr8(world_party_speed_y, speed);
    both_backward();
    wr8(world_party_facing, UP);
    look_ahead(-1, -1);
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7A8C WorldWalkScriptStepUpUpRight
 * WHAT IT DOES: Command $A4: one steep step, two tiles up and one right.
 * HOW: Twice the speed upward; the party faces up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptStepUpUpRight(void)
{
    u8 speed = rd8(world_walk_speed);

    set_speed_across(speed, FORWARD);
    set_speed_down(negative((u8)(speed << 1)), BACKWARD);
    wr8(world_party_facing, UP);
    look_ahead(1, -2);
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7ABC WorldWalkScriptStepUpRightRight
 * WHAT IT DOES: Command $A5: one flat step, a tile up and two right.
 * HOW: Twice the speed to the right; the party faces right.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptStepUpRightRight(void)
{
    set_speed_across((u8)(rd8(world_walk_speed) << 1), FORWARD);
    set_speed_down(negative(rd8(world_walk_speed)), BACKWARD);
    wr8(world_party_facing, RIGHT);
    look_ahead(2, -1);
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7AEE WorldWalkScriptStepDownRightRight
 * WHAT IT DOES: Command $A6: one flat step, a tile down and two right.
 * HOW: Twice the speed to the right; the party faces right.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptStepDownRightRight(void)
{
    u8 speed = rd8(world_walk_speed);

    set_speed_down(speed, FORWARD);
    set_speed_across((u8)(speed << 1), FORWARD);
    wr8(world_party_facing, RIGHT);
    look_ahead(2, 1);
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7B19 WorldWalkScriptStepDownDownRight
 * WHAT IT DOES: Command $A7: one steep step, two tiles down and one right.
 * HOW: Twice the speed downward; the party faces down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptStepDownDownRight(void)
{
    u8 speed = rd8(world_walk_speed);

    set_speed_across(speed, FORWARD);
    set_speed_down((u8)(speed << 1), FORWARD);
    wr8(world_party_facing, DOWN);
    look_ahead(1, 2);
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7B44 WorldWalkScriptStepDownDownLeft
 * WHAT IT DOES: Command $A8: one steep step, two tiles down and one left.
 * HOW: Twice the speed downward; the party faces down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptStepDownDownLeft(void)
{
    set_speed_down((u8)(rd8(world_walk_speed) << 1), FORWARD);
    set_speed_across(negative(rd8(world_walk_speed)), BACKWARD);
    wr8(world_party_facing, DOWN);
    look_ahead(-1, 2);
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7B76 WorldWalkScriptStepDownLeftLeft
 * WHAT IT DOES: Command $A9: one flat step, a tile down and two left.
 * HOW: Twice the speed to the left; the party faces left.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptStepDownLeftLeft(void)
{
    u8 speed = rd8(world_walk_speed);

    set_speed_down(speed, FORWARD);
    set_speed_across(negative((u8)(speed << 1)), BACKWARD);
    wr8(world_party_facing, LEFT);
    look_ahead(-2, 1);
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7BA6 WorldWalkScriptStepUpLeftLeft
 * WHAT IT DOES: Command $AA: one flat step, a tile up and two left.
 * HOW: Twice the speed to the left; the party faces left.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptStepUpLeftLeft(void)
{
    u8 speed = negative(rd8(world_walk_speed));

    wr8(world_party_speed_y, speed);
    wr8(world_party_speed_x, (u8)(speed << 1));
    both_backward();
    wr8(world_party_facing, LEFT);
    look_ahead(-2, -1);
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7BD6 WorldWalkScriptStepUpUpLeft
 * WHAT IT DOES: Command $AB: one steep step, two tiles up and one left.
 * HOW: Twice the speed upward; the party faces up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptStepUpUpLeft(void)
{
    u8 speed = negative(rd8(world_walk_speed));

    wr8(world_party_speed_x, speed);
    wr8(world_party_speed_y, (u8)(speed << 1));
    both_backward();
    wr8(world_party_facing, UP);
    look_ahead(-1, -2);
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7D02 WorldWalkScriptSpeedSlowest
 * WHAT IT DOES: Command $C0: the party walks at a 64th of a tile a frame.
 * HOW: Speed 4 in $F3.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptSpeedSlowest(void)
{
    wr8(world_walk_speed, 0x04);
    WorldWalkScriptNext();
}

/*
 * @routine EE:7D0B WorldWalkScriptSpeedSlow
 * WHAT IT DOES: Command $C1: the party walks at a 32nd of a tile a frame.
 * HOW: Speed 8 in $F3.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptSpeedSlow(void)
{
    wr8(world_walk_speed, 0x08);
    WorldWalkScriptNext();
}

/*
 * @routine EE:7D14 WorldWalkScriptSpeedMiddle
 * WHAT IT DOES: Command $C2: the party walks at a 16th of a tile a frame.
 * HOW: Speed $10 in $F3.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptSpeedMiddle(void)
{
    wr8(world_walk_speed, 0x10);
    WorldWalkScriptNext();
}

/*
 * @routine EE:7D1D WorldWalkScriptSpeedFast
 * WHAT IT DOES: Command $C3: the party walks at an eighth of a tile a frame.
 * HOW: Speed $20 in $F3.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptSpeedFast(void)
{
    wr8(world_walk_speed, 0x20);
    WorldWalkScriptNext();
}

/*
 * @routine EE:7D26 WorldWalkScriptSpeedFastest
 * WHAT IT DOES: Command $C4: the party walks at a quarter of a tile a frame.
 * HOW: Speed $40 in $F3.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptSpeedFastest(void)
{
    wr8(world_walk_speed, 0x40);
    WorldWalkScriptNext();
}
