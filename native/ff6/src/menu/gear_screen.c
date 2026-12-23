/* gear_screen.c: the screens for equipment and for relics: windows, words, and what the member wears now. */
#include "data/menu_gear_tables.h"
#include "menu/menu_gear.h"

u16 menu_relics_before[2];

/* Where the names of what is worn stand on both screens, two rows apart: hands, head and body, or relics in the last
   two. */
enum { WORN_COLUMN = 9 };
#define WORN_ROW VER(7, 6)
#define RELICS_ROW (WORN_ROW + 4)

/*
 * @routine C3:93F2 MenuTakeUpChosenMember
 * WHAT IT DOES: Takes up the record of the member whose screen is shown.
 */
Character *MenuTakeUpChosenMember(void)
{
    menu_member = menu_party[menu_chosen_number].character;
    return menu_member;
}

/*
 * @routine C3:941D MenuGearHandsEmpty
 * WHAT IT DOES: Finds out whether a member has nothing in either hand.
 */
bool MenuGearHandsEmpty(const Character *character)
{
    return character->gear[GEAR_RIGHT_HAND] == NOTHING && character->gear[GEAR_LEFT_HAND] == NOTHING;
}

/*
 * @routine C3:904E MenuEquipOptionsWrite
 * WHAT IT DOES: Writes the equipment screen's four options: equip, optimum, remove and empty.
 */
static void MenuEquipOptionsWrite(void)
{
    MenuTextList(&menu_gear_texts, GEAR_TEXT_EQUIP_OPTIONS, 4, LETTERS_WHITE);
}

/*
 * @routine C3:905C MenuRelicOptionsWrite
 * WHAT IT DOES: Writes the relic screen's two options: equip and remove.
 */
void MenuRelicOptionsWrite(void)
{
    MenuTextList(&menu_gear_texts, GEAR_TEXT_RELIC_OPTIONS, 2, LETTERS_WHITE);
}

/*
 * @routine C3:960C MenuGearScreenTop
 * WHAT IT DOES: Shows the upper part of the screen's map, with the window for the options.
 */
void MenuGearScreenTop(void)
{
    MenuTextHeadingBlank();
    picture.layer[LAYER_2].scroll_x = 0;
}

/*
 * @routine C3:9614 MenuGearScreenOther
 * WHAT IT DOES: Shows the other half of the windows' layer, whose top window has no options but a heading.
 */
void MenuGearScreenOther(void)
{
    enum { OTHER_HALF = 256 };

    MenuTextHeadingBlank();
    picture.layer[LAYER_2].scroll_x = OTHER_HALF;
}

/*
 * @routine C3:93E5 MenuGearMemberName
 * WHAT IT DOES: Writes the member's name; the Japanese version also what he is by calling.
 */
static void MenuGearMemberName(void)
{
    const Character *member = MenuTakeUpChosenMember();

    if (JP) {
        MenuNameDraw(MENU_PLACE(LAYER_3, 19, 10), member, LETTERS_WHITE);
        MenuCallingDraw(MENU_PLACE(LAYER_3, 19, 12), member, LETTERS_WHITE);
    } else {
        MenuNameDraw(MENU_PLACE(LAYER_3, 23, 13), member, LETTERS_WHITE);
    }
}

/*
 * @routine C3:9093 MenuGearScreenDraw
 * WHAT IT DOES: Draws what the equipment screen and the relic screen have in common: windows, the member's name and
 * portrait, and the labels of the figures. The list is out of sight.
 */
static void MenuGearScreenDraw(void)
{
    enum { WINDOWS = GEAR_BOX_ALL - GEAR_BOXES_SCREEN };

    MenuGearSumsUp();
    MenuGearListShow(false);
    MenuGearScreenTop();
    MenuClearMap(LAYER_2, SCREEN_FIRST);
    MenuClearMap(LAYER_2, SCREEN_RIGHT);
    for (unsigned n = 0; n < WINDOWS; n++) {
        MenuWindow(&menu_gear_boxes[GEAR_BOXES_SCREEN + n]);
    }
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuClearMap(LAYER_1, SCREEN_RIGHT);
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuClearMap(LAYER_3, SCREEN_BELOW);
    MenuGearMemberName();
    MenuEquipPortraitStart();
    MenuTextList(&menu_gear_texts, GEAR_TEXT_FIGURES, 14, LETTERS_3_BLUE);
    MenuTextList(&menu_gear_texts, GEAR_TEXT_FIGURES_MORE, 4, LETTERS_3_BLUE);
}

/*
 * @routine_jp C3:99D6 MenuGearAbilitiesWrite
 * @routine C3:922E MenuGearAbilityColour
 * WHAT IT DOES: Writes in what way weapons and heavy things may be worn by the member's relics: one word for each of
 * three gifts he has, after wiping the lines they stand in.
 */
