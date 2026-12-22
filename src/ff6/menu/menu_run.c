/* Coming into the menu program, the menus it can open, and the loop that runs one. */
#include "ff6.h"

enum {
    MODE_MAIN = 0,
    MODE_NAME = 1,
    MODE_LOAD = 2,
    MODE_SIX = 6
};

enum {
    STEP_MAIN = 0x04,
    STEP_LOAD = 0x20,
    STEP_SHOP = 0x24,
    STEP_PARTY = 0x2C,
    STEP_FIVE = 0x2F,
    STEP_SIX = 0x3F,
    STEP_NAME = 0x5D,
    STEP_COLOSSEUM = 0x71,
    STEP_LAST_BATTLE = 0x73,
    STEP_LEAVE = 0xFF
};

/* The nine doors at the head of the bank are far calls from the rest of the game. */

/*
 * @routine C3:0000 MenuDoorOpen
 * WHAT IT DOES: Door to the menu: opens the one that $0200 asks for.
 * HOW: A jump, so that the caller's address does not depend on what follows.
 * WAITS: until the player leaves the menu.
 * Entry: nothing. Exit: nothing; the menu's answer is at $0205.
 */
void MenuDoorOpen(void)
{
    MenuOpen();
}

/*
 * @routine C3:0003 MenuDoorButtonsMember
 * WHAT IT DOES: Door to the reading of the buttons for one party member, who may have the second pad.
 * HOW: A jump.
 * WAITS: no.
 * Entry: the member at $0201. Exit: nothing.
 */
void MenuDoorButtonsMember(void)
{
    MenuPadsReadMember();
}

/*
 * @routine C3:0006 MenuDoorButtonsSetup
 * WHAT IT DOES: Door to the setting up of the button reading: repeat times and the player's button layout.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDoorButtonsSetup(void)
{
    MenuPadsSetup();
}

/*
 * @routine C3:0009 MenuDoorButtonsRead
 * WHAT IT DOES: Door to the reading of the first pad's buttons.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDoorButtonsRead(void)
{
    MenuPadsReadPlain();
}

/*
 * @routine C3:000C MenuDoorPlayTime
 * WHAT IT DOES: Door to the play time clock, which goes on by one frame.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDoorPlayTime(void)
{
    MenuPlayTimeFrame();
}

/*
 * @routine C3:000F MenuDoorReload
 * WHAT IT DOES: Door to the bringing back of the last game that was saved or loaded, after a defeat.
 * HOW: A jump. $0205 tells afterwards if there was one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDoorReload(void)
{
    MenuReloadLastSave();
}

/*
 * @routine C3:0012 MenuDoorC51C
 * WHAT IT DOES: Door to the scene program at C3:C51C, which the field code asks for.
 * HOW: A jump.
 * WAITS: as that program does.
 * Entry: nothing. Exit: nothing.
 */
void MenuDoorC51C(void)
{
    EndingSceneRun();
}

/*
 * @routine C3:0015 MenuDoorEquipMember
 * WHAT IT DOES: Door to C3:96D2, which finds one party member and works on what he wears.
 * HOW: A jump.
 * WAITS: no.
 * Entry: the member at $0201. Exit: nothing.
 */
void MenuDoorEquipMember(void)
{
    MenuEquipBestFor();
}

/*
 * @routine C3:0018 MenuDoorD57F
 * WHAT IT DOES: Door to C3:D57F, which the world map code calls.
 * HOW: A jump.
 * WAITS: as that routine does.
 * Entry: nothing. Exit: nothing.
 */
void MenuDoorD57F(void)
{
    EndingGroundForWorld();
}

