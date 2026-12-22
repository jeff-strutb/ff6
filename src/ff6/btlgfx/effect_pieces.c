/* The sprites of weapons and effects that belong to somebody in the battle, before and behind him. */
#include "ff6.h"

/* Records of 16 bytes at $64DE, eight for each of the four party members and then the
   six enemies: +0 in use, +1 across, +3 down, +5 picture, +6 first tile, +7 the mirrored
   pictures (bit 6), +8 attributes, +9 not 0 for behind the one it belongs to. */
enum {
    RECORD_BYTES = 0x10,
    FIGURES = 10,         /* four party members and six enemies */
    SPRITE_BYTES = 4,
    LIST_END = 0xFF,
    BELOW_FIELD = 0x97,   /* first line of the windows */
    OFF_SCREEN = 0xE0
};

/* How many records to go through: two in every other frame while $60AA asks for it,
   otherwise what the caller put into $7B0D. */
static u8 records_wanted(void)
{
    if (rd8(effect_records_in_turns) != 0 && (rd8(battle_clock) & 1) != 0) {
        return 2;
    }
    return rd8(effect_records_wanted);
}

static bool drawn_behind(u16 record)
{
    if (rd8(slot_picture_shown + record) == 0) {
        return false;
    }
    return rd8(slot_behind + record) != 0;
}

static bool drawn_before(u16 record)
{
    if (rd8(slot_picture_shown + record) == 0) {
        return false;
    }
    if ((rd8(slot_layers + record) & 3) != 0) {
        return false;
    }
    return rd8(slot_behind + record) == 0;
}

/*
 * @routine C1:25DE BattleGfxDrawPiecesBehind
 * WHAT IT DOES: Draws the pieces of an effect that lie behind a figure.
 * HOW: Normally the figure's own records. While $62D1 is set, one animation is played on
 * several targets: the list at $6142 says for each of the ten groups of records whose
 * target it is, and every group for this figure is drawn. Called after the figure, for
 * a later sprite is covered by an earlier one.
 * WAITS: no.
 * Entry: a = high byte always 0, x = the figure's first record, $7B = the figure, an
 * enemy's number or a party member's with bit 7. Exit: the last value looked at.
 */
u16 BattleGfxDrawPiecesBehind(u16 a, u16 x)
{
    if (rd8(blow_list_on) == 0) {
        return BattleGfxDrawGroupBehind(W(HI(a), 0), x);
    }
    a = 0;
    for (u16 group = 0; group != FIGURES; group++) {
        u8 figure = rd8(drawn_figure);

        a = figure;
        if (figure == rd8(blow_targets + group)) {
            a = BattleGfxDrawGroupBehind(0, rd16(battler_slots + group * 2));
        }
    }
    return a;
}

/*
 * @routine C1:2605 BattleGfxDrawGroupBehind
 * WHAT IT DOES: Draws those records of a group that lie behind the figure.
 * HOW: Goes through as many as $7B0D says, none if that has bit 7. A count of 0 would
 * mean 256. A record is drawn if it is in use and its last byte is not 0.
 * WAITS: no.
 * Entry: a = high byte always 0, x = first record. Exit: 0, or the count with bit 7.
 */
u16 BattleGfxDrawGroupBehind(u16 a, u16 x)
{
    u8 count = records_wanted();

    if ((count & 0x80) != 0) {
        return W(HI(a), count);
    }
    wr8(effect_records_left, count & 0x0F);
    do {
        if (drawn_behind(x)) {
            BattleGfxDrawPiece(x);
            x = rd16(effect_record_drawn);
        }
        x += RECORD_BYTES;
    } while (dec8(effect_records_left) != 0);
    return 0;
}

/*
 * @routine C1:263F BattleGfxDrawPiecesBefore
 * WHAT IT DOES: Draws the pieces of an effect that lie before a figure.
 * HOW: As BattleGfxDrawPiecesBehind, but called ahead of the figure.
 * WAITS: no.
 * Entry: a = high byte always 0, x = the figure's first record, $7B = the figure.
 * Exit: the last value looked at.
 */
u16 BattleGfxDrawPiecesBefore(u16 a, u16 x)
{
    if (rd8(blow_list_on) == 0) {
        return BattleGfxDrawGroupBefore(W(HI(a), 0), x);
    }
    a = 0;
    for (u16 group = 0; group != FIGURES; group++) {
        u8 figure = rd8(drawn_figure);

        a = figure;
        if (figure == rd8(blow_targets + group)) {
            a = BattleGfxDrawGroupBefore(0, rd16(battler_slots + group * 2));
        }
    }
    return a;
}

