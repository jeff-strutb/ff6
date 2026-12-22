/* Where an animation begins and where it ends: a place at the figure that strikes and one
   at the figure that is struck. */
#include "ff6.h"

/*
 * The top three bits of the second byte of an animation script, its pointer at $22, say
 * where at a figure the picture belongs.
 */
enum {
    AT_FEET = 0x00,           /* standing on the figure's feet by the picture's height */
    AT_MIDDLE = 0x20,
    AT_FEET_FIXED = 0x40,     /* at a member 8 above the feet; at an enemy its upper edge */
    AT_SIDE = 0x80,           /* beside the figure when it is struck */
    AT_KEPT_PLACE = 0xA0,     /* the place kept at $7B22 and $7B24 */
    AT_SIDE_FAR = 0xC0,
    AT_MIDDLE_CORNER = 0xE0,
    PLACE_BITS = 0xE0
};

/* The way the figure at $10 looks: not 0 if mirrored. */
static bool striker_mirrored(u8 high)
{
    u16 member = W(high, rd8(display_scratch_1) & 3);

    return (rd8(member_facing_right + member) & 1) != 0;
}

/* The place beside an enemy that is struck: as far from its middle as the word at $14
   says, on the side of who strikes, and down at its feet. */
static void beside_enemy(u16 enemy, u8 high)
{
    bool mirrored = striker_mirrored(high);
    u16 middle = rd16(enemy_middle_x + enemy);
    u16 away = rd16(display_scratch_3);

    wr16(display_scratch_3, (u16)(mirrored ? middle - away : middle + away));
    wr16(display_scratch_4, rd16(enemy_feet_y + enemy));
}

/*
 * @routine C1:C435 BattleGfxFarBesideEnemy
 * WHAT IT DOES: Works out a place well beside an enemy: 32 dots past its edge.
 * HOW: Its middle, and half its width, four dots for each tile, with 32 more, to the side
 * the member who strikes comes from. Returns with A still 16 bits wide, which its callers
 * make up for by setting the width themselves.
 * WAITS: no.
 * Entry: the enemy's number times 2. Exit: the place at $14 and $16.
 */
void BattleGfxFarBesideEnemy(u16 enemy)
{
    u8 half_width = rd8(enemy_size_tiles + enemy) << 2;

    wr8(display_scratch_3, half_width);
    wr8(display_scratch_3 + 1, 0);
    wr16(display_scratch_3, (u16)(rd16(display_scratch_3) + 0x20));
    beside_enemy(enemy, 0);
}

/*
 * @routine C1:C47D BattleGfxPickRise
 * WHAT IT DOES: Picks how much higher than usual animations are placed at a member.
 * HOW: 12 dots up while $64BA is not 0, none otherwise; the word goes to $18.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: nothing.
 */
void BattleGfxPickRise(u16 a)
{
    if (rd8(party_in_armour) != 0) {
        wr16(display_scratch_5, 0xFFF4);
    } else {
        wr16(display_scratch_5, W(HI(a), 0));
    }
}

/*
 * @routine C1:C48B BattleGfxPlaceAtStruck
 * WHAT IT DOES: Works out the animation's place at the figure that is struck.
 * HOW: Sets $14 to 1 for that end and hands over the figure at $12.
 * WAITS: no.
 * Entry: the high byte of A, always 0, and the animation's slot. Exit: the place at $14
 * and $16.
 */
void BattleGfxPlaceAtStruck(u16 a, u16 slot)
{
    u8 figure;

    BattleGfxPickRise(a);
    wr8(display_scratch_3, 1);
    figure = rd8(display_scratch_2);
    BattleGfxPlaceAtFigure(W(HI(a), figure), slot, (figure & 0x80) != 0);
}

/*
 * @routine C1:C496 BattleGfxPlaceAtStriker
 * WHAT IT DOES: Works out the animation's place at the figure that strikes.
 * HOW: Sets $14 to 0 for that end and hands over the figure at $10.
 * WAITS: no.
 * Entry: the high byte of A, always 0, and the animation's slot. Exit: the place at $14
 * and $16.
 */
void BattleGfxPlaceAtStriker(u16 a, u16 slot)
{
    u8 figure;

    BattleGfxPickRise(a);
    wr8(display_scratch_3, 0);
    figure = rd8(display_scratch_1);
    BattleGfxPlaceAtFigure(W(HI(a), figure), slot, (figure & 0x80) != 0);
}

static void put_place(u16 across, u16 down)
{
    wr16(display_scratch_3, across);
    wr16(display_scratch_4, down);
}

static void take_kept_place(void)
{
    wr16(display_scratch_3, rd16(layer3_middle_x));
    wr16(display_scratch_4, rd16(layer3_middle_y));
}

/* The height of the slot's picture in dots, to $16. */
static void take_height(u16 slot)
{
    wr8(display_scratch_4, rd8(slot_height + slot) << 3);
    wr8(display_scratch_4 + 1, 0);
}

/* On a member's feet: the word at $16 less 8 dots above them. */
static void on_member_feet(u16 member)
{
    u16 down;
    u16 height;
    u16 rise;

    wr16(display_scratch_3, rd16(member_middle_x + member));
    down = rd16(member_feet_y + member);
    height = rd16(display_scratch_4);
    rise = rd16(display_scratch_5);
    wr16(display_scratch_4, (u16)(down + 8 - height + rise));
}

