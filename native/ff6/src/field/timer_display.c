/* The countdown shown on the map: its digits and their tiles. */
#include "data/field_frame_tables.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

/* The digits' tiles among the sprites': each is the upper left quarter of a sprite of 16 by 16 dots, so they stand two
   apart, with a row left empty under them. */
enum { TILES_A_ROW = 16, DIGITS_A_ROW = 8 };

static u16 digit_tile(unsigned digit)
{
    return (u16)(SPRITE_TILES_TIMER + digit / DIGITS_A_ROW * 2 * TILES_A_ROW + digit % DIGITS_A_ROW * 2);
}

/*
 * @routine C0:6A04 FieldTimerDraw
 * WHAT IT DOES: Shows the first timer as minutes and seconds at the lower right of the screen, if it is one that is
 * shown.
 */
void FieldTimerDraw(void)
{
    enum { FRAMES_A_SECOND = 60, ROW = 204, FIRST_COLUMN = 200, FIRST_PLACE = 3, IN_FRONT = 3 };
    /* The places of the sprites: the four digits', then the colon's. */
    enum { SIGNS = 5, PLACE_OF_COLON = FIRST_PLACE + 4 };
    unsigned seconds = game.timers[0].frames / FRAMES_A_SECOND;
    const struct { unsigned sign; u8 place; } signs[SIGNS] = {
        { seconds / 600, FIRST_PLACE },
        { seconds / 60 % 10, FIRST_PLACE + 1 },
        { TIMER_COLON, PLACE_OF_COLON },
        { seconds / 10 % 6, FIRST_PLACE + 2 },
        { seconds % 10, FIRST_PLACE + 3 }
    };

    if (!(game.timers[0].flags & TIMER_ON_MAP)) {
        return;
    }
    for (unsigned i = 0; i < SIGNS; i++) {
        field_sprites[signs[i].place] = (Sprite){
            .x = (s16)(FIRST_COLUMN + 8 * i), .y = ROW, .tile = digit_tile(signs[i].sign),
            .priority = IN_FRONT, .shown = true
        };
    }
}

/*
 * @routine C0:6ADB FieldTimerLoadDigits
 * WHAT IT DOES: Puts the tiles of the timer's digits and colon among the sprites' tiles, on maps that ask for them.
 * What else is in their four rows goes.
 */
void FieldTimerLoadDigits(void)
{
    enum { ROWS = 4 };

    if (!map_properties.timer_digits) {
        return;
    }
    tiles_clear(&field_sprite_tiles, SPRITE_TILES_TIMER, ROWS * TILES_A_ROW);
    for (unsigned sign = 0; sign < TIMER_ART_TILES; sign++) {
        tiles_write(&field_sprite_tiles, digit_tile(sign), &timer_digits[sign], 1);
    }
}
