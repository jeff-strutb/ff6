/* The hands that point at targets, and the arrow over the member whose menu is open. */
#include "ff6.h"

enum {
    OFF_SCREEN = 0xE0,
    POINTS_RIGHT = 0x38,    /* the hand's attributes, */
    POINTS_LEFT = 0x78,     /* and turned round */
    HAND_TILE = 0xE0,
    LOWEST_LINE = 0xA0      /* no hand below this line */
};

/* Where one side's hands go: whether each is turned round, and its x and y, words whose
   high bytes tell that it is off the screen. */
struct hand_places {
    u32 turned, x, x_high, y, y_high;
};
static const struct hand_places at_members = {member_hand_offset, member_hand_x, member_hand_x + 1, member_hand_y, (member_hand_y + 1)};
static const struct hand_places at_enemies = {enemy_hand_offset, enemy_hand_x, enemy_hand_x + 1, enemy_hand_y, (enemy_hand_y + 1)};

static void hide_sprite(u32 sprite)
{
    wr8(sprite, OFF_SCREEN);
    wr8(sprite + 1, OFF_SCREEN);
}

/* A bit for each member who may be pointed at. */
static u8 members_there(void)
{
    u8 bits = rd8(members_in_battle);

    bits &= rd8(members_targetable_a);
    bits &= rd8(members_targetable_b);
    bits &= rd8(members_targetable_c);
    return bits;
}

/*
 * @routine C1:B3AD BattleGfxStartRoulette
 * WHAT IT DOES: Starts the hand that jumps from target to target and stops at one by chance.
 * HOW: Clears its state, lets it run quickly for 128 to 255 passes, and raises $62B5, by
 * which each frame's sprite work goes. The same number picks the target it starts from.
 * WAITS: no.
 * Entry: A's high byte is handed on. Exit: nothing.
 */
void BattleGfxStartRoulette(u16 a)
{
    u8 passes;

    wr8(roulette_slow, 0);
    wr8(roulette_stopped, 0);
    wr8(roulette_member, 0);
    wr8(roulette_enemy, 0);
    passes = (BattleGfxRandom(a) & 0x7F) + 0x80;
    wr8(roulette_place, passes);
    wr8(roulette_quick_passes, passes);
    inc8(roulette_on);
}

/* Moves the roulette's hand to the next target there is: eight places for the members and
   eight for the enemies, taken in turn. */
static void roulette_next(void)
{
    u8 place, target;

    for (;;) {
        inc8(roulette_place);
        if (rd8(roulette_place) & 8) {
            place = rd8(roulette_place) & 7;
            target = members_there();
            target &= rd8(battle_nmi_scratch_8);
            target &= rd8(number_bits + place);
            if (target != 0) {
                wr8(roulette_member, target);
                wr8(roulette_enemy, 0);
                return;
            }
        } else {
            place = rd8(roulette_place) & 7;
            target = rd8(enemies_seen);
            target &= rd8(number_bits + place);
            if (target != 0) {
                wr8(roulette_enemy, target);
                wr8(roulette_member, 0);
                return;
            }
        }
    }
}

/* Puts a hand's place into $36 and $37, off the screen if the ninth bit of either is set,
   and turns it round where it stands on the other side. */
static void place_roulette_hand(const struct hand_places *hand, u16 i)
{
    if (rd8(hand->turned + i) != 0) {
        wr8(battle_nmi_scratch_8 + 1, POINTS_LEFT);
    }
    if ((rd8(hand->x_high + i) & 1) || (rd8(hand->y_high + i) & 1)) {
        wr8(battle_nmi_scratch_6, OFF_SCREEN);
        wr8(battle_nmi_scratch_6 + 1, OFF_SCREEN);
        return;
    }
    wr8(battle_nmi_scratch_6, rd8(hand->x + i));
    wr8(battle_nmi_scratch_6 + 1, rd8(hand->y + i));
}

