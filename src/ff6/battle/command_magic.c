/* The start of the commands that cast a spell or use an item: Magic, Item, Throw, Tools, Slot, Dance. */
#include "ff6.h"

enum {
    FIRST_MONSTER = 8,
    /* announce_kind, which caption the act is shown with */
    CAPTION_SPELL = 0, CAPTION_ITEM = 1, CAPTION_SUMMON = 2, CAPTION_MONSTER = 5, CAPTION_SLOT = 7
};

/* Hand the attack over; x stays the attacker. */
static struct r_x8_y8 strike(u16 a, u8 attacker, u8 y)
{
    return (struct r_x8_y8){ attacker, BattleCarryOutAttack(a, attacker, y).y };
}

/*
 * @routine C2:171A BattleCommandShock
 * WHAT IT DOES: Starts Shock.
 * HOW: It is spell $82.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleCommandShock(u8 actor)
{
    return BattleCommandFixedSpell(0x82, actor);
}

/*
 * @routine C2:171E BattleCommandHealth
 * WHAT IT DOES: Starts Health.
 * HOW: It is spell $2E.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleCommandHealth(u8 actor)
{
    return BattleCommandFixedSpell(0x2E, actor);
}

/*
 * @routine C2:1720 BattleCommandFixedSpell
 * WHAT IT DOES: Starts a command that is always the same spell.
 * HOW: Notes the spell and goes on with caption kind 5.
 * WAITS: no.
 * Entry: spell; actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleCommandFixedSpell(u8 spell, u8 actor)
{
    wr8(act_shown_number, spell);
    return BattleCastSpell(CAPTION_MONSTER, actor);
}

/*
 * @routine C2:1726 BattleCommandSlot
 * WHAT IT DOES: Starts what the slot reels brought up.
 * HOW: Spell $94 has caption 7. Below $51 it is an esper that comes. $FE, the worst spin,
 * is told with message 7 and goes on like any other spell. The actor takes no step
 * forward (bit 4 of B0).
 * WAITS: no.
 * Entry: actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleCommandSlot(u8 actor)
{
    enum { SPELL_OWN_CAPTION = 0x94, AFTER_ESPERS = 0x51, SPELL_WORST = 0xFE, MESSAGE_WORST = 7 };
    u8 spell;

    clear8(battle_start_marks, 0x10);
    spell = rd8(act_shown_number);
    if (spell == SPELL_OWN_CAPTION) {
        return BattleCastSpell(CAPTION_SLOT, actor);
    }
    if (spell < AFTER_ESPERS) {
        return BattleCommandSummon(actor);
    }
    if (spell == SPELL_WORST) {
        wr8(act_message, MESSAGE_WORST);
    }
    return BattleCommandMagic(actor);
}

/*
 * @routine C2:1741 BattleCommandMagic
 * WHAT IT DOES: Starts Magic and X-Magic.
 * HOW: Terra (character 0) in the scene that sets bit 1 of 3EBC: the bit is used up, act
 * $23 number 6 is put in line, and this spell cannot miss. Then it is a spell like any other.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleCommandMagic(u8 actor)
{
    enum { WHO_TERRA = 0, SCENE_WAITS = 0x02, CANNOT_MISS = 0x20 };

    if (actor < FIRST_MONSTER && rd8(battler_character + actor) == WHO_TERRA) {
        u8 scene = rd8(script_variables + 12);

        wr8(script_variables + 12, scene & (u8)~SCENE_WAITS);
        if (scene & SCENE_WAITS) {
            (void)BattleActNow(0x23, 6);
            set8(attack_flags_3, CANNOT_MISS);
        }
    }
    return BattleCommandSpell(actor);
}

/*
 * @routine C2:175F BattleCommandSpell
 * WHAT IT DOES: Starts Lore, MagiTek and every act that is a spell with its own name.
 * HOW: Caption kind 0.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleCommandSpell(u8 actor)
{
    return BattleCastSpell(CAPTION_SPELL, actor);
}

/*
 * @routine C2:1763 BattleCommandSummon
 * WHAT IT DOES: Starts Summon.
 * HOW: Caption kind 2.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleCommandSummon(u8 actor)
{
    return BattleCastSpell(CAPTION_SUMMON, actor);
}

/*
 * @routine C2:1765 BattleCastSpell
 * WHAT IT DOES: Sets a spell out and carries it out.
 * HOW: The spell in B6 is loaded with the command, then the caster's figures. What the
 * slots bring (command $0F) costs no magic points.
 * WAITS: no.
 * Entry: caption, its kind; actor. Exit: x the actor, y as the attack leaves it.
 */
