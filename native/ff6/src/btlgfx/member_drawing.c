/* member_drawing.c: one party member: figure, number, sign, reflection, trail and the second picture of Image. */
#include "battle/kefka_figaro.h"
#include "battle/kefkas_side.h"
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_party.h"

Sprite trail_sprites[TRAIL_PLACES][2];
u8 trail_member;
bool trail_on;
u8 trail_frame_mask;
bool party_tiles_held;
u8 members_reflected;

/* Whether there is a figure of his to draw. */
static bool member_to_draw(u8 member)
{
    return (members_in_battle & members_shown & 1u << member) != 0
        && member_looks[member].character != NOBODY
        && (member_figures[member].states & STATE_HIDDEN) == 0;
}

/*
 * @routine C1:2A47 BattleGfxDrawTrail
 * WHAT IT DOES: Draws the images a moving member leaves behind him.
 * HOW: Eight past places of his figure are kept. Every so many frames they move on by one and the figure just drawn
 * goes in front. Each frame shows four of the eight, the odd ones and the even ones in turn.
 */
static void BattleGfxDrawTrail(u8 member, const Sprite *figure)
{
    if (member != trail_member || !trail_on) {
        return;
    }
    if ((battle_frames & trail_frame_mask) == 0) {
        for (u8 place = TRAIL_PLACES - 1; place > 0; place--) {
            trail_sprites[place][0] = trail_sprites[place - 1][0];
            trail_sprites[place][1] = trail_sprites[place - 1][1];
        }
        trail_sprites[0][0] = figure[0];
        trail_sprites[0][1] = figure[1];
    }
    for (u8 place = battle_frames & 1; place < TRAIL_PLACES; place += 2) {
        Sprite *sprites = battle_sprites_take(2);

        sprites[0] = trail_sprites[place][0];
        sprites[1] = trail_sprites[place][1];
    }
}

/*
 * @routine C1:3172 BattleGfxDrawMemberFoot
 * WHAT IT DOES: Draws a member's shadow behind him, sixteen lines below his upper edge. The height he is at in the
 * armour or while he floats is left out: it stays on the ground.
 */
static void BattleGfxDrawMemberFoot(u8 member)
{
    enum { TILE_SHADOW = SPRITE_TILES_MOVING + 12, PALETTE_SHADOW = 6, BELOW = 16 };
    const MemberFigure *figure = &member_figures[member];

    *battle_sprites_take(1) = (Sprite){
        .x = (s16)(figure->x + figure->leap_x + figure->shift_x),
        .y = (s16)(figure->y + figure->leap_y + BELOW),
        .tile = TILE_SHADOW,
        .palette = PALETTE_SHADOW,
        .priority = figure->priority,
        .shown = true
    };
}

/*
 * @routine C1:297C BattleGfxDrawMember
 * @routine C1:2A24 BattleGfxPickMemberPiece
 * WHAT IT DOES: Draws one member with his damage number, the sign over his head, his figure, reflection, trail and
 * shadow; or in the armour, which has a drawing of its own and neither sign nor trail.
 * HOW: While an animation uses the place of the members' tiles only the number is drawn. Which way he looks also says
 * which of the two pictures of the number counting down over him goes into his tiles.
 */
void BattleGfxDrawMember(u8 member)
{
    Sprite *figure;

    if (!member_to_draw(member)) {
        return;
    }
    BattleGfxDrawNumber(member);
    if (party_tiles_held) {
        return;
    }
    if (BattleKefkaUnseen() && (members_turned_round & 1u << member) != 0) {
        BattleGfxVeilMember(BattleGfxPutMemberSprites(member, MEMBER_HIMSELF));
        return;                         /* he casts no shadow */
    }
    if (BattleOfTheArmors() && (members_turned_round & 1u << member) != 0) {
        return;                         /* he sits in a suit of Armor that is drawn as a monster */
    }
    if (member_in_armour(member)) {
        figure = BattleGfxPutMemberSprites(member, MEMBER_HIMSELF);
        countdown_mirrored[member] = member_drawn_mirrored(&member_figures[member]);
        BattleGfxDrawArmour(member, figure);
        return;
    }
    BattleGfxPutMemberExtra(member);
    figure = BattleGfxPutMemberSprites(member, MEMBER_HIMSELF);
    if ((members_reflected & 1u << member) != 0) {
        (void)BattleGfxPutMemberSprites(member, MEMBER_REFLECTION);
    }
    countdown_mirrored[member] = member_drawn_mirrored(&member_figures[member]);
    BattleGfxDrawTrail(member, figure);
    BattleGfxDrawMemberFoot(member);
}

/*
 * @routine C1:2D8F BattleGfxDrawImage
 * WHAT IT DOES: Draws the second picture of a member who has the Image status.
 */
void BattleGfxDrawImage(u8 member)
{
    if (member_to_draw(member) && !party_tiles_held && (member_figures[member].states_shown & STATE_IMAGE) != 0) {
        (void)BattleGfxPutMemberSprites(member, MEMBER_IMAGE);
    }
}

void member_drawing_start(void)
{
    for (u8 place = 0; place < TRAIL_PLACES; place++) {
        trail_sprites[place][0] = (Sprite){ 0 };
        trail_sprites[place][1] = (Sprite){ 0 };
    }
    trail_member = 0;
    trail_on = false;
    trail_frame_mask = 0;
    party_tiles_held = false;
    members_reflected = 0;
    member_veil_start();
}
