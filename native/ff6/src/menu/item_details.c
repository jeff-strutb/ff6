/* Taking an item from the bag: some are used, the others show what they are and who can use them. */
#include "battle/battle_commands.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"

enum { SLIDE_ACROSS_FRAMES = 10, SLIDE_ACROSS_DOTS = 12 };
#define LETTER_PLUS VER(0xCA, 0xD3)
#define LETTER_MINUS VER(0xC4, 0xC5)

s16 menu_slide_speed;

static void fade_to_step(MenuStep next)
{
    menu_step_next = next;
    menu_step = STEP_FADE_OUT;
}

/* Something that works once the menu is gone: a tent, or a way out of a cave. */
static void use_and_leave(u16 item, u8 answer)
{
    menu_request.answer = answer;
    MenuBagTake(item);
    fade_to_step(STEP_LEAVE);
}

/* On to the choice of a member to use the item on; the place in the list is kept. */
static void choose_member(void)
{
    menu_list_kept = (ListPlaceKept){ { menu_hand.list_column, menu_hand.list_row }, menu_list.first_row };
    fade_to_step(STEP_ITEM_USE_OPEN);
}

/* Something that is used up. What cannot be used here leads back to the list. */
static void use_item(u16 item)
{
    menu_step = STEP_ITEM;
    if (!item_records[item].used_in_menu) {
        return;
    }
    switch (item) {
    case ITEM_TENT:
        if (menu_request.operand & MENU_MAY_SAVE) {
            use_and_leave(item, MENU_ANSWER_TENT);
        }
        break;
    case ITEM_SLEEPING_BAG:
        if (menu_request.operand & MENU_MAY_SAVE) {
            choose_member();
        }
        break;
    case ITEM_WARP_STONE:
        if (menu_request.operand & MENU_MAY_WARP) {
            use_and_leave(item, MENU_ANSWER_WARP);
        }
        break;
    default:
        choose_member();
        break;
    }
}

/*
 * @routine C3:8595 MenuItemDetailsTaskStart
 * WHAT IT DOES: Starts the mark at the left of the page with the names of those who can use the item.
 */
static void start_page_mark(void)
{
    enum { MARK_DOWN = 128 };

    menu_page_mark = PAGE_MARK_SECOND;
    menu_task_place_y(MenuTaskStart(TASKS_HANDS, MenuPageMarkTask), MARK_DOWN);
}

/*
 * @routine C3:85AD MenuItemNameThenUsers
 * WHAT IT DOES: Writes the item's name over its details, and behind it "can be used by".
 * HOW: The words go in at the name's first blank, or in the colon's place behind the longest name.
 */
static void draw_heading(u16 item)
{
    BuiltText name = { .length = 0 }, text = { .length = 0 };
    unsigned letters = 1;               /* the sign of its kind stays, whatever it is */

    MenuItemNameLetters(&name, item);
    while (letters < name.length - 1u && name.letters[letters] != LETTER_EMPTY) {
        letters++;
    }
    MenuBuildName(&text, name.letters, (u8)letters);
    MenuBuildWords(&text, item_users_words);
    MenuBuiltText(MENU_PLACE(LAYER_3, VER(2, 3), VER(21, 20)), text.letters, LETTERS_3_BLUE);
}

/*
 * @routine C3:85D5 MenuItemUsersDraw
 * WHAT IT DOES: Writes the names of the characters who can use the item, those who are there.
 * HOW: A character is the first of the records that has his number.
 */
static void draw_users(u16 wearers)
{
    unsigned shown = 0;

    for (unsigned number = 0; number < ITEM_USERS; number++) {
        if (!(wearers >> number & 1)) {
            continue;
        }
        for (unsigned record = 0; record < CHARACTERS; record++) {
            if (game.characters[record].number == number) {
                if (event_flag(FLAG_ROSTER + record)) {
                    MenuNameDraw(item_user_places[shown++], &game.characters[record], LETTERS_WHITE);
                }
                break;
            }
        }
    }
}

/*
 * @routine C3:8836 MenuItemAddedWrite
 * @routine C3:881A MenuItemEvasionWrite
 * WHAT IT DOES: Writes what is added to a figure: a sign and its digits, or 0 without a sign.
 */
static void draw_added(u8 x, u8 y, s8 added, u8 digits)
{
    BuiltText text = { .length = 0 };

    if (added == 0) {
        MenuBuildNumber(&text, 0, digits + 1);
    } else {
        MenuBuildLetter(&text, added > 0 ? LETTER_PLUS : LETTER_MINUS);
        MenuBuildNumber(&text, (u32)(added > 0 ? added : -added), digits);
    }
    MenuText(MENU_PLACE(LAYER_3, x, y), text.letters, LETTERS_WHITE);
}

