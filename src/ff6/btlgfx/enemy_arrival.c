/* Enemies that come, go or are replaced in the middle of a battle. */
#include "ff6.h"

enum { ENEMIES = 6 };

/* Shifts a byte of work RAM right and hands back the bit that falls out. */
static bool take_bit(u32 place)
{
    u8 v = rd8(place);

    wr8(place, v >> 1);
    return (v & 1) != 0;
}

/* A byte of the display command being done. */
static u32 command_place(u16 i)
{
    return AT(0x7E, rd16(display_command_pointer)) + i;
}

/*
 * @routine C1:91CE BattleGfxReloadFormation
 * WHAT IT DOES: Reads the formation again and draws its enemies.
 * HOW: Three calls: the places, the pictures, and the enemies' part in the other bank.
 * WAITS: for the frames that sending the pictures takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxReloadFormation(void)
{
    BattleGfxLoadFormation();
    (void)BattleGfxDrawFormation();
    BattleGfxEnemyCrumbles();
}

/*
 * @routine C1:9326 BattleGfxCommandNewFormation
 * WHAT IT DOES: Display command 18: the enemies there are leave, and another formation
 * takes their place.
 * HOW: Bit 7 of the command's second byte asks for the next background first. The third
 * and fourth byte say who leaves and who comes: the enemies that stand leave with nobody
 * coming, the new formation is loaded with everything about the old one cleared, and then
 * those the fourth byte named come, in the way the formation has at $2F48.
 * WAITS: for the frames of the two movements, and of loading.
 * Entry: a's high byte goes on; $0076 the command. Exit: nothing.
 */
void BattleGfxCommandNewFormation(u16 a)
{
    u8 way, comers;

    way = rd8(command_place(1));
    if ((way & 0x80) != 0) {
        way &= 0x7F;
        wr8(command_place(1), way);
        BattleGfxNextBackground(W(HI(a), way));
    }
    wr8(command_place(2), rd8(enemies_in_battle));
    comers = rd8(command_place(3));
    wr8(command_place(3), 0);
    BattleGfxEnemiesLeaveAndCome(0);

    for (u16 i = 0; i != ENEMIES; i++) {
        wr8(enemy_changed + i, 0);
        wr8(enemy_has_flashed + i, 0);
    }
    wr8(enemies_in_battle, 0);
    wr8(enemies_shown, 0);
    wr8(enemies_left, 0);
    wr8(enemies_not_hidden, 0xFF);
    BattleGfxLoadFormation();
    (void)BattleGfxDrawFormation();
    BattleGfxLoadEnemyPalettes();
    BattleGfxBuildEnemySprites();
    (void)BattleGfxSendFormation(BattleGfxArrangeSides());

    wr8(command_place(2), 0);
    wr8(command_place(3), comers);
    wr8(enemies_left, comers);
    wr8(enemies_shown, comers);
    way = rd8(enemy_arrival_way) & 0x0F;
    wr8(command_place(1), way);
    BattleGfxEnemiesLeaveAndCome(way);
    wr8(enemies_in_battle, comers);
}

/*
 * @routine C1:9399 BattleGfxCommandEnemiesComeAndGo
 * WHAT IT DOES: Display command 19: enemies of the formation come into the battle or leave
 * it.
 * HOW: The fourth byte has a bit for each who comes, the third for each who goes, the
 * second how. For those who come, two bytes of state are cleared, and the pictures are
 * drawn and sent again unless the way is $0E or $64BA is set. If nobody comes, the
 * movement is done only if one of those who are to go is there.
 * WAITS: for the frames of the movement.
 * Entry: a's high byte goes on; $0076 the command. Exit: nothing.
 */
void BattleGfxCommandEnemiesComeAndGo(u16 a)
{
    enum { WAY_KEEPS_PICTURES = 0x0E };
    u8 v = rd8(command_place(3));

    if (v == 0) {
        v = rd8(enemies_in_battle);
        v &= rd8(enemies_shown);
        v &= rd8(command_place(2));
        if (v != 0) {
            BattleGfxEnemiesLeaveAndCome(W(HI(a), v));
        }
        return;
    }
    wr8(display_scratch_1, v);
    for (u16 i = 0; i != ENEMIES; i++) {
        if (take_bit(display_scratch_1)) {
            wr8(enemy_changed + i, 0);
            wr8(enemy_has_flashed + i, 0);
        }
    }
    a = rd8(command_place(1));
    if (a != WAY_KEEPS_PICTURES) {
        a = rd8(party_in_armour);
        if (a == 0) {
            a = BattleGfxSendFormation(BattleGfxDrawFormation());
        }
    }
    BattleGfxEnemiesLeaveAndCome(a);
}

