/* Whom an act really hits: the sides, who can be aimed at, and the pick of one out of many. */
#include "ff6.h"

/*
 * $B8 holds the targets: a bit for each party member in the low byte, for each monster
 * in the high. $BB is the act's way of aiming and $BA its exceptions.
 */
enum { FIRST_MONSTER = 8, LAST_BATTLER = 18, FORMATION_PINCER = 2, FORMATION_SIDE = 3 };

/* Whether a battler has none of the given ailments: `ailments` at $3EE4, `states` at $3EF8. */
static bool free_of(u8 battler, u16 ailments, u16 states)
{
    if (rd16(fighter_states_1 + battler) & ailments) {
        return false;
    }
    return !(rd16(fighter_states_2 + battler) & states);
}

/*
 * @routine C2:5864 BattleStatusNoneOf
 * WHAT IT DOES: Tells whether a battler has none of the ailments the caller names.
 * HOW: The caller pushes two words, the ailments looked for at $3EE4 and then the states
 * looked for at $3EF8. The routine reads them on the stack and takes them off it, moving
 * its return address up over them.
 * WAITS: no.
 * Entry: y the battler, the states and the ailments. Exit: c set if it has none of them.
 */
bool BattleStatusNoneOf(u8 y, u16 states, u16 ailments)
{
    return free_of(y, ailments, states);
}

/* Leaves one of the targets, drawn by chance. */
static void draw_one(void)
{
    wr16(act_targets, BattlePickOneBit(rd16(act_targets)));
}

/*
 * @routine C2:587E BattleTargetsSettle
 * WHAT IT DOES: Turns the targets asked for into the ones an act will hit.
 * HOW: An act of kind 2 hits its user. Otherwise those who cannot be aimed at or are
 * down are taken out; if nobody is left, or $BA bit 6 asks for it, a side is aimed at
 * afresh by the user's state, and the formation may cut it down. $BA bit 5 falls back on
 * $3A4E when that leaves nobody. Unless the act takes several, one target is drawn; with
 * bit 5 of $BB alone it is drawn half of the time.
 * WAITS: no.
 * Entry: x the user. Exit: $B8 the targets.
 */
void BattleTargetsSettle(u8 x)
{
    enum { AIM_SELF = 2 };
    bool afresh;
    u8 rules, aim;

    if (rd8(act_aim) == AIM_SELF) {
        wr8(act_targets, rd8(battler_bit + x));
        wr8(act_targets + 1, rd8(battler_bit + 1 + x));
        return;
    }

    BattleTargetsAllowed(x);
    rules = rd8(act_aim_bits);
    afresh = (rules & 0x40) != 0;
    if (!afresh) {
        u8 party, monsters;
        if (!(rules & 0x08)) {
            BattleTargetsStanding();
        }
        party = rd8(act_targets);
        monsters = rd8(act_targets + 1);
        if (party | monsters) {
            if (!(rd8(act_aim) & 0x2C)) {
                draw_one();
            }
            return;
        }
        afresh = !(rd8(act_aim_bits) & 0x04);
    }
    if (afresh) {
        BattleTargetsBySide(x);
        BattleTargetsAllowed(x);
        if (!(rd8(act_aim_bits) & 0x08)) {
            BattleTargetsStanding();
        }
    }
    BattleTargetsByFormation(x);

    if ((rd8(act_aim_bits) & 0x20) && rd16(act_targets) == 0) {
        wr16(act_targets, rd16(targets_spare));
    }
    aim = rd8(act_aim);
    if (aim & 0x0C) {
        return;
    }
    if ((aim & 0x20) && BattleTossCoin()) {
        return;
    }
    draw_one();
}

/*
 * @routine C2:58FA BattleTargetsAllowed
 * WHAT IT DOES: Takes out the targets this act may not have.
 * HOW: Bit 1 of $3A46 lets everything through once. Otherwise only those who can be
 * aimed at stay; bit 7 of $BA rules out the party, bit 0 the user.
 * WAITS: no.
 * Entry: x the user. Exit: nothing.
 */