/*
 * @routine C3:88AE MenuElementsList
 * @routine C3:88FE MenuElementsDraw
 * @routine C3:8937 MenuElementPicture
 * WHAT IT DOES: Draws the elements of a set side by side, each a small picture of two by two tiles.
 * HOW: From the highest bit down, and six at most: a seventh and eighth are left out. The tiles of a picture go down
 * its left side, then its right.
 */
static void draw_elements(u8 x, u8 y, u8 elements)
{
    enum { ELEMENTS = 8, MOST_SHOWN = 6, PICTURE_TILES = 4, PICTURE_PALETTE = 5 };
    unsigned shown = 0;

    for (unsigned n = 0; n < ELEMENTS && shown < MOST_SHOWN; n++) {
        if (!(elements & 0x80 >> n)) {
            continue;
        }
        for (unsigned tile = 0; tile < PICTURE_TILES; tile++) {
            map_put(&menu_maps[LAYER_3], x + 2 * shown + tile / 2, y + tile % 2,
                    (Cell){ .tile = LETTERS_3_SMALL + PICTURE_TILES * n + tile, .palette = PICTURE_PALETTE,
                            .priority = 1 });
        }
        shown++;
    }
}

/*
 * @routine C3:879C MenuItemWeaponPower
 * WHAT IT DOES: Writes a weapon's battle power, or question marks for four weapons whose power is not a plain number.
 */
static void draw_weapon_power(u16 item)
{
    switch (item) {
    case ITEM_ATMA_WEAPON:
    case ITEM_SOUL_SABRE:
    case ITEM_DICE:
    case ITEM_FIXED_DICE:
        MenuTextHere(&menu_items_texts, ITEMS_TEXT_POWER_SECRET, LETTERS_WHITE);
        break;
    default:
        MenuNumber(MENU_PLACE(LAYER_3, 61, 23), item_records[item].power, 3, LETTERS_WHITE);
        break;
    }
}

/*
 * @routine C3:8671 MenuItemDetailsDraw
 * @routine C3:8795 MenuItemAbilityWrite
 * @routine C3:87C7 MenuItemSpellTaught
 * @routine C3:87EB MenuItemEvasions
 * @routine C3:88A0 MenuItemElements
 * @routine C3:88CE MenuElementsUpperLeft
 * @routine C3:88DA MenuElementsUpperRight
 * @routine C3:88E6 MenuElementsLowerLeft
 * @routine C3:88F2 MenuElementsLowerRight
 * @routine C3:8959 MenuItemElementsOther
 * WHAT IT DOES: Draws the window with all the item does: what it adds to vigor, speed, stamina and magic power, its
 * power or its two defences, the two evasions, the elements, for a weapon what else can be done with it and for the
 * rest the spell it teaches.
 */
static void draw_details(u16 item)
{
    enum { ADDED = 62, EVASIONS = 61, LEFT = 2, RIGHT = 16, UPPER = 14, LOWER = 18 };
    const ItemRecord *record = &item_records[item];

    MenuClearMap(LAYER_3, SCREEN_RIGHT);
    MenuTextList(&menu_items_texts, ITEMS_TEXT_DETAILS, 14, LETTERS_3_BLUE);
    MenuTextList(&menu_items_texts, ITEMS_TEXT_DETAILS_MORE, 4, LETTERS_3_BLUE);
    draw_added(ADDED, 15, record->vigor, 1);
    draw_added(ADDED, 17, record->speed, 1);
    draw_added(ADDED, 19, record->stamina, 1);
    draw_added(ADDED, 21, record->magic_power, 1);
    draw_added(EVASIONS, 27, record->evasion, 2);
    draw_added(EVASIONS, 31, record->magic_evasion, 2);
    if (record->kind != ITEM_WEAPON) {
        MenuNumber(MENU_PLACE(LAYER_3, 61, 25), record->power, 3, LETTERS_WHITE);
        MenuNumber(MENU_PLACE(LAYER_3, 61, 29), record->magic_defence, 3, LETTERS_WHITE);
        draw_elements(LEFT, UPPER, record->element);
        draw_elements(RIGHT, UPPER, record->absorbs);
        draw_elements(LEFT, LOWER, record->immune);
        draw_elements(RIGHT, LOWER, record->weak);
        MenuTextList(&menu_items_texts, ITEMS_TEXT_ELEMENTS, 4, LETTERS_3_BLUE);
        if (record->learn_rate != 0) {
            MenuEsperSpellText(MENU_PLACE(LAYER_3, 51, VER(11, 10)), record->learn_rate, record->learn_spell);
        }
        return;
    }
    draw_weapon_power(item);
    MenuTextHere(&menu_items_texts, ITEMS_TEXT_ATTACK, LETTERS_3_BLUE);
    draw_elements(LEFT, UPPER, record->element);
    if (record->weapon_flags & WEAPON_RUNIC) {
        MenuTextHere(&menu_items_texts, ITEMS_TEXT_RUNIC, LETTERS_WHITE);
    }
    if (record->weapon_flags & WEAPON_IN_BOTH_HANDS) {
        MenuTextHere(&menu_items_texts, ITEMS_TEXT_TWO_HANDS, LETTERS_WHITE);
    }
    if (record->weapon_flags & WEAPON_SWORDTECH) {
        MenuTextHere(&menu_items_texts, ITEMS_TEXT_SWORDTECH, LETTERS_WHITE);
    }
}