/*
 * @routine C1:93E0 BattleGfxEnemiesFall
 * WHAT IT DOES: Takes the enemies that have just been beaten off the screen, and brings
 * the display's own lists up to what the battle program says.
 * HOW: Those who were there and are no longer named at $2F2F get a palette from bright
 * purple to dark, the sound $2D plays at the place of the last of them, and the palette
 * sinks to black in 32 frames. The other layers are cleared and the colour arithmetic set
 * to add while it lasts. If grey pictures are asked for, the palette is made grey first.
 * In any case, enemies that are new at $2F2F are added, and each enemy's priority and
 * mirrored look are set from $2F54.
 * WAITS: 32 frames and those the clearing takes, if an enemy fell; otherwise no.
 * Entry: a's high byte goes on. Exit: nothing.
 */
void BattleGfxEnemiesFall(u16 a)
{
    enum { FADE_FRAMES = 32, SOUND_ENEMY_FALLS = 0x2D };
    u8 fallen, v;

    wr8(enemies_not_vanished, rd8(monsters_not_drawn) ^ 0xFF);
    if (rd8(battle_begins_empty) != 0) {
        wr8(enemies_not_vanished, 0);
    }
    fallen = rd8(enemies_left) ^ 0xFF;
    fallen &= rd8(enemies_in_battle);
    fallen &= rd8(enemies_shown);
    if (fallen != 0) {
        wr8(draw_figures_way, 0);
        (void)BattleGfxFrameStep(W(HI(a), fallen));
        (void)BattleGfxClearEnemyLayer();
        (void)BattleGfxSendLayer3Map(BattleGfxClearLayerMap1EE());
        (void)BattleGfxKeepEnemyLooks();
        for (u16 i = 0; i != 0x20; i++) {
            wr8(animation_palette_half_a + i, rd8(fallen_enemy_colours + i));
        }
        if (rd8(pause_forbidden) != 0) {
            wr16(display_scratch_5, 0x0160);
            wr16(display_scratch_6, 0x0180);
            (void)BattleGfxColoursToOneTint();
        }
        wr16(display_scratch_1, 0x0202);
        (void)BattleGfxFillColourArithmetic(0x10);
        wr8(display_scratch_1, fallen);
        wr8(display_scratch_2, fallen);
        for (u16 i = 0; i != 2 * ENEMIES; i += 2) {
            if (take_bit(display_scratch_2)) {
                wr8(enemy_sprite_flags + i, (rd8(enemy_sprite_flags + i) & 0xC1) | 0x06);
                wr8(enemy_layer + i, 0x01);
                wr8(display_scratch_3, rd8(enemy_left_x + i));
            }
        }
        wr8(display_scratch_1, rd8(display_scratch_3));
        BattleGfxAskSound(SOUND_ENEMY_FALLS);
        for (u8 left = FADE_FRAMES; left != 0; left--) {
            (void)BattleGfxFrameStep(left);
            (void)BattleGfxFallPaletteStep();
        }
        wr8(enemies_in_battle, rd8(enemies_left));
        wr16(display_scratch_1, 0);
        (void)BattleGfxFillColourArithmetic(0);
        (void)BattleGfxRestoreEnemyLooks();
        (void)BattleGfxRequestUpdateEnemyWindow();
    }

    v = rd8(enemies_in_battle);
    if (v != rd8(enemies_left)) {
        v = rd8(enemies_in_battle);
        v |= rd8(enemies_left);
        wr8(enemies_in_battle, v);
    }
    wr8(display_scratch_1, rd8(enemy_mirror_asked));
    for (u16 i = 0; i != 2 * ENEMIES; i += 2) {
        wr8(enemy_layer + i, 0x21);
        wr8(enemy_mirror_now + i, rd8(display_scratch_1) & 1);
        (void)take_bit(display_scratch_1);
    }
}

/*
 * @routine C1:94BD BattleGfxFallPaletteStep
 * WHAT IT DOES: One step of the fallen enemies' palette on its way to black.
 * HOW: Takes 1 from red, green and blue of its 16 colours, each no further than 0.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxFallPaletteStep(void)
{
    enum { ONE_STEP = 0x00E1, COLOURS = 16 };

    wr16(display_scratch_3, ONE_STEP);
    wr16(display_scratch_4, ONE_STEP);
    wr16(display_scratch_5, ONE_STEP);
    BattleGfxSpreadColourLevels();
    for (u16 i = 0; i != 2 * COLOURS; i += 2) {
        wr16(animation_palette_half_a + i, BattleGfxSubtractColour(rd16(animation_palette_half_a + i)));
    }
    return 0;
}
