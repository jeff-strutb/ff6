/* Commands $20 to $2D: what the battle does of itself or for a monster's script. */
#include "ff6.h"

/* What the display is asked for by BattleOrderAddWord: a request, with its operand in the high byte. */
enum {
    SHOW_BATTLER = 0x0E,
    SHOW_SCENE = 0x0F,
    SHOW_MESSAGE = 0x10,
    SHOW_NEW_MONSTERS = 0x12,
    SHOW_COMING_GOING = 0x13
};

/*
 * @routine C2:4F57 BattleCommandScene
 * WHAT IT DOES: Command $23: plays a scene in the middle of the battle.
 * HOW: A line in the display script; the display does the rest.
 * WAITS: no.
 * Entry: the scene at act_shown_number. Exit: nothing.
 */
void BattleCommandScene(void)
{
    u8 scene = rd8(act_shown_number);

    (void)BattleOrderAddWord(W(scene, SHOW_SCENE));
}

/*
 * @routine C2:4F5F BattleCommandAimedSpell
 * WHAT IT DOES: Command $26: casts a spell on one battler for the battle itself, such as the
 * doom that falls when a count runs out.
 * HOW: The operand at act_shown_number is the battler and the first target byte the spell; they change
 * places. Doom (number 13) also puts bit $10 on the battler's list of things to put right and is
 * dropped when no monster stands. The act costs nothing, is not reflected or evaded, and is
 * aimed at the battler alone.
 * WAITS: no.
 * Entry: y. Exit: the battler's slot; y.
 */
struct r_x8_y8 BattleCommandAimedSpell(u8 y)
{
    enum { DOOM = 0x0D };
    u8 spell = rd8(act_targets);
    u8 slot = rd8(act_shown_number);

    wr8(act_shown_number, spell);
    if (spell == DOOM) {
        set8(battler_requests + slot, 0x10);
        if (rd8(foes_able_count) == 0) {
            BattleCommandNothing();
            return (struct r_x8_y8){slot, y};
        }
    }
    wr8(act_shown_kind, 0x02);
    (void)BattleLoadCommand(W(spell, 0x02));
    BattleTakeAttackerStrength(slot);
    clear8(battle_start_marks, 0x10);
    wr8(attack_flags_2, 0x02);
    set8(attack_flags_3, 0x20);
    wr8(attack_mp_cost, 0);
    y = BattleStrikeSelf(slot, y);
    return (struct r_x8_y8){slot, y};
}

/*
 * @routine C2:4F97 BattleCommandMonstersComeGo
 * WHAT IT DOES: Command $24: monsters come or go as a script asks.
 * HOW: The first target byte says which way (table at C2:51E4), the second which monsters; those
 * that are not in this formation (formation_monsters) are left out. (display_order + 2) and (display_order + 3) collect who goes
 * and who comes for the display, which shows it in the manner given at act_shown_number.
 * WAITS: no.
 * Entry: nothing. Exit: the table's index; the slot after the last one looked at, 6.
 */
struct r_x8_y8 BattleCommandMonstersComeGo(void)
{
    u8 absent, way, manner;
    int slot;

    wr8(display_order + 2, 0);
    wr8(display_order + 3, 0);
    absent = (u8)~rd8(formation_monsters);
    clear8(act_targets + 1, absent);
    way = (u8)(rd8(act_targets) << 1);
    for (slot = 0x12; slot >= 8; slot -= 2) {
        u8 who = rd8(battler_bit + 1 + slot);

        if (who & rd8(act_targets + 1)) {
            BattleMonsterComeGoTable(way, who, (u8)slot);
        }
    }
    manner = rd8(act_shown_number);
    (void)BattleOrderAddWord(W(manner, SHOW_COMING_GOING));
    return (struct r_x8_y8){way, 6};
}

/*
 * @routine C2:4FC2 BattleMonsterGoesBattleStays
 * WHAT IT DOES: A monster goes, and the battle is not over even if it was the last.
 * HOW: end_held_off holds the end off.
 * WAITS: no.
 * Entry: the monster's bit; its slot. Exit: nothing.
 */
void BattleMonsterGoesBattleStays(u8 who, u8 slot)
{
    wr8(end_held_off, 0xFF);
    BattleMonsterHides(who, slot);
}

/*
 * @routine C2:4FCB BattleMonsterLeaves
 * WHAT IT DOES: A monster leaves the battle.
 * HOW: It joins those going (battlers_going + 1) and is then hidden.
 * WAITS: no.
 * Entry: the monster's bit; its slot. Exit: nothing.
 */
void BattleMonsterLeaves(u8 who, u8 slot)
{
    set8(battlers_going + 1, who);
    BattleMonsterHides(who, slot);
}

