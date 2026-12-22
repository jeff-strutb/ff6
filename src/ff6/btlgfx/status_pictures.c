/* The party members' figures, poses and signs as their status changes them. */
#include "ff6.h"

/* Status bytes of a member's record: now at $2EBD on, and as shown at $2EC1 on. */
enum {
    DARK = 0x01,          /* first byte, $2EBD */
    POISON = 0x04,
    VANISH = 0x10,
    IMP = 0x20,
    WOUND = 0x80,
    NEAR_FATAL = 0x02,    /* second byte, $2EBE */
    MUTE = 0x08,
    BERSERK = 0x10,
    MUDDLED = 0x20,
    SLEEP = 0x80,
    RAGE = 0x01,          /* fourth byte, $2EC0 */
    MORPH = 0x08,
    CHANT = 0x10          /* a spell on its way */
};

enum { PICTURE_IMP = 0x0F, PICTURE_MORPH = 0x12 };

/* Which of the signs over a member's head his status asks for. */
static u8 sign_for_status(u16 record)
{
    u8 second = rd8(party_display_records + 16 + record);

    wr8(display_scratch_1, second);
    if ((second & SLEEP) != 0) {
        return 6;
    }
    if ((second & MUDDLED) != 0) {
        return 2;
    }
    if ((second & BERSERK) != 0) {
        return 4;
    }
    if ((rd8(party_display_records + 18 + record) & RAGE) != 0) {
        return 4;
    }
    if ((rd8(member_roulette_barred + record) & POISON) != 0) {
        return 1;
    }
    if ((rd8(member_roulette_barred + record) & DARK) != 0) {
        return 3;
    }
    if ((rd8(display_scratch_1) & MUTE) != 0) {
        return 5;
    }
    return 0;
}

/*
 * @routine C1:2F21 BattleGfxPickStatusSign
 * WHAT IT DOES: Picks the sign over a member's head: 6 asleep, 2 muddled, 4 berserk or
 * raging, 1 poisoned, 3 dark, 5 mute, 0 none.
 * HOW: The first one found in that order counts.
 * WAITS: no.
 * Entry: x = the member's record. Exit: the sign at $61CF of the record.
 */
void BattleGfxPickStatusSign(u16 x)
{
    wr8(member_status_sign + x, sign_for_status(x));
}

/*
 * @routine C1:2F72 BattleGfxShowStatusPictureFar
 * WHAT IT DOES: BattleGfxShowStatusPicture for calls from other banks.
 * HOW: Calls it.
 * WAITS: no.
 * Entry: a = high byte always 0. Exit: as there.
 */
u16 BattleGfxShowStatusPictureFar(u16 a)
{
    return BattleGfxShowStatusPicture(a);
}

/* The picture a status puts in place of the member's own, 0 for none. Nobody is changed
   while bit 0 of $2F4B is set. */
static u8 picture_for_status(u16 record)
{
    if ((rd8(battle_song_options) & 1) != 0) {
        return 0;
    }
    if ((rd8(party_display_records + 18 + record) & MORPH) != 0) {
        return PICTURE_MORPH;
    }
    if ((rd8(member_roulette_barred + record) & IMP) != 0) {
        return PICTURE_IMP;
    }
    return 0;
}

static bool is_vanished(u16 record)
{
    if ((rd8(battle_song_options) & 1) != 0) {
        return false;
    }
    return (rd8(member_roulette_barred + record) & VANISH) != 0;
}

/* Unpacks another picture for a member; it comes out whole, not as an outline. */
static void change_picture(u16 a, u16 member, u8 picture)
{
    wr8(member_look_shown + member, picture);
    BattleGfxUnpackMemberPicture(W(HI(a), picture), LO(member));
    wr8(member_outlined + member, 0);
}

/*
 * @routine C1:2F76 BattleGfxShowStatusPicture
 * WHAT IT DOES: Brings one party member's figure in line with his status, one member a
 * call in turn: the picture of the imp or of the morphed form, the outline alone when
 * he has vanished, his pose and the sign over his head.
 * HOW: Nothing while an earlier change of his is under way, by $61CD. The picture is
 * unpacked only when it is another than the one at $7B6C. Vanishing and coming back
 * are changes that take a while: the old picture is copied aside, the new one made, and
 * $61CD set to $1E; only one member may be in such a change, which $7B6A says. Last,
 * the status now becomes the status shown. $61CE keeps the figure from being redrawn
 * meanwhile.
 * WAITS: no.
 * Entry: a = high byte always 0. Exit: 0, or the countdown when it was not 0.
 */
u16 BattleGfxShowStatusPicture(u16 a)
{
    u16 member = W(HI(a), rd8(status_picture_turn) & 3);
    u16 record = W(HI(a), LO(member) << 5);
    u8 left = rd8(member_change_count + record);
    u8 picture;
    bool vanished, outlined;

    if (left != 0) {
        inc8(status_picture_turn);
        return W(HI(a), left);
    }
    wr8(member_picture_held + record, 1);

    picture = picture_for_status(record);
    if (picture != 0) {
        if (rd8(member_look_shown + member) != picture) {
            change_picture(a, member, picture);
            a = 0;
        }
    } else {
        picture = rd8(member_look_shown + member);
        if (picture != rd8(party_display_records + record)) {
            change_picture(a, member, rd8(party_display_records + record));
            a = 0;
        }
    }

    vanished = is_vanished(record);
    outlined = rd8(member_outlined + member) != 0;
    if (vanished != outlined && rd8(member_change_busy) == 0) {
        inc8(member_change_busy);
        a = BattleGfxKeepOldPicture(a);
        if (vanished) {
            BattleGfxOutlinePicture(a);
            wr8(member_outlined + member, 1);
        } else {
            BattleGfxUnpackMemberPicture(W(HI(a), rd8(member_look_shown + member)), LO(member));
            wr8(member_outlined + member, 0);
        }
        wr8(member_change_count + record, 0x1E);
    }

    wr8(member_picture_held + record, 0);
    BattleGfxPickStatusPose(record);
    BattleGfxPickStatusSign(record);
    wr16(party_display_records + 19 + record, rd16(member_roulette_barred + record));
    wr16(party_display_records + 21 + record, rd16(party_display_records + 17 + record));
    inc8(status_picture_turn);
    return 0;
}

