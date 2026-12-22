/* Which battle it is, and how the two sides stand to each other. */
#include "ff6.h"

/*
 * @routine C2:2E3A BattleChooseFormation
 * WHAT IT DOES: Draws how the two sides stand: 0 face to face, 1 the party taken from behind, 2 the party
 * between its enemies, 3 the enemies between the party.
 * HOW: $2F48 has one bit in its high half for each way the battle allows. The relic bit $3A6D bit 1 takes
 * out 2 and 1, and fewer than three people standing take out 3, each only if another way is left. One
 * of the rest is drawn by weight.
 * WAITS: no.
 * Entry: nothing. Exit: the way drawn; $201F is set too.
 */
u8 BattleChooseFormation(void)
{
    bool guarded = (rd8(party_relic_bits) & 0x02) != 0;
    u8 ways = rd8(formation_ways_allowed);
    u8 drawn;

    if (guarded) {
        if (ways & 0xB0) {
            ways &= 0xB0;
        }
        if (ways & 0xD0) {
            ways &= 0xD0;
        }
    }
    if (rd8(members_able_count) < 3 && (ways & 0x70)) {
        ways &= 0x70;
    }
    drawn = BattlePickByWeights(ways, 0x10).x;
    wr8(sides_stand, drawn);
    return drawn;
}

/*
 * @routine C2:2E68 BattleApplyFormation
 * WHAT IT DOES: Carries out what the way the sides stand brings with it, and tells the display each
 * member's row.
 * HOW: Any way but face to face drops bit 0 of $11E4, a special meeting. A jump table then has one routine
 * for each way. Bit 5 of $3AA1, the back row, goes to each member's figure.
 * WAITS: no.
 * Entry: the way in $201F. Exit: nothing.
 */
void BattleApplyFormation(void)
{
    u8 formation = rd8(sides_stand);
    u8 index = (u8)(formation << 1);

    if (formation != 0) {
        clear8(battle_request_flags, 0x01);
    }
    BattleFormationTable(index, index);
    for (int member = 6; member >= 0; member -= 2) {
        u8 row = rd8(fighter_marks_2 + member) & 0x20;

        wr8(party_display_records + 23 + (member << 4), row);
    }
}

/*
 * @routine C2:2E9B BattleRollFirstBlow
 * WHAT IT DOES: Rolls whether the party gets the first blow, when it stands face to face or has its
 * enemies between.
 * HOW: 32 in 256 face to face, 56 in 256 from the sides, doubled by the relic bit $3A6D bit 0. Not when a
 * monster strikes first ($B1 bit 7), nor when the battle forbids it ($2F4B bit 2).
 * WAITS: no.
 * Entry: the way the sides stand, times two. Exit: nothing; $B0 bit 6 for a first blow.
 */
void BattleRollFirstBlow(u8 formation_index)
{
    u8 roll;

    if (rd8(battle_marks) & 0x80) {
        return;
    }
    if (rd8(battle_song_options) & 0x04) {
        return;
    }
    wr8(battle_scratch_1, (u8)(formation_index << 2) | 0x20);
    if (rd8(party_relic_bits) & 0x01) {
        wr8(battle_scratch_1, (u8)(rd8(battle_scratch_1) << 1));
    }
    roll = BattleRandomByte();
    if (roll < rd8(battle_scratch_1)) {
        set8(battle_start_marks, 0x40);
    }
}

/*
 * @routine C2:2EC1 BattleStandBetweenEnemies
 * WHAT IT DOES: The party between its enemies: everybody stands in the front row, and no one can run.
 * HOW: Bit 5 of $3AA1 is cleared for each member.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleStandBetweenEnemies(void)
{
    for (int member = 6; member >= 0; member -= 2) {
        BattleStateFlagsKeep(0xDF, (u8)member);
    }
    BattleMarkBadStart();
}

/*
 * @routine C2:2ECE BattleStandTakenFromBehind
 * WHAT IT DOES: The party taken from behind: front and back row change places.
 * HOW: Bit 5 of $3AA1 is turned over for each member.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleStandTakenFromBehind(void)
{
    for (int member = 6; member >= 0; member -= 2) {
        wr8(fighter_marks_2 + member, rd8(fighter_marks_2 + member) ^ 0x20);
    }
    BattleMarkBadStart();
}

/*
 * @routine C2:2EDC BattleMarkBadStart
 * WHAT IT DOES: Marks a battle that began badly for the party.
 * HOW: Bit 5 of $B1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleMarkBadStart(void)
{
    set8(battle_marks, 0x20);
}

/*
 * @routine C2:30E8 BattleLoadFormation
 * WHAT IT DOES: Settles the battle's number and loads its formation.
 * HOW: Eight pairs of numbers at CF:3780 put another battle in the place of one, each when its event bit
 * in the word $3EB9 is set (the top bit for the last pair). Bit 15 of the number means one of the four from
 * there on, at random. A first battle leaves its number in $3ED4. Then the four bytes at CF:5900
 * go to $2F48, the ways to stand turned over, and the 15 byte formation at CF:6200 goes to $3F44, with one
 * byte of the next behind it.
 * WAITS: no.
 * Entry: the battle in $11E0. Exit: nothing.
 */
void BattleLoadFormation(void)
{
    enum { FORMATION = 15 };
    u16 battle, options, formation;
    u8 pick;

    wr16(battle_scratch_1, rd16(script_variables + 9));
    for (int pair = 0x1C; pair >= 0; pair -= 4) {
        u16 events = rd16(battle_scratch_1);

        if (events & 0x8000) {
            u16 replaced = rd16(battle_replacements + pair);

            if (replaced == rd16(battle_number)) {
                wr16(battle_number, rd16(battle_replacements + 2 + pair));
            }
        }
        wr16(battle_scratch_1, (u16)(events << 1));
    }
    battle = rd16(battle_number);
    wr16(battle_number, battle & 0x7FFF);
    if (battle & 0x8000) {
        pick = BattleRandomByte() & 3;
        wr16(battle_number, (u16)(pick + rd16(battle_number)));
    }
    if (rd16(first_battle) & 0x8000) {
        wr16(first_battle, rd16(battle_number));
    }
    options = (u16)(rd16(battle_number) << 2);
    wr16(battle_guest_record, rd16(battle_records + 2 + options));
    wr16(formation_ways_allowed, rd16(battle_records + options) ^ 0x00F0);
    formation = (u16)(rd16(battle_number) * FORMATION);
    for (int i = 0; i < 16; i += 2) {
        wr16(formation_record + i, rd16(battle_formations + (u16)(formation + i)));
    }
}
