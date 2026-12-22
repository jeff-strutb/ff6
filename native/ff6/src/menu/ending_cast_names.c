/* ending_cast_names.c: the names in the ending's cast scenes: the player's own, the word "as", and the full name. */
#include <string.h>

#include "menu/ending_figures.h"

#include "data/ending_figures_tables.h"
#include "data/field_events_tables.h"
#include "menu/menu_core.h"

enum { FULL_NAME_Y = 208 };             /* where the full names start from */

TileSet ending_name_letters = TILES(4, 64);
bool ending_names_end;
u16 ending_full_name_wait;

/*
 * @routine C3:DFB3 EndingOwnNameCentre
 * WHAT IT DOES: Moves the third layer so that the name on it stands in the middle.
 * HOW: The US letters have widths of their own; they are added up to the first empty one. The Japanese are all of one
 * width: four dots for each empty place.
 */
static void EndingOwnNameCentre(const u8 name[NAME_LETTERS])
{
    unsigned right;
#if JP
    enum { HALF_LETTER = 4 };
    unsigned empty = 0;

    for (unsigned i = 0; i < NAME_LETTERS; i++) {
        if (name[i] == LETTER_EMPTY) {
            empty++;
        }
    }
    right = empty * HALF_LETTER;
#else
    enum { FIRST_LETTER = 0x60 };       /* in names; the dialogue's letters begin with it */
    unsigned width = 0;

    for (unsigned i = 0; i < NAME_LETTERS && name[i] != LETTER_EMPTY; i++) {
        width += letter_widths[(u8)(name[i] - FIRST_LETTER)];
    }
    right = SCREEN_WIDTH / 2 - width / 2;
#endif
    picture.layer[LAYER_3].scroll_x = (s16)-(int)right;
}

/*
 * @routine C3:DF5F EndingOwnNameLoad
 * WHAT IT DOES: Finds the name the player gave a character and draws it on the third layer, in the middle. For somebody
 * no record is of, it is six question marks.
 */
void EndingOwnNameLoad(u8 who)
{
    enum { QUESTION_MARK = VER(0xBF, 0xCB) };
    u8 name[NAME_LETTERS];

    memset(name, QUESTION_MARK, sizeof name);
    for (unsigned i = 0; i < COUNT(game.characters); i++) {
        if (game.characters[i].number == who) {
            memcpy(name, game.characters[i].name, sizeof name);
            break;
        }
    }
    EndingOwnNameCentre(name);
    MenuSmallNameTiles();
    MenuSmallName(&ending_name_letters, name);
}

/*
 * @routine C3:E022 EndingFullNameStart
 * @routine C3:E08F EndingFullNameTaskStart
 * WHAT IT DOES: Starts the two words of a cast member's full name. Who has one name has an empty picture for the
 * second.
 */
void EndingFullNameStart(u8 who)
{
    for (unsigned word = 0; word < FULL_NAME_WORDS; word++) {
        MenuTask *task = ending_sprite_start(TASKS_HANDS, EndingFullNameTask,
                                             (u16)(LIST_FULL_NAMES + who * FULL_NAME_WORDS + word));

        menu_task_place(task, ending_full_name_across[who][word], FULL_NAME_Y);
    }
}

/*
 * @routine C3:E098 EndingOneTitleStart
 * WHAT IT DOES: Starts a single title that rises as the full names do, for the scene without a cast member that has
 * one.
 */
void EndingOneTitleStart(void)
{
    menu_task_place(ending_sprite_start(TASKS_HANDS, EndingFullNameTask, LIST_TITLE), 104, FULL_NAME_Y);
}

/*
 * @routine C3:E897 EndingWordAsStart
 * WHAT IT DOES: Starts the small word "as" below the player's own name, for 600 frames.
 */
void EndingWordAsStart(void)
{
    enum { FRAMES = 600 };
    MenuTask *task = ending_sprite_start(TASKS_BEHIND, EndingDriftTimedTask, LIST_WORD_AS);

    task->counter = FRAMES;
    menu_task_place(task, 121, 192);
}