/* Where in bank $7F the pictures of the member are whose turn it is. */
static u16 pictures_of_member(u16 a)
{
    return rd16(member_pictures_at + W(HI(a), (rd8(status_picture_turn) & 3) << 1));
}

/*
 * @routine C1:304D BattleGfxKeepOldPicture
 * WHAT IT DOES: Copies a member's 8 KB of pictures aside to $7F:8000, for the change from
 * the old to the new.
 * HOW: A block move inside bank $7F.
 * WAITS: no.
 * Entry: a = high byte always 0. Exit: 0.
 */
u16 BattleGfxKeepOldPicture(u16 a)
{
    move_up(0x7F8000, AT(0x7F, pictures_of_member(a)), 0x2000);
    return 0;
}

/* The pose for a status, 0 for none. */
static u8 pose_for_status(void)
{
    enum { LIES = 0x01, CASTS = 0x09, KNEELS = 0x0A, IS_MUDDLED = 0x25 };
    u8 second;

    if ((rd8(display_scratch_1) & WOUND) != 0) {
        return LIES;
    }
    second = rd8(display_scratch_1 + 1);
    if ((second & SLEEP) != 0) {
        return KNEELS;
    }
    if ((second & MUDDLED) != 0) {
        return IS_MUDDLED;
    }
    if ((rd8(display_scratch_2 + 1) & CHANT) != 0) {
        return CASTS;
    }
    if ((rd8(display_scratch_1) & POISON) != 0) {
        return KNEELS;
    }
    if ((rd8(display_scratch_1 + 1) & NEAR_FATAL) != 0) {
        return KNEELS;
    }
    return 0;
}

/*
 * @routine C1:306E BattleGfxPickStatusPose
 * WHAT IT DOES: Picks the pose a member stands in when he does nothing.
 * HOW: The first of these found counts: wounded, asleep, muddled, casting, poisoned,
 * near fatal. Otherwise the pose at $61BB of his record, or 6 if that is 0.
 * WAITS: no.
 * Entry: x = the member's record. Exit: the pose at $61BF of the record.
 */
void BattleGfxPickStatusPose(u16 x)
{
    enum { STANDS = 0x06 };
    u8 pose;

    wr16(display_scratch_1, rd16(member_roulette_barred + x));
    wr16(display_scratch_2, rd16(party_display_records + 17 + x));
    pose = pose_for_status();
    if (pose == 0) {
        pose = rd8(member_act_pose + x);
        if (pose == 0) {
            pose = STANDS;
        }
    }
    wr8(member_usual_pose_row + x, pose);
}

/* Leaves of 256 tiles in bank $7F only the dots of colour 1, which are the outline: a dot
   stays where the first bit plane has it and none of the other three does. */
static void keep_outline(u16 at)
{
    for (u16 tile = 0x100; tile != 0; tile--) {
        wr8(display_scratch_4, 8);
        do {
            u8 others = rd8(picture_ram + 1 + at);

            others |= rd8(picture_ram + 16 + at);
            others |= rd8(picture_ram + 17 + at);
            wr8(picture_ram + at, (u8)~others & rd8(picture_ram + at));
            wr8(picture_ram + 1 + at, 0);
            wr8(picture_ram + 16 + at, 0);
            wr8(picture_ram + 17 + at, 0);
            at += 2;
        } while (dec8(display_scratch_4) != 0);
        at += 0x10;
    }
}

/*
 * @routine C1:30C0 BattleGfxOutlineKeptPicture
 * WHAT IT DOES: Leaves only the outline of the pictures kept at $7F:8000. Nothing calls it.
 * HOW: What BattleGfxOutlinePicture does, at a fixed place.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxOutlineKeptPicture(void)
{
    keep_outline(0x8000);
}

/*
 * @routine C1:3103 BattleGfxOutlinePicture
 * WHAT IT DOES: Leaves only the outline of a member's pictures, for one who has vanished.
 * HOW: Goes through his 256 tiles, eight lines each, with a counter at $16.
 * WAITS: no.
 * Entry: a = high byte always 0. Exit: nothing.
 */
void BattleGfxOutlinePicture(u16 a)
{
    keep_outline(pictures_of_member(a));
}

/*
 * @routine C1:3154 BattleGfxUnpackMemberPicture
 * WHAT IT DOES: Unpacks a character's pictures to the place of the member whose turn it is.
 * HOW: Hands number, member and place to the unpacker.
 * WAITS: no.
 * Entry: a = number of the picture, y = the member. Exit: nothing.
 */
void BattleGfxUnpackMemberPicture(u16 a, u8 y)
{
    u16 at;

    wr8(display_scratch_1, y);
    at = pictures_of_member(a);
    (void)BattleGfxLoadLook(LO(a), at);
}