/*
 * @routine C1:2666 BattleGfxDrawGroupBefore
 * WHAT IT DOES: Draws those records of a group that lie before the figure.
 * HOW: As BattleGfxDrawGroupBehind, for records whose last byte is 0; the two low bits
 * at $6F86 hide one.
 * WAITS: no.
 * Entry: a = high byte always 0, x = first record. Exit: 0, or the count with bit 7.
 */
u16 BattleGfxDrawGroupBefore(u16 a, u16 x)
{
    u8 count = records_wanted();

    if ((count & 0x80) != 0) {
        return W(HI(a), count);
    }
    wr8(effect_records_left, count & 0x0F);
    do {
        if (drawn_before(x)) {
            BattleGfxDrawPiece(x);
            x = rd16(effect_record_drawn);
        }
        x += RECORD_BYTES;
    } while (dec8(effect_records_left) != 0);
    return 0;
}

/* Sets the ninth bit of a sprite's place across in the list's high table. */
static void set_ninth_bit(u16 sprite)
{
    u8 at = rd8(sprite_high_group + sprite);
    u8 bits = rd8(sprite_high_bits + at);

    bits |= rd8(sprite_high_left + sprite);
    wr8(sprite_high_bits + at, bits);
}

/* A sprite's line, or one off the screen when it would lie on the windows or outside. */
static u8 visible_line(u16 down)
{
    u8 line = LO(down);

    if ((HI(down) & 1) != 0) {
        return line >= OFF_SCREEN ? line : OFF_SCREEN;
    }
    return line < BELOW_FIELD ? line : OFF_SCREEN;
}

/*
 * @routine C1:26A7 BattleGfxDrawPiece
 * WHAT IT DOES: Puts one record's picture into the sprite list.
 * HOW: The picture's number picks a list of sprites in work RAM, from one of two tables
 * for the plain and the mirrored ones. The list has four bytes a sprite: steps across
 * and down, both signed, tile and attributes, and ends with $FF. Sprites that reach the
 * windows go off the screen. A slip in the original: the sign of a step across is taken from
 * the compare with the end mark, so a step of 127 right gets the ninth bit of one to the left.
 * WAITS: no.
 * Entry: x = the record. Exit: $71 counts the sprites on, $7AFA = the record.
 */
void BattleGfxDrawPiece(u16 x)
{
    u16 number, piece, sprite;

    wr16(effect_record_drawn, x);
    wr8(battle_nmi_scratch_9, rd8(slot_picture_tile + x));
    wr16(battle_nmi_scratch_6, rd16(slot_picture_x + x));
    wr16(battle_nmi_scratch_7, rd16(slot_picture_y + x));
    wr16(battle_nmi_scratch_8, rd16(slot_picture_mirrored + x));
    number = LO(rd16(slot_picture + x)) * 2;
    if ((rd16(battle_nmi_scratch_8) & 0x0040) != 0) {
        piece = rd16(effect_piece_lists_mirrored + number);
    } else {
        piece = rd16(effect_piece_lists + number);
    }
    sprite = LO(rd16(battle_sprite_next)) * SPRITE_BYTES;

    for (;;) {
        u8 step = rd8(zero_word + piece);
        u8 part;
        u16 across, down;

        if (step == LIST_END) {
            return;
        }
        across = rd16(battle_nmi_scratch_6) + (s8)step;
        if (step == 0x7F) {
            across += 0x0100;
        }
        wr8(sprite_table + sprite, LO(across));
        if ((HI(across) & 1) != 0) {
            wr16(battle_nmi_scratch_10, piece);
            set_ninth_bit(sprite);
        }
        step = rd8(zero_word + 1 + piece);
        down = rd16(battle_nmi_scratch_7) + (s8)step;
        wr8(battle_nmi_scratch_10, LO(down));
        wr8(sprite_table + 1 + sprite, visible_line(down));
        part = rd8(zero_word + 2 + piece);
        wr8(sprite_table + 2 + sprite, part + rd8(battle_nmi_scratch_9));
        part = rd8(zero_word + 3 + piece);
        wr8(sprite_table + 3 + sprite, part | rd8(battle_nmi_scratch_8 + 1));
        piece += SPRITE_BYTES;
        sprite += SPRITE_BYTES;
        inc8(battle_sprite_next);
    }
}
