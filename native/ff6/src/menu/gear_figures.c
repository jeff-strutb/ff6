/* gear_figures.c: a member's figures beside his equipment: as they are, and as they would be with something else on. */
#include "battle/battle.h"
#include "data/menu_gear_tables.h"
#include "menu/menu_gear.h"

enum { FIGURES = 9, FIGURE_BATTLE_POWER = 4 };

/* The sums with what the member wears now, for comparing, and how he uses his hands: $7E3000, $A0, $CE. */
static WornStats figures_kept;
static bool one_weapon_kept, two_weapons_kept;

/*
 * @routine C3:9110 MenuGearSumsUp
 * WHAT IT DOES: Has the battle program add up a member's figures with all he wears.
 */
void MenuGearSumsUp(void)
{
    BattleDoorEquipmentStats(menu_party[menu_chosen_number].number);
}

/*
 * @routine C3:9371 MenuGearPowerNew
 * @routine C3:93AB MenuGearPowerKept
 * WHAT IT DOES: Works out the battle power of both hands together. With one weapon in both hands it counts for each of
 * them; without, and without the gift of two weapons, the second hand counts only if the first is empty.
 */
u16 MenuGearPower(const WornStats *sums, bool one_in_both, bool two_weapons)
{
    u8 first = sums->hand_attack[0], second = sums->hand_attack[1];

    if (one_in_both) {
        return (u16)(2 * (first != 0 ? first : second));
    }
    if (!two_weapons && first != 0) {
        return first;
    }
    return (u16)(first + second);
}

/* The nine figures in the order of the screen, from the top. */
static void list_figures(u16 figures[FIGURES], const WornStats *sums, bool one_in_both, bool two_weapons)
{
    figures[0] = sums->vigor;
    figures[1] = sums->speed;
    figures[2] = sums->stamina;
    figures[3] = sums->magic_power;
    figures[FIGURE_BATTLE_POWER] = MenuGearPower(sums, one_in_both, two_weapons);
    figures[5] = sums->defence;
    figures[6] = sums->evasion;
    figures[7] = sums->magic_defence;
    figures[8] = sums->magic_evasion;
}

/* Where they stand, two rows apart: as they are, and as they would be. */
enum { FIGURES_COLUMN = 23, NEW_FIGURES_COLUMN = 27, FIGURES_ROW = 17, FIGURE_DIGITS = 3 };

/*
 * @routine C3:9207 MenuGearFiguresKeep
 * WHAT IT DOES: Keeps a member's present sums for comparing, and how he uses his hands.
 */
static void MenuGearFiguresKeep(const Character *member)
{
    figures_kept = worn;
    one_weapon_kept = MenuEquipOneWeaponInBothHands(member);
    two_weapons_kept = (worn.effects_equipment & WORN_TWO_WEAPONS) != 0;
}

/*
 * @routine C3:91EC MenuGearStatesTakeOff
 * WHAT IT DOES: Takes the states off a member that his things keep away: darkness, poison and the imp.
 */
void MenuGearStatesTakeOff(u8 barred, Character *character)
{
    enum { DARK = 0x01, POISON = 0x04, IMP = 0x20 };

    character->states &= (u8)~(barred & (DARK | POISON | IMP));
}

/* Of Character.states_more and WornStats.states_given. */
enum { FLOATS = 0x80, GIVEN_FLOAT = 0x01 };

/*
 * @routine C3:91FB MenuGearStatesPutOn
 * WHAT IT DOES: Lets a member float if his things make him.
 */
void MenuGearStatesPutOn(u8 given, Character *character)
{
    if (given & GIVEN_FLOAT) {
        character->states_more |= FLOATS;
    }
}

/*
 * @routine C3:91C4 MenuGearStatesUpdate
 * WHAT IT DOES: Brings a member's lasting states into line with what he wears.
 * HOW: Bit 0 of his second byte notes that it is his things that let him float, so that he comes down when they are
 * gone.
 */
static void MenuGearStatesUpdate(Character *member)
{
    MenuGearStatesTakeOff((u8)figures_kept.states_barred, member);
    if (figures_kept.states_given & GIVEN_FLOAT) {
        member->states_more |= FLOATS | GIVEN_FLOAT;
    } else if (member->states_more & GIVEN_FLOAT) {
        member->states_more &= (u8)~(FLOATS | GIVEN_FLOAT);
    }
}

/*
 * @routine C3:913E MenuGearFiguresDraw
 * WHAT IT DOES: Writes a member's nine figures as they are, and keeps them to be compared with later ones.
 */
void MenuGearFiguresDraw(void)
{
    Character *member = MenuTakeUpChosenMember();
    u16 figures[FIGURES];

    MenuGearSumsUp();
    MenuGearFiguresKeep(member);
    MenuGearStatesUpdate(member);
    list_figures(figures, &figures_kept, one_weapon_kept, two_weapons_kept);
    for (unsigned n = 0; n < FIGURES; n++) {
        MenuNumber(MENU_PLACE(LAYER_3, FIGURES_COLUMN, (u8)(FIGURES_ROW + 2 * n)), figures[n], FIGURE_DIGITS,
                   LETTERS_WHITE);
    }
}

/*
 * @routine C3:9320 MenuGearFiguresColours
 * WHAT IT DOES: Finds the colour for a figure that was `before` and would be `after`: better, worse or the same.
 */
static u8 MenuGearFiguresColours(u16 after, u16 before)
{
    if (after == before) {
        return LETTERS_WHITE;
    }
    return after < before ? LETTERS_3_GREY : LETTERS_3_YELLOW;
}

/*
 * @routine C3:9233 MenuGearFiguresCompare
 * WHAT IT DOES: Shows what a member's nine figures would be with the thing under the hand on, each in a colour for
 * better, worse or the same. Wipes them if there is nothing to choose or he may not wear it.
 * HOW: The thing goes into its place in his record, the sums are made, and at the end the old thing comes back. `worn`
 * stays as the sums were made: what may be worn with it on is what the list goes by.
 */
void MenuGearFiguresCompare(void)
{
    enum { CHOICE_EQUIPMENT = 2 };
    Character *member = MenuTakeUpChosenMember();
    u16 before[FIGURES], after[FIGURES];
    u8 slot;
    u16 had;

    if (menu_gear_list.count == 0 || !MenuEquipMayTake(menu_hand.number, menu_row_kept)) {
        MenuNewFiguresWipe();
        return;
    }
    slot = menu_main_choice == CHOICE_EQUIPMENT ? menu_row_kept : (u8)(GEAR_RELIC_1 + menu_row_kept);
    had = member->gear[slot];
    member->gear[slot] = menu_gear_list_item(menu_hand.number);
    MenuGearSumsUp();
    list_figures(before, &figures_kept, one_weapon_kept, two_weapons_kept);
    list_figures(after, &worn, MenuEquipOneWeaponInBothHands(member), (worn.effects_equipment & WORN_TWO_WEAPONS) != 0);
    for (unsigned n = 0; n < FIGURES; n++) {
        MenuNumber(MENU_PLACE(LAYER_3, NEW_FIGURES_COLUMN, (u8)(FIGURES_ROW + 2 * n)), after[n], FIGURE_DIGITS,
                   MenuGearFiguresColours(after[n], before[n]));
    }
    member->gear[slot] = had;
}
