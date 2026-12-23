/* Using an item from the bag on a member of the party. */
#include "battle/battle.h"
#include "battle/battle_rules.h"
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

/* Those with one of these can be given no points. */
#define STATES_NOT_HEALED (STATE_WOUND | STATE_PETRIFY | STATE_ZOMBIE)

/*
 * @routine C3:8C2B MenuItemChosenNumber
 * WHAT IT DOES: Tells which item is being used.
 */
static u16 item_in_use(void)
{
    return game.bag_items[menu_chosen_number];
}

/*
 * @routine C3:8A6D MenuItemUseCount
 * WHAT IT DOES: Writes how many of the item there are.
 */
static void draw_count(void)
{
    MenuNumber(MENU_PLACE(LAYER_3, 5, 9), game.bag_counts[menu_chosen_number], 2, LETTERS_WHITE);
}

/*
 * @routine C3:8A0E MenuItemUseDraw
 * @routine C3:8A47 MenuItemUseLine
 * WHAT IT DOES: Draws the screen on which a member is chosen for the item: windows, members, and the item with its
 * count.
 */
static void draw_screen(void)
{
    enum { MEMBERS_ACROSS = -64 };
    const int NAME = VER(13, 9);
    BuiltText name = { .length = 0 };

    MenuClearMap(LAYER_2, SCREEN_FIRST);
    for (unsigned n = ITEMS_BOX_USE; n < ITEMS_BOX_CAST; n++) {
        MenuWindow(&menu_items_boxes[n]);
    }
    MenuClearMap(LAYER_1, SCREEN_RIGHT);
    picture.layer[LAYER_1].scroll_x = MEMBERS_ACROSS;
    menu_shows.one_column = true;
    MenuMembersDrawClean();
    MenuTextHere(&menu_items_texts, ITEMS_TEXT_OWNED, LETTERS_WHITE);
    MenuItemName(&name, menu_chosen_number);
    name.letters[NAME] = 0;             /* without the colon that leads to the count in the list */
    MenuBuiltText(MENU_PLACE(LAYER_3, 1, VER(3, 2)), name.letters, LETTERS_WHITE);
    draw_count();
}

/*
 * @routine C3:8A84 MenuStepItemUseOpen
 * WHAT IT DOES: Opens the screen on which a member is chosen for the item.
 */
void MenuStepItemUseOpen(void)
{
    MenuMemberChoiceScreen();
    draw_screen();
    MenuHandTaskStart();
    menu_shows.members_for_use = true;
    MenuFadeInThen(STEP_ITEM_USE);
}

/*
 * @routine C3:8AB5 MenuItemUseLeave
 * WHAT IT DOES: Goes back from the choice of a member to the bag.
 */
static void leave(void)
{
    menu_shows.one_column = false;
    menu_shows.members_for_use = false;
    menu_step_next = STEP_ITEM_REOPEN;
    menu_step = STEP_FADE_OUT;
}

static void refuse(void)
{
    MenuSoundWrong();
    MenuFlickerStart();
}

/*
 * @routine C3:8AC0 MenuRenameCardUse
 * WHAT IT DOES: Uses a Rename Card on the member under the hand: the menu closes and the screen for names opens.
 * HOW: Characters from number 14 on, who are only guests, are refused.
 */
static void use_rename_card(void)
{
    enum { FIRST_GUEST = 14 };
    Character *member = MenuTargetRecord();

    if (member->number >= FIRST_GUEST) {
        refuse();
        return;
    }
    menu_next_operand = (u8)(member - game.characters);
    MenuSoundChosen();
    menu_request.answer = MENU_ANSWER_RENAME;
    menu_step_next = STEP_LEAVE;
    menu_step = STEP_FADE_OUT;
    MenuBagTake(ITEM_RENAME_CARD);
}

/*
 * @routine C3:8BE5 MenuItemWouldHelpBoth
 * WHAT IT DOES: Whether hit points or magic points are missing.
 */
static bool points_missing(Character *member)
{
    return !MenuCapHitPoints(member) || !MenuCapMagicPoints(member);
}

/* Whether he floats, and not by what he wears, which no rest takes away. */
static bool floats_for_now(const Character *member)
{
    enum { GIVEN_FLOAT = 0x01 };

    if (!(member->states_more & STATE_FLOAT >> 24)) {
        return false;
    }
    BattleDoorEquipmentStats((u8)(member - game.characters));
    return !(worn.states_given & GIVEN_FLOAT);
}