/* No distance to the side: the word at figure_place_scratch, cleared a byte at a time. */
static void not_aside(void)
{
    wr8(figure_place_scratch, 0);
    wr8(figure_place_scratch + 1, 0);
}

/* At a member's feet, `aside` dots from his middle but not off the screen. */
static void beside_member(u16 member)
{
    enum { LAST_COLUMN = 0xFC };
    u16 across;
    u16 down;
    u16 rise;

    across = rd16(member_middle_x + member);
    across = (u16)(across + rd16(figure_place_scratch));
    if ((across & 0x8000) != 0) {
        across = 0;
    } else if (across >= LAST_COLUMN) {
        across = LAST_COLUMN;
    }
    wr16(display_scratch_3, across);
    down = rd16(member_feet_y + member);
    rise = rd16(display_scratch_5);
    wr16(display_scratch_4, (u16)(down + rise));
}

static void place_at_member(u16 member, u16 slot, u8 high)
{
    u8 place = rd8(rd24(display_scratch_10) + 1) & PLACE_BITS;
    u16 across;
    u16 down;
    u16 rise;
    u16 aside;

    switch (place) {
    case AT_FEET:
        take_height(slot);
        on_member_feet(member);
        break;
    case AT_FEET_FIXED:
        wr8(display_scratch_4, 0x10);
        wr8(display_scratch_4 + 1, 0);
        on_member_feet(member);
        break;
    case AT_MIDDLE:
    case AT_MIDDLE_CORNER:
        across = rd16(member_middle_x + member);
        down = rd16(member_middle_y + member);
        rise = rd16(display_scratch_5);
        down = (u16)(down + rise);
        if (place == AT_MIDDLE_CORNER) {
            across = (u16)(across - 8);
            down = (u16)(down - 8);
        }
        put_place(across, down);
        break;
    case AT_SIDE:
    case AT_SIDE_FAR:
        aside = striker_mirrored(high) ? 0xFFE8 : 0x0018;
        wr16(figure_place_scratch, aside);
        if (rd8(display_scratch_3) == 0) {
            not_aside();
        }
        beside_member(member);
        break;
    case AT_KEPT_PLACE:
        if (rd8(display_scratch_3) != 0) {
            take_kept_place();
            break;
        }
        not_aside();
        beside_member(member);
        break;
    default:
        not_aside();
        beside_member(member);
        break;
    }
}

static void place_at_enemy(u16 enemy, u16 slot, u8 high)
{
    u8 beside;
    u16 across;
    u16 down;
    u16 height;

    switch (rd8(rd24(display_scratch_10) + 1) & PLACE_BITS) {
    case AT_FEET:
        take_height(slot);
        across = rd16(enemy_middle_x + enemy);
        down = rd16(enemy_feet_y + enemy);
        height = rd16(display_scratch_4);
        put_place(across, (u16)(down + 8 - height));
        break;
    case AT_FEET_FIXED:
        across = rd16(enemy_middle_x + enemy);
        down = rd16(enemy_top_y + enemy);
        put_place(across, down);
        break;
    case AT_SIDE:
        beside = rd8(enemy_size_tiles + enemy) << 2;
        wr8(display_scratch_3, (u8)(beside + 0x10));
        wr8(display_scratch_3 + 1, 0);
        beside_enemy(enemy, high);
        break;
    case AT_SIDE_FAR:
        BattleGfxFarBesideEnemy(enemy);
        break;
    case AT_KEPT_PLACE:
        take_kept_place();
        break;
    default:
        across = rd16(enemy_middle_x + enemy);
        down = rd16(enemy_middle_y + enemy);
        put_place(across, down);
        break;
    }
}

/*
 * @routine C1:C49D BattleGfxPlaceAtFigure
 * WHAT IT DOES: Works out where at a figure an animation's picture belongs.
 * HOW: The top three bits of the script's second byte pick the way. At a member: his
 * feet less the picture's height, his middle, his middle less 8 dots each way, 24 dots
 * beside him at the struck end (kept between 0 and 252 across), or a place kept from
 * before. At an enemy: its feet less the picture's height, its middle, its upper edge, 16
 * or 32 dots past its edge, or the kept place. The sides follow the way the member who
 * strikes looks. A member's places are raised by the word at $18, an enemy's are not. The
 * ways to the side of an enemy return with A still 16 bits wide, as its callers allow
 * for.
 * WAITS: no.
 * Entry: the figure, the animation's slot, and whether bit 7 of the figure is set, for an
 * enemy; $14 is 0 for the end that strikes; the script's pointer at $22. Exit: the place
 * at $14 and $16.
 */
void BattleGfxPlaceAtFigure(u16 a, u16 slot, bool enemy)
{
    u8 figure = LO(a);

    wr8(figure_place_scratch, figure);
    if (enemy) {
        place_at_enemy(W(HI(a), ((figure & 0x7F) - 4) << 1), slot, HI(a));
    } else {
        place_at_member(W(HI(a), figure << 1), slot, HI(a));
    }
}
