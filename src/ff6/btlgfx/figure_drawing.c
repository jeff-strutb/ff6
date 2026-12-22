/* The order in which the battle's figures go into the sprite list, and the enemies among them. */
#include "ff6.h"

enum {
    PARTY = 4,
    ENEMIES = 6,
    LOOSE_FIRST = 0x0520, /* three effect records that belong to nobody */
    LOOSE_SECOND = 0x0530,
    LOOSE_THIRD = 0x0540
};

/*
 * @routine C1:2769 BattleGfxDrawFigures
 * WHAT IT DOES: Draws everybody in the battle for this frame.
 * HOW: Works out which enemies there are to draw. Then takes the numbers off the screen
 * whose target is gone: four can float at $631A, whose targets at $631E are 0 to 3 for
 * the party and 4 to 9 for the enemies. $7B67 picks one of two ways to go on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxDrawFigures(void)
{
    u8 there = rd8(enemies_in_battle);

    there &= rd8(enemies_shown);
    there &= rd8(enemies_drawn_mask);
    wr8(enemies_to_draw, there);
    for (u16 i = 0; i != 4; i++) {
        u8 target;

        if ((rd8(single_number_shown + i) & 0x7F) == 0) {
            continue;
        }
        target = rd8(single_number_target + i);
        if (target >= PARTY) {
            there = BattleGfxBitOfNumber(target - PARTY).a;
            there &= rd8(enemies_to_draw);
        } else {
            there = BattleGfxBitOfNumber(target).a;
            there &= rd8(members_in_battle);
            there &= rd8(members_targetable_a);
        }
        if (there == 0) {
            wr8(single_number_shown + i, 0);
        }
    }
    BattleGfxDrawFiguresTable((u8)(rd8(draw_figures_way) << 1));
}

/*
 * @routine C1:27B9 BattleGfxDrawFiguresAll
 * WHAT IT DOES: The usual way of drawing: every enemy there is.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxDrawFiguresAll(void)
{
    BattleGfxDrawInOrder();
}

/*
 * @routine C1:27BC BattleGfxDrawFiguresUnmarked
 * WHAT IT DOES: The other way of drawing: the marked enemies are left out.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxDrawFiguresUnmarked(void)
{
    BattleGfxDrawFiguresButMarked();
}

/* An enemy a second time, upside down below itself: moved down by its own height, with
   the flip turned over, and behind more of the background. */
static u16 draw_upside_down(u16 a)
{
    u16 enemy = W(HI(a), (rd8(enemy_drawn) & 7) << 1);
    u16 top;
    u8 colours, flips, turned;

    wr16(battle_nmi_scratch_6, W(HI(a), rd8(enemy_size_tiles + 1 + enemy)) << 3);
    top = rd16(enemy_top_y + enemy);
    wr16(enemy_top_y + enemy, top + rd16(battle_nmi_scratch_6));
    colours = rd8(enemy_layer + enemy);
    flips = rd8(enemy_facing + enemy);
    flips ^= rd8(enemy_mirror_now + enemy);
    turned = rd8(enemy_facing + enemy);
    turned ^= rd8(enemy_mirror_now + enemy);
    turned |= 0x02;
    wr8(enemy_facing + enemy, turned);
    turned = (rd8(enemy_layer + enemy) & 0xCF) | 0x20;
    wr8(enemy_layer + enemy, turned);
    (void)BattleGfxPutEnemySprites(turned);
    wr8(enemy_facing + enemy, flips);
    wr8(enemy_layer + enemy, colours);
    wr16(enemy_top_y + enemy, top);
    return 0;
}

/*
 * @routine C1:27BF BattleGfxDrawEnemy
 * WHAT IT DOES: Draws one enemy with what belongs to it: effects before it, its damage
 * number, its picture, effects behind it.
 * HOW: The picture is drawn if every one of the masks for "there", "shown", and so on
 * has its bit. Its sprites are counted from $60, which starts as $71 and gives it the
 * count back. $619D asks for a picture upside down as well, a reflection; for that the
 * enemy's record is changed and put back. What goes back into $80F3 is the flip with
 * $617E already worked in, not what was there.
 * WAITS: no.
 * Entry: a = high byte always 0, $88D2 = number of the enemy. Exit: that number.
 */
u16 BattleGfxDrawEnemy(u16 a)
{
    u8 enemy = rd8(enemy_drawn);
    u16 group;
    u8 shown;

    wr8(drawn_figure, enemy);
    group = rd16(battler_slots + 8 + W(HI(a), enemy << 1));
    a = BattleGfxDrawPiecesBefore(0, group);
    a = BattleGfxDrawNumber(W(HI(a), rd8(enemy_drawn)));
    wr8(enemy_sprite_next, rd8(battle_sprite_next));

    shown = BattleGfxBitOfNumber(W(HI(a), rd8(enemy_drawn))).a;
    shown &= rd8(enemies_to_draw);
    shown &= rd8(enemies_in_battle);
    shown &= rd8(enemies_shown);
    shown &= rd8(enemies_not_vanished);
    shown &= rd8(enemies_not_hidden);
    if (shown != 0) {
        a = BattleGfxPutEnemySprites(W(HI(a), shown));
        shown = BattleGfxBitOfNumber(W(HI(a), rd8(enemy_drawn) & 7)).a;
        shown &= rd8(enemies_reflected);
        if (shown != 0) {
            a = draw_upside_down(a);
        }
    }

    shown = rd8(enemy_sprite_next);
    wr8(battle_sprite_next, shown);
    a = BattleGfxDrawPiecesBehind(W(HI(a), shown), group);
    return W(HI(a), enemy);
}