/*
 * @routine C3:001B MenuOpen
 * WHAT IT DOES: Opens the menu that $0200 asks for, runs it until it is left, and puts the
 * screen out. When the main menu was left with a request for another menu ($0205 has its top
 * bit set), that menu is run and the main menu then opens again.
 * HOW: Sets up the direct page's zero word, the interrupt jumps, the screen and the tasks, then
 * jumps by mode. After a game is loaded with the sound option at $1D4E bit 5 set, order $F3 goes
 * to the sound program. Answer $FE runs the naming menu on the character at $0206 and $0207, any
 * other runs mode 6 on the byte at $0206; $0201 is kept at $020F meanwhile.
 * WAITS: until the player leaves the menu.
 * Entry: mode at $0200, operands from $0201. Exit: nothing; the answer is at $0205.
 */
void MenuOpen(void)
{
    enum { ANSWER_OTHER_MENU = 0x80, ANSWER_NAME = 0xFE, OPTION_SOUND = 0x20, DARK = 0x8F };

    for (;;) {
        u8 answer;

        wr16(zero_word, 0);
        wr8(WMADDH, 0x7E);
        MenuSetInterruptJumps();
        if (rd8(menu_request) == MODE_LOAD) {
            MenuStartingValues();
        }
        MenuSetup();
        MenuRunMode();
        MenuPadsSetup();
        wr8(INIDISP, DARK);
        wr8(NMITIMEN, 0);
        wr8(MDMAEN, 0);
        wr8(HDMAEN, 0);
        if (rd8(menu_request) == MODE_LOAD && (rd8(menu_answer) & 0x80) && (rd8(config_display) & OPTION_SOUND)) {
            MenuSoundStereoOrMono(0xFF);
        }
        if (rd8(menu_request) != MODE_MAIN) {
            return;
        }
        answer = rd8(menu_answer);
        if (!(answer & ANSWER_OTHER_MENU)) {
            return;
        }
        if (answer == ANSWER_NAME) {
            wr8(menu_request, MODE_NAME);
            wr8(menu_operand_kept, rd8(menu_operand));
            wr16(menu_operand, rd16(menu_next_operand));
        } else {
            wr8(menu_request, MODE_SIX);
            wr8(menu_operand_kept, rd8(menu_operand));
            wr8(menu_operand, rd8(menu_next_operand));
        }
        MenuDoorOpen();
        wr8(menu_operand, rd8(menu_operand_kept));
        wr8(menu_request, MODE_MAIN);
    }
}

/*
 * @routine C3:00C0 MenuSetInterruptJumps
 * WHAT IT DOES: Points the game's two interrupt jumps in work RAM at the menu program.
 * HOW: Writes a far jump (opcode $5C) at $1500, taken at the vertical blank, and one at $1504.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSetInterruptJumps(void)
{
    enum { FAR_JUMP = 0x5C, THIS_BANK = 0xC3 };

    wr8(vblank_jump, FAR_JUMP);
    wr8(timer_jump, FAR_JUMP);
    wr16(vblank_jump + 1, at_MenuVblankInterrupt);
    wr16(timer_jump + 1, at_MenuEmptyInterrupt);
    wr8(vblank_jump + 3, THIS_BANK);
    wr8(timer_jump + 3, THIS_BANK);
}

/*
 * @routine C3:00DD MenuRunMode
 * WHAT IT DOES: Runs the menu that $0200 asks for.
 * HOW: Jump table of nine modes.
 * WAITS: until the menu is left.
 * Entry: nothing. Exit: nothing.
 */
void MenuRunMode(void)
{
    MenuModeTable((u8)(rd8(menu_request) << 1));
}

/*
 * @routine C3:00F8 MenuSetup
 * WHAT IT DOES: Gets everything ready that all menus share.
 * HOW: Clears the menu's variables, lists the party, keeps the party's order, sets the screen
 * registers, the buttons and the line by line effects, clears the tasks, does what the mode
 * itself needs and builds the window tiles.
 * WAITS: no.
 * Entry: mode at $0200. Exit: nothing.
 */
