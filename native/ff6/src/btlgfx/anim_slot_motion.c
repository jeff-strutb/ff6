/* anim_slot_motion.c: a slot's picture shaken, swayed, circling and flying past, and a member who circles. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"

/*
 * @routine C1:DCAE BattleGfxAnimShakePicture
 * WHAT IT DOES: Script command: shifts the slot's picture by chance.
 * HOW: The parameters are masks for two random numbers, across and down. Across it goes to the left for a slot that
 * faces the other way.
 */
void BattleGfxAnimShakePicture(void)
{
    s16 across = BattleGfxRandom() & anim_script[0];
    s16 down = BattleGfxRandom() & anim_script[1];

    anim_slot->offset_x = (s16)(anim_slot->facing != 0 ? -across : across);
    anim_slot->offset_y = down;
    anim_script++;
}

/*
 * @routine C1:DCF4 BattleGfxAnimSwirlStep
 * WHAT IT DOES: One step of a picture's turn around its place, on a circle or on an ellipse half as high as it is wide.
 * HOW: Across it is the sine, turned round for a slot that faces the other way; down it is the cosine. Then the first
 * parameter is added to the size, the second to the angle.
 */
static void swirl_step(bool flat)
{
    AnimSlot *slot = anim_slot;
    s8 across = BattleGfxSineTimesByte(slot->orbit_angle, slot->radius);
    u8 height = flat ? slot->radius / 2 : slot->radius;

    slot->offset_x = (s16)(slot->facing != 0 ? -across : across);
    slot->offset_y = BattleGfxSineTimesByte((u8)(slot->orbit_angle + QUARTER_TURN), height);
    slot->radius = (u8)(slot->radius + anim_script[0]);
    slot->orbit_angle = (u8)(slot->orbit_angle + anim_script[1]);
    anim_script++;
}

/*
 * @routine C1:DCEC BattleGfxAnimSwirlFlat
 * WHAT IT DOES: Script command: moves the slot's picture on along a flat ellipse.
 */
void BattleGfxAnimSwirlFlat(void)
{
    swirl_step(true);
}

/*
 * @routine C1:DCF2 BattleGfxAnimSwirl
 * WHAT IT DOES: Script command: moves the slot's picture on along a circle or a spiral.
 */
void BattleGfxAnimSwirl(void)
{
    swirl_step(false);
}

/*
 * @routine C1:E60C BattleGfxAnimCircleMember
 * WHAT IT DOES: Script command: moves the slot's party member on along a flat ellipse around the slot's offset, wider
 * or narrower with each step.
 * HOW: Down the radius counts half. Parameters: what is added to the radius, never below 0; the step of the angle,
 * taken the other way round for a member who looks to the left; and how many bytes of the script to go over once the
 * radius is at its widest.
 */
void BattleGfxAnimCircleMember(void)
{
    AnimSlot *slot = anim_slot;
    MemberFigure *member = BattleGfxSlotActingMember();
    u8 radius = (u8)(slot->circle_radius + anim_script[0]);
    u8 turn = anim_script[1];
    u8 stretch = anim_script[2];

    member->leap_x = (s16)(slot->offset_x
                           + BattleGfxSineTimes((u8)(slot->circle_angle + QUARTER_TURN), slot->circle_radius));
    member->leap_y = (s16)(slot->offset_y + BattleGfxSineTimes(slot->circle_angle, slot->circle_radius / 2));
    anim_script += 2;
    if (radius >= 0x80) {
        radius = 0;
    }
    if (radius >= slot->circle_widest) {
        radius = slot->circle_widest;
        anim_script += stretch;
    }
    slot->circle_radius = radius;
    slot->circle_angle = (u8)(member->facing_right ? slot->circle_angle + turn : slot->circle_angle - turn);
}

/*
 * @routine C1:E6A0 BattleGfxAnimSway
 * WHAT IT DOES: Script command: lets the slot's picture sway about its place; the parameter is twice how far.
 * HOW: Across it is the sine of one angle, down that of a second one, kept in the radius. The first goes on by 4, the
 * second by 6, which makes the path cross itself.
 */
void BattleGfxAnimSway(void)
{
    AnimSlot *slot = anim_slot;

    slot->offset_x = BattleGfxSineTimesByte(slot->orbit_angle, anim_script[0]);
    slot->offset_y = BattleGfxSineTimesByte(slot->radius, anim_script[0]);
    slot->orbit_angle = (u8)(slot->orbit_angle + 4);
    slot->radius = (u8)(slot->radius + 6);
}

/*
 * @routine C1:EA18 BattleGfxAnimFlyThrough
 * WHAT IT DOES: Script command: flies the slot's picture straight to its target and then on past it, a little to one
 * side.
 * HOW: Parameters: the step in dots, and how far the script goes back for the next frame. When the target is reached
 * the picture's place there becomes its base, the way turns a little, and a flight of 240 dots begins. The script goes
 * on after the step at which it is reached, and also whenever 240 dots are gone.
 */
void BattleGfxAnimFlyThrough(void)
{
    enum { FAR_AWAY = 240, TURN = 0x18 };
    AnimSlot *slot = anim_slot;

    BattleGfxAnimPlaceOnFlight();
    slot->distance_gone = (u16)(slot->distance_gone + anim_script[0]);
    if (slot->distance_gone < FAR_AWAY && slot->distance_gone < slot->distance) {
        anim_script_back();
        return;
    }
    if (slot->distance_gone < FAR_AWAY) {
        slot->distance = FAR_AWAY;
        slot->distance_gone = 0;
        slot->x = (s16)(slot->x + slot->offset_x);
        slot->offset_x = 0;
        slot->y = (s16)(slot->y + slot->offset_y);
        slot->offset_y = 0;
        slot->direction = (u8)(slot->direction + TURN);
    }
    anim_script++;
}
