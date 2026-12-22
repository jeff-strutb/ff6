/* Saved games: writing, reading and checking the three places in the cartridge's own RAM. */
#include "ff6.h"

/* A saved game is work RAM $1600 to $1FFF as it stands; its last word is the sum of the rest. */
enum { GAME_BYTES = 0x0A00, SUMMED_BYTES = 0x09FE, TIMER_BYTES = 0x18 };

/*
 * @routine C3:14FE MenuReloadLastSave
 * WHAT IT DOES: Brings back the game that was last saved or loaded, for going on after a defeat.
 * HOW: $021F is its number, 0 for none. The game counts only if its sum is right; then the event
 * timers are set from it. $0205 is 0 when a game is there and $FF when not. A game that
 * fails the test has by then been copied over the present one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuReloadLastSave(void)
{
    enum { FOUND = 0x00, NO_GAME = 0xFF };
    u8 place = rd8(last_saved_place);

    if (place != 0) {
        MenuReadGame(place);
        MenuSumGame();
        if (!MenuCheckGameSum().z) {
            MenuTimersFromSave();
            wr8(menu_answer, FOUND);
            return;
        }
    }
    wr8(menu_answer, NO_GAME);
}

#if !JP
/*
 * @routine C3:151D MenuSaveGameMasked
 * WHAT IT DOES: Saves the game, after making sure that the place's number is no more than 3.
 * HOW: Drops the upper bits and runs on into the saving.
 * WAITS: no.
 * Entry: the number of the place. Exit: nothing.
 */
void MenuSaveGameMasked(u8 a)
{
    MenuSaveGame(a & 0x03);
}
#endif

/*
 * @routine C3:151F MenuSaveGame
 * WHAT IT DOES: Saves the game in one of the three places.
 * HOW: Notes the place in cartridge RAM and at $0224, so that the cursor stands there next time.
 * The play time and the event timers are put into the saved part first, then its sum, then
 * all of it is copied to where the table says. Last the mark that says that the cartridge
 * RAM holds something is written.
 * WAITS: no.
 * Entry: the number of the place, 1 to 3. Exit: nothing.
 */
void MenuSaveGame(u8 a)
{
    u8 place = a;
    u16 to, i;

    wr8(saved_last_place, place);
    wr8(save_cursor_place, place);
    wr16(saved_play_time, rd16(play_time_hours));
    wr8(saved_play_seconds, rd8(play_time_seconds));
    MenuTimersToSave();
    MenuSumGame();
    wr16(saved_game_sum, rd16(menu_scratch_address_1));
    to = rd16(saved_game_offsets + (u8)(place << 1));
    i = rd16(zero_word);
    do {
        wr8(saved_games + to, rd8(character_number + i));
        to++;
        i++;
    } while (i != GAME_BYTES);
    MenuMarkSaveMemory();
}

/*
 * @routine C3:1566 MenuReadGame
 * WHAT IT DOES: Copies one saved game over the present one, unchecked.
 * HOW: The place's number finds its start in the table; numbers 0 and 1 are the same place.
 * WAITS: no.
 * Entry: the number of the place. Exit: nothing.
 */
void MenuReadGame(u8 a)
{
    u16 entry = W(rd8(zero_word), a << 1);
    u16 from = rd16(saved_game_offsets + entry);
    u16 i = rd16(zero_word);

    do {
        wr8(character_number + i, rd8(saved_games + from));
        from++;
        i++;
    } while (i != GAME_BYTES);
}

/*
 * @routine C3:1586 MenuTimersToSave
 * WHAT IT DOES: Puts the event timers into the part of memory that is saved.
 * HOW: Copies 24 bytes, four timers of six.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTimersToSave(void)
{
    u16 i;

    for (i = 0; i != TIMER_BYTES; i++) {
        wr8(saved_event_timers + i, rd8(timer_1_flags + i));
    }
}

/*
 * @routine C3:1595 MenuTimersFromSave
 * WHAT IT DOES: Sets the event timers as they were when the game was saved.
 * HOW: Copies the 24 bytes back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTimersFromSave(void)
{
    u16 i;

    for (i = 0; i != TIMER_BYTES; i++) {
        wr8(timer_1_flags + i, rd8(saved_event_timers + i));
    }
}

/*
 * @routine C3:18AC MenuSetGameAside
 * WHAT IT DOES: Puts the present game aside while the saved ones are looked at.
 * HOW: Copies it to $7E:AC8D through the work RAM port, whose bank stays as it was set before.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSetGameAside(void)
{
    u16 i;

    wr16(WMADDL, PTR(menu_work_area));
    i = rd16(zero_word);
    do {
        wr8(WMDATA, rd8(character_number + i));
        i++;
    } while (i != GAME_BYTES);
}

/*
 * @routine C3:18C1 MenuTakeGameBack
 * WHAT IT DOES: Puts the game that was set aside back in its place.
 * HOW: Copies it from $7E:AC8D.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTakeGameBack(void)
{
    u16 i = rd16(zero_word);

    do {
        wr8(character_number + i, rd8(menu_work_area + i));
        i++;
    } while (i != GAME_BYTES);
}

/*
 * @routine C3:19D1 MenuSumGame
 * WHAT IT DOES: Adds up the game's bytes, for the sum that tells a good saved game from a bad one.
 * HOW: A 16-bit sum at $E7 of all bytes but the last two. The loop's compare leaves the carry
 * clear each time round, so none comes in from the sum before.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the sum is at $E7.
 */
void MenuSumGame(void)
{
    u16 i;

    wr8(menu_scratch_address_1, 0);
    wr8(menu_scratch_address_1 + 1, 0);
    i = rd16(zero_word);
    do {
        bool carry = false;
        u8 byte = rd8(character_number + i);
        wr8(menu_scratch_address_1, add8(byte, rd8(menu_scratch_address_1), &carry));
        wr8(menu_scratch_address_1 + 1, add8(0, rd8(menu_scratch_address_1 + 1), &carry));
        i++;
    } while (i != SUMMED_BYTES);
}

/*
 * @routine C3:19EB MenuCheckGameSum
 * WHAT IT DOES: Tells whether the game just read is a good one.
 * HOW: Compares the sum at $E7 with the one saved at the game's end.
 * WAITS: no.
 * Entry: nothing. Exit: the sum, or 0 if they differ; z is set for 0, so a sum of 0 counts as bad.
 */
struct r_y16_z MenuCheckGameSum(void)
{
    u16 sum = rd16(menu_scratch_address_1);

    if (sum != rd16(saved_game_sum)) {
        sum = 0;
    }
    return (struct r_y16_z){sum, sum == 0};
}