/*
 * @routine C1:2866 BattleGfxDrawFiguresButMarked
 * WHAT IT DOES: Draws everybody but the marked enemies.
 * HOW: Takes the marked ones out of the mask of enemies to draw.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxDrawFiguresButMarked(void)
{
    u8 there = (u8)~BattleGfxCollectMarkedEnemies();

    there &= rd8(enemies_in_battle);
    there &= rd8(enemies_shown);
    wr8(enemies_to_draw, there);
    BattleGfxDrawInOrder();
}

/*
 * @routine C1:2877 BattleGfxCollectMarkedEnemies
 * WHAT IT DOES: Gathers bit 0 of $80F4, a mark from the formation, of all six enemies in
 * one mask.
 * HOW: Each bit comes in at the top through the carry and moves down as the others
 * follow. The marks' upper bits, normally 0, would get in too.
 * WAITS: no.
 * Entry: nothing. Exit: the mask, also at $88D1.
 */
u8 BattleGfxCollectMarkedEnemies(void)
{
    u8 mask = 0;

    wr8(enemies_to_draw, 0);
    for (u16 enemy = 0; enemy != ENEMIES * 2; enemy += 2) {
        u8 mark = rd8(enemy_facing + 1 + enemy);

        mask = mark >> 1 | rd8(enemies_to_draw);
        mask = (mark & 1) << 7 | mask >> 1;
        wr8(enemies_to_draw, mask);
    }
    mask >>= 2;
    wr8(enemies_to_draw, mask);
    return mask;
}

/* One of the three records that belong to nobody. */
static u16 draw_loose_piece(u16 a, u16 record)
{
    wr8(effect_records_wanted, 1);
    return BattleGfxDrawGroupBefore(W(HI(a), 1), record);
}

/* An enemy whose turn it is, if it is there or an attack has it as a target. */
static u16 draw_enemy_in_turn(u16 a, u8 enemy)
{
    u16 index = W(HI(a), enemy);
    u8 wanted;

    wr8(enemy_drawn, enemy);
    wanted = rd8(number_bits + index);
    wanted &= rd8(enemies_targeted);
    if (wanted == 0) {
        wanted = rd8(number_bits + index);
        wanted &= rd8(enemies_in_battle);
        wanted &= rd8(enemies_shown);
        if (wanted == 0) {
            return a;
        }
    }
    return BattleGfxDrawEnemy(W(HI(a), wanted));
}

/* A party member whose turn it is, between his effects. */
static u16 draw_member_in_turn(u16 a, u8 member)
{
    u8 tag = member | 0x80;
    u16 group;

    wr8(drawn_figure, tag);
    group = rd16(battler_slots + W(HI(a), (tag & 3) << 1));
    wr8(effect_records_wanted, rd8(effect_records_member));
    tag = rd8(drawn_figure);
    a = BattleGfxDrawPiecesBefore(tag, group);
    a = BattleGfxDrawMember(W(HI(a), tag));
    a = W(HI(a), LO(a) & 0x7F);
    if (LO(a) == rd8(image_turn)) {
        a = BattleGfxDrawImage(a);
    }
    return BattleGfxDrawPiecesBehind(a, group);
}

/*
 * @routine C1:2894 BattleGfxDrawInOrder
 * WHAT IT DOES: Puts everybody into the sprite list from the front to the back.
 * HOW: The order is a list of ten entries of four bytes at $7A47, whose third byte is 0
 * to 3 for a party member and 4 to 9 for an enemy. $7B0C says that a new order lies at
 * $7A1F and is to be taken over. The three effect records that belong to nobody come
 * first; the first of them comes last while $62B0 is set. $7B0E and $7B0F are the
 * records to draw for each enemy and for each party member. $7B68 goes round the party
 * by one a frame: that member gets the second picture of the Image status.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxDrawInOrder(void)
{
    u16 a;

    if (rd8(depth_order_ready) != 0) {
        wr8(depth_order_ready, 0);
        for (u8 i = 0; i != 0x14; i += 4) {
            wr16(draw_order + i, rd16(figures_by_depth + i));
            wr16(draw_order + 2 + i, rd16(figures_by_depth + 2 + i));
            wr16(draw_order + 20 + i, rd16(figures_by_depth + 20 + i));
            wr16(draw_order + 22 + i, rd16(figures_by_depth + 22 + i));
        }
    }
    a = BattleGfxPlaceParty(0);
    if (rd8(loose_effect_behind) == 0) {
        a = draw_loose_piece(a, LOOSE_FIRST);
    }
    a = draw_loose_piece(a, LOOSE_SECOND);
    (void)draw_loose_piece(a, LOOSE_THIRD);

    a = 0;
    for (u16 entry = 0; entry != (PARTY + ENEMIES) * 4; entry += 4) {
        u8 who;

        wr8(effect_records_wanted, rd8(effect_records_enemy));
        who = rd8(draw_order + 2 + entry);
        if (who < PARTY) {
            a = draw_member_in_turn(a, who);
        } else if (who < PARTY + ENEMIES) {
            a = draw_enemy_in_turn(a, who - PARTY);
        }
    }

    if (rd8(loose_effect_behind) != 0) {
        (void)draw_loose_piece(a, LOOSE_FIRST);
    }
    wr8(image_turn, (rd8(image_turn) + 1) & 3);
}