void MenuSetup(void)
{
    MenuClearVariables();
    MenuListParty();
    MenuRememberParty();
    MenuScreenRegisters();
    MenuPadsSetup();
    MenuWindowShading(0);
    MenuWindowMaskStart();
    MenuTasksClear();
    MenuLoadForMode();
    MenuWindowDesignSet();
}

/*
 * @routine C3:011A MenuModeMain
 * WHAT IT DOES: Mode 0: the main menu.
 * HOW: Starts the menu loop at its first step.
 * WAITS: until the menu is left.
 * Entry: nothing. Exit: nothing.
 */
void MenuModeMain(void)
{
    wr8(menu_step, STEP_MAIN);
    MenuLoop();
}

/*
 * @routine C3:0121 MenuModeShop
 * WHAT IT DOES: Mode 3: a shop.
 * HOW: Puts the player's text colour in place and starts the menu loop at the shop's first step.
 * WAITS: until the shop is left.
 * Entry: the shop at $0201. Exit: nothing.
 */
void MenuModeShop(void)
{
    MenuLetterColourSet();
    wr8(menu_step, STEP_SHOP);
    MenuLoop();
}

/*
 * @routine C3:012B MenuModeParty
 * WHAT IT DOES: Mode 4: the menu where parties are put together.
 * HOW: Text colour, the remembered place of the hand cleared, then the menu loop.
 * WAITS: until the menu is left.
 * Entry: nothing. Exit: nothing.
 */
void MenuModeParty(void)
{
    MenuLetterColourSet();
    MenuForgetHandPlace();
    wr8(menu_step, STEP_PARTY);
    MenuLoop();
}

/*
 * @routine C3:0138 MenuForgetHandPlace
 * WHAT IT DOES: Forgets where the hand last stood: the word at $8E becomes 0.
 * HOW: One store.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuForgetHandPlace(void)
{
    wr16(menu_list_place_kept, 0);
}

/*
 * @routine C3:013D MenuModeFive
 * WHAT IT DOES: Mode 5: a menu whose first step, $2F, shows one character's portrait.
 * HOW: Text colour, the remembered place of the hand cleared, then the menu loop.
 * WAITS: until the menu is left.
 * Entry: nothing. Exit: nothing.
 */
void MenuModeFive(void)
{
    MenuLetterColourSet();
    MenuForgetHandPlace();
    wr8(menu_step, STEP_FIVE);
    MenuLoop();
}

/*
 * @routine C3:0149 MenuModeSix
 * WHAT IT DOES: Mode 6: a menu the main menu can ask for, which begins at step $3F.
 * HOW: Text colour, then the menu loop. Only the Japanese version has a screen at that step;
 * the US version's step $3F clears a work table and nothing more.
 * WAITS: until the menu is left.
 * Entry: its operand at $0201. Exit: nothing.
 */
void MenuModeSix(void)
{
    MenuLetterColourSet();
    wr8(menu_step, STEP_SIX);
    MenuLoop();
}

/*
 * @routine C3:0152 MenuModeColosseum
 * WHAT IT DOES: Mode 7: the colosseum's menu.
 * HOW: Text colour, the places at $79 to $7B cleared, the answer set to $FF until something is
 * staked, then the menu loop.
 * WAITS: until the menu is left.
 * Entry: nothing. Exit: nothing.
 */
void MenuModeColosseum(void)
{
    MenuLetterColourSet();
    wr8(skill_kind_attributes, 0);
    wr8(skill_kind_attributes + 1, 0);
    wr8(skill_kind_attributes + 2, 0);
    wr8(menu_answer, 0xFF);
    wr8(menu_step, STEP_COLOSSEUM);
    MenuLoop();
}

/*
 * @routine C3:0166 MenuModeLastBattle
 * WHAT IT DOES: Mode 8: the order of the fighters in the last battle.
 * HOW: Text colour, then the menu loop.
 * WAITS: until the menu is left.
 * Entry: nothing. Exit: nothing.
 */