static void MenuGearAbilitiesWrite(void)
{
    static const u8 gifts[] = { WORN_HEAVY, WORN_TWO_WEAPONS, WORN_ONE_WEAPON_BOTH_HANDS };
    enum { BLANKS = 2 };

    MenuTextList(&menu_gear_texts, GEAR_TEXT_ABILITIES, BLANKS, LETTERS_WHITE);
    for (unsigned n = 0; n < COUNT(gifts); n++) {
        if (worn.effects_equipment & gifts[n]) {
            MenuTextHere(&menu_gear_texts, GEAR_TEXT_ABILITIES + BLANKS + n, LETTERS_3_BLUE);
        }
    }
}

/*
 * @routine C3:93FC MenuEquipHandsWrite
 * @routine C3:9435 MenuEquipHeadWrite
 * @routine C3:9443 MenuEquipBodyWrite
 * @routine C3:946D MenuGearNameAt
 * WHAT IT DOES: Write what the member holds in his two hands and wears on his head and body.
 */
static void write_equipment(void)
{
    const Character *member = MenuTakeUpChosenMember();
    bool both_empty = MenuGearHandsEmpty(member);

    for (u8 slot = GEAR_RIGHT_HAND; slot <= GEAR_BODY; slot++) {
        MenuGearNameDraw(MENU_PLACE(LAYER_3, WORN_COLUMN, (u8)(WORN_ROW + 2 * slot)), member->gear[slot],
                         both_empty && slot <= GEAR_LEFT_HAND, LETTERS_WHITE);
    }
}

/*
 * @routine C3:911B MenuEquipWornDraw
 * WHAT IT DOES: Writes the member's figures and what he wears in both hands, on head and body; the Japanese version
 * also the gifts of his relics.
 */
void MenuEquipWornDraw(void)
{
    MenuEquipHandNames();
    MenuGearFiguresDraw();
    if (JP) {
        MenuGearAbilitiesWrite();
    }
    write_equipment();
}

/*
 * @routine C3:9131 MenuRelicWornDraw
 * @routine C3:9451 MenuRelicFirstWrite
 * @routine C3:945F MenuRelicSecondWrite
 * WHAT IT DOES: Writes the member's figures and his two relics.
 */
void MenuRelicWornDraw(void)
{
    const Character *member;

    MenuGearFiguresDraw();
    member = MenuTakeUpChosenMember();
    for (u8 n = 0; n < 2; n++) {
        MenuGearNameDraw(MENU_PLACE(LAYER_3, WORN_COLUMN, (u8)(RELICS_ROW + 2 * n)), member->gear[GEAR_RELIC_1 + n],
                         false, LETTERS_WHITE);
    }
}

/*
 * @routine C3:9032 MenuEquipScreenDraw
 * WHAT IT DOES: Draws the equipment screen.
 */
void MenuEquipScreenDraw(void)
{
    MenuGearScreenDraw();
    MenuEquipWornDraw();
    MenuTextList(&menu_gear_texts, GEAR_TEXT_HEAD_BODY, 2, LETTERS_3_BLUE);
    MenuEquipOptionsWrite();
}

/*
 * @routine C3:906A MenuRelicScreenDraw
 * WHAT IT DOES: Draws the relic screen, and notes the two relics worn, to see later whether they were changed.
 */
void MenuRelicScreenDraw(void)
{
    const Character *member;

    MenuGearScreenDraw();
    member = MenuTakeUpChosenMember();
    menu_relics_before[0] = member->gear[GEAR_RELIC_1];
    menu_relics_before[1] = member->gear[GEAR_RELIC_2];
    MenuRelicWornDraw();
    MenuTextList(&menu_gear_texts, GEAR_TEXT_RELICS, 2, LETTERS_3_BLUE);
    MenuRelicOptionsWrite();
    MenuRelicDescriptionTiles();
}

/*
 * @routine C3:9621 MenuStepEquipOptions
 * WHAT IT DOES: STEP_EQUIP_OPTIONS: the hand is on the equipment screen's options. A takes one, B goes back to the main
 * menu, L and R open the screen for another member.
 */
void MenuStepEquipOptions(void)
{
    MenuGearScreenTop();
    MenuEquipOptionsWrite();
    MenuEquipOptionsHandMove();
    if (buttons.pressed & BUTTON_A) {
        MenuSoundChosen();
        MenuEquipChoice();
        return;
    }
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        MenuGearSumsUp();
        menu_step_next = STEP_MAIN_OPEN;
        menu_step = STEP_FADE_OUT;
        return;
    }
    menu_gear_other_member(STEP_EQUIP_OPEN);
}
