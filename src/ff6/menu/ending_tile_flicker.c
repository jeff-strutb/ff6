/* Tiles of the ending's ground that change every frame. */
#include "ff6.h"

/*
 * The vertical blank sends up to two blocks: $12 the length, $14 the place in video memory, $16 the source,
 * and the same from $19 on. A length of 1 sends one byte, a tile's number in the ground's map.
 */
enum { ONE_BYTE = 1, WORK_RAM = 0x7E };

/*
 * @routine C3:D0A8 EndingFlickerPairTask
 * WHAT IT DOES: The task that changes two tiles of the ground every frame in the receding scene.
 * HOW: Two tile numbers for odd frames and two for even ones.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingFlickerPairTask(void)
{
    if (rd8(menu_blank_count) & 1) {
        wr8(menu_list_scroll_table, 0x51);
        wr8(menu_list_scroll_table + 1, 0x4F);
    } else {
        wr8(menu_list_scroll_table, 0x59);
        wr8(menu_list_scroll_table + 1, 0x5A);
    }
    EndingFlickerPairSend();
    return true;
}

/*
 * @routine C3:D0D0 EndingFlickerPairSend
 * WHAT IT DOES: Asks for the two tile numbers to be sent in the vertical blank.
 * HOW: The byte at $9849 goes to $0283 in video memory, the one at $984A to $0206.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingFlickerPairSend(void)
{
    wr16(menu_send_first_to, 0x0283);
    wr16(menu_send_first_from, PTR(menu_list_scroll_table));
    wr16(menu_send_second_to, 0x0206);
    wr16(menu_send_second_from, PTR(menu_list_scroll_table + 1));
    wr8(menu_send_first_from + 2, WORK_RAM);
    wr8(menu_send_second_from + 2, WORK_RAM);
    wr16(menu_send_first_size, ONE_BYTE);
    wr16(menu_send_second_size, ONE_BYTE);
}

/*
 * @routine C3:D0F2 EndingFlickerTask
 * WHAT IT DOES: The task that changes one tile of the ground every frame in the producer's scene.
 * HOW: One tile number for odd frames and one for even ones.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingFlickerTask(void)
{
    if (rd8(menu_blank_count) & 1) {
        wr8(menu_list_scroll_table, 0x58);
    } else {
        wr8(menu_list_scroll_table, 0x34);
    }
    EndingFlickerSend();
    return true;
}

/*
 * @routine C3:D10E EndingFlickerSend
 * WHAT IT DOES: Asks for the tile number to be sent in the vertical blank.
 * HOW: The byte at $9849 goes to $0892 in video memory.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingFlickerSend(void)
{
    wr16(menu_send_first_to, 0x0892);
    wr16(menu_send_first_from, PTR(menu_list_scroll_table));
    wr8(menu_send_first_from + 2, WORK_RAM);
    wr16(menu_send_first_size, ONE_BYTE);
}