/*
 * @routine C3:8B3D MenuItemWouldHelp
 * @routine C3:8BD0 MenuItemAnswerNo
 * @routine C3:8BD2 MenuItemWouldHelpSleep
 * @routine C3:8BD5 MenuItemWouldHelpMagic
 * @routine C3:8BE3 MenuItemAnswerYes
 * @routine C3:8C11 MenuItemWouldHelpRest
 * WHAT IT DOES: Tells whether an item would do a member any good.
 * HOW: For the fallen there is only the Fenix Down. A cure wants its own state to be there; what gives points wants
 * some to be missing, and no state that stops healing. A night's rest takes away every state but one, and floating.
 * Items not named here, the Fenix Down for the living among them, are refused.
 */
static bool would_help(u16 item, Character *member)
{
    bool healed = !(member->states & STATES_NOT_HEALED);

    if (member->states & STATE_WOUND) {
        return item == ITEM_FENIX_DOWN;
    }
    switch (item) {
    case ITEM_DRIED_MEAT:
    case ITEM_TONIC:
    case ITEM_POTION:
    case ITEM_X_POTION:
        return healed && !MenuCapHitPoints(member);
    case ITEM_TINCTURE:
    case ITEM_ETHER:
    case ITEM_X_ETHER:
        return healed && !MenuCapMagicPoints(member);
    case ITEM_ELIXIR:
        return healed && points_missing(member);
    case ITEM_SLEEPING_BAG:
        return (member->states & (u8)~STATE_MAGITEK) || floats_for_now(member) || points_missing(member);
    case ITEM_REVIVIFY:
        return member->states & STATE_ZOMBIE;
    case ITEM_ANTIDOTE:
        return member->states & STATE_POISON;
    case ITEM_EYEDROP:
        return member->states & STATE_DARK;
    case ITEM_SOFT:
        return member->states & STATE_PETRIFY;
    case ITEM_REMEDY:
        return member->states & (STATE_PETRIFY | STATE_IMP | STATE_POISON | STATE_DARK);
    case ITEM_GREEN_CHERRY:
        return member->states & STATE_IMP;
    default:
        return false;
    }
}

/*
 * @routine C3:8CCD MenuItemStrength
 * @routine C3:8CD6 MenuItemShare
 * WHAT IT DOES: How many points an item gives: its power, or so many sixteenths of the most he can have.
 */
static u16 points_given(const ItemRecord *record, u16 most)
{
    return record->use_flags & ITEM_USE_SHARES ? (u16)((u32)most * record->power / 16) : record->power;
}

/*
 * @routine C3:8B11 MenuItemUseUp
 * @routine C3:8B1A MenuItemWork
 * @routine C3:8C33 MenuItemGivePoints
 * WHAT IT DOES: Lets the item work on a member and takes one of it out of the bag: his states, by the battle's rules,
 * then his hit and magic points.
 * HOW: The most he can have counts what his equipment adds; what is too much is cut off.
 */
static void use_up(u16 item, Character *member)
{
    const ItemRecord *record = &item_records[item];
    States states = BattleMenuWorkOutDamage(MENU_ITEM, item, member, 0, 0).states;

    member->states = (u8)states;
    member->states_more = (u8)(states >> 24);
    if (record->use_flags & ITEM_USE_HP) {
        member->hp += points_given(record, MenuLimitHitPoints(MenuAddBoost(member->hp_most, member->hp_bonus)));
        MenuCapHitPoints(member);
    }
    if (record->use_flags & ITEM_USE_MP) {
        member->mp += points_given(record, MenuLimitMagicPoints(MenuAddBoost(member->mp_most, member->mp_bonus)));
        MenuCapMagicPoints(member);
    }
    MenuTargetGearStates();
    MenuBagTake(item);
}

/*
 * @routine C3:8AE7 MenuItemUseTry
 * WHAT IT DOES: Uses the item on the member under the hand if it does him any good, else refuses.
 * HOW: When the last one is gone the screen is left.
 */
static void try_to_use(u16 item)
{
    Character *member = MenuTargetRecord();

    if (!would_help(item, member)) {
        refuse();
        return;
    }
    MenuEffectC5();
    use_up(item, member);
    draw_count();
    MenuMembersRedraw();
    if (game.bag_counts[menu_chosen_number] == 0) {
        leave();
    }
}

/*
 * @routine C3:8A96 MenuStepItemUse
 * WHAT IT DOES: Uses the item on the member under the hand when A is pressed, and goes back to the bag on B.
 */
void MenuStepItemUse(void)
{
    if (buttons.pressed & BUTTON_A) {
        if (item_in_use() == ITEM_RENAME_CARD) {
            use_rename_card();
            return;
        }
        try_to_use(item_in_use());
    }
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        leave();
    }
}