/*
 * @routine C1:B3CB BattleGfxRunRoulette
 * WHAT IT DOES: One frame of the hand that picks a target by chance: quick at first, then
 * slow, then at rest; at the end the battle program gets the target.
 * HOW: Quick, it moves every fourth frame while $62BA counts down. Then a chance number of
 * 8 to 15 slow moves follows, one in eight frames; then 32 frames of rest that count only
 * on odd frames, blinking, since the even ones draw nothing. The target's bits then go from
 * $62BB (members) and $62BC (enemies) to $2F42. Members with bit 7 set in $2EBD of their
 * record are passed over. The hand goes to the next free sprite, counted by $71.
 * Original bugs: the test for whether there is any target at all takes the passed over
 * members' bits from the enemies instead of from the members; and so, when only such
 * members are left, the search for the next target never ends.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxRunRoulette(void)
{
    u16 a, record, sprite;
    u8 bits;

    if (rd8(roulette_on) == 0) {
        return;
    }
    wr8(battle_nmi_scratch_8, 0);
    for (record = 0; record < 0x80; record += 0x20) {
        bits = rd8(member_roulette_barred + record) & 0x80;
        wr8(battle_nmi_scratch_8, bits | rd8(battle_nmi_scratch_8) >> 1);
    }
    wr8(battle_nmi_scratch_8, (rd8(battle_nmi_scratch_8) >> 4) ^ 0xFF);
    wr8(battle_nmi_scratch_6, members_there());
    bits = rd8(enemies_seen);
    bits &= rd8(battle_nmi_scratch_8);
    bits |= rd8(battle_nmi_scratch_6);
    if (bits == 0) {
        return;
    }

    if (rd8(roulette_stopped) != 0) {
        if (!(rd8(battle_clock) & 1)) {
            return;
        }
        if (dec8(roulette_steps_left) == 0) {
            wr16(roulette_target, rd16(roulette_member));
            wr8(roulette_on, 0);
            return;
        }
    } else if (rd8(roulette_slow) != 0) {
        if (!(rd8(battle_clock) & 7)) {
            if (dec8(roulette_steps_left) != 0) {
                roulette_next();
            } else {
                inc8(roulette_stopped);
                wr8(roulette_steps_left, 0x20);
            }
        }
    } else {
        if (rd8(roulette_quick_passes) == 0) {
            wr8(roulette_steps_left, (BattleGfxRandom(0) & 7) + 8);
            inc8(roulette_slow);
        }
        dec8(roulette_quick_passes);
        if (!(rd8(battle_clock) & 3)) {
            roulette_next();
        }
    }

    wr16(battle_nmi_scratch_8, POINTS_RIGHT << 8 | HAND_TILE);
    bits = rd8(roulette_member);
    if (bits != 0) {
        a = BattleGfxNumberOfBit(bits);
        place_roulette_hand(&at_members, W(HI(a), LO(a) << 1));
    } else {
        bits = rd8(roulette_enemy);
        if (bits == 0) {
            return;
        }
        a = BattleGfxNumberOfBit(bits);
        place_roulette_hand(&at_enemies, W(HI(a), LO(a) << 1));
    }
    sprite = rd8(battle_sprite_next) * 4;
    wr16(sprite_table + sprite, rd16(battle_nmi_scratch_6));
    wr16(sprite_table + 2 + sprite, rd16(battle_nmi_scratch_8));
    inc8(battle_sprite_next);
}

/*
 * @routine C1:B514 BattleGfxResetHands
 * WHAT IT DOES: Gives the ten hands their usual attributes and the first four their tiles.
 * HOW: $38 into the last of each hand's four bytes at $88E3; tiles $E0, $E0, $E0 and $E2
 * at $7A6F.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxResetHands(void)
{
    u16 at;

    for (at = 0; at < 10 * 4; at += 4) {
        wr8(hand_cursors + 3 + at, POINTS_RIGHT);
    }
    wr16(menu_hand_tiles, 0xE0E0);
    wr16(menu_hand_tiles + 2, 0xE2E0);
}

/* The arrow over the member whose command menu is open; false if it must not show. */
static bool show_menu_arrow(u16 a)
{
    u8 record, i, v;

    if (rd8(member_cursor_off) != 0 || rd8(figure_transfers_off) != 0 || rd8(menu_arrow_on) == 0) {
        return false;
    }
    record = rd8(menu_member) << 5;
    BattleGfxFloatOffset(W(HI(a), record), record);
    i = rd8(menu_member) << 1;
    if ((rd8(member_middle_x + 1 + i) & 1) || (rd8(VER(member_middle_y + 1, jp_member_middle_y + 1) + i) & 1)) {
        return false;
    }
    wr8(sprite_table + 24, rd8(member_middle_x + i) - 8);
    v = rd8(member_middle_y + i) - 0x18;
    v += rd8(battle_nmi_scratch_7);
    wr8(sprite_table + 25, v);
    wr8(sprite_table + 26, 0x2E);
    wr8(sprite_table + 27, 0x28);
    return true;
}

/* The second hand stands in a list that scrolls; false if its line is out of sight. */
static bool show_list_hand(void)
{
    u16 line;

    if (rd8(held_mark_on) == 0) {
        return false;
    }
    wr8(hand_cursors + 5, rd8(held_mark_x));
    wr8(hand_cursors + 4, 1);
    line = rd16(held_mark_y);
    if (line < rd16(list_top_line) || line >= 0x00CA) {
        return false;
    }
    wr8(hand_cursors + 6, rd8(held_mark_y));
    return true;
}

/*
 * @routine C1:B53D BattleGfxDrawHands
 * WHAT IT DOES: Each frame, turns the menu arrow and the ten hands into sprites.
 * HOW: The arrow, sprite 6, stands over the member whose command menu is open; it is put
 * off the screen while the menu is not at rest or the member is out of sight. A hand has
 * four bytes from $88E3 on: whether it shows, x, y and attributes. The first four are the
 * menus' and go to sprites 60 to 63: the second one follows a list and shows only in the
 * list's lines, the third comes from $7BB5, the fourth changes its look every 16 frames by
 * the pairs of tile and attributes at C1:B531. The other six point at the targets, worked
 * out by a routine of their own, and go to the first six sprites.
 * WAITS: no.
 * Entry: A's high byte, which is 0. Exit: nothing.
 */
