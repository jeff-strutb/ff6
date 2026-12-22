/* What the windows at the foot of the screen show: gauges, points, ailments and the monsters' names. */
#include "ff6.h"

/*
 * @routine C2:5C54 BattlePanelGauges
 * WHAT IT DOES: Copies the party's gauges to where the display reads them.
 * HOW: For each of the four, three bytes: how full the turn gauge is, less 1, the morph
 * gauge and the doom count.
 * WAITS: no.
 * Entry: nothing. Exit: $FF, the counter run out.
 */
u8 BattlePanelGauges(void)
{
    int member;

    for (member = 3; member >= 0; member--) {
        wr8(member_wait_gauge + member, (u8)(rd8(fighter_gauge + member * 2) - 1));
        wr8(member_morph_gauge + member, rd8(member_morph_left + member * 2));
        wr8(member_countdown + member, rd8(doom_timer + member * 2));
    }
    return 0xFF;
}

/*
 * @routine C2:5C73 BattleMonsterListMake
 * WHAT IT DOES: Lists the monsters' names with how many there are of each, and works out
 * how hard it is to run from them.
 * HOW: Four names at $200D with four counts at $2015; $3ECA counts the names. Counted
 * are the monsters who are there, in reach and not down, unless bit 2 of $3C9D hides the
 * name. Each adds 2 to $3A3B, or 6 if bit 0 of $3C88 is set. Bit 1 of $B1 means there is
 * no escape: with both halves of monsters around the party (formation 2), for a monster
 * with bit 3 of $3C88, which also sets bit 2, and for $3A42. When the party stands on
 * either side of them (formation 3), or with bit 6 of $B0, running takes no time.
 * WAITS: no.
 * Entry: nothing. Exit: $0C, the counter run out.
 */
u8 BattleMonsterListMake(void)
{
    enum { MONSTERS = 6, NAMES = 4, NO_NAME = 0x8000, NO_ESCAPE = 0x02 };
    enum { FORMATION_PINCER = 2, FORMATION_SIDE = 3 };
    int i, monster;

    for (i = 8; i != 0; i -= 2) {
        wr16(enemy_window_monsters + 6 + i, 0);
        wr16(monster_number + 10 + i, 0xFFFF);
    }
    clear8(battle_marks, 0x06);
    if (rd8(sides_stand) == FORMATION_PINCER) {
        u8 left = rd8(enemies_on_left);
        if (left & rd8(enemies_left)) {
            u8 right = rd8(enemies_on_right);
            if (right & rd8(enemies_left)) {
                set8(battle_marks, NO_ESCAPE);
            }
        }
    }

    wr8(run_distance, 0);
    wr8(panel_name_total, 0);
    for (monster = 0; monster < MONSTERS * 2; monster += 2) {
        u8 bit, traits;

        if (!(rd8(fighter_marks_2 + 7 + monster) & 0x01)) {
            continue;
        }
        bit = rd8(battler_bit + 9 + monster);
        if ((bit & rd8(monsters_fallen)) || !(bit & rd8(battlers_in_play + 1))) {
            continue;
        }
        if (rd8(fighter_states_1 + 8 + monster) & 0xC2) {
            continue;
        }
        traits = rd8(monster_traits + 8 + monster);
        if (traits & 0x08) {
            set8(battle_marks, 0x04 | NO_ESCAPE);
        }
        wr8(run_distance, (u8)(rd8(run_distance) + (traits & 0x01 ? 6 : 2)));
        if (rd8(battler_nature + 8 + monster) & 0x04) {
            continue;
        }
        for (i = 0; i < NAMES * 2; i += 2) {
            u16 name = rd16(enemy_window_monsters + i);
            if (name & NO_NAME) {
                name = rd16(monster_name + monster);
                wr16(enemy_window_monsters + i, name);
                inc16(panel_name_total);
            }
            if (name == rd16(monster_name + monster)) {
                inc16(enemy_window_counts + i);
                break;
            }
        }
    }

    if (rd8(sides_stand) == FORMATION_SIDE || (rd8(battle_start_marks) & 0x40)) {
        wr8(run_distance, 0);
    }
    if (rd8(party_enemies_standing) != 0) {
        set8(battle_marks, NO_ESCAPE);
    }
    return MONSTERS * 2;
}

/*
 * @routine C2:5D26 BattlePanelVitals
 * WHAT IT DOES: Copies the party's points and ailments to where the display reads them.
 * HOW: Six words for each of the four: hit points now and at most, magic points now and
 * at most, and the two words of ailments.
 * WAITS: no.
 * Entry: nothing. Exit: y $FE, the counter run out.
 */
u8 BattlePanelVitals(void)
{
    static const struct { u32 from, to; } shown[] = {
        { fighter_hp, panel_hp }, { fighter_hp_most, panel_hp_most }, { fighter_mp, panel_mp },
        { fighter_mp_most, panel_mp_most }, { fighter_states_1, panel_ailments }, { fighter_states_2, panel_states },
    };
    int member, i;

    for (member = 6; member >= 0; member -= 2) {
        for (i = 0; i < 6; i++) {
            wr16(shown[i].to + member, rd16(shown[i].from + member));
        }
    }
    return 0xFE;
}