void MenuModeLastBattle(void)
{
    MenuLetterColourSet();
    wr8(menu_step, STEP_LAST_BATTLE);
    MenuLoop();
}

/*
 * @routine C3:016F MenuModeLoad
 * WHAT IT DOES: Mode 2: the choice of a saved game. With no saved game on the cartridge the
 * menu is left at once and a new game begins.
 * HOW: Counts the visit at $30:7FF1, which stirs the chances. If the cartridge RAM carries the
 * game's mark, song 1 is started and the menu begins; if not, the saved games have just been
 * cleared, the starting values are written, and the loop is given the leaving step.
 * WAITS: until the menu is left.
 * Entry: nothing. Exit: nothing.
 */
void MenuModeLoad(void)
{
    enum { SOUND_SONG = 0x10, SONG_PRELUDE = 0x01, FULL_VOLUME = 0x80 };

    (void)inc8(saved_random_start);
    MenuPadsSetup();
    if (MenuCheckSaveMemory()) {
        wr8(sound_operand_1, SONG_PRELUDE);
        wr8(sound_command, SOUND_SONG);
        wr8(sound_operand_2, FULL_VOLUME);
        SoundDoorRequest();
        wr8(menu_answer, 0xFF);
        wr8(menu_step, STEP_LOAD);
    } else {
        MenuPlayTimeClear();
        wr8(save_cursor_place, 1);
        wr8(last_saved_place, 0);
        wr8(menu_step, STEP_LEAVE);
        wr8(menu_answer, 0);
    }
    MenuLoop();
}

/*
 * @routine C3:01B3 MenuModeName
 * WHAT IT DOES: Mode 1: a character is given a name.
 * HOW: Text colour, then the menu loop.
 * WAITS: until the menu is left.
 * Entry: the character at $0201. Exit: nothing.
 */
void MenuModeName(void)
{
    MenuLetterColourSet();
    wr8(menu_step, STEP_NAME);
    MenuLoop();
}

/*
 * @routine C3:01BA MenuLoop
 * WHAT IT DOES: The menu program's loop: once a frame, the step at $26, all tasks (hands,
 * portraits, arrows), the wait for the vertical blank with the buttons read, and the timer.
 * HOW: The step number is an index into a table of routines; each step sets the next one.
 * Step $FF leaves, with the line by line effects off.
 * WAITS: one vertical blank each time round, until a step asks to leave.
 * Entry: the first step at $26. Exit: nothing.
 */
void MenuLoop(void)
{
    MenuVblankSend();

    for (;;) {
        u8 step = rd8(menu_step);
        u16 index;

        if (step == STEP_LEAVE) {
            break;
        }
        index = (u16)(step << 1);
        MenuStepTable(index, LO(index), index, false);
        (void)MenuTasksRun();
        MenuFrameEnd();
        MenuLeaveWhenTimeIsUp();
    }
    wr8(menu_table_channels, 0);
}

/*
 * @routine C3:02DB MenuLeaveWhenTimeIsUp
 * WHAT IT DOES: Leaves the menu when an event's timer that may do so has run out.
 * HOW: Needs bit 5 of the timer's flags at $1188 and its count at $1189 to be 0. The next step
 * is the fade out ($26 = 0) with leaving after it ($27 = $FF), the answer is 5, and $B4 keeps
 * this from being done twice.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLeaveWhenTimeIsUp(void)
{
    enum { TIMER_LEAVES_MENU = 0x20, ANSWER_TIME_UP = 5 };

    if (rd8(menu_shared_flag_2) != 0) {
        return;
    }
    if (!(rd8(timer_1_flags) & TIMER_LEAVES_MENU)) {
        return;
    }
    if (rd16(timer_1_frames) == 0) {
        wr8(menu_step_next, STEP_LEAVE);
        wr8(menu_step, 0);
        wr8(menu_answer, ANSWER_TIME_UP);
        wr8(menu_shared_flag_2, ANSWER_TIME_UP);
    }
}
