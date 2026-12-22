/* The start of the commands that change who does what: Sketch, Control, Rage, Leap, Morph, Row and others. */
#include "ff6.h"

enum {
    FIRST_MONSTER = 8,
    NONE = 0xFF,
    /* attack_flags_1 and attack_flags_3, what kind of attack it is */
    PHYSICAL = 0x01, CANNOT_MISS = 0x20
};

/* Hand the attack over; x stays the attacker. */
static struct r_x8_y8 strike(u16 a, u8 attacker, u8 y)
{
    return (struct r_x8_y8){ attacker, BattleCarryOutAttack(a, attacker, y).y };
}

/* The same for an act that only touches the one who does it. */
static struct r_x8_y8 act_on_self(u8 actor)
{
    return (struct r_x8_y8){ actor, BattleStrikeSelf(actor, actor) };
}

/*
 * @routine C2:151F BattleCommandSketch
 * WHAT IT DOES: Starts Sketch.
 * HOW: The sketch itself goes first, as special effect $AA. If it worked, 3417 names the
 * monster and 3400 the attack drawn. The sketcher then takes over two of the monster's
 * entries (3C81 and 322D), and the attack is started in the monster's place, with 3417
 * naming the sketcher.
 * WAITS: no.
 * Entry: a, its high byte goes on to the attack; actor. Exit: x and y as the attack leaves them; x
 * the actor if the sketch failed.
 */
struct r_x8_y8 BattleCommandSketch(u16 a, u8 actor)
{
    enum { EFFECT_SKETCH = 0xAA };
    u8 model;

    a = BattleLoadBareCommand(a);
    wr8(act_shown_detail, NONE);
    wr8(attack_effect, EFFECT_SKETCH);
    (void)BattleCarryOutAttack(W(HI(a), EFFECT_SKETCH), actor, actor);
    model = rd8(attack_lender);
    if (model & 0x80) {
        BattleCommandIdle();
        return (struct r_x8_y8){ actor, model };
    }
    wr8(attack_lender, actor);
    wr8(special_attack_picture + actor, rd8(special_attack_picture + model));
    wr8(special_attack + actor, rd8(special_attack + model));
    wr8(targets_as_aimed, 0);
    wr8(act_shown_number, rd8(attack_waiting));
    wr8(attack_waiting, NONE);
    set8(act_switches, 0x01);
    return BattleStartAttackBySpell(model);
}

/*
 * @routine C2:1554 BattleStartAttackBySpell
 * WHAT IT DOES: Starts the attack in B6 as the command it belongs to.
 * HOW: The command for the attack's number goes to B5, and that command's start routine
 * is called from the table at C2:19C7.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the start routine leaves them.
 */
struct r_x8_y8 BattleStartAttackBySpell(u8 actor)
{
    u16 command = BattleCommandOfAttack(rd8(act_shown_number)).a;
    u8 index = (u8)(command << 1);

    wr8(act_shown_kind, LO(command));
    return BattleCommandTable(index, W(HI(command), index), index, actor, (command & 0x80) != 0);
}

/*
 * @routine C2:1560 BattleCommandRage
 * WHAT IT DOES: Starts Rage: the actor fights like the monster whose rage he has.
 * HOW: Without one of his own (33A8 is $FF) he copies the rage of the last one who raged,
 * 3A93, or slot 0's if that is no slot. He is marked as raging, one of the monster's two
 * attacks is chosen, his figures become the monster's for the length of the attack, and
 * what he may do is settled again after it.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleCommandRage(u8 actor)
{
    enum { AFTER_SLOTS = 0x14, RAGING = 0x01 };
    struct r_x8_y8 r;

    if (rd8(rage_monster + actor) == NONE) {
        u8 model = rd8(last_rager);

        if (model >= AFTER_SLOTS) {
            model = 0;
        }
        wr8(rage_monster + actor, rd8(rage_monster + model));
        wr8(rage_monster + 1 + actor, 0);
    }
    wr8(last_rager, actor);
    wr8(fighter_states_2 + 1 + actor, rd8(fighter_states_2 + 1 + actor) | RAGING);
    BattleRageTakeMonster(actor);
    BattleSetDeathAndPoisonGuards(actor);
    r = BattleStartAttackBySpell(actor);
    (void)BattleSetPairedGuards(r.x);
    return r;
}

/*
 * @routine C2:1907 BattleCommandCoinToss
 * WHAT IT DOES: Starts GP Rain.
 * HOW: Special effect $A2 with a power of one more than nothing; it ignores defense and is
 * dealt out among the targets ($60 of 11A2). A monster's has caption kind 5.
 * WAITS: no.
 * Entry: a, its high byte goes on to the attack; actor. Exit: x the actor, y as the attack leaves
 * it.
 */
struct r_x8_y8 BattleCommandCoinToss(u16 a, u8 actor)
{
    enum { EFFECT_COINS = 0xA2 };

    a = BattleLoadBareCommand(a);
    inc8(attack_power);
    set8(attack_flags_1, 0x60);
    wr8(damage_varies, 0);
    if (actor >= FIRST_MONSTER) {
        wr8(announce_kind, 5);
    }
    wr8(attack_effect, EFFECT_COINS);
    return strike(W(HI(a), EFFECT_COINS), actor, actor);
}

/*
 * @routine C2:1927 BattleCommandRevert
 * WHAT IT DOES: Starts Revert.
 * HOW: One who is not in the other shape only has it shown that nothing happens.
 * WAITS: no.
 * Entry: a; x, carried through; actor; set, false, the carry handed on to the change of shape.
 * Exit: as the act leaves them; without one, x as it came and y the actor.
 */
struct r_x8_y8 BattleCommandRevert(u16 a, u8 x, u8 actor, bool set)
{
    enum { MORPHED = 0x08 };
    u8 state = rd8(fighter_states_2 + 1 + actor);