struct r_x8_y8 BattleCastSpell(u8 caption, u8 actor)
{
    enum { COMMAND_SLOT = 0x0F };
    struct r_a16_c r;
    u8 command;

    wr8(announce_kind, caption);
    r = BattleLoadWithCommand(rd8(act_shown_number));
    BattleTakeAttackerStrength(actor);
    command = rd8(act_shown_kind);
    if (command == COMMAND_SLOT) {
        wr8(attack_mp_cost, 0);
    }
    return strike(W(HI(r.a), command), actor, actor);
}

/*
 * @routine C2:177D BattleCommandDance
 * WHAT IT DOES: Starts Dance.
 * HOW: The dancer is marked in 3EF8 and his dance kept in 32E1. If the ground (11E2)
 * already is the dance's own, a step of it is cast. If not, he has an even chance: he
 * brings the dance's ground with him (B7 and 11E2) and casts, or he stumbles, which ends
 * the dance, shows message 6 and passes as command $20.
 * WAITS: no.
 * Entry: a, its high byte handed on when he stumbles; actor. Exit: x and y as the attack leaves
 * them; x the actor when he stumbles.
 */
struct r_x8_y8 BattleCommandDance(u16 a, u8 actor)
{
    enum { DANCING = 0x01, MESSAGE_STUMBLE = 6, SHOWN_AS_STUMBLE = 0x20 };
    u8 dance;
    u8 ground;

    wr8(fighter_states_2 + actor, rd8(fighter_states_2 + actor) | DANCING);
    wr8(act_shown_detail, 0xFF);
    dance = rd8(dance_chosen + actor);
    if (dance & 0x80) {
        dance = rd8(dance_picked);
        wr8(dance_chosen + actor, dance);
    }
    ground = rd8(battle_ground);
    if (dance == rd8(ground_dance + ground)) {
        return BattleCommandMagic(actor);
    }
    if (BattleTossCoin()) {
        ground = rd8(dance_grounds + dance);
        wr8(act_shown_detail, ground);
        wr8(battle_ground, ground);
        return BattleCommandMagic(actor);
    }
    wr8(fighter_states_2 + actor, rd8(fighter_states_2 + actor) & (u8)~DANCING);
    wr8(act_message, MESSAGE_STUMBLE);
    wr8(act_shown_kind, SHOWN_AS_STUMBLE);
    (void)BattleLoadBareAttack(W(HI(a), SHOWN_AS_STUMBLE));
    return (struct r_x8_y8){ actor, BattleStrikeSelf(actor, actor) };
}