/*
 * @routine C2:4FCE BattleMonsterHides
 * WHAT IT DOES: A monster is hidden: neither hit nor seen.
 * HOW: Its bit goes off among those who can be aimed at and those standing, on among those the
 * display takes away, and it gets the status of being hidden.
 * WAITS: no.
 * Entry: the monster's bit; its slot. Exit: nothing.
 */
void BattleMonsterHides(u8 who, u8 slot)
{
    clear8(battlers_in_play + 1, who);
    clear8(enemies_left, who);
    set8(display_order + 2, who);
    set8(fighter_states_2 + 1 + slot, 0x20);
    BattleCommandNothing();
}

/*
 * @routine C2:4FDF BattleCommandNothing
 * WHAT IT DOES: Nothing; the return of commands that come to nothing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleCommandNothing(void)
{
}

/*
 * @routine C2:4FE0 BattleMonsterComesWhole
 * WHAT IT DOES: A monster comes with all its hit points.
 * HOW: The most it can have becomes what it has.
 * WAITS: no.
 * Entry: the monster's bit; its slot. Exit: nothing.
 */
void BattleMonsterComesWhole(u8 who, u8 slot)
{
    wr16(fighter_hp + slot, rd16(fighter_hp_most + slot));
    BattleMonsterComes(who);
}

/*
 * @routine C2:4FEC BattleMonsterComes
 * WHAT IT DOES: A monster comes into the battle.
 * HOW: No longer fallen, standing, among those the display brings in and those coming, and one
 * that can be aimed at. The end of the battle is not held off any more.
 * WAITS: no.
 * Entry: the monster's bit. Exit: nothing.
 */
void BattleMonsterComes(u8 who)
{
    clear8(monsters_fallen, who);
    set8(enemies_left, who);
    set8(display_order + 3, who);
    set8(battlers_coming + 1, who);
    set8(battlers_in_play + 1, who);
    wr8(end_held_off, 0);
}

/*
 * @routine C2:4FFF BattleMonsterFalls
 * WHAT IT DOES: A monster goes and counts as killed.
 * HOW: Hidden, and wounded.
 * WAITS: no.
 * Entry: the monster's bit; its slot. Exit: nothing.
 */
void BattleMonsterFalls(u8 who, u8 slot)
{
    BattleMonsterHides(who, slot);
    set8(fighter_states_1 + slot, 0x80);
}

/*
 * @routine C2:500B BattleCommandSlowDamage
 * WHAT IT DOES: Command $22: poison, seizure and the like take a little of a battler's hit
 * points, regen gives a little.
 * HOW: Dropped when no monster stands or the battler's bit $10 at fighter_marks is set. The amount
 * is the most hit points it can have, times its stamina, over 1024, and 2, no more than 255.
 * Bit 1 of act_shown_number makes it healing. Bit 2 is poison: the damage is multiplied by the count
 * at poison_strength, which rises by 2 each time up to 14, and is of the element poison.
 * WAITS: no.
 * Entry: a, whose high byte goes on; x, handed back when it is dropped; the battler's slot.
 * Exit: x, the slot once the damage is done; y.
 */
struct r_x8_y8 BattleCommandSlowDamage(u16 a, u8 x, u8 slot)
{
    enum { POISON = 0x08 };
    u8 v, kind, amount;
    u16 part;

    if (rd8(foes_able_count) == 0) {
        BattleCommandNothing();
        return (struct r_x8_y8){x, slot};
    }
    clear8(fighter_marks_2 + slot, 0x10);
    v = rd8(fighter_marks + slot);
    if (v & 0x10) {
        BattleCommandNothing();
        return (struct r_x8_y8){x, slot};
    }
    (void)BattleLoadBareCommand(W(HI(a), v));
    clear8(act_switches_2, 0x90);
    wr8(act_shown_kind, 0x12);
    wr8(attack_flags_1, 0x68);

    /* bit 0 of the act's flags at attack_flags_3, healing, is replaced by bit 1 of the kind */
    v = rd8(attack_flags_3);
    wr8(attack_flags_3, v >> 1);
    kind = rd8(act_shown_number);
    v = rd8(attack_flags_3);
    wr8(attack_flags_3, (u8)(v << 1 | (kind >> 1 & 1)));

    if (kind & 0x04) {
        u8 times = rd8(poison_strength + slot);

        wr8(strength_steps + 1, times);
        times = (u8)(times + 2);
        if (times >= 0x0F) {
            times = 0x0E;
        }
        wr8(poison_strength + slot, times);
        wr8(attack_element, POISON);
    }

    v = rd8(fighter_stamina + slot);
    wr8(scaled_product, v);
    part = BattleScaleBy256th(rd16(fighter_hp_most + slot)) >> 2;
    amount = part >= 0xFE ? 0xFF : (u8)(part + 2);
    wr8(attack_power, amount);
    return (struct r_x8_y8){slot, BattleStrikeSelf(slot, slot)};
}

