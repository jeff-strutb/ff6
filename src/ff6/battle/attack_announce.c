/* The attack's entry in the list of things to show, and the line that names it on the screen. */
#include "ff6.h"

/* The next entry of the list will be the one to come back to. */
static void mark_entry(void)
{
    wr8(display_order_rewritten, rd8(display_orders_end));
}

/*
 * @routine C2:35AD BattleShowAttack
 * WHAT IT DOES: Adds the attack as it now stands to the list of things to show, and remembers where.
 * HOW: The place of the new entry is kept at $3A71 so that it can be rewritten later. Then the
 * command, the attack and the two bytes after them are taken from $B4 and queued. Entered with a
 * 16-bit A it does the same, and goes on in the same width.
 * WAITS: no.
 * Entry: nothing. Exit: what the queueing routine hands back.
 */
u16 BattleShowAttack(void)
{
    mark_entry();
    BattleAttackToEntry();
    return BattleOrderAdd();
}

/* The same, entered with a 16-bit A. */
void BattleShowAttack_a16(void)
{
    mark_entry();
    BattleAttackToEntry();
    BattleOrderAdd_a16();
}

/*
 * @routine C2:35BB BattleShowAttackInstead
 * WHAT IT DOES: Rewrites the entry last added by BattleShowAttack with the attack as it now stands.
 * HOW: Takes the four bytes from $B4 and runs on into BattleRewriteShown. The same with a 16-bit A.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleShowAttackInstead(void)
{
    BattleAttackToEntry();
    BattleRewriteShown();
}

/* The same, entered with a 16-bit A. */
void BattleShowAttackInstead_a16(void)
{
    BattleAttackToEntry();
    BattleRewriteShown_a16();
}

/*
 * @routine C2:35BE BattleRewriteShown
 * WHAT IT DOES: Puts the four bytes at $3A28 over the entry at $3A71 of the list of things to show.
 * HOW: The end of the list is moved back for the moment and put right afterwards. The same with a
 * 16-bit A.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleRewriteShown(void)
{
    u8 end = rd8(display_orders_end);

    wr8(display_orders_end, rd8(display_order_rewritten));
    (void)BattleOrderAdd();
    wr8(display_orders_end, end);
}

/* The same, entered with a 16-bit A. */
void BattleRewriteShown_a16(void)
{
    u8 end = rd8(display_orders_end);

    wr8(display_orders_end, rd8(display_order_rewritten));
    BattleOrderAdd_a16();
    wr8(display_orders_end, end);
}

/*
 * @routine C2:35D4 BattleAttackToEntry
 * WHAT IT DOES: Puts the attack at $B4 to $B7 into the entry being made at $3A28.
 * HOW: Two words.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackToEntry(void)
{
    wr16(display_order, rd16(act_shown_order));
    wr16(display_order + 2, rd16(act_shown_number));
}

/*
 * @routine C2:3666 BattleShowAttackName
 * WHAT IT DOES: Queues the line at the top of the screen that names the attack, once for each attack.
 * HOW: Bit 0 of $B2 is set while the name is still to be shown. $3412 is the kind of name; its
 * routine gives the number to print, and may change the entry's first two bytes.
 * WAITS: no.
 * Entry: x the attacker, y anything. Exit: y, which is the attacker once a name was shown.
 */
u8 BattleShowAttackName(u8 x, u8 y)
{
    u8 waiting = rd8(act_switches);
    u8 kind, name;

    wr8(act_switches, waiting & 0xFE);
    if (!(waiting & 0x01)) {
        BattleAttackReturn();
        return y;
    }
    kind = rd8(announce_kind);
    if (kind & 0x80) {
        BattleAttackReturn();
        return y;
    }
    wr8(display_order + 1, kind);
    wr8(display_order, 0x01);
    name = BattleAttackNameTable((u8)(kind << 1), 0x01, x, false).a;
    wr8(display_order + 2, name);
    (void)BattleOrderAdd();
    return x;
}

/*
 * @routine C2:3687 BattleNameOfAttack
 * WHAT IT DOES: Names the attack by its own number.
 * HOW: Hands back $B6.
 * WAITS: no.
 * Entry: nothing. Exit: the number to print.
 */
u8 BattleNameOfAttack(void)
{
    return rd8(act_shown_number);
}

/*
 * @routine C2:368A BattleNameOfChosen
 * WHAT IT DOES: Names the attack by the number that was chosen for the command.
 * HOW: Hands back $3A7D.
 * WAITS: no.
 * Entry: nothing. Exit: the number to print.
 */
u8 BattleNameOfChosen(void)
{
    return rd8(command_given + 1);
}

/*
 * @routine C2:368E BattleNameOfEsper
 * WHAT IT DOES: Names a summons.
 * HOW: The espers' attacks begin at $36, so the number is $B6 less that.
 * WAITS: no.
 * Entry: nothing. Exit: the number to print; false for an attack below the first esper.
 */
struct r_a8_c BattleNameOfEsper(void)
{
    bool enough = true;
    u8 number = sub8(rd8(act_shown_number), 0x36, &enough);

    return (struct r_a8_c){ number, enough };
}

/*
 * @routine C2:3694 BattleNameOfCommand
 * WHAT IT DOES: Names the attack by its command.
 * HOW: Hands back $B5.
 * WAITS: no.
 * Entry: nothing. Exit: the number to print.
 */
u8 BattleNameOfCommand(void)
{
    return rd8(act_shown_kind);
}

/*
 * @routine C2:3697 BattleNameOfEnemyOwnAttack
 * WHAT IT DOES: Names the attack that an enemy has for itself.
 * HOW: The entry becomes one of kind $11, which has a 16-bit number: the enemy's at $33A8.
 * WAITS: no.
 * Entry: y the attacker. Exit: the number's high byte.
 */
u8 BattleNameOfEnemyOwnAttack(u8 y)
{
    wr8(display_order, 0x11);
    wr8(display_order + 1, rd8(rage_monster + y));
    return rd8(rage_monster + 1 + y);
}

/*
 * @routine C2:36A6 BattleNameOfDesperation
 * WHAT IT DOES: Names attack $55, and makes the attack one that cannot be dodged.
 * HOW: Sets bit 1 of $3A46, takes bit 1 off $11A2, sets bit 5 of $11A4, and makes the name one
 * of the first kind.
 * WAITS: no.
 * Entry: nothing. Exit: the number to print.
 */
u8 BattleNameOfDesperation(void)
{
    set8(aim_exceptions, 0x02);
    clear8(attack_flags_1, 0x02);
    set8(attack_flags_3, 0x20);
    wr8(display_order + 1, 0x00);
    return 0x55;
}

/*
 * @routine C2:36BB BattleNameOfChosenAttack
 * WHAT IT DOES: Names the attack chosen for the command, from the list of attack names.
 * HOW: Makes the name one of the first kind and hands back $3A7D.
 * WAITS: no.
 * Entry: nothing. Exit: the number to print.
 */
u8 BattleNameOfChosenAttack(void)
{
    wr8(display_order + 1, 0x00);
    return rd8(command_given + 1);
}
