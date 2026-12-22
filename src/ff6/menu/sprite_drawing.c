/* The menu's sprites: a task's picture turned into entries of the sprite list. */
#include "ff6.h"

/*
 * A picture is a count and then four bytes for each sprite: across (bit 7 asks for the large
 * size), down, tile, and colours with the flips. The animation at $EB is a list of three bytes a
 * step: where the picture is and how many frames it stays.
 */

enum { WORK_BANK = 0x7E };

/*
 * @routine C3:1263 MenuSpriteStepFrames
 * WHAT IT DOES: Starts the wait for an animation step: loads how long the present step stays.
 * HOW: The third byte of the step the task is on, from the list at $EB, goes to its counter.
 * The task's number is 8 bits wide here, and so is the sum that finds the byte.
 * WAITS: no.
 * Entry: the task's place in the lists. Exit: the same.
 */
u16 MenuSpriteStepFrames(u8 x)
{
    u8 step = rd8(menu_task_animation_step + x);
    u8 frames_at = (u8)(step + 2);

    wr8(menu_task_step_frames + x, rd8(rd24(menu_scratch_address_2) + frames_at));
    return x;
}

/*
 * @routine C3:1273 MenuSpriteDraw
 * WHAT IT DOES: Puts the picture of a task's present animation step into the sprite list.
 * HOW: The step gives the picture's place in the bank at $35CA. Each of its sprites is worked out at
 * $E0 to $E3 and written at $0E in the list. The 2 bits a sprite has apart, size and the top
 * of its place across, gather at $34 and go to $10, a byte for four sprites; $33 counts them down. With
 * bit 0 of $364A the picture moves with the first layer. $31 is how many sprites are still free;
 * at none the rest is left out.
 * WAITS: no.
 * Entry: the task's place in the lists. Exit: the task.
 */
u16 MenuSpriteDraw(u8 x)
{
    enum { LARGE = 0x80, WITH_LAYER = 0x01 };
    u16 task = x, at;
    u8 step = rd8(menu_task_animation_step + x);
    u8 sprites;

    wr16(menu_scratch_address_1, rd16(rd24(menu_scratch_address_2) + step));
    wr8(menu_scratch_bank_1, rd8(menu_task_animation_bank + x));
    at = rd16(zero_word);
    if (rd8(menu_sprites_left) == 0) {
        return task;
    }
    sprites = rd8(rd24(menu_scratch_address_1) + at);
    wr8(menu_scratch_row, sprites);
    if (sprites == 0) {
        return task;
    }
    at++;
    do {
        u8 across = rd8(rd24(menu_scratch_address_1) + at);
        u8 bits;

        wr8(menu_scratch_byte_1, across);
        if (across & LARGE) {
            u8 place = rd8(menu_sprite_bits_turn);
            u8 size_bit = rd8(other_sprite_large_bits + place);
            bits = rd8(menu_sprite_bits);
            bits = (u8)(size_bit + bits);
            wr8(menu_sprite_bits, bits);
            wr8(AT(WORK_BANK, rd16(menu_sprite_bits_place)), bits);
            task = rd16(menu_task_slot);
        } else {
            bits = rd8(menu_sprite_bits);
            wr8(AT(WORK_BANK, rd16(menu_sprite_bits_place)), bits);
        }
        clear8(menu_scratch_byte_1, LARGE);
        if (rd8(menu_task_look + task) & WITH_LAYER) {
            u16 place, scroll;
            wr8(menu_scratch_byte_2, 0);
            place = rd16(menu_scratch_byte_1);
            scroll = rd16(menu_layer1_across);
            wr16(menu_scratch_byte_1, (u16)(place - scroll));
        }
        at = MenuSpritePiece(task, at);
        if (dec8(menu_sprite_bits_turn) & 0x80) {
            wr8(menu_sprite_bits_turn, 3);
            wr8(menu_sprite_bits, 0);
            inc16(menu_sprite_bits_place);
        }
        {
            u16 place = rd16(menu_scratch_byte_1), look;
            wr16(AT(WORK_BANK, rd16(menu_sprite_place)), place);
            inc16(menu_sprite_place);
            inc16(menu_sprite_place);
            look = rd16(menu_scratch_byte_3);
            wr16(AT(WORK_BANK, rd16(menu_sprite_place)), look);
            inc16(menu_sprite_place);
            inc16(menu_sprite_place);
        }
    } while (dec8(menu_sprites_left) != 0 && dec8(menu_scratch_row) != 0);
    return task;
}

/*
 * @routine C3:12FC MenuSpritePiece
 * WHAT IT DOES: Works out one sprite of a picture: its place on the screen, its tile and its look.
 * HOW: The task's own place is added to the picture's; sums wrap at 256. Bit 1 of $364A
 * turns the sprite sideways, and a palette at $3749 takes the place of the picture's own.
 * WAITS: no.
 * Entry: the task, and the picture's reading place, on the sprite's first byte, which is at $E0
 * already. Exit: the reading place of the next sprite.
 */
u16 MenuSpritePiece(u16 x, u16 y)
{
    enum { SIDEWAYS = 0x02, FLIP_ACROSS = 0x40, NOT_PALETTE = 0xF1 };
    u16 task = x, at = y;
    u8 inside, base, look;

    inside = rd8(menu_scratch_byte_1);
    base = rd8(menu_task_across + task);
    wr8(menu_scratch_byte_1, (u8)(inside + base));
    at++;
    inside = rd8(rd24(menu_scratch_address_1) + at);
    base = rd8(menu_task_down + task);
    wr8(menu_scratch_byte_2, (u8)(inside + base));
    at++;
    wr8(menu_scratch_byte_3, rd8(rd24(menu_scratch_address_1) + at));
    at++;
    if (rd8(menu_task_look + task) & SIDEWAYS) {
        look = rd8(rd24(menu_scratch_address_1) + at) | FLIP_ACROSS;
    } else {
        look = rd8(rd24(menu_scratch_address_1) + at);
    }
    wr8(menu_scratch_byte_4, look);
    if (rd8(menu_task_palette + task) != 0) {
        look = rd8(menu_scratch_byte_4) & NOT_PALETTE;
        look |= rd8(menu_task_palette + task);
        wr8(menu_scratch_byte_4, look);
    }
    at++;
    return at;
}

/*
 * @routine C3:1338 MenuSpritesHideRest
 * WHAT IT DOES: Puts the sprites that no task used this frame below the screen.
 * HOW: From the list's end down, as many as $31 says are left get the place 1 across, 224 down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSpritesHideRest(void)
{
    enum { BELOW_SCREEN = 0xE001, LAST_SPRITE = 0x01FC };
    u16 left = rd16(menu_sprites_left);
    u16 sprite = LAST_SPRITE;

    if (left == 0) {
        return;
    }
    do {
        wr16(sprite_table + sprite, BELOW_SCREEN);
        sprite -= 4;
    } while (--left != 0);
}