/*
 * @routine C2:5072 BattleCommandNewFormation
 * WHAT IT DOES: Command $20: other monsters take the place of those there.
 * HOW: The formation comes in the two target bytes; the top bit of the second is turned over and
 * kept as the top bit of (aim_exceptions + 1). The formation's data is read, the six monsters' places are
 * emptied, and the new ones are set up as at the start of a battle, with statuses settled, damage
 * cleared and the way they stand chosen anew.
 * WAITS: no.
 * Entry: nothing. Exit: X and Y as the setting up leaves them.
 */
struct r_x8_y8 BattleCommandNewFormation(void)
{
    u8 low, flags, high, manner, stand, y;
    int i;

    low = rd8(act_targets);
    wr8(battle_number, low);
    flags = rd8(aim_exceptions + 1);
    wr8(aim_exceptions + 1, (u8)(flags << 1));
    high = rd8(act_targets + 1) ^ 0x80;
    flags = rd8(aim_exceptions + 1);
    wr8(aim_exceptions + 1, flags >> 1 | (high & 0x80));
    wr8(battle_number + 1, high & 0x7F);
    BattleLoadFormation();
    for (i = 0x0A; i >= 0; i -= 2) {
        wr16(fighter_marks_2 + 7 + i, 0);
        wr16(battler_act_marks + 8 + i, 0);
        wr16(monster_number + i, 0xFFFF);
        wr16(battler_requests + 8 + i, 0xFFBC);
    }
    BattleLoadFormationMonsters();
    (void)BattleSettleStates();
    y = BattleAfflictionsSettle();
    y = BattleSettleAll(y);
    BattleCountStanding();
    BattleSetAllPairedGuards();
    stand = BattleChooseFormation();
    wr8(display_order + 3, rd8(monsters_able));
    wr8(display_order + 2, rd8(enemies_in_battle));
    manner = rd8(act_shown_number);
    (void)BattleOrderAddWord(W(manner, SHOW_NEW_MONSTERS));
    return (struct r_x8_y8){stand, y};
}

/*
 * @routine C2:50CD BattleCommandShowTwo
 * WHAT IT DOES: Command $25: has the display carry out request 2, a line of battle dialogue.
 * HOW: Shares the next routine but one.
 * WAITS: no.
 * Entry: the operand at act_shown_number. Exit: nothing.
 */
void BattleCommandShowTwo(void)
{
    BattleCommandShow(0x02);
}

/*
 * @routine C2:50D1 BattleCommandShowMessage
 * WHAT IT DOES: Command $21: has the display carry out request $10, the short text of a
 * monster's script.
 * HOW: Shares the next routine.
 * WAITS: no.
 * Entry: the operand at act_shown_number. Exit: nothing.
 */
void BattleCommandShowMessage(void)
{
    BattleCommandShow(SHOW_MESSAGE);
}

/*
 * @routine C2:50D3 BattleCommandShow
 * WHAT IT DOES: Asks the display for something that has one operand.
 * HOW: The request in the low byte, the operand from act_shown_number in the high one, 0 for the third.
 * WAITS: no.
 * Entry: the request. Exit: nothing.
 */
void BattleCommandShow(u8 request)
{
    u8 operand = rd8(act_shown_number);

    wr8(display_order + 2, 0);
    (void)BattleOrderAddWord(W(operand, request));
}

/*
 * @routine C2:50DD BattleCommandScan
 * WHAT IT DOES: Command $27: shows what Scan found out: level, hit points, magic points if
 * there are any, and one line for each element the target is weak against.
 * HOW: Each line is message request 2 at display_script with its text at (display_script + 1) and its numbers at
 * message_values (what there is) and (message_values + 3) (the most there can be), shown at once by display
 * request 4. The texts of the eight elements follow each other from $15. An element that the
 * target also absorbs, ignores or halves is not named.
 * WAITS: as each message does.
 * Entry: the target's slot at act_shown_number. Exit: the slot.
 */
