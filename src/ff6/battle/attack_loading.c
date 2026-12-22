/* Bringing in the attack behind a command: its figures, its targets, the item it uses. */
#include "ff6.h"

/*
 * @routine C2:26D3 BattleLoadCommand
 * WHAT IT DOES: Loads what a battle command does: how it may be aimed and the attack it stands for.
 * HOW: Under $1E, the command's byte at C2:278A gives the first aiming bits for $BA and, in bits 1 and 2,
 * which loader reads its second byte: none, item, magic or tool. The aiming byte $BB comes from the command
 * table. A higher number takes the plain loader with aiming byte $40.
 * WAITS: no.
 * Entry: the command in the low half, the attack or item in the high. Exit: the command in the low half,
 * what the loader left in the high, and the loader's carry.
 */
struct r_a16_c BattleLoadCommand(u16 command_and_what)
{
    u8 command = LO(command_and_what);
    u8 loader = 0;
    u8 what = command;
    struct r_a16_c loaded;

    wr8(act_aim_bits, 0);
    wr8(act_aim, 0x40);
    if (command < 0x1E) {
        u8 ways = rd8(command_load_ways + command);

        wr8(act_aim_bits, ways & 0xE1);
        set8(act_aim_bits, (ways & 0x18) >> 1);
        wr8(act_aim, rd8(command_data + 1 + (u8)(command << 1)));
        loader = ways & 0x06;
        what = HI(command_and_what);
    }
    loaded = BattleLoadCommandTable(loader, what);
    BattleLoadCommandEnd();
    return (struct r_a16_c){ W(HI(loaded.a), command), loaded.c };
}

/*
 * @routine C2:2707 BattleLoadCommandEnd
 * WHAT IT DOES: Nothing: the common end of the loaders.
 * HOW: A return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleLoadCommandEnd(void)
{
}

/*
 * @routine C2:2708 BattleLoadTool
 * WHAT IT DOES: Loader for tools: some are really attacks, the rest work as items.
 * HOW: Five item numbers at C2:2778 have at C2:277D what must be taken off to get the attack's number.
 * WAITS: no.
 * Entry: the tool. Exit: what is left in A; true when no attack was loaded.
 */
struct r_a16_c BattleLoadTool(u8 tool)
{
    for (int i = 4; i >= 0; i--) {
        if (tool == rd8(tool_attack_items + i)) {
            return BattleLoadSpell((u8)(tool - rd8(tool_attack_offsets + i)));
        }
    }
    /* The item loader leaves the carry alone, so the one set here is what comes out. */
    return (struct r_a16_c){ BattleLoadItemAim(tool).a, true };
}

/*
 * @routine C2:271A BattleLoadItemAim
 * WHAT IT DOES: Notes the item being used, and how it is aimed.
 * HOW: The item's 30 byte record gives the aiming byte; an item that does nothing about wounds, stone or
 * the undead ($C2 of its states) may not be used on the fallen, so bit 3 of $BA goes.
 * WAITS: no.
 * Entry: the item. Exit: the spell the item casts in the low half and the record's offset's
 * high byte in the high; X its low byte; true for a spell byte with the top bit.
 */
struct r_a16_x8_n BattleLoadItemAim(u8 item)
{
    u16 record;
    u8 spell;

    wr8(item_used, item);
    record = BattleItemRecordOffset(item);
    wr8(act_aim, rd8(item_data + 14 + record));
    if (!(rd8(item_data + 21 + record) & 0xC2)) {
        clear8(act_aim_bits, 0x08);
    }
    spell = rd8(item_data + 18 + record);
    return (struct r_a16_x8_n){ W(HI(record), spell), LO(record), (spell & 0x80) != 0 };
}

/*
 * @routine C2:273C BattleLoadItem
 * WHAT IT DOES: Loader for items. Gear that holds a spell casts it; potions and the like, from $E6 on,
 * have no attack of their own.
 * HOW: The spell number is the low six bits of the item's spell byte; without its top bit $B1
 * gets bit 4, which keeps the item from being struck off as used.
 * WAITS: no.
 * Entry: the item. Exit: what is left in A; true when no attack was loaded.
 */
struct r_a16_c BattleLoadItem(u8 item)
{
    bool plain = item >= 0xE6;
    struct r_a16_x8_n held = BattleLoadItemAim(item);

