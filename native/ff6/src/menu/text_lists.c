/* text_lists.c: lists of texts written one after the other. */
#include "menu/menu_core.h"

/*
 * @routine C3:69BA MenuTextList
 * @routine_jp C3:714E MenuTextListTall
 * WHAT IT DOES: Writes texts that follow each other in a set, each at its own place.
 */
void MenuTextList(const MenuTexts *set, unsigned first, unsigned count, u8 colour)
{
    for (unsigned n = first; n < first + count; n++) {
        MenuTextHere(set, n, colour);
    }
}
