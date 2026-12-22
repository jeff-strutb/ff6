/* The party's sprite tiles: unpacking a look, and building the pose that is shown. */
#include "ff6.h"

enum {
    TILE_BANK = 0x7F,
    PIECE_BYTES = 0x40,   /* two tiles side by side */
    PIECES = 4,           /* a member is two tiles by four */
    COLOUR_BYTES = 0x18   /* the first 12 of a member's 16 colours */
};

/* Where the four pieces of a pose lie in the block that goes to video memory: tiles are
   16 to a row there, and the lower sprite follows on to the right of the upper one. */
static const u16 piece_place[PIECES] = { 0x0000, 0x0200, 0x0040, 0x0240 };

/* Two tiles in bank $7F, one after the other, to another place in it. */
static void copy_piece(u16 to, u16 from)
{
    move_up(AT(TILE_BANK, to), AT(TILE_BANK, from), PIECE_BYTES);
}

/* One row of dots of two tiles: two of the four bit planes of each lie 16 bytes on. */
static void copy_dot_row(u16 to, u16 from)
{
    wr16(picture_ram + to, rd16(picture_ram + from));
    wr16(picture_ram + 16 + to, rd16(picture_ram + 16 + from));
    wr16(picture_ram + 32 + to, rd16(picture_ram + 32 + from));
    wr16(picture_ram + 48 + to, rd16(picture_ram + 48 + from));
}

/*
 * @routine C1:369F BattleGfxUpdatePoses
 * WHAT IT DOES: Every frame, builds the tiles of each party member whose pose has
 * changed.
 * HOW: $61C3 in the member's 32 bytes is the pose drawn, $61C4 the one whose tiles were
 * built last. Every eighth step of $61C2 builds them whether changed or not; $61CE holds
 * a member's picture as it is. Mirrored poses, from $30 on, use the plain ones' tiles.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxUpdatePoses(void)
{
    enum { MEMBER_BYTES = 0x20, MEMBERS_END = 0x80, MIRRORED_POSES = 0x30 };
    u16 a = 0;
    u8 offset = 0;

    wr8(battle_nmi_scratch_1, 0);
    do {
        u16 slot = W(HI(a), offset);

        if (rd8(member_picture_held + slot) == 0) {
            bool build = ((rd8(member_step_count + slot) - 1) & 7) == 0;
            u8 pose;

            if (!build) {
                pose = rd8(member_pose + slot);
                build = pose != rd8(member_pose_built + slot);
            }
            if (build) {
                pose = rd8(member_pose + slot);
                wr8(member_pose_built + slot, pose);
                if (pose >= MIRRORED_POSES) {
                    pose -= MIRRORED_POSES;
                }
                wr8(battle_nmi_scratch_6 + 1, pose);
                wr8(battle_nmi_scratch_8, rd8(member_change_count + slot));
                wr8(battle_nmi_scratch_8 + 1, 0);
                a = BattleGfxBuildPose(W(HI(a), rd8(battle_nmi_scratch_1)));
            }
        }
        inc8(battle_nmi_scratch_1);
        offset += MEMBER_BYTES;
    } while (offset != MEMBERS_END);
}

/*
 * @routine C1:36DF BattleGfxBuildPose
 * WHAT IT DOES: Builds the tiles of one party member's pose in the block that goes to
 * video memory.
 * HOW: With $3A at 0 the pose is copied whole. Otherwise the member is changing from
 * one picture into another and $3A, 1 to 31, says how many of its 32 rows are still
 * the other one's; the piece the border runs through picks one of four routines. If
 * $202A is set for the member, the top two tiles are then replaced with the ones whose
 * place in bank $7F is at $E9D2.
 * WAITS: no.
 * Entry: the member in the low byte of A, the pose at $37, $3A. The high byte of A,
 * always 0, goes into the indexes. Exit: 0.
 */
u16 BattleGfxBuildPose(u16 a)
{
    u16 left;
    u16 index, from, to;
    u8 rows;

    wr8(battle_nmi_scratch_9, LO(a));
    rows = rd8(battle_nmi_scratch_8);
    if (rows == 0) {
        left = BattleGfxBuildWholePose(W(HI(a), 0));
    } else {
        index = W(HI(a), ((rows >> 3) & 3) << 1);
        left = BattleGfxPoseBorderTable(index, index);
    }
    index = W(HI(left), a & 3);
    if (rd8(member_countdown + index) == 0) {
        return W(HI(left), 0);
    }
    index = W(HI(left), LO(index) << 1);
    from = rd16(countdown_tiles_from + index);
    to = rd16(member_pose_block + index);
    wr16(battle_nmi_scratch_8, 8);
    do {
        copy_dot_row(to, from);
        from += 2;
        to += 2;
    } while (dec16(battle_nmi_scratch_8) != 0);
    return 0;
}

/*
 * @routine C1:3744 BattleGfxBuildWholePose
 * WHAT IT DOES: Copies the eight tiles of a pose into the block that goes to video
 * memory.
 * HOW: A pose is 256 bytes in the member's 8 KB of bank $7F, so the pose's number at $37
 * is the high byte of its offset. It goes in four pieces of two tiles. While $64BA is
 * set the last piece is left out.
 * WAITS: no.
 * Entry: $3C the member, $37 the pose; the high byte of A, always 0, goes into the
 * index. Exit: 0.
 */
