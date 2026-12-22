/* btlgfx_windows_tables.c: the sections of btlgfx_windows_tables.h. */
#include "data/btlgfx_windows_tables.h"

const u8 (*lore_names)[VER(10, 8)];
const u8 (*magitek_names)[VER(10, 8)];
const u8 (*enemy_attack_names)[VER(10, 8)];
BlockSet battle_messages;
BlockSet enemy_texts;
BlockSet scene_texts;
const u8 *message_frames;
const Tile (*window_look_tiles)[WINDOW_LOOK_TILES];
const Tile *window_sign_tiles;
const Tile *window_letter_tiles;
const u16 *letter_colours;
const u16 *text_block_colours;
const ScrollMotion *scroll_motions;

void data_bind_btlgfx_windows(void)
{
    DATA_BIND(lore_names, "lore_names", LORE_NAMES);
    DATA_BIND(magitek_names, "magitek_names", MAGITEK_NAMES);
    DATA_BIND(enemy_attack_names, "enemy_attack_names", ENEMY_ATTACK_NAMES);
    battle_messages = data_blocks("battle_messages", MESSAGES);
    enemy_texts = data_blocks("enemy_texts", MESSAGES);
    scene_texts = data_blocks("scene_texts", MESSAGES);
    DATA_BIND(message_frames, "message_frames", 8);
    DATA_BIND(window_look_tiles, "window_look_tiles", WINDOW_LOOKS);
    DATA_BIND(window_sign_tiles, "window_sign_tiles", WINDOW_SIGN_TILES);
    DATA_BIND(window_letter_tiles, "window_letter_tiles", WINDOW_LETTERS);
    DATA_BIND(letter_colours, "letter_colours", 16);
    DATA_BIND(text_block_colours, "text_block_colours", 12);
    DATA_BIND(scroll_motions, "scroll_motions", SCROLL_MOTIONS);
}
