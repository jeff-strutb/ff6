/* armour_drawing.c: the Magitek armour under a member. */
#include "btlgfx/btlgfx_party.h"

enum { ARMOUR_SIDE = 4, NO_TILES_ASKED = 0xFF };

static u8 armour_dip[MEMBERS];          /* $64D0: 1 while the rider sits a dot lower */
static u8 tiles_member, tiles_picture;  /* $7BAF: whose tiles the next frame brings, NO_TILES_ASKED for nobody's */

/* The picture of his armour now: the way it moves and the step of the walk, which changes every four frames, every
   eight while the battle is held. */
static u8 armour_picture(u8 member)
{
    u16 step = battle_frames >> (battle_held ? 3 : 2);

    return armour_steps[member_figures[member].armour_walk][step % 4];
}

/*
 * @routine C1:329C BattleGfxDrawArmour
 * @routine C1:3268 BattleGfxStepArmour
 * @routine C1:31EC BattleGfxAskArmourTiles
 * WHAT IT DOES: Draws the armour behind the member whose figure was drawn last. The rider goes down by a dot at some
 * steps.
 * HOW: The members take turns, one in each frame: he whose turn it is gets the picture of the step and the rider's
 * height for it, which is a dot lower in every picture but the first.
 */
void BattleGfxDrawArmour(u8 member, Sprite *rider)
{
    const MemberFigure *figure = &member_figures[member];
    const SpritePart *part = &armour_sprites[member];
    bool his_turn = battle_frames % MEMBERS == member;

    if (his_turn) {
        armour_dip[member] = armour_picture(member) != 0;
    }
    rider[0].y += armour_dip[member];
    rider[1].y += armour_dip[member];
    *battle_sprites_take(1) = (Sprite){
        .x = (s16)(figure->x + figure->leap_x + figure->shift_x + part->x),
        .y = (s16)(figure->y + figure->leap_y + figure->shift_y + part->y),
        .tile = part->tile,
        .palette = spare_sprite_palette,
        .priority = figure->priority,
        .hflip = member_drawn_mirrored(figure),
        .vflip = figure->upside_down,
        .large = true,
        .shown = true
    };
    if (his_turn) {
        tiles_member = member;
        tiles_picture = armour_picture(member);
    }
}

/* Whether the coming frame has tiles of an armour to show. */
bool armour_tiles_asked(void)
{
    return tiles_member != NO_TILES_ASKED;
}

/* Shows them. */
void armour_tiles_show(void)
{
    enum { TILES_IN_ROW = 16 };

    if (tiles_member == NO_TILES_ASKED) {
        return;
    }
    for (u8 row = 0; row < ARMOUR_SIDE; row++) {
        battle_tiles_write((u16)(TILES_SPRITES + armour_sprites[tiles_member].tile + row * TILES_IN_ROW),
                           armour_pictures[tiles_picture].tiles[row], ARMOUR_SIDE);
    }
    tiles_member = NO_TILES_ASKED;
}

void armour_drawing_start(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        armour_dip[member] = 0;
    }
    tiles_member = NO_TILES_ASKED;
    tiles_picture = 0;
}