u16 BattleGfxBuildWholePose(u16 a)
{
    u16 index = W(HI(a), rd8(battle_nmi_scratch_9) << 1);
    u16 to, from;

    wr8(battle_nmi_scratch_6, 0);
    to = rd16(member_pose_block + index);
    wr16(battle_nmi_scratch_7, to);
    from = rd16(member_pictures_at + index);
    from += rd16(battle_nmi_scratch_6);
    copy_piece(to, from);
    for (u16 piece = 1; piece != PIECES; piece++) {
        if (piece == PIECES - 1 && (rd16(party_in_armour) & 0x00FF) != 0) {
            break;
        }
        to = rd16(battle_nmi_scratch_7) + piece_place[piece];
        from += PIECE_BYTES;
        copy_piece(to, from);
    }
    return 0;
}

/* A pose while the member changes from one picture into another: `border` is the piece,
   0 to 3 from the top, that has rows of both. */
static u16 build_changing_pose(u16 a, u16 border)
{
    u16 index = W(HI(a), rd8(battle_nmi_scratch_9) << 1);
    u16 to, from;

    wr8(battle_nmi_scratch_6, 0);
    wr16(battle_nmi_scratch_9, rd16(member_other_picture_way + index));
    to = rd16(member_pose_block + index);
    wr16(battle_nmi_scratch_7, to);
    from = rd16(member_pictures_at + index);
    from += rd16(battle_nmi_scratch_6);
    for (u16 piece = 0;;) {
        if (piece == border) {
            from = BattleGfxCopyBorderPiece(from, to);
        } else {
            copy_piece(to, from);
            from += PIECE_BYTES;
        }
        piece++;
        if (piece == PIECES) {
            return 0;
        }
        to = rd16(battle_nmi_scratch_7) + piece_place[piece];
    }
}

/*
 * @routine C1:3797 BattleGfxBuildPoseBorder4
 * WHAT IT DOES: Builds the pose of a member who is changing, the border between the two
 * pictures being in the lowest of the four pieces.
 * HOW: The rows above the border come from the member's own tiles, the ones below it from
 * the picture kept at $7F:8000 on; the words at C2:E412 are the way from one to the other.
 * As $61CD counts down the member's own tiles come in from the top.
 * WAITS: no.
 * Entry: $3C the member, $37 the pose, $3A the rows left of the other picture; the high
 * byte of A, always 0, goes into the index. Exit: 0.
 */
u16 BattleGfxBuildPoseBorder4(u16 a)
{
    return build_changing_pose(a, 3);
}

/*
 * @routine C1:37E4 BattleGfxBuildPoseBorder3
 * WHAT IT DOES: The same with the border in the third piece.
 * HOW: The lowest piece is all the other picture's.
 * WAITS: no.
 * Entry: as for BattleGfxBuildPoseBorder4. Exit: the same.
 */
u16 BattleGfxBuildPoseBorder3(u16 a)
{
    return build_changing_pose(a, 2);
}

/*
 * @routine C1:3831 BattleGfxBuildPoseBorder2
 * WHAT IT DOES: The same with the border in the second piece.
 * HOW: The lower two pieces are all the other picture's.
 * WAITS: no.
 * Entry: as for BattleGfxBuildPoseBorder4. Exit: the same.
 */
u16 BattleGfxBuildPoseBorder2(u16 a)
{
    return build_changing_pose(a, 1);
}

/*
 * @routine C1:387E BattleGfxBuildPoseBorder1
 * WHAT IT DOES: The same with the border in the top piece.
 * HOW: The lower three pieces are all the other picture's.
 * WAITS: no.
 * Entry: as for BattleGfxBuildPoseBorder4. Exit: the same.
 */
u16 BattleGfxBuildPoseBorder1(u16 a)
{
    return build_changing_pose(a, 0);
}

/*
 * @routine C1:38CF BattleGfxCopyBorderPiece
 * WHAT IT DOES: Copies two tiles whose upper rows come from one picture and whose lower
 * ones from another.
 * HOW: The low three bits of $3A are the number of rows from the second picture, which
 * lies $3C bytes on from the first.
 * WAITS: no.
 * Entry: X the tiles in the first picture, Y where they go, both in bank $7F.
 * Exit: the second picture's next piece.
 */
u16 BattleGfxCopyBorderPiece(u16 x, u16 y)
{
    u16 from = x;
    u16 to = y;

    wr16(battle_nmi_scratch_8, rd16(battle_nmi_scratch_8) & 7);
    wr16(battle_nmi_scratch_10, 8 - rd16(battle_nmi_scratch_8));
    do {
        copy_dot_row(to, from);
        from += 2;
        to += 2;
    } while (dec16(battle_nmi_scratch_10) != 0);

    if (rd16(battle_nmi_scratch_8) != 0) {
        from += rd16(battle_nmi_scratch_9);
        do {
            copy_dot_row(to, from);
            from += 2;
            to += 2;
        } while (dec16(battle_nmi_scratch_8) != 0);
    }
    return (u16)(x + rd16(battle_nmi_scratch_9) + PIECE_BYTES);
}