void BattleGfxDrawHands(u16 a)
{
    enum { MENU_HANDS = 3 * 4, TARGET_HANDS = 6 * 4 };
    u8 at, i, phase, look;

    if (!show_menu_arrow(a)) {
        wr8(sprite_table + 24, OFF_SCREEN);
        wr8(sprite_table + 25, OFF_SCREEN);
    }
    if (!show_list_hand()) {
        wr8(hand_cursors + 4, 0);
    }
    wr8(hand_cursors + 8, 0);
    if (rd8(hand_mark_on) != 0) {
        wr8(hand_cursors + 9, rd8(hand_mark_x));
        inc8(hand_cursors + 8);
        wr8(hand_cursors + 10, rd8(hand_mark_y));
    }

    for (at = 0, i = 0; at < MENU_HANDS; at += 4, i++) {
        if (rd8(hand_cursors + at) == 0) {
            hide_sprite(sprite_table + 496 + at);
        } else {
            wr8(sprite_table + 496 + at, rd8(menu_hand_x + at));
            wr8(sprite_table + 497 + at, rd8(menu_hand_y + at));
            wr8(sprite_table + 499 + at, rd8(hand_cursors + 3 + at));
            wr8(sprite_table + 498 + at, rd8(menu_hand_tiles + i));
        }
    }
    if (rd8(hand_cursors + at) == 0) {
        hide_sprite(sprite_table + 496 + at);
    } else {
        wr8(sprite_table + 496 + at, rd8(menu_hand_x + at));
        wr8(sprite_table + 497 + at, rd8(menu_hand_y + at));
        phase = rd8(battle_clock) >> 3 & 2;
        wr8(battle_nmi_scratch_6, phase);
        look = rd8(hand_cursors + 3 + at) << 2;
        look += rd8(battle_nmi_scratch_6);
        wr8(sprite_table + 498 + at, rd8(hand_looks + look));
        wr8(sprite_table + 499 + at, rd8(hand_looks + 1 + look));
    }

    BattleGfxPlaceTargetHands();
    for (at = 0; at < TARGET_HANDS; at += 4) {
        if (rd8(hand_cursors + 16 + at) == 0) {
            hide_sprite(sprite_table + at);
        } else {
            wr8(sprite_table + at, rd8(hand_cursors + 17 + at));
            wr8(sprite_table + 1 + at, rd8(hand_cursors + 18 + at));
            wr8(sprite_table + 3 + at, rd8(hand_cursors + 19 + at));
            wr8(sprite_table + 2 + at, HAND_TILE);
        }
    }
}

/* Sets the six target hands by the bits in $36, which are used up. */
static void point_at(const struct hand_places *hand)
{
    u8 at, i, bits;

    for (at = 0, i = 0; at < 6 * 4; at += 4, i += 2) {
        bits = rd8(battle_nmi_scratch_6);
        wr8(battle_nmi_scratch_6, bits >> 1);
        if (!(bits & 1)) {
            continue;
        }
        if (rd8(hand->turned + i) != 0) {
            wr8(hand_cursors + 19 + at, POINTS_LEFT);
        }
        if ((rd8(hand->x_high + i) & 1) || (rd8(hand->y_high + i) & 1)) {
            continue;
        }
        if (rd8(hand->y + i) >= LOWEST_LINE) {
            continue;
        }
        wr8(hand_cursors + 16 + at, 1);
        wr8(hand_cursors + 17 + at, rd8(hand->x + i));
        wr8(hand_cursors + 18 + at, rd8(hand->y + i));
    }
}

/*
 * @routine C1:B681 BattleGfxPlaceTargetHands
 * WHAT IT DOES: Places a hand at every target chosen in the menu.
 * HOW: The chosen members' bits are at $7B7D, the enemies' at $7B7E. One side's hands are
 * shown: the members' if any of them is chosen. When $7B7F says both sides are chosen, the
 * two take turns frame by frame. A target that has gone, or stands off the screen, gets
 * none.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxPlaceTargetHands(void)
{
    u8 at, bits;
    bool members;

    for (at = 0; at < 3 * 4; at += 4) {
        wr8(hand_cursors + 19 + at, POINTS_RIGHT);
        wr8(hand_cursors + 16 + at, 0);
        wr8(hand_cursors + 31 + at, POINTS_RIGHT);
        wr8(hand_cursors + 28 + at, 0);
    }
    if (rd8(several_targets_chosen) != 0) {
        members = !(rd8(battle_clock) & 1);
    } else {
        members = rd8(target_members) != 0;
    }
    if (members) {
        bits = rd8(target_members);
        bits &= members_there();
        wr8(battle_nmi_scratch_6, bits);
        point_at(&at_members);
    } else {
        bits = rd8(target_enemies);
        bits &= rd8(enemies_seen);
        wr8(battle_nmi_scratch_6, bits);
        point_at(&at_enemies);
    }
}