void BattleTargetsAllowed(u8 x)
{
    enum { ANYONE_ONCE = 0x02 };
    u8 flags = rd8(aim_exceptions), rules;

    wr8(aim_exceptions, (u8)(flags & ~ANYONE_ONCE));
    if (flags & ANYONE_ONCE) {
        return;
    }
    BattleTargetsInReach();
    rules = rd8(act_aim_bits);
    if (rules & 0x80) {
        wr8(act_targets, 0);
    }
    if (rules & 0x01) {
        clear16(act_targets, rd16(battler_bit + x));
    }
}

/*
 * @routine C2:5917 BattleTargetsInReach
 * WHAT IT DOES: Leaves only the targets that can be aimed at.
 * HOW: A target must be in all of the masks at $3403 with $2F46, $3A78 and $3408. If the
 * top bit of $341B is set, those in the mask at $3F2C are out too.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetsInReach(void)
{
    u8 monsters = rd8(monsters_in_reach);
    u8 party = rd8(members_in_reach);
    u16 mask = W(monsters, party);

    mask &= rd16(battlers_here);
    mask &= rd16(battlers_in_play);
    mask &= rd16(act_targets);
    wr16(act_targets, mask);
    if (rd16(answers_allowed) & 0x8000) {
        clear16(act_targets, rd16(battlers_off_ground));
    }
}

/* Turns the aim to the other side: bit 7 of $B8, on for the monsters. */
static void other_side(void)
{
    wr8(act_targets, 0x80 ^ rd8(act_targets));
}

/*
 * @routine C2:5937 BattleTargetsBySide
 * WHAT IT DOES: Aims at a whole side, or at both, as the user's state has it.
 * HOW: Two flags are worked out in $B8. The top one says the monsters: it starts as
 * whether the user is a monster and is turned over by a value below $80 at $3395, by
 * being among those of the party who fight for the monsters ($3A40), by an act meant for
 * the other side, and by confusion. Bit 4 of $BA skips all of that but the last turn.
 * The other says both sides: set for an act of kind 4 and for a zombie. Party members in
 * $3A40 count as monsters.
 * WAITS: no.
 * Entry: x the user. Exit: nothing.
 */
void BattleTargetsBySide(u8 x)
{
    enum { MONSTERS = 0x80, BOTH = 0x40, WHOLE_PARTY = 0x0F, ALL_MONSTERS = 0x3F };
    u8 side;

    wr8(act_targets + 1, 0);
    wr8(act_targets, x >= FIRST_MONSTER ? MONSTERS : 0);
    if (rd8(act_aim_bits) & 0x10) {
        other_side();
    } else {
        u8 member;

        if (!(rd8(charmed_by + x) & 0x80)) {
            other_side();
        }
        member = rd8(battler_bit + x);
        if (member & rd8(party_as_enemies)) {
            other_side();
        }
        if ((rd8(act_aim) & 0x0C) == 0x04) {
            set8(act_targets, BOTH);
        }
        side = (u8)((rd8(act_aim) & 0x40) << 1);
        wr8(act_targets, side ^ rd8(act_targets));
        if (rd8(fighter_states_1 + x) & 0x02) {
            set8(act_targets, BOTH);
        }
        if (rd8(fighter_states_1 + 1 + x) & 0x20) {
            other_side();
        }
    }

    side = rd8(act_targets);
    wr8(act_targets, 0);
    if (side & (BOTH | MONSTERS)) {
        set8(act_targets + 1, ALL_MONSTERS);
        set8(act_targets, rd8(party_as_enemies));
    }
    if ((side & BOTH) || !(side & MONSTERS)) {
        set8(act_targets, WHOLE_PARTY ^ rd8(party_as_enemies));
    }
}

/*
 * Of a side that stands in two halves, takes one out of the targets. A user in one of
 * the halves keeps to it; one from outside, whose targets are in both, picks a half by
 * chance.
 */
