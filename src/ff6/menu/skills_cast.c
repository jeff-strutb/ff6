/* The page on which a spell's target in the party is chosen: its windows, the spell and its cost. */
#include "ff6.h"

/*
 * @routine C3:5807 MenuPortraitAskAway
 * WHAT IT DOES: Asks a portrait's task to end.
 * HOW: Sets the byte whose top bit the task looks at.
 * WAITS: no.
 * Entry: the task's place at $60. Exit: nothing.
 */
void MenuPortraitAskAway(void)
{
    u16 task = rd8(menu_portrait_slots);

    wr8(menu_task_own + task, 0xFF);
}

/*
 * @routine C3:5812 MenuCastDraw
 * WHAT IT DOES: Draws the page for casting a spell on the party: three windows, the members, the
 * spell's name and its cost.
 * HOW: The frames go out on layer 2, the members and the spell on layers 1 and 3. $35 moves a
 * layer 64 lines.
 * WAITS: for the part of a line outside the picture.
 * Entry: the spell's place in the list at $4B, the member at $28. Exit: nothing.
 */
void MenuCastDraw(void)
{
    (void)MenuClearLayer2();
    (void)MenuWindowHere(VER(0x583F, 0x5E9E));
    (void)MenuWindowHere(VER(0x5843, 0x5EA2));
    (void)MenuWindowHere(VER(0x5847, 0x5EA6));
    MenuSendLayer2();
    MenuClearLayer1Second();
    wr16(menu_layer1_across, 0xFFC0);
    set8(menu_mode_flags, 0x02);
    MenuMembersDrawClean();
    (void)MenuCastSpell();
    MenuMapsSend();
}

/*
 * @routine C3:584B MenuCastSpell
 * WHAT IT DOES: Writes the chosen spell's name on the casting page, and what it costs.
 * HOW: The label "MP Needed" (US), the name by the list's common writer, then two digits. At the
 * end the text at $7E:9E89, still the name, is written once more to no effect.
 * WAITS: for the part of a line outside the picture.
 * Entry: the spell's place in the list at $4B. Exit: carry from the last text.
 */
bool MenuCastSpell(void)
{
    bool c;

    wr8(menu_text_attribute, 0x20);
#if JP
    c = MenuFrameTilesOrText(0x5EE2, false).c;     /* a carry coming in is lost at the first letter */
#else
    (void)MenuTextHere(0x5889);
    (void)MenuTextHere(0x588E);
    c = false;
#endif
    wr8(menu_scratch_entry, rd8(menu_hand_number));
    MenuSpellNames();
    wr16(menu_built_text, VER(0x790D, 0x78CF));
    MenuBuildName(MenuListEntry());
    (void)MenuBuiltText(c);
    (void)MenuNumberByte(MenuAttackCost(MenuListEntry()).a);
    return MenuBuiltText(MenuDigitsLastTwoOfThree(VER(0x7A0F, 0x7A53))).c;
}
