/* The world map's script for a vehicle: commands that play a scene or change the vehicle's effect. */
#include "ff6.h"

/* $CA is the number of the effect that draws the vehicle or what stands in its place. */
enum {
    EFFECT_AIRSHIP = 0x01,
    EFFECT_OTHER_VEHICLE = 0x0C,
    EFFECT_BREAKUP = 0x10,
    EFFECT_LONE_FLYER = 0x12
};

enum { BEAM_SWEEP_OTHER = 0x08 };

/*
 * @routine EE:74A4 WorldRideScriptFarFlight
 * WHAT IT DOES: Commands E1 to F2: meant to play the flight seen from afar.
 * HOW: The scene ends in a far return, but is called here by a near call. The original takes the saved
 * data bank, 0, for the bank to return to and goes on at 00:74A9, where there is no program: with
 * these commands the machine is lost. The C goes on as if the scene had come back.
 * WAITS: as the scene does.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptFarFlight(void)
{
    WorldSceneFarFlight();
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:74B0 WorldRideScriptBeamOther
 * WHAT IT DOES: Command F3: plays the scene of the beam that sweeps over the world, the sweep to the
 * left.
 * HOW: Sets bit 3 of $E9, which the scene and its puffs read. The script rests until the next frame.
 * WAITS: as the scene does.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptBeamOther(void)
{
    set8(world_scene_flags, BEAM_SWEEP_OTHER);
    WorldBeamScene();
    WorldRideScriptRest();
}

/*
 * @routine EE:74C4 WorldRideScriptLoadSprites
 * WHAT IT DOES: Command F4: brings other sprite tiles and a palette in.
 * HOW: Turns the interrupts, the table channels and the picture off, unpacks the block named at
 * EE:B251 to $7E:2000, sends $1800 bytes of it to video memory at $6400 by channel 0, copies the
 * palette at D2:EF00 to $7E:E100 and turns the interrupts on again. The picture itself comes back with
 * the brightness that the interrupt sends.
 * WAITS: for the vertical blank interrupt's mark at $24.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptLoadSprites(void)
{
    enum { UNPACKED = 0x2000, UNPACKED_BANK = 0x7E, SPRITE_TILES = 0x6400, TILE_BYTES = 0x1800 };
    u16 i;

    wr8(NMITIMEN, 0);
    wr8(HDMAEN, 0);
    wr8(INIDISP, 0x80);

    wr8(world_unpack_from, rd8(world_party_sprites_2));
    wr8(world_unpack_from + 1, rd8(world_party_sprites_2 + 1));
    wr8(world_unpack_from + 2, rd8(world_party_sprites_2 + 2));
    wr16(world_unpack_to, UNPACKED);
    wr8(world_unpack_to + 2, UNPACKED_BANK);
    WorldUnpack();

    wr8(VMAIN, 0x80);
    wr16(VMADDL, SPRITE_TILES);
    wr16(DMAP0, 0x1801);
    wr16(A1T0L, UNPACKED);
    wr8(A1B0, UNPACKED_BANK);
    wr16(DAS0L, TILE_BYTES);
    wr8(MDMAEN, 0x01);

    for (i = 0; i != 0x20; i++) {
        wr8(world_sprite_colors + i, rd8(world_color_sets + 768 + i));
    }

    wr8(NMITIMEN, 0xB1);
    wr8(world_frames_passed, 0);
    while (rd8(world_frames_passed) == 0) { }
    wr8(world_frames_passed, 0);
    WorldRideScriptRest();
}

/*
 * @routine EE:753D WorldRideScriptBeam
 * WHAT IT DOES: Command F5: plays the scene of the beam that sweeps over the world, the sweep to the
 * right.
 * HOW: Clears bit 3 of $E9, which the scene and its puffs read. The script rests until the next frame.
 * WAITS: as the scene does.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptBeam(void)
{
    clear8(world_scene_flags, BEAM_SWEEP_OTHER);
    WorldBeamScene();
    WorldRideScriptRest();
}

/*
 * @routine EE:7551 WorldRideScriptSplitPalette
 * WHAT IT DOES: Command F6: takes the palette apart into red, green and blue, for a later dimming.
 * HOW: Calls the work with flags and data bank saved, then reads the next command.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptSplitPalette(void)
{
    (void)WorldPaletteSplit();
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:755D WorldRideScriptLoneFlyer
 * WHAT IT DOES: Command F7: puts another flying figure in the airship's place.
 * HOW: Changes the effect's number to the one that starts it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptLoneFlyer(void)
{
    wr8(world_picture_routines, EFFECT_LONE_FLYER);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:7568 WorldRideScriptTwoBlasts
 * WHAT IT DOES: Command F8: plays the scene of two growing discs of light.
 * HOW: Calls the scene with flags and data bank saved, then reads the next command.
 * WAITS: as the scene does.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptTwoBlasts(void)
{
    WorldSceneTwoBlasts();
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:7574 WorldRideScriptRayAndBlasts
 * WHAT IT DOES: Command F9: plays the scene of the ray and the row of blasts, which never comes back.
 * HOW: Calls the scene; nothing follows the call.
 * WAITS: for ever, in the scene.
 * Entry: nothing. Exit: none.
 */
void WorldRideScriptRayAndBlasts(void)
{
    WorldSceneRayAndBlasts();
}

/*
 * @routine EE:7580 WorldRideScriptFlightCrosses
 * WHAT IT DOES: Command FA: plays the scene of the airship that rises before the ground seen from high
 * up.
 * HOW: Calls the scene with flags and data bank saved, then reads the next command.
 * WAITS: as the scene does.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptFlightCrosses(void)
{
    WorldSceneFlightCrosses();
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:758C WorldRideScriptBreakup
 * WHAT IT DOES: Command FB: lets the airship shake and lose pieces.
 * HOW: Changes the effect's number to the one that starts it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptBreakup(void)
{
    wr8(world_picture_routines, EFFECT_BREAKUP);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:759B WorldRideScriptShakenFlight
 * WHAT IT DOES: Command FC: plays the scene of the airship shaken about above the ground.
 * HOW: Changes the effect's number back to the plain airship, then calls the scene with flags, data
 * bank and direct page saved, and reads the next command.
 * WAITS: as the scene does.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptShakenFlight(void)
{
    wr8(world_picture_routines, EFFECT_AIRSHIP);
    WorldSceneShakenFlight();
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:75AF WorldRideScriptOtherVehicle
 * WHAT IT DOES: Command FD: changes the airship for another flying vehicle, with a palette of its own.
 * HOW: Changes the effect's number to the one that starts it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptOtherVehicle(void)
{
    wr8(world_picture_routines, EFFECT_OTHER_VEHICLE);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:75BA WorldRideScriptSwingingBeams
 * WHAT IT DOES: Command FE: plays the scene of the four swinging beams of light.
 * HOW: Calls the scene with flags, data bank and direct page saved, then reads the next command.
 * WAITS: as the scene does.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptSwingingBeams(void)
{
    WorldSceneSwingingBeams();
    WorldRideScriptNextCommand();
}
