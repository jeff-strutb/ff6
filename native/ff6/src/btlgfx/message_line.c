/* message_line.c: the line at the top of the battle screen that names an attack or shows a message. */
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_targets.h"
#include "btlgfx/btlgfx_windows.h"

enum { MESSAGE_PALETTE = 4 };

/*
 * @routine C1:997D BattleGfxMessageMapNumbered
 * WHAT IT DOES: Lays out the message line's map so that a text drawn into the first letters of layer 3 is shown there,
 * then sends the map. The Japanese line is two columns shorter.
 */
Flow BattleGfxMessageMapNumbered(void)
{
    enum { LAYING_OUT, SENDING };
    const int FIRST_COLUMN = VER(2, 3);
    const int COLUMNS = VER(28, 26);
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case LAYING_OUT:
        BattleGfxClearMessageMap();
        for (u8 tile = 0; tile < MESSAGE_ROWS * COLUMNS; tile++) {
            message_map[tile % MESSAGE_ROWS][FIRST_COLUMN + tile / MESSAGE_ROWS] = (Cell){
                .tile = tile, .palette = MESSAGE_PALETTE, .priority = 1
            };
        }
        step->at = SENDING;
        // fall through
    case SENDING:
        if (BattleGfxMessageMapSend() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:9999 BattleGfxMessageMapSend
 * WHAT IT DOES: Sends the message line's map to layer 3 and sets its colours.
 */
Flow BattleGfxMessageMapSend(void)
{
    enum { ROW_ON_SCREEN = 2 };

    (void)FLOW_ENTER_PLAIN();
    if (BattleGfxSendCells(&battle_map_3, 0, PICTURE_ROWS + ROW_ON_SCREEN, MESSAGE_COLUMNS, MESSAGE_ROWS,
                           &message_map[0][0]) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    BattleGfxMessageColours();
    return flow_done();
}

/*
 * @routine C1:99A9 BattleGfxMessageColours
 * WHAT IT DOES: Sets the colours of the messages' palette: black, red, and the text colour the player chose; then greys
 * them when the battle is shown in grey.
 */
void BattleGfxMessageColours(void)
{
    enum { BLACK = 0, RED = 0x001F, COLOURS_TO_A_PALETTE = 4 };
    u16 *colours = &battle_colours[COLOURS_LETTERS + COLOURS_TO_A_PALETTE * MESSAGE_PALETTE];

    colours[1] = BLACK;
    colours[2] = RED;
    colours[3] = game.settings.text_colour;
    BattleGfxGreyLayer3Colours();
}
