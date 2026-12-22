/* The world map's script for a party on foot: reading commands, how the party stands, the end. */
#include "ff6.h"

/*
 * This is the script machine of a party on foot; riding and flying have another.
 * The script is at the pointer in $EA to $EC plus the offset in $ED. A routine
 * takes a command, does it and goes straight on to the next one, so a frame
 * runs commands until one of them takes time. $E7 holds the state: bit 0 a
 * script runs, bit 2 the command in $F0 takes more frames, bit 4 the party
 * stands in ground that hides its lower half, bit 5 the party is hidden.
 */
enum { CONTINUED = 0x04, PARTY_HIDDEN = 0x20 };
enum { UP, RIGHT, DOWN, LEFT };

/*
 * @routine EE:78FB WorldWalkScriptFrame
 * WHAT IT DOES: Runs the world map's script for one frame.
 * HOW: Stops the party first (both speeds to 0). A command that said it takes more
 * frames is done again from $F0; otherwise the next one is read.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptFrame(void)
{
    wr16(world_party_speed_x, 0);
    wr16(world_party_speed_y, 0);
    if (rd8(world_party_state) & CONTINUED) {
        WorldWalkScriptDispatch(rd8(world_script_command));
        return;
    }
    WorldWalkScriptNext();
}

/*
 * @routine EE:790D WorldWalkScriptNext
 * WHAT IT DOES: Takes the next command of the world map's script and does it.
 * HOW: Reads the byte at the script's pointer plus offset into $F0, moves the
 * offset on and runs into the dispatcher. Every command that takes no time ends here.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptNext(void)
{
    u16 place = rd16(world_script_place);
    u8 command = rd8(rd24(world_script_pointer) + place);

    wr8(world_script_command, command);
    wr16(world_script_place, (u16)(place + 1));
    WorldWalkScriptDispatch(command);
}

/*
 * @routine EE:7916 WorldWalkScriptDispatch
 * WHAT IT DOES: Goes to the routine of a script command.
 * HOW: The command's number, doubled, is the place in a table of 256 addresses.
 * WAITS: no.
 * Entry: the command. Exit: nothing.
 */
void WorldWalkScriptDispatch(u8 command)
{
    WorldWalkScriptCommandTable((u16)(command * 2));
}

/*
 * @routine EE:7920 WorldWalkScriptFrameDone
 * WHAT IT DOES: Ends the script's work for this frame.
 * HOW: The original only puts back the processor flags that the frame's start saved
 * and returns; nothing of that is left in C.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptFrameDone(void)
{
}

/*
 * @routine EE:7922 WorldWalkScriptPose
 * WHAT IT DOES: Commands $00 to $7F: shows the party's leader in the pose of that number.
 * HOW: The command itself is the pose; the routine called sets up the sprite.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptPose(void)
{
    wr8(world_leader_pose, rd8(world_script_command));
    WorldFigureShow();
    WorldWalkScriptNext();
}

/* Turns the party, shows it standing that way and goes on with the script. */
static void turn_party(u8 facing)
{
    wr8(world_party_facing, facing);
    WorldFigurePose();
    WorldWalkScriptNext();
}

/*
 * @routine EE:7D9E WorldWalkScriptTurnUp
 * WHAT IT DOES: Commands $CA to $CC: turns the party to face up.
 * HOW: Facing 0; the picture is set by the routine called.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptTurnUp(void)
{
    turn_party(UP);
}

/*
 * @routine EE:7DAE WorldWalkScriptTurnRight
 * WHAT IT DOES: Command $CD: turns the party to face right.
 * HOW: Facing 1; the picture is set by the routine called.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptTurnRight(void)
{
    turn_party(RIGHT);
}

/*
 * @routine EE:7DBE WorldWalkScriptTurnDown
 * WHAT IT DOES: Command $CE: turns the party to face down.
 * HOW: Facing 2; the picture is set by the routine called.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptTurnDown(void)
{
    turn_party(DOWN);
}

/*
 * @routine EE:7DCE WorldWalkScriptTurnLeft
 * WHAT IT DOES: Command $CF: turns the party to face left.
 * HOW: Facing 3; the picture is set by the routine called.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptTurnLeft(void)
{
    turn_party(LEFT);
}

/*
 * @routine EE:7DDE WorldWalkScriptShowParty
 * WHAT IT DOES: Command $D0: shows the party again.
 * HOW: Clears bit 5 of $E7. The sprite follows when its picture is next set.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptShowParty(void)
{
    clear8(world_party_state, PARTY_HIDDEN);
    WorldWalkScriptNext();
}

/*
 * @routine EE:7DE9 WorldWalkScriptHideParty
 * WHAT IT DOES: Command $D1: hides the party.
 * HOW: Sets bit 5 of $E7, which places the sprite below the screen when its picture
 * is next set.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptHideParty(void)
{
    set8(world_party_state, PARTY_HIDDEN);
    WorldWalkScriptNext();
}

/*
 * @routine EE:817E WorldWalkScriptEnd
 * WHAT IT DOES: Command $FF: ends the script and gives the party back to the player.
 * HOW: Clears bits 0 and 1 of $E7.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptEnd(void)
{
    clear8(world_party_state, 0x03);
    WorldWalkScriptFrameDone();
}
