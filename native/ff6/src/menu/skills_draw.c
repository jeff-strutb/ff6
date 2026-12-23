/* Drawing the skills screen: windows, the kinds of skills, the member's data, and what is moved from line to line. */
#include "battle/battle_rules.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

enum { GOGO = 12 };

bool menu_skill_kinds[SKILL_KINDS];

/*
 * @routine C3:4C80 MenuSkillsDraw
 * WHAT IT DOES: Draws the whole skills screen: windows, the member, and the names of the seven kinds of skills, those
 * he has in white and the others grey.
 */
void MenuSkillsDraw(void)
{
    menu_spell_costs = false;
    MenuClearMap(LAYER_2, SCREEN_FIRST);
    MenuClearMap(LAYER_2, SCREEN_RIGHT);
    for (unsigned n = ITEMS_BOX_SKILLS; n < ITEMS_BOXES; n++) {
        MenuWindow(&menu_items_boxes[n]);
    }
    MenuSkillsDrawMember();
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuClearMap(LAYER_3, SCREEN_RIGHT);
    MenuClearMap(LAYER_3, SCREEN_BELOW);
    MenuSkillDescriptionTiles();
    if (JP) {
        MenuSmallSwordTechNames();
    }
    MenuSkillsMark(menu_party[menu_chosen_number].character, menu_skill_kinds);
    for (unsigned kind = 0; kind < SKILL_KINDS; kind++) {
        MenuTextHere(&menu_items_texts, ITEMS_TEXT_SKILLS + kind,
                     menu_skill_kinds[kind] ? LETTERS_WHITE : LETTERS_3_GREY);
    }
}

/*
 * @routine C3:4F08 MenuSkillsMemberEsper
 * WHAT IT DOES: Writes the name of the esper the member wears.
 */
void MenuSkillsMemberEsper(void)
{
    MenuEsperNameDraw(MENU_PLACE(LAYER_1, VER(42, 41), VER(7, 6)), menu_party[menu_chosen_number].character,
                      LETTERS_WHITE);
}

/*
 * @routine C3:4D27 MenuSkillsDrawMember
 * @routine C3:4EE5 MenuSkillsMemberData
 * WHAT IT DOES: Draws the member on empty maps: labels, states, two strokes, his level, hit and magic points and the
 * esper he wears.
 * HOW: The figures of a fallen one are grey, as the word for that before them.
 */
void MenuSkillsDrawMember(void)
{
    const int AILMENTS_X = VER(80, 72);
    const int AILMENTS_Y = VER(79, 71);
    u8 colour;

    menu_member = menu_party[menu_chosen_number].character;
    colour = menu_member->states & STATE_WOUND ? LETTERS_1_GREY : LETTERS_WHITE;
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuClearMap(LAYER_1, SCREEN_RIGHT);
    MenuTextList(&menu_items_texts, ITEMS_TEXT_MEMBER, 3, LETTERS_1_BLUE);
    MenuAilmentsDraw(AILMENTS_X, AILMENTS_Y, MENU_PLACE(LAYER_1, VER(42, 41), 10), FIGURE_FIRST_KIND);
    MenuTextList(&menu_items_texts, ITEMS_TEXT_STROKES, 2, colour);
    MenuVitals(skills_vitals, colour);
    MenuSkillsMemberEsper();
}

/*
 * @routine C3:4D3D MenuSkillsMark
 * WHAT IT DOES: Finds out which of the seven kinds of skills a character can use: those whose battle command he has.
 * HOW: The command for magic stands for the espers too; but Gogo, who can wear none, has none of these.
 */
bool MenuSkillsMark(const Character *character, bool kinds[SKILL_KINDS])
{
    bool any = false;

    for (unsigned kind = 0; kind < SKILL_KINDS; kind++) {
        kinds[kind] = false;
        for (unsigned slot = 0; slot < COUNT(character->commands); slot++) {
            if (character->commands[slot] == skill_kind_commands[kind]) {
                kinds[kind] = true;
            }
        }
    }
    if (character->number == GOGO) {
        kinds[SKILL_ESPERS] = false;
    }
    for (unsigned kind = 0; kind < SKILL_KINDS; kind++) {
        any |= kinds[kind];
    }
    return any;
}

/*
 * @routine C3:4D7F MenuMagicDraw
 * WHAT IT DOES: Draws the spell list with its heading.
 */
void MenuMagicDraw(void)
{
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuMagicList();
    MenuMagicLines();
    MenuTextList(&menu_items_texts, ITEMS_TEXT_MAGIC, VER(1, 2), LETTERS_3_BLUE);
    MenuStatusPortraitStart();
}

/*
 * @routine C3:4DBC MenuSkillsLineTables
 * WHAT IT DOES: Sets what changes from line to line on the skills screen: layer 3's letters stand further apart, and
 * layer 1 has the list in a window.
 */
void MenuSkillsLineTables(void)
{
    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_3, skill_letter_lines);
    MenuListScrollTable();
    MenuListAcross(skill_across_lines);
}

/*
 * @routine C3:4E2D MenuListScrollTable
 * WHAT IT DOES: Scrolls a skill list's lines to the row it stands at.
 */
void MenuListScrollTable(void)
{
    MenuListLines(skill_list_lines, VER(8, 9));
}