/*
 * @routine C3:8497 MenuItemChosen
 * @routine C3:858C MenuItemDetailsMarks
 * WHAT IT DOES: Acts on the item picked twice in the bag. Things that are used up are used: a tent and a warp stone
 * close the menu and leave the rest to the field, others ask for a member. Weapons, armour and relics show their
 * details and who can use them.
 * HOW: The Megalixir, tools, which have no details, and what cannot be used in the menu lead back to the list.
 */
void MenuItemChosen(void)
{
    u16 item = game.bag_items[menu_hand.number];

    menu_chosen_number = menu_hand.number;
    if (item == NOTHING || item == ITEM_MEGALIXIR || item_records[item].kind == ITEM_TOOL) {
        menu_step = STEP_ITEM;
        return;
    }
    if (item_records[item].kind == ITEM_FOR_USE) {
        use_item(item);
        return;
    }
    MenuListPartAcross(PART_ITEM_DETAILS);
    menu_shows.hand = false;
    menu_hands_shown &= ~ARROWS;
    menu_shows.no_description = true;
    start_page_mark();
    draw_heading(item);
    draw_users(item_records[item].wearers);
    draw_details(item);
    menu_step = STEP_ITEM_USERS;
}

/* The two pages about an item slide across, and then the other one's step goes on. */
static void slide_to(MenuStep next, s16 dots)
{
    menu_wait_frames = SLIDE_ACROSS_FRAMES;
    menu_slide_speed = dots;
    menu_step_next = next;
    menu_step = STEP_SLIDE_ACROSS;
}

/*
 * @routine C3:8983 MenuStepItemUsers
 * @routine C3:89DE MenuItemListMarksBack
 * WHAT IT DOES: The names of those who can use the item are on the screen. A or left slides the details in, B goes back
 * to the bag.
 * HOW: The names are wiped a frame before the list comes back into its window.
 */
Flow MenuStepItemUsers(void)
{
    enum { LOOKS, WIPED };
    enum { NAMES_ROW = 12, NAMES_ROWS = 20, SCREEN_COLUMNS = 32 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case LOOKS:
        if (buttons.pressed & (BUTTON_A | BUTTON_LEFT)) {
            MenuSoundChosen();
            menu_page_mark = PAGE_MARK_GOES;
            slide_to(STEP_ITEM_DETAILS, -SLIDE_ACROSS_DOTS);
            break;
        }
        if (!(buttons.pressed & BUTTON_B)) {
            break;
        }
        MenuSoundHandAlways();
        menu_page_mark = PAGE_MARK_GOES;
        map_fill(&menu_maps[LAYER_3], 0, NAMES_ROW, SCREEN_COLUMNS, NAMES_ROWS, (Cell){ .tile = 0 });
        menu_shows.hand = true;
        MenuBagArrowStart();
        menu_shows.no_description = false;
        step->at = WIPED;
        return flow_wait();
    case WIPED:
        MenuListPartAcross(PART_LIST);
        menu_step = STEP_ITEM;
        break;
    }
    return flow_done();
}

/*
 * @routine C3:89E6 MenuStepItemDetails
 * WHAT IT DOES: The item's details are on the screen. B or right slides back to the names of those who can use it.
 */
void MenuStepItemDetails(void)
{
    if (!(buttons.pressed & (BUTTON_B | BUTTON_RIGHT))) {
        return;
    }
    MenuSoundHandAlways();
    menu_hands_shown &= ~(HAND_CHOSEN | HAND_SECOND);
    slide_to(STEP_ITEM_USERS, SLIDE_ACROSS_DOTS);
    start_page_mark();
}