/* Mirrors eight dots left to right. The result passes through $10. */
static void mirror_dots(u32 at)
{
    u8 dots = rd8(at);

    for (u16 bit = 0; bit != 8; bit++) {
        wr8(display_scratch_1, (u8)(rd8(display_scratch_1) >> 1 | (dots & 0x80)));
        dots <<= 1;
    }
    wr8(at, rd8(display_scratch_1));
}

/*
 * @routine C1:3D40 BattleGfxLoadLook
 * WHAT IT DOES: Loads the tiles and the colours of one look for a party member.
 * HOW: The looks' tiles start at the 24-bit pointers at C2:CE43. The 256 words at C2:C745
 * are the offsets of the 8 tiles of each of 32 poses, $FFFF for an empty one. The lower
 * two tiles of poses 3 and $10 are the only ones needed mirrored, so they are turned
 * about here. The table at C2:CE2B gives the look its colours, 12 for each set at
 * ED:6300; character 1 in look $0E gets set 0 instead while bit 3 of $1EA0 is set. Last,
 * the member's $61C4 is changed so that his pose is built anew.
 * WAITS: no.
 * Entry: the look in the low byte of A, $FF for nobody; the high byte, always 0, goes
 * into the indexes; X where in bank $7F the tiles go; $10 the member.
 * Exit: A as it came for nobody, else the last byte of colour.
 */
u16 BattleGfxLoadLook(u16 a, u16 x)
{
    enum {
        NOBODY = 0xFF,
        ALL_TILES = 32 * 8,
        TILE_WORDS = 16,
        NO_TILE = 0xFFFF,
        SPECIAL_LOOK = 0x0E,
        SPECIAL_CHARACTER = 1
    };
    u16 look = a;
    u16 to, from, index, slot, first_slot;
    u8 member, set, v;

    if (LO(a) == NOBODY) {
        return a;
    }
    wr8(display_scratch_3, LO(look));
    wr16(display_scratch_7, x);
    member = rd8(display_scratch_1);
    wr16(display_scratch_6, rd16(display_scratch_7));
    v = (u8)(rd8(display_scratch_3) << 1);
    v += rd8(display_scratch_3);
    index = W(HI(a), v);
    wr8(display_scratch_4, 0xC2);
    wr8(display_scratch_2, rd8(look_tiles + 2 + index));
    wr16(display_scratch_1, rd16(look_tiles + index));
    wr16(display_scratch_3, VER(0xC745, 0xC6E7));
    to = rd16(display_scratch_6);
    wr16(display_scratch_6, ALL_TILES);
    do {
        wr16(display_scratch_5, TILE_WORDS);
        from = rd16(rd24(display_scratch_3));
        if (from == NO_TILE) {
            do {
                wr16(picture_ram + to, 0);
                to += 2;
            } while (dec16(display_scratch_5) != 0);
        } else {
            do {
                wr16(picture_ram + to, rd16(rd24(display_scratch_1) + from));
                to += 2;
                from += 2;
            } while (dec16(display_scratch_5) != 0);
        }
        inc16(display_scratch_3);
        inc16(display_scratch_3);
    } while (dec16(display_scratch_6) != 0);

    to = rd16(display_scratch_7);
    wr8(display_scratch_2, PIECE_BYTES);
    do {
        mirror_dots(picture_ram + 960 + to);
        mirror_dots(picture_ram + 4288 + to);
        to++;
    } while (dec8(display_scratch_2) != 0);

    slot = (u8)(member << 5);
    if (rd8(party_display_records + slot) == SPECIAL_LOOK && rd8(member_character + slot) == SPECIAL_CHARACTER
        && (rd8(event_flags + 32) & 0x08) != 0) {
        set = 0;
    } else {
        set = rd8(look_colour_set + look);
    }
    from = (u16)(set << 5);
    first_slot = slot;
    wr8(display_scratch_1, COLOUR_BYTES);
    do {
        v = rd8(look_colours + from);
        wr8(member_colours_plain + slot, v);
        from++;
        slot++;
    } while (dec8(display_scratch_1) != 0);
    inc8(member_pose_built + first_slot);
    return v;
}

/*
 * @routine C1:3E4A BattleGfxLoadSharedSpriteColours
 * WHAT IT DOES: Loads the last four colours of the party's four sprite palettes, which
 * are not the members' own.
 * HOW: Eight bytes for each from C2:C689 on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxLoadSharedSpriteColours(void)
{
    for (u16 i = 0; i != 8; i++) {
        wr8(member_palettes + 24 + i, rd8(party_shared_colours + i));
        wr8(member_palettes + 56 + i, rd8(party_shared_colours + 8 + i));
        wr8(member_palettes + 88 + i, rd8(party_shared_colours + 16 + i));
        wr8(member_palettes + 120 + i, rd8(party_shared_colours + 24 + i));
    }
}