/*
 * @routine C2:1885 BattleCommandTools
 * WHAT IT DOES: Starts Tools.
 * HOW: B6 becomes the tool's number, counted from item $A3: the subtraction of $A2 also
 * takes the borrow of the clear carry that the jump to here leaves.
 * WAITS: no.
 * Entry: actor; no_borrow, false. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleCommandTools(u8 actor, bool no_borrow)
{
    u8 tool = sub8(rd8(act_shown_number), 0xA2, &no_borrow);

    wr8(act_shown_number, tool);
    return BattleUseItem(actor);
}

/*
 * @routine C2:188D BattleCommandThrow
 * WHAT IT DOES: Starts Throw.
 * HOW: The damage step BD is 2, twice the damage, and bit 4 of B3 is cleared.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleCommandThrow(u8 actor)
{
    wr8(strength_steps + 1, 2);
    clear8(act_switches_2, 0x10);
    return BattleUseItem(actor);
}

/*
 * @routine C2:1897 BattleCommandItem
 * WHAT IT DOES: Starts Item.
 * HOW: Clears the mark at 3414 and bit 7 of B3.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleCommandItem(u8 actor)
{
    wr8(damage_varies, 0);
    clear8(act_switches_2, 0x80);
    return BattleUseItem(actor);
}

/*
 * @routine C2:189E BattleUseItem
 * WHAT IT DOES: Uses an item, thrown, worked as a tool or simply taken.
 * HOW: The item at 3A7D is loaded with the command. The item is put back afterwards if
 * bit 4 of B1 is set; if not, 32F4 forgets it. The loader's carry tells an item that has
 * an effect of its own from one that casts a spell. The first kind is set out from 3411;
 * unless it is for the fallen (the states $C2 at 11AA), those already gone from the
 * battle are taken off its targets. The second kind casts the spell at 3410 (command 1
 * then passes as 2) without magic points, reflection or a miss.
 * WAITS: no.
 * Entry: actor. Exit: x the actor, y as the attack leaves it.
 */
struct r_x8_y8 BattleUseItem(u8 actor)
{
    enum { COMMAND_ITEM = 1, FOR_THE_FALLEN = 0xC2 };
    struct r_a16_c r;
    u16 a;
    u8 given;
    u8 command;
    u8 states;
    u16 present;

    wr8(announce_kind, CAPTION_ITEM);
    r = BattleLoadWithCommand(rd8(command_given + 1));
    given = rd8(battle_marks);
    wr8(battle_marks, given & (u8)~0x10);
    if (!(given & 0x10)) {
        wr8(battler_item_held + actor, 0xFF);
    }
    set8(items_to_hand_back, rd8(battler_bit + actor));
    command = rd8(act_shown_kind);
    if (!r.c) {
        if (command == COMMAND_ITEM) {
            inc8(act_shown_kind);
            wr8(act_shown_number, rd8(attack_used));
        }
        wr8(strength_steps + 1, 0);
        BattleTakeAttackerStrength(actor);
        set8(attack_flags_2, 0x02);
        set8(attack_flags_3, 0x20);
        clear8(act_aim_bits, 0x08);
        wr8(attack_mp_cost, 0);
        return strike(W(HI(r.a), 0x08), actor, actor);
    }
    a = BattleItemAsAttack(rd8(item_used), actor, command >= 2);
    states = rd8(attack_states);
    if (states & FOR_THE_FALLEN) {
        return strike(W(HI(a), states), actor, actor);
    }
    present = rd16(members_able);
    present |= rd16(party_enemies_standing);
    present &= rd16(act_targets);
    wr16(act_targets, present);
    clear8(act_switches_2, 0x04);
    return strike(W(HI(present), 0x04), actor, actor);
}

/*
 * @routine C2:19B2 BattleCommandLoreWithRequest
 * WHAT IT DOES: Starts command $1E: a spell carried out as Lore, with a display request of its own after it.
 * HOW: The command becomes $0C. Afterwards request 6 with detail $21 joins the list.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the spell left them.
 */
struct r_x8_y8 BattleCommandLoreWithRequest(u8 actor)
{
    enum { COMMAND_LORE = 0x0C, REQUEST = 0x06, DETAIL = 0x21 };
    struct r_x8_y8 r;

    wr8(act_shown_kind, COMMAND_LORE);
    r = BattleCommandSpell(actor);
    (void)BattleOrderAddWord(W(DETAIL, REQUEST));
    return r;
}

/*
 * @routine C2:19C1 BattleLoadWithCommand
 * WHAT IT DOES: Loads an attack for the command being carried out.
 * HOW: The loader wants the command in the low byte and its spell or item in the high one.
 * WAITS: no.
 * Entry: number, the spell or item. Exit: a and c as the loader leaves them.
 */
struct r_a16_c BattleLoadWithCommand(u8 number)
{
    return BattleLoadCommand(W(number, rd8(act_shown_kind)));
}