u8 BattleCommandScan(void)
{
    enum { SHOW_SCRIPT = 4, TEXT_LEVEL = 0x34, TEXT_HP = 0x30, TEXT_MP = 0x31, TEXT_WEAK = 0x15 };
    u8 slot = rd8(act_shown_number), weak, not_so;
    u16 most;
    int bit;

    wr8(display_script + 4, 0xFF);
    wr8(display_script, 0x02);
    wr8(message_values + 1, 0);
    wr8(message_values + 2, 0);
    wr8(message_values + 5, 0);
    wr8(message_values, rd8(fighter_level + slot));
    wr8(display_script + 1, TEXT_LEVEL);
    (void)BattleDisplayCall(SHOW_SCRIPT);

    wr16(message_values, rd16(fighter_hp + slot));
    wr16(message_values + 3, rd16(fighter_hp_most + slot));
    wr8(display_script + 1, TEXT_HP);
    (void)BattleDisplayCall(SHOW_SCRIPT);

    wr16(message_values, rd16(fighter_mp + slot));
    most = rd16(fighter_mp_most + slot);
    wr16(message_values + 3, most);
    if (most != 0) {
        wr8(display_script + 1, TEXT_MP);
        (void)BattleDisplayCall(SHOW_SCRIPT);
    }

    wr8(display_script + 1, TEXT_WEAK);
    weak = rd8(elements_doubled + slot);
    wr8(battle_scratch_1, weak);
    not_so = rd8(elements_halved + slot);
    not_so |= rd8(elements_absorbed + slot);
    not_so |= rd8(elements_without_effect + slot);
    clear8(battle_scratch_1, not_so);
    for (bit = 0x01; bit < 0x100; bit <<= 1) {
        if (bit & rd8(battle_scratch_1)) {
            (void)BattleDisplayCall(SHOW_SCRIPT);
        }
        inc8(display_script + 1);
    }
    return slot;
}

/* The next of a row of flags in memory: its lowest bit, moved out. */
static bool next_flag(u32 place)
{
    u8 flags = rd8(place);

    wr8(place, flags >> 1);
    return flags & 1;
}

/*
 * @routine C2:5161 BattleCommandStatusRunsOut
 * WHAT IT DOES: Command $29: statuses whose time is up end: stop, reflect, frozen and sleep.
 * HOW: The four low bits of act_targets say which; an act is made up that takes them away and done to
 * the battler at (command_given + 1). Sleep only if it is there still, and then the act shows as number
 * $78.
 * WAITS: no.
 * Entry: a, whose high byte goes on; y. Exit: the battler's slot; y.
 */
struct r_x8_y8 BattleCommandStatusRunsOut(u16 a, u8 y)
{
    enum { STOP = 0x10, REFLECT = 0x80, FROZEN = 0x02, SLEEP = 0x80, TAKES_AWAY = 0x04 };
    u8 slot = rd8(command_given + 1);

    (void)BattleLoadBareCommand(a);
    wr8(act_shown_kind, 0x12);
    clear8(battle_start_marks, 0x10);
    if (next_flag(act_targets)) {
        set8(hand_attack, STOP);
    }
    if (next_flag(act_targets)) {
        set8(hand_attack, REFLECT);
    }
    if (next_flag(act_targets)) {
        set8(hand_attack + 1, FROZEN);
    }
    if (next_flag(act_targets)) {
        u8 asleep = rd8(fighter_states_1 + 1 + slot) & SLEEP;

        if (asleep) {
            set8(attack_states + 1, asleep);
            wr8(act_shown_kind, 0x02);
            wr8(act_shown_number, 0x78);
        }
    }
    set8(attack_flags_3, TAKES_AWAY);
    y = BattleStrikeSelf(slot, y);
    return (struct r_x8_y8){slot, y};
}

/*
 * @routine C2:51A8 BattleCommandShowBattler
 * WHAT IT DOES: Command $2C: a line for the display about one battler, sent among others when a
 * character's waiting act is broken off.
 * HOW: Request $0E with half the slot, so the battler's number.
 * WAITS: no.
 * Entry: the slot at (command_given + 1). Exit: nothing.
 */
void BattleCommandShowBattler(void)
{
    u8 battler = rd8(command_given + 1) >> 1;

    (void)BattleOrderAddWord(W(battler, SHOW_BATTLER));
}

/*
 * @routine C2:51B2 BattleCommandDrainHeld
 * WHAT IT DOES: Command $2D: a battler that holds another draws hit points from it.
 * HOW: An act is made up of strength 16 and power 16 that takes hit points and gives them to the
 * one who acts. Bit $02 of aim_exceptions has the loop follow it up, and bit $80 of act_switches goes off.
 * WAITS: no.
 * Entry: a, whose high byte goes on; the battler's slot. Exit: the slot; y.
 */
struct r_x8_y8 BattleCommandDrainHeld(u16 a, u8 slot)
{
    enum { DRAINS = 0x02 };
    struct r_a16_y8 r;
    u8 flags = rd8(fighter_marks_2 + slot) & 0xEF;

    wr8(fighter_marks_2 + slot, flags);
    a = BattleLoadBareCommand(W(HI(a), flags));
    wr8(attack_stat, 0);
    wr8(attack_level, 0x10);
    wr8(attack_power, 0x10);
    wr8(attack_flags_1, 0x28);
    wr8(attack_flags_2, 0x02);
    set8(attack_flags_3, DRAINS);
    set8(aim_exceptions, 0x02);
    clear8(act_switches, 0x80);
    wr8(act_shown_kind, 0x12);
    r = BattleCarryOutAttack(W(HI(a), 0x12), slot, slot);
    return (struct r_x8_y8){slot, r.y};
}