    if (plain) {
        BattleLoadCommandEnd();
        return (struct r_a16_c){ held.a, true };
    }
    if (!held.n) {
        set8(battle_marks, 0x10);
    }
    return BattleLoadSpell(held.a & 0x3F);
}

/*
 * @routine C2:274D BattleLoadSpell
 * WHAT IT DOES: Loader for magic and everything else that is an attack by number.
 * HOW: Notes the attack in $3410 and loads its record.
 * WAITS: no.
 * Entry: the attack. Exit: what is left in A; false, an attack was loaded.
 */
struct r_a16_c BattleLoadSpell(u8 attack)
{
    wr8(attack_used, attack);
    return BattleLoadAttackAim(attack);
}

/*
 * @routine C2:2752 BattleLoadPlainAttack
 * WHAT IT DOES: Loader for commands with no attack of their own: record $EE, the bare blow.
 * HOW: Puts $EE in the attack's place and loads its record.
 * WAITS: no.
 * Entry: nothing. Exit: what is left in A; false.
 */
struct r_a16_c BattleLoadPlainAttack(void)
{
    return BattleLoadAttackAim(0xEE);
}

/*
 * @routine C2:2754 BattleLoadAttackAim
 * WHAT IT DOES: Loads an attack's record and the way it is aimed.
 * HOW: An aiming byte of $FF for the command means that the attack's own is to be used. Three bits of the
 * attack's first flags go to $BA: bit 2 to bit 3, bit 4 to bit 6, bit 7 stays.
 * WAITS: no.
 * Entry: the attack. Exit: bit 7 of the flags in the low half; false.
 */
struct r_a16_c BattleLoadAttackAim(u8 attack)
{
    u16 rest = BattleCopyAttackRecord(attack);
    u8 flags;

    if (rd8(act_aim) == 0xFF) {
        wr8(act_aim, rd8(attack_aim));
    }
    flags = rd8(attack_flags_1);
    set8(act_aim_bits, (u8)((flags & 0x04) << 1));
    set8(act_aim_bits, (u8)((flags & 0x10) << 2));
    set8(act_aim_bits, flags & 0x80);
    return (struct r_a16_c){ W(HI(rest), flags & 0x80), false };
}

/*
 * @routine C2:2966 BattleCopyAttackRecord
 * WHAT IT DOES: Copies an attack's 14 byte record from C4:6AC0 to $11A0, where the battle works on it.
 * HOW: The special effect number at $11A9 is doubled for its jump tables; one past 127 becomes 0.
 * WAITS: no.
 * Entry: the attack. Exit: $FFFF, as the block move leaves A.
 */
u16 BattleCopyAttackRecord(u8 attack)
{
    enum { RECORD = 14 };
    u16 offset = BattleMultiplyBytes(W(attack, RECORD));
    u8 effect;

    move_up(attack_aim, AT(BANK(attack_records), PTR(attack_records) + offset), RECORD);
    effect = rd8(attack_effect);
    wr8(attack_effect, (u8)(effect << 1));
    if (effect & 0x80) {
        wr8(attack_effect, 0);
    }
    return 0xFFFF;
}

/*
 * @routine C2:298A BattleLoadBareCommand
 * WHAT IT DOES: Loads the command now being carried out ($3A7C) as one without power of its own.
 * HOW: Goes on with the next routine.
 * WAITS: no.
 * Entry: the command's second byte in the high half. Exit: $20 in the low half, the loader's in the high.
 */
u16 BattleLoadBareCommand(u16 a)
{
    return BattleLoadBareAttack(W(HI(a), rd8(command_given)));
}

/*
 * @routine C2:298D BattleLoadBareAttack
 * WHAT IT DOES: Loads a command, then strips it: sure to hit, no special effect, no level or strength.
 * HOW: Bit 5 of $11A4 set; $11A9, $11AF and $11AE cleared.
 * WAITS: no.
 * Entry: the command in the low half, its second byte in the high. Exit: $20 in the low half, the
 * loader's in the high.
 */
u16 BattleLoadBareAttack(u16 command_and_what)
{
    u16 loaded = BattleLoadCommand(command_and_what).a;

    set8(attack_flags_3, 0x20);
    wr8(attack_effect, 0);
    wr8(attack_level, 0);
    wr8(attack_stat, 0);
    return W(HI(loaded), 0x20);
}