    if (state & MORPHED) {
        return BattleChangeShape(W(HI(a), state), actor, set);
    }
    BattleShowNothingHappens(actor);
    return (struct r_x8_y8){ x, actor };
}

/*
 * @routine C2:192E BattleShowNothingHappens
 * WHAT IT DOES: Asks the display to show that a battler's command comes to nothing.
 * HOW: Request $0E with the battler's number as its detail in the high byte.
 * WAITS: no.
 * Entry: actor. Exit: nothing.
 */
void BattleShowNothingHappens(u8 actor)
{
    enum { REQUEST = 0x0E };

    (void)BattleOrderAddWord(W(actor >> 1, REQUEST));
}

/*
 * @routine C2:1936 BattleCommandMorph
 * WHAT IT DOES: Starts Morph.
 * HOW: Sets the carry, which tells the shared routine to set the state.
 * WAITS: no.
 * Entry: a; actor. Exit: x the actor, y as the act leaves it.
 */
struct r_x8_y8 BattleCommandMorph(u16 a, u8 actor)
{
    return BattleChangeShape(a, actor, true);
}

/*
 * @routine C2:1937 BattleChangeShape
 * WHAT IT DOES: Changes Terra's shape: the state of being morphed is set or taken away.
 * HOW: The state is bit 3 of 11AD; bit 2 of 11A4 has it taken away. The carry says which:
 * set for Morph, clear for Revert.
 * WAITS: no.
 * Entry: a; actor; set, true to set the state. Exit: x the actor, y as the act leaves it.
 */
struct r_x8_y8 BattleChangeShape(u16 a, u8 actor, bool set)
{
    enum { MORPHED = 0x08, TAKES_STATES_AWAY = 0x04 };

    (void)BattleLoadBareCommand(a);
    wr8(hand_attack + 1, MORPHED);
    set8(attack_flags_3, set ? 0 : TAKES_STATES_AWAY);
    return act_on_self(actor);
}

/*
 * @routine C2:194C BattleCommandRow
 * WHAT IT DOES: Starts Row: the actor changes between the front and the back row.
 * HOW: Turns bit 5 of 3AA1 over.
 * WAITS: no.
 * Entry: a; actor. Exit: x the actor, y as the act leaves it.
 */
struct r_x8_y8 BattleCommandRow(u16 a, u8 actor)
{
    u8 state = rd8(fighter_marks_2 + actor) ^ 0x20;

    wr8(fighter_marks_2 + actor, state);
    (void)BattleLoadBareCommand(W(HI(a), state));
    return act_on_self(actor);
}

/*
 * @routine C2:195B BattleCommandRunic
 * WHAT IT DOES: Starts Runic: the actor stands ready to catch the next spell.
 * HOW: Sets bit 2 of 3E4C.
 * WAITS: no.
 * Entry: a; actor. Exit: x the actor, y as the act leaves it.
 */
struct r_x8_y8 BattleCommandRunic(u16 a, u8 actor)
{
    u8 state = rd8(battler_act_marks + actor) | 0x04;

    wr8(battler_act_marks + actor, state);
    (void)BattleLoadBareCommand(W(HI(a), state));
    return act_on_self(actor);
}

/*
 * @routine C2:196A BattleCommandDefend
 * WHAT IT DOES: Starts Defend.
 * HOW: Sets bit 1 of 3AA1 through the routine at C2:5BAB.
 * WAITS: no.
 * Entry: a; actor. Exit: x the actor, y as the act leaves it.
 */
struct r_x8_y8 BattleCommandDefend(u16 a, u8 actor)
{
    BattleTurnFlagSet(0x02, actor);
    (void)BattleLoadBareCommand(a);
    return act_on_self(actor);
}

/*
 * @routine C2:1976 BattleCommandControl
 * WHAT IT DOES: Starts Control, or lets the monster under control act.
 * HOW: While the actor controls a monster (bit 4 of 3EF9), 32B8 names it: his turn is
 * shown and the monster carries out the attack in B6. Otherwise he tries to take
 * control: special effect $A6, not physical, without a common miss.
 * WAITS: no.
 * Entry: a, its high byte goes on to the attack; actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleCommandControl(u16 a, u8 actor)
{
    enum { CONTROLS = 0x10, EFFECT_CONTROL = 0xA6 };
    u8 state = rd8(fighter_states_2 + 1 + actor);

    a = W(HI(a), state);
    if (state & CONTROLS) {
        u8 monster;

        BattleShowNothingHappens(actor);
        monster = rd8(control_whom + actor);
        return BattleStartAttackBySpell(monster);
    }
    a = BattleLoadBareCommand(a);
    wr8(attack_effect, EFFECT_CONTROL);
    clear8(attack_flags_1, PHYSICAL);
    set8(attack_flags_3, CANNOT_MISS);
    return strike(W(HI(a), CANNOT_MISS), actor, actor);
}

/*
 * @routine C2:199D BattleCommandLeap
 * WHAT IT DOES: Starts Leap.
 * HOW: Special effect $A8, not physical, on one target (BB is $40).
 * WAITS: no.
 * Entry: a, its high byte goes on to the attack; actor. Exit: x the actor, y as the attack leaves
 * it.
 */
struct r_x8_y8 BattleCommandLeap(u16 a, u8 actor)
{
    enum { EFFECT_LEAP = 0xA8, ONE_TARGET = 0x40 };

    a = BattleLoadBareCommand(a);
    wr8(attack_effect, EFFECT_LEAP);
    clear8(attack_flags_1, PHYSICAL);
    wr8(act_aim, ONE_TARGET);
    return strike(W(HI(a), ONE_TARGET), actor, actor);
}
