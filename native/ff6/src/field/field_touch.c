/* field_touch.c: what the touch controls have to know of the field (input/touch_game.h). */
#include "field/field.h"
#include "field/field_events.h"
#include "field/field_map.h"
#include "field/field_objects.h"

static TouchFigure figure_of(const Object *object)
{
    if (object == NULL || object_is_special(object)) {
        return (TouchFigure){ 0 };
    }
    return (TouchFigure){ .there = true, .pictures = object->pictures, .colours = object->palette, .pose = object->pose };
}

/* The prompt for what stands before the party. It is over the head of a person, and over a chest; when the leader looks
   down it hangs below, so that it does not cover him. */
static void find_prompt(TouchGame *now)
{
    enum { TILE_SIDE = 16, HEAD_ABOVE = 16, FEET_BELOW = 8, GAP = 2 };
    const Object *leader = leader_object(), *person = field_person_ahead();
    bool down = leader->facing == FACING_DOWN;
    int above = HEAD_ABOVE, below = FEET_BELOW;
    s16 x, y;

    if (person != NULL) {
        now->spots |= SPOT_BIT(SPOT_TALK);
        now->faced = figure_of(person);
        object_in_picture(person, &x, &y);
    } else if (field_chest_ahead()) {
        TileStep step = direction_steps[DIRECTION_UP + leader->facing];

        now->spots |= SPOT_BIT(SPOT_OPEN);
        object_in_picture(leader, &x, &y);
        x += (s16)(step.x * TILE_SIDE);
        y += (s16)(step.y * TILE_SIDE);
        above = leader->facing == FACING_UP ? 0 : HEAD_ABOVE;       /* at the side it is above his head too */
        below = TILE_SIDE;
    } else {
        return;
    }
    now->prompt = (TouchPrompt){
        .x = (s16)(x + TILE_SIDE / 2), .y = (s16)(down ? y + below + GAP : y - above - GAP), .hangs = down
    };
}

TouchGame FieldTouchGame(void)
{
    TouchGame now = { .layout = TOUCH_WALK, .spots = SPOT_BIT(SPOT_HAND), .party = game.party,
                      .leader = figure_of(leader_object()) };

    if (event_running() && dialog_state != DIALOG_NONE) {
        bool choice = choice_count >= 2;

        return (TouchGame){
            .layout = TOUCH_TALK, .choice = choice,
            .spots = !choice && dialog_key_wait != DIALOG_KEY_NONE ? SPOT_BIT(SPOT_NEXT) : 0
        };
    }
    /* Many tiles run a script for a moment whenever somebody stands on them. */
    if (event_running() || leader_object()->movement.mover != MOVED_BY_PLAYER) {
        return (TouchGame){ .layout = TOUCH_WATCH, .may_pass = true };
    }
    if (field_may_dash()) {
        now.spots |= SPOT_BIT(SPOT_DASH);
    }
    if (!event_flag(FLAG_NO_MENU)) {
        now.spots |= SPOT_BIT(SPOT_MENU);
        if (event_flag(FLAG_SAVING_ALLOWED)) {
            now.spots |= SPOT_BIT(SPOT_SAVE);
        }
    }
    if (event_flag(FLAG_PARTIES_CAN_SWITCH)) {
        now.spots |= SPOT_BIT(SPOT_PARTY);
        now.next_leader = figure_of(field_next_leader());
    }
    find_prompt(&now);
    return now;
}