static void keep_one_half(u32 targets, u8 half, u8 other_half, bool stands_there, u8 own_bit)
{
    u8 out;

    if (stands_there) {
        out = half & own_bit ? other_half : half;
    } else {
        if (!(half & rd8(targets))) {
            return;
        }
        if (!(other_half & rd8(targets))) {
            return;
        }
        out = BattleTossCoin() ? half : other_half;
    }
    clear8(targets, out);
}

/*
 * @routine C2:59AC BattleTargetsByFormation
 * WHAT IT DOES: Cuts the targets down to those that can be reached together.
 * HOW: With bits 4 and 1 of $BA, and a user who is not confused, half of the time the
 * user of the act before this one takes it alone, if among the targets; the byte at
 * $2C5F is in the last record of acts to be shown. Without bit 4, an act that does not
 * go for both sides hits only one half of the monsters when they stand on either side
 * (formation 2, halves at $2EAC and $2EAD) and only one of the party's pairs when the
 * party is split (formation 3). If both sides are still hit, one is dropped by chance.
 * WAITS: no.
 * Entry: x the user. Exit: $B8.
 */
void BattleTargetsByFormation(u8 x)
{
    enum { BOTH_SIDES = 0x04, FRONT_PAIR = 0x03, BACK_PAIR = 0x0C };
    u8 rules = rd8(act_aim_bits), kind;

    if (rules & 0x10) {
        u8 battler;
        u16 mask;
        if (!(rules & 0x02) || (rd8(fighter_states_1 + 1 + x) & 0x20) || BattleTossCoin()) {
            return;
        }
        battler = (u8)(rd8(number_sets + 145 + rd8(act_records_end)) << 1);
        mask = rd16(battler_bit + battler);
        if (mask & rd16(act_targets)) {
            wr16(act_targets, mask);
        }
        return;
    }

    kind = rd8(act_aim) & 0x0C;
    if (!(kind & BOTH_SIDES)) {
        if (rd8(sides_stand) == FORMATION_PINCER) {
            u8 right = rd8(enemies_on_right);
            u8 left = rd8(enemies_on_left);
            bool monster = x >= FIRST_MONSTER;
            keep_one_half(act_targets + 1, left, right, monster, monster ? rd8(battler_bit + 1 + x) : 0);
        }
        if (rd8(sides_stand) == FORMATION_SIDE) {
            bool member = x < FIRST_MONSTER;
            keep_one_half(act_targets, FRONT_PAIR, BACK_PAIR, member, member ? rd8(battler_bit + x) : 0);
        }
    }

    if (kind != BOTH_SIDES && rd8(act_targets) != 0 && rd8(act_targets + 1) != 0) {
        u8 dropped = BattleRandomByte() & 1;
        wr8(DP(act_targets, dropped), 0);
    }
}

/*
 * @routine C2:5A4D BattleTargetsStanding
 * WHAT IT DOES: Takes the fallen, the hidden and the absent out of the targets.
 * HOW: A monster is out if dead, a statue or a zombie, a party member only if dead.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetsStanding(void)
{
    enum { HERE = 0x0001, HIDDEN = 0x2000, MEMBER_DOWN = 0x0080, MONSTER_DOWN = 0x00C2 };
    int battler;

    for (battler = LAST_BATTLER; battler >= 0; battler -= 2) {
        bool out;

        if (!(rd16(battler_bit + battler) & rd16(act_targets))) {
            continue;
        }
        out = !(rd16(fighter_marks + battler) & HERE);
        if (!out) {
            u16 down = battler >= FIRST_MONSTER ? MONSTER_DOWN : MEMBER_DOWN;
            out = (rd16(fighter_states_1 + battler) & down) != 0;
        }
        if (!out) {
            out = (rd16(fighter_states_2 + battler) & HIDDEN) != 0;
        }
        if (out) {
            clear16(act_targets, rd16(battler_bit + battler));
        }
    }
}
