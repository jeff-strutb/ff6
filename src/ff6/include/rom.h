/* rom.h: the ROM's tables and data.
   Written by tools/ff6/gen.py; do not edit. */
#ifndef FF6_ROM_H
#define FF6_ROM_H
#define power_on_map                     0xC00004u  /* u16: the first map after power on, with flags above its number */
#define power_on_place                   0xC00006u  /* u8[2]: tile the party stands on when the first map opens, across and down */
#define powers_of_ten_low                0xC0032Eu  /* u16[8]: low words of ten million down to one */
#define powers_of_ten_high               0xC0033Eu  /* u16[8]: high words of ten million down to one */
#define light_window_rows                0xC0067Du  /* u8[16]: four rows of the three window mask registers, one byte unused in each */
#define effect_colour_rows               0xC00D8Du  /* u16[4]: pointers to an unused effect's rows of fixed colour */
#define mosaic_flash_table               0xC00E82u  /* u8[30]: mosaic register's values for the flash, up and down again */
#define shake_masks                      0xC00F45u  /* u8[8]: masks for the earthquake's strength and length */
#define tint_steps                       0xC01143u  /* u8[4]: fade step for each tint speed */
#define layer_size_masks                 0xC0177Au  /* u8[4]: 15, 31, 63 and 127 for the two-bit layer sizes */
#define facing_step_x                    0xC01A6Fu  /* s8[4]: one tile across for up, right, down, left */
#define facing_step_y                    0xC01A73u  /* s8[4]: one tile down for up, right, down, left */
#define window_graphics_offsets          0xC02E98u  /* u16[8]: offset in bank ED of each window style's graphics */
#define window_step_new_rows             0xC0327Au  /* u16[45]: 5 steps of 9 rows: 1 for a row the window reaches at this step */
#define window_step_frame_scroll         0xC032D4u  /* u16[45]: layer 1 scroll pointers of the window at each step */
#define window_step_text_scroll          0xC0332Eu  /* u16[45]: layer 3 scroll pointers of the window at each step */
#define window_step_shape                0xC03388u  /* u16[45]: window shape pointers at each step */
#define window_step_math                 0xC033E2u  /* u16[45]: colour math pointers at each step */
#define window_step_tilemaps             0xC0343Cu  /* u16[45]: tilemap pointers at each step */
#define text_step_tilemaps               0xC03496u  /* u16[45]: tilemap pointers at each step for text over the map */
#define window_step_colour               0xC034F0u  /* u16[45]: fixed colour pointers at each step */
#define window_step_layers               0xC0354Au  /* u16[45]: layers pointers at each step */
#define text_step_layers                 0xC035A4u  /* u16[45]: layers pointers at each step for text over the map */
#define dialog_line_cells                0xC036C1u  /* u8[64]: tiles of one line of dialogue text, top bit set for a blank */
#define window_frame_cells               0xC03701u  /* u8[288]: tiles of the dialogue window's frame, 9 rows of 32 */
#define unused_greys                     0xC03998u  /* u16[8]: eight greys for a table no channel is set to */
#define soft_edge_colours_end_base       0xC03CC6u  /* u8: one below soft_edge_colours, for reading them from the last to the first with a count from 16 down to 1 */
#define soft_edge_colours                0xC03CC7u  /* u8[16]: fixed colours of a soft edge, strong to weak */
#define window_shade_colours             0xC03CD7u  /* u8[200]: fixed colours of the dialogue window at 5 sizes, one a line */
#define window_text_line_scroll          0xC04116u  /* u16[72]: scroll down of the 72 lines of dialogue text */
#define window_text_line_scroll_b        0xC041F2u  /* u16[32]: scroll down of 32 more lines of text */
#define window_squeeze_scroll            0xC04236u  /* u8[128]: scroll down of the frame while the window opens, 56, 40, 24 and 8 lines */
#define wave_table                       0xC04567u  /* s16[64]: sway of 16 lines from any of 16 phases */
#define layer3_wave_table                0xC045E7u  /* s16[32]: sway of 8 lines from any of 8 phases, zeros from the 17th word on */
#define counter_step_x                   0xC04857u  /* s8[4]: columns to the next tile for each facing */
#define counter_step_y                   0xC0485Bu  /* s8[4]: rows to the next tile for each facing */
#define other_facing_step_x              0xC04D0Fu  /* s8[4]: one tile ahead, by facing: across */
#define other_facing_step_y              0xC04D13u  /* s8[4]: one tile ahead, by facing: down */
#define direction_exit_bit               0xC04F10u  /* u8[4]: the bit that lets one leave a tile, by direction */
#define tile_above_step                  0xC04F7Bu  /* u8[9]: by direction, which of the tiles round the leader is above the one ahead */
#define tile_of_step                     0xC04F8Du  /* u8[9]: by direction, which of the tiles round the leader is ahead */
#define portrait_places                  0xC051BAu  /* u16[16]: where each portrait's tiles are in bank ED */
#define portrait_tile_order              0xC051DAu  /* u8[25]: which tile of a packed portrait comes next */
#define portrait_vram_tiles              0xC051F3u  /* u8[25]: where in a square of 5 by 5 each goes */
#define sprite_high_masks                0xC0571Cu  /* u8[16]: masks that clear the ninth bit of x of four sprites */
#define sprite_high_sets                 0xC0572Cu  /* u8[16]: the ninth bit of x of four sprites */
#define vehicle_pictures                 0xC0580Du  /* u8[16]: four pictures to a facing for an object on a vehicle */
#define walk_pictures                    0xC0581Du  /* u8[16]: four pictures to a facing for an object on foot */
#define standing_pictures                0xC0582Du  /* u8[4]: picture of an object standing: up, right, down, left */
#define clock_pictures                   0xC05831u  /* u8[8]: first picture of an object that changes by the clock */
#define jump_curves                      0xC059ADu  /* u8[128]: height of a jump by the frames left: two curves of 64 */
#define tile_slot_tiles                  0xC05B5Bu  /* u8[48]: first tile of each piece of video memory, two bytes to a piece */
#define armor_upper_left_tiles           0xC05EB6u  /* u16[16]: tile and attributes by facing and step */
#define armor_upper_right_tiles          0xC05ED6u  /* u16[16]: tile and attributes by facing and step */
#define armor_lower_left_tiles           0xC05EF6u  /* u16[16]: tile and attributes by facing and step */
#define armor_lower_right_tiles          0xC05F16u  /* u16[16]: tile and attributes by facing and step */
#define raft_upper_left_tiles            0xC0609Au  /* u16[4]: tile and attributes by facing */
#define raft_upper_right_tiles           0xC060A2u  /* u16[4]: tile and attributes by facing */
#define raft_lower_left_tiles            0xC060AAu  /* u16[4]: tile and attributes by facing */
#define raft_lower_right_tiles           0xC060B2u  /* u16[4]: tile and attributes by facing */
#define chocobo_behind_sway_x            0xC061E0u  /* s16[4]: columns the small piece sways by, going up */
#define chocobo_behind_sway_y            0xC061E8u  /* u16[4]: rows of the small piece, going up */
#define chocobo_behind_bob               0xC061F0u  /* u16[4]: rows the rider bobs by, going up */
#define chocobo_behind_sway_tiles        0xC061F8u  /* u16[4]: tile and attributes of the small piece, going up */
#define chocobo_behind_rider_attributes  0xC06201u  /* u8[7]: the rider's attributes, two bytes apart, going up */
#define chocobo_behind_upper_tiles       0xC06208u  /* u16[4]: tile and attributes, going up */
#define chocobo_behind_lower_tiles       0xC06210u  /* u16[4]: tile and attributes, going up */
#define chocobo_front_sway_x             0xC062B9u  /* s16[4]: columns the small piece sways by, going down */
#define chocobo_front_sway_y             0xC062C1u  /* u16[4]: rows of the small piece, going down */
#define chocobo_front_bob                0xC062C9u  /* s16[4]: rows the rider bobs by, going down */
#define chocobo_front_sway_tiles         0xC062D1u  /* u16[4]: tile and attributes of the small piece, going down */
#define chocobo_front_rider_attributes   0xC062DAu  /* u8[7]: the rider's attributes, two bytes apart, going down */
#define chocobo_front_upper_tiles        0xC062E1u  /* u16[4]: tile and attributes, going down */
#define chocobo_front_lower_tiles        0xC062E9u  /* u16[4]: tile and attributes, going down */
#define chocobo_side_bob                 0xC063C5u  /* s16[4]: rows the rider bobs by, going left or right */
#define chocobo_right_upper_right_tiles  0xC063CDu  /* u16[4]: tile and attributes, going right */
#define chocobo_right_upper_left_tiles   0xC063D5u  /* u16[4]: tile and attributes, going right */
#define chocobo_right_lower_right_tiles  0xC063DDu  /* u16[4]: tile and attributes, going right */
#define chocobo_right_lower_left_tiles   0xC063E5u  /* u16[4]: tile and attributes, going right */
#define chocobo_left_upper_left_tiles    0xC064CDu  /* u16[4]: tile and attributes, going left */
#define chocobo_left_upper_right_tiles   0xC064D5u  /* u16[4]: tile and attributes, going left */
#define chocobo_left_lower_left_tiles    0xC064DDu  /* u16[4]: tile and attributes, going left */
#define chocobo_left_lower_right_tiles   0xC064E5u  /* u16[4]: tile and attributes, going left */
#define special_picture_masks            0xC0671Du  /* u8[4]: mask of the picture count, by number of pictures */
#define frame_first_slot                 0xC06777u  /* u8[4]: offset of the first of the six tile slots each of four frames sees to */
#define tile_place_quarters              0xC0693Cu  /* u16[4]: offset of the first video memory place in each of four frames */
#define tile_slot_places                 0xC06944u  /* u16[24]: video memory address of each tile slot */
#define timer_digit_tiles                0xC06AD1u  /* u8[10]: tile of each digit */
#define object_quarter_starts            0xC0730Au  /* u8[4]: where in the object order each of four frames starts */
#define object_command_table             0xC07807u  /* u16[58]: routines of the object script commands $C6 to $FF */
#define direction_step_x                 0xC07D20u  /* s8[5]: tiles across for none, up, right, down, left */
#define direction_step_y                 0xC07D25u  /* s8[5]: tiles down for none, up, right, down, left */
#define object_speed_factors             0xC07ECAu  /* u8[10]: factor of each speed number */
#define direction_share_x                0xC07ED4u  /* u16[16]: share of the speed across for each direction */
#define direction_sign_x                 0xC07EF4u  /* u16[16]: $FFFF where a direction goes left */
#define direction_share_y                0xC07F14u  /* u16[16]: share of the speed down for each direction */
#define direction_sign_y                 0xC07F34u  /* u16[16]: $FFFF where a direction goes up */
#define direction_facing                 0xC07F54u  /* u8[16]: facing for each direction */
#define dialog_clear_places              VER(0xC085F3u, 0xC08528u)  /* u16[8]: video memory places of the eight parts of the dialogue text */
#define choice_cursor_rows               VER(0xC08832u, 0xC08767u)  /* u8[12]: the choice's cursor, one byte to a row */
#define dialog_phrases                   VER(0xC08C7Bu, 0xC08BB0u)  /* u16[24]: addresses of the phrases that dialogue codes $D8 on stand for (Japanese version) */
#define palette_glow_shares              VER(0xC08DF2u, 0xC08D27u)  /* u8[18]: share of its light a glowing colour keeps at each step, in 256ths */
#define tile_anim_sets                   VER(0xC091D5u, 0xC0910Au)  /* u16[21]: where each map set of moving tiles starts in the table after it */
#define tile_anim_table                  VER(0xC091FFu, 0xC09134u)  /* u16[720]: speed and four picture addresses of each group of moving tiles */
#define layer3_anim_sets                 VER(0xC0979Fu, 0xC096D4u)  /* u16[7]: where each of the third layer's moving pictures starts in the table after it */
#define layer3_anim_table                VER(0xC097ADu, 0xC096E2u)  /* u16[60]: speed, size and eight phase places of each moving picture */
#define palette_cycle_table              VER(0xC09825u, 0xC0975Au)  /* u8[120]: two groups of six bytes for each set of moving colours */
#define event_commands                   VER(0xC098C4u, 0xC097F9u)  /* u16[203]: routine of each event command from $35 on */
#define level_change_table               VER(0xC0A228u, 0xC0A15Du)  /* s8[4]: what is added to the average level for a new character */
#define skill_bits_table                 VER(0xC0A22Cu, 0xC0A161u)  /* u8[9]: 0 to 8 low bits set */
#define tint_red_table                   VER(0xC0A76Cu, 0xC0A6A1u)  /* u16[4]: strengths of a palette change for red */
#define tint_blue_table                  VER(0xC0A774u, 0xC0A6A9u)  /* u16[4]: strengths for blue, as in a colour's high byte */
#define tint_green_table                 VER(0xC0A77Cu, 0xC0A6B1u)  /* u16[4]: strengths for green */
#define shade_mask_table                 VER(0xC0AABBu, 0xC0A9F0u)  /* u16[8]: which of red, green and blue are kept */
#define event_hp_amounts                 VER(0xC0AED8u, 0xC0AE0Du)  /* u16[8]: 1 to 128, what a script gives or takes of hit points */
#define event_mp_amounts                 VER(0xC0AF95u, 0xC0AECAu)  /* u16[7]: what a script gives or takes of magic points: all 0 */
#define bit_word_table                   VER(0xC0B4F3u, 0xC0B428u)  /* u16[16]: 1 shifted up 0 to 15 times */
#define bit_table                        VER(0xC0BAFCu, 0xC0BA31u)  /* u8[8]: 1 shifted up 0 to 7 times */
#define bit_clear_table                  VER(0xC0BB04u, 0xC0BA39u)  /* u8[8]: the same turned over, for clearing one bit */
#define world_battle_backgrounds         VER(0xC0C27Fu, 0xC0C1B1u)  /* u8[16]: battle background for each kind of ground, 8 for each world */
#define world_rate_shifts                VER(0xC0C28Fu, 0xC0C1C1u)  /* u8[8]: how many 2-bit fields to pass over for each kind of ground */
#define world_ground_classes             VER(0xC0C297u, 0xC0C1C9u)  /* u8[8]: class of each kind of ground in the encounter tables */
#define world_encounter_rates            VER(0xC0C29Fu, 0xC0C1D1u)  /* u16[16]: danger added by a step: 4 rates for each charm value */
#define map_encounter_rates              VER(0xC0C2BFu, 0xC0C1F1u)  /* u16[16]: danger added by a step on a field map: 4 rates for each charm value */
#define overlay_video_addresses          VER(0xC0C800u, 0xC0C732u)  /* u16[64]: video address of each 8 by 8 tile of the 16 overlay pictures */
#define overlay_stair_pieces             VER(0xC0C9EDu, 0xC0C91Fu)  /* u8[45]: five ways of moving, three pieces each: across, down, tile */
#define overlay_move_offsets             VER(0xC0CC73u, 0xC0CBA5u)  /* u8[10]: offset into the next table for each way of moving */
#define overlay_move_pieces              VER(0xC0CC7Du, 0xC0CBAFu)  /* u8[24]: four pairs of pieces: across, down, tile */
#define pose_upper_attributes            VER(0xC0CD3Au, 0xC0CC6Cu)  /* u8[128]: sprite attributes that each pose gives to the upper half: $40 mirrors it */
#define pose_lower_attributes            VER(0xC0CDBAu, 0xC0CCECu)  /* u8[128]: sprite attributes that each pose gives to the lower half: $40 mirrors it */
#define pose_pieces                      VER(0xC0CE3Au, 0xC0CD6Cu)  /* u16[384]: six offsets of $40 byte pieces to each pose */
#define picture_set_low                  VER(0xC0D0F2u, 0xC0D024u)  /* u16[165]: low 16 bits of where each person's pictures are */
#define picture_set_bank                 VER(0xC0D23Cu, 0xC0D16Eu)  /* u16[165]: bank of each person's pictures, and $40, the length of a piece */
#define letter_pairs                     0xC0DFA0u  /* u8[256]: the two letters each script byte with bit 7 set stands for (US) */
#define object_shown_flags_new_game      0xC0E0A0u  /* u8[128]: the object flags a new game begins with */
#define overlay_tiles                    0xC0E2A0u  /* u8[8]: 8 by 8 tiles of the overlay pictures, one bit a dot */
#define overlay_picture_tiles            0xC0EEA0u  /* u16[4]: four offsets into the overlay tiles for each picture */
#define overlay_list_offsets             0xC0F4A0u  /* u16: offset of each packed overlay list */
#define random_table                     0xC0FD00u  /* u8[256]: 256 random bytes */
#define color_math_settings              0xC0FE00u  /* u8[64]: three bytes each: color math layers, main screen, sub screen */
#define layer_speed_settings             0xC0FE40u  /* u8[192]: eight bytes each: four signed speeds, four shares of the camera's movement */
#define header_checksum                  0xC0FFDEu  /* u16: sum of all the cartridge's bytes, in its header */
#define btlgfx_program_start             0xC10000u  /* u8: first bytes of the battle display's program, read as chance */
#define script_after_win                 0xC1016Bu  /* u8[5]: display script after a won battle */
#define ready_map_addresses              0xC10461u  /* u16[4]: where in work RAM each ready made screen map is; entry 0 is not used */
#define animation_a_vram                 VER(0xC10591u, 0xC10579u)  /* u16[8]: places in video memory for the first animation layer's map, a quarter of a screen map each */
#define shake_steps                      VER(0xC10D4Bu, 0xC10D2Eu)  /* u8[17]: scroll steps of the shaking screen, 16 and the first again */
#define opening_enemies_first            VER(0xC11420u, 0xC113F8u)  /* u8[16]: for each way the enemies come in, whether the opening script's two commands change places */
#define script_opening                   VER(0xC11431u, 0xC11409u)  /* u8[9]: display script that opens a battle */
#define attack_kind_routines             VER(0xC1143Au, 0xC11412u)  /* u16[4]: arrangement for each kind of attack */
#define size_placed_steps                VER(0xC11584u, 0xC1155Cu)  /* u8[4]: up or down steps of the enemy in battle $23F */
#define battler_enemy_bits               VER(0xC119FDu, 0xC119D5u)  /* u8[4]: the enemies' bits read with a battler's number, 4 to 9, which falls into number_bits right behind; these four bytes themselves are not used */
#define number_bits                      VER(0xC11A01u, 0xC119D9u)  /* u8[8]: the bit of each number from 0 to 7 */
#define powers_of_ten                    VER(0xC11AA3u, 0xC11A7Bu)  /* u32[7]: ten million down to ten */
#define window_letters                   VER(0xC13FC8u, 0xC14141u)  /* u8[21]: letters that are copied for the layers with 16 colours */
#define window_look_tiles                VER(0xC13FDDu, 0xC13FA3u)  /* u24[8]: tiles of the eight window looks */
#define window_look_colour_places        VER(0xC13FF5u, 0xC13FBBu)  /* u24[8]: where the save has the colours of each window look */
#define fade_greys                       VER(0xC1414Bu, 0xC14111u)  /* u16[8]: eight greys the fade works from, turned over */
#define fade_text_colours                VER(0xC14163u, 0xC14129u)  /* u16[12]: twelve colours the fade works from, turned over */
#define window_map_transfers             VER(0xC14746u, 0xC14701u)  /* u16[8]: length and place in video memory of each window map */
#define name_offsets                     VER(0xC1476Au, 0xC14725u)  /* u8[4]: offset of each line's name in the drawn names */
#define slot_picture_tiles               VER(0xC14958u, 0xC14913u)  /* u16[6]: first tile of each Slot picture */
#define label_tiles                      VER(0xC14A34u, 0xC149E1u)  /* u8[21]: tiles of the labels beside the magic list, rows of seven */
#define label_attributes                 VER(0xC14A49u, 0xC149EFu)  /* u8[21]: their attributes */
#define member_commands_at               VER(0xC14B58u, 0xC14AF7u)  /* u8[4]: where each member's commands begin, 12 bytes apart */
#define member_spells_at                 VER(0xC14B5Cu, 0xC14AFBu)  /* u16[4]: where each member's esper, spells and lores begin, 316 bytes apart */
#define member_hands_at                  VER(0xC14B64u, 0xC14B03u)  /* u8[4]: where each member's hands begin, 5 bytes apart */
#define hands_row_text                   VER(0xC14BA9u, 0xC2E022u)  /* u8[14]: codes of the row that shows both hands (US) */
#define tool_pair_row_text               VER(0xC14BE6u, 0xC2E022u)  /* u8[14]: codes of a row of two tools (US) */
#define frame_pattern                    VER(0xC154FDu, 0xC154E4u)  /* u8[16]: tiles of the windows' background, four rows of four */
#define frame_top                        VER(0xC1550Du, 0xC154F4u)  /* u8[4]: tiles of a frame's top edge */
#define frame_bottom                     VER(0xC15511u, 0xC154F8u)  /* u8[4]: tiles of a frame's bottom edge */
#define frame_corners                    VER(0xC15515u, 0xC154FCu)  /* u8[4]: tiles of a frame's corners: the two at the top, then the two at the bottom */
#define frame_left                       VER(0xC15519u, 0xC15500u)  /* u8[2]: tiles of a frame's left side */
#define frame_right                      VER(0xC1551Du, 0xC15504u)  /* u8[2]: tiles of a frame's right side */
#define member_record_places             VER(0xC15EF5u, 0xC15EDCu)  /* u16[4]: where the four party members' display records are */
#define message_line_places              VER(0xC1607Fu, 0xC16038u)  /* u16[4]: places in video memory of a scene's four lines of text */
#define letter_moves_left                VER(0xC16106u, 0xC160BFu)  /* u16[4]: how far a letter moves left for a pen in the first four dots */
#define dots_left_of_pen                 VER(0xC1624Bu, 0xC1622Eu)  /* u8[8]: for each place of the pen in its eight dots, the dots left of it */
#define missing_member_blanks            VER(0xC167D9u, 0xC167F4u)  /* u8[7]: how many blanks stand for each thing the party window shows */
#define gauge_tiles                      VER(0xC168A9u, 0xC168C4u)  /* u8[128]: 32 fillings of the four middle tiles of a gauge */
#define blitz_button_masks               VER(0xC16F67u, 0xC16F0Bu)  /* u16[15]: button mask of each code in the Blitz list */
#define blitz_code_offsets               VER(0xC16F85u, 0xC16F29u)  /* u8[8]: where each Blitz begins in its list */
#define figure_bits                      VER(0xC1775Eu, 0xC17702u)  /* u8[6]: the bit of each figure's number */
#define target_group_lists               VER(0xC17764u, 0xC17708u)  /* u8[4]: where each group begins in the lists at $7A86 */
#define control_hand_places              VER(0xC17A33u, 0xC179D7u)  /* u8[8]: x and y of the hand on the commands of an enemy under control */
#define command_hand_places              VER(0xC17A3Bu, 0xC179D7u)  /* u8[8]: x and y of the hand on the four commands in the window */
#define cross_hand_places                VER(0xC17A43u, 0xC179DFu)  /* u8[8]: x and y of the hand on the four commands in the cross */
#define slot_luck_masks                  VER(0xC17EDEu, 0xC17E7Au)  /* u8[6]: for each symbol, the bits of the luck that must be clear */
#define spell_hand_columns               VER(0xC1827Du, 0xC18219u)  /* u8[3]: x of the hand for each column of the spell list */
#define hand_menu_columns                VER(0xC18280u, 0xC1821Cu)  /* u8[2]: the menu hand's place across for the two hands */
#define tools_hand_columns               VER(0xC18282u, 0xC1821Cu)  /* u8[2]: x of the hand for each column of the list for Tools */
#define item_menu_columns                VER(0xC18284u, 0xC1821Cu)  /* u8[2]: the menu hand's place across in the item list */
#define rage_hand_columns                VER(0xC18286u, 0xC1821Eu)  /* u8[2]: x of the hand for each column of the Rage and Magitek lists; of the Dance list too in the Japanese version */
#define lore_hand_columns                VER(0xC18288u, 0xC18220u)  /* u8[2]: x of the hand for each column of the Lore list */
#define list_hand_rows                   VER(0xC1828Au, 0xC18222u)  /* u8[4]: y of the hand for the four rows of a list */
#define list_ring_vram                   VER(0xC1828Eu, 0xC18226u)  /* u16[5]: video memory of the five rows a list's window holds */
#define magitek_targeting                VER(0xC19101u, 0xC190B7u)  /* u8[8]: targeting of the eight Magitek attacks */
#define magitek_attacks_full             VER(0xC19109u, 0xC190BFu)  /* u8[8]: Magitek attacks of character 0 */
#define magitek_attacks_short            VER(0xC19111u, 0xC190C7u)  /* u8[8]: Magitek attacks of everybody else, $FF for none */
#define casting_glows                    VER(0xC1918Bu, 0xC19141u)  /* u16[4]: places in the attack data of the glows before a spell; the fourth is not used */
#define name_text_codes                  VER(0xC1979Eu, 0xC1974Fu)  /* u8[6]: text code for each kind of name; bit 7 for one that a routine builds */
#define message_frames                   VER(0xC1986Fu, 0xC19820u)  /* u8[8]: frames a battle message stays, for the eight speeds */
#define step_back_frames                 VER(0xC199BEu, 0xC1996Fu)  /* u8[2]: how many frames stepping back takes: at three dots, at one */
#define frame_columns                    VER(0xC1A010u, 0xC19FC1u)  /* u8[32]: map offset of each column, then the same for mirrored maps */
#define shared_frames                    VER(0xC1A053u, 0xC1A004u)  /* u16[21]: seven shared sprite animations: number, place of the plain lists, place of the mirrored ones */
#define number_blank_vram                VER(0xC1A5C8u, 0xC1A579u)  /* u16[4]: video memory address of the empty row of tiles below each single number */
#define number_send_vram                 VER(0xC1A5D0u, 0xC1A581u)  /* u16[4]: video memory address for each single number's tiles */
#define digit_tiles                      VER(0xC1A732u, 0xC1A6E3u)  /* u16[10]: where in bank $7F the tile of each digit is */
#define number_places                    VER(0xC1A746u, 0xC1A6F7u)  /* u16[10]: where in bank $7F each battler's number is put together */
#define target_bits                      VER(0xC1A75Au, 0xC1A70Bu)  /* u16[10]: the bit of each of ten targets, members in the low byte, enemies in the high */
#define hand_looks                       VER(0xC1B531u, 0xC1B4E2u)  /* u8[12]: six pairs of tile and attributes for the menus' fourth hand */
#define parry_scripts                    VER(0xC1B748u, 0xC1B6F9u)  /* u8[7]: animation for each way of stopping a blow */
#define parry_palettes                   VER(0xC1B74Fu, 0xC1B700u)  /* u8[7]: palette for each way of stopping a blow */
#define parry_sounds                     VER(0xC1B756u, 0xC1B707u)  /* u8[7]: sound for each way of stopping a blow */
#define protector_steps                  VER(0xC1BE9Eu, 0xC1BE4Fu)  /* s16[12]: where those who protect a figure stand by it: across and down, three pairs for each way of looking */
#define weapon_effect_routines           VER(0xC1C270u, 0xC1C221u)  /* u16[5]: routine for each kind of weapon effect */
#define animation_more_routines          VER(0xC1C888u, 0xC1C839u)  /* u16[141]: routine for each command of the family behind $80 */
#define die_face_pictures                VER(0xC1CB12u, 0xC1CAC3u)  /* u8[8]: picture number shift for each face of a die */
#define random_anim_palettes             VER(0xC1CF74u, 0xC1CF25u)  /* u8[8]: palettes one of which is picked at random */
#define colour_wave_strengths            VER(0xC1D299u, 0xC1D24Au)  /* u8[32]: one wave of colour strengths, up and down */
#define colour_wave_colours              VER(0xC1D2B9u, 0xC1D26Au)  /* u8[16]: colour bits of the waves, two sets of eight */
#define wave_table_places                VER(0xC1EF37u, 0xC1EED2u)  /* u16[8]: addresses of the eight wave tables */
#define hop_distances                    VER(0xC1F7B6u, 0xC1F751u)  /* u8[8]: how far up or down each step of the hop before an action goes */
#define hop_directions                   VER(0xC1F7BEu, 0xC1F759u)  /* u8[8]: which way: $C0 up, $20 down */
#define scene_attacks                    VER(0xC1FE0Cu, 0xC1FDA7u)  /* u16[20]: offset of the attack data of each attack that scenes use */
#define battle_program_start             0xC20000u  /* u8: first bytes of the battle program, read as chance */
#define commands_at_random               0xC204D0u  /* u8[4]: a bit for each command a member out of control may give */
#define commands_when_berserk            0xC204D4u  /* u8[4]: a bit for each command that is left when he is berserk */
#define commands_with_attacks            0xC204D8u  /* u8[10]: pairs of commands whose attack is drawn, for the two tables of routines */
#define dance_step_limits                0xC205CEu  /* u8[3]: limits a random number is held against to choose a dance's step */
#define command_waits                    0xC2067Bu  /* u8[30]: wait between choosing and doing, for each command */
#define evasion_bonuses                  VER(0xC21105u, 0xC210FDu)  /* s16[11]: 0 to 50 by tens, then -10 to -50 */
#define script_order_lengths             VER(0xC21DAFu, 0xC21DAAu)  /* u8[16]: length of each script order from $F0 to $FF, its own byte included; the last serves attacks too */
#define attack_command_steps             VER(0xC21DD8u, 0xC21DD3u)  /* u8[11]: first attack number of each run of attacks that belong to one command */
#define attack_command_numbers           VER(0xC21DE3u, 0xC21DDEu)  /* u8[11]: the command each of those runs belongs to */
#define tool_attack_items                VER(0xC22778u, 0xC22773u)  /* u8[5]: tools that stand for an attack */
#define tool_attack_offsets              VER(0xC2277Du, 0xC22778u)  /* u8[5]: what to take off each to get the attack */
#define command_load_ways                VER(0xC2278Au, 0xC22785u)  /* u8[30]: for each command: aiming bits, and in bits 1 and 2 how its attack is loaded */
#define change_to_item_chances           VER(0xC23DC5u, 0xC23DADu)  /* u8[8]: chance in 256 to change an enemy into an item, by the top three bits at $3C94 */
#define last_battle_stages               VER(0xC24AABu, 0xC24A93u)  /* u16[4]: formations of the last battle's stages, each followed by the next */
#define last_battle_changes              VER(0xC24AB3u, 0xC24A9Bu)  /* u8[6]: how the scene changes to the next stage, two bytes apart */
#define numbered_commands                VER(0xC24E3Cu, 0xC24E24u)  /* u8[5]: commands whose choice is a number of their own */
#define numbered_command_first           VER(0xC24E41u, 0xC24E29u)  /* u8[5]: the first attack of each of those commands */
#define command_without_targets          VER(0xC24E46u, 0xC24E2Eu)  /* u8[4]: a bit for each command that gets no targets when chosen */
#define slots_attacks                    VER(0xC24E4Au, 0xC24E32u)  /* u8[8]: attack that each result of the slot reels gives, $FF for an esper by chance */
#define slots_targets                    VER(0xC24E52u, 0xC24E3Au)  /* u8[2]: whom two of those results are aimed at */
#define pick_weights                     VER(0xC25269u, 0xC25251u)  /* u8[20]: rows of four weights, each less one */
#define menu_test_commands               VER(0xC252E9u, 0xC252D1u)  /* u8[8]: commands with a test of whether they can be chosen */
#define member_menu_places               VER(0xC2544Au, 0xC25432u)  /* u16[4]: address of each member's command menu in work RAM */
#define relic_commands                   VER(0xC25452u, 0xC2543Au)  /* u8[5]: commands that a relic turns into another */
#define relic_commands_become            VER(0xC25457u, 0xC2543Fu)  /* u8[5]: what a relic turns them into */
#define menu_keep_commands               VER(0xC25468u, 0xC25450u)  /* u8[6]: commands with a test of whether they are in the menu at all */
#define item_type_flags                  VER(0xC25549u, 0xC25531u)  /* u8[8]: flags of each type of item for the battle's item list */
#define spells_first_moved               VER(0xC2574Bu, 0xC25733u)  /* s8[6]: how far spells 0 to 23 move for each order of the three schools */
#define spells_second_moved              VER(0xC25751u, 0xC25739u)  /* s8[6]: how far spells 24 to 44 move for each order */
#define spells_third_moved               VER(0xC25757u, 0xC2573Fu)  /* s8[6]: how far spells 45 to 53 move for each order */
#define money_limit                      VER(0xC25FC7u, 0xC25FAFu)  /* u8[3]: 9999999 */
#define experience_limit                 VER(0xC26276u, 0xC2625Eu)  /* u8[3]: 15000000 */
#define ending_full_names                VER(0xC28DE4u, 0xC28DD4u)  /* u8[84]: for each of 14 characters six bytes: picture and place across of the full name's first word, then of its second */
#define credit_letter_order              VER(0xC29854u, 0xC2984Cu)  /* u8[64]: order in which the tiles of the credits' letters are set out */
#define slot_reels                       0xC2A800u  /* u16[48]: pictures on the three Slot reels, 16 each */
#define slot_reel_second                 0xC2A820u  /* u8[32]: symbols of the second Slot reel, every second byte */
#define slot_reel_third                  0xC2A840u  /* u8[32]: symbols of the third Slot reel, every second byte */
#define tech_figure_colors               0xC2A860u  /* u8[15]: attributes for the SwdTech figures, 8 white and 7 gray */
#define row_steps_back                   0xC2A86Fu  /* s8[16]: dots a figure moves each frame into the back row, by the way the sides stand and the member */
#define row_steps_front                  0xC2A87Fu  /* s8[16]: dots a figure moves each frame into the front row, by the way the sides stand and the member */
#define crumble_masks                    0xC2A8D2u  /* u8[62]: masks for the crumbling, each stage 2 bytes further on */
#define hp_line_vram                     0xC2ADB9u  /* u16[16]: three places in video memory for each line of hit points, and a zero */
#define hp_line_offset                   0xC2ADD9u  /* u16[4]: where each line of hit points is in its tiles */
#define battle_command_names_jp          0xC2ADE1u  /* u8[224]: names of the battle commands in the Japanese version, seven letters each */
#define state_names                      VER(0xC2ADE1u, 0xE6F700u)  /* u8[320]: names of states such as petrified, ten letters each (US) */
#define sprite_large_bits                VER(0xC2AF97u, 0xC2AF37u)  /* u8[4]: size bit of each sprite in a group of four */
#define sprite_large_left_bits           VER(0xC2AF9Bu, 0xC2AF3Bu)  /* u8[4]: the same with the ninth bit of the place across */
#define sprite_left_bits                 VER(0xC2AF9Fu, 0xC2AF3Fu)  /* u8[4]: the ninth bit of the place across alone */
#define fallen_enemy_colours             VER(0xC2B05Du, 0xC2AFFDu)  /* u16[16]: palette of an enemy that has been beaten */
#define short_colour_list                VER(0xC2B07Du, 0xC2B01Du)  /* u16[56]: sets of 8 colours for the upper half of the animation's sprite palette */
#define background_rattle                VER(0xC2B0C5u, 0xC2B065u)  /* s16[4]: scroll down for background 44, 0 to -3 */
#define crumble_tremble                  VER(0xC2B13Eu, 0xC2B0DEu)  /* u16[8]: sideways steps of an enemy that crumbles */
#define command_attack_data              VER(0xC2B4BEu, 0xC2B45Eu)  /* u16[57]: places in the attack data of the commands' own animations */
#define enemy_blocks                     VER(0xC2B9E7u, 0xC2B987u)  /* u8[256]: place, tile and attributes of each 32 dot block an enemy's picture is made of */
#define changed_picture_across           VER(0xC2BB70u, 0xC2BB12u)  /* u16[17]: bytes to skip across, by the old picture's width */
#define changed_picture_down             VER(0xC2BB92u, 0xC2BB34u)  /* u16[17]: bytes to skip down, by the old picture's height */
#define random_palette_numbers           VER(0xC2BBF2u, 0xC2BB94u)  /* u8[8]: palettes at D2:6000 that the animation picks from at random */
#define battle_songs                     VER(0xC2BF3Bu, 0xC2BEDDu)  /* u8[8]: song of a battle by bits 3 to 5 of $2F4B, $FF for none */
#define countdown_places                 VER(0xC2BF43u, 0xC2BEE5u)  /* u16[8]: places in bank $7F of each member's two countdown tiles, for the usual picture, then for the mirrored one */
#define countdown_places_mirrored        VER(0xC2BF4Bu, 0xC2BEEDu)  /* u16[4]: the same in the mirrored picture */
#define digit_tile_places                VER(0xC2BFFFu, 0xC2BFA1u)  /* u16[10]: places in bank $7F of the tiles of the ten digits */
#define digit_tile_places_mirrored       VER(0xC2C013u, 0xC2BFB5u)  /* u16[10]: the same for the mirrored digits */
#define way_poses_b                      VER(0xC2C1A3u, 0xC2C145u)  /* u8[16]: poses $18 to $1B by the way a member goes, eight for each way he can face */
#define way_poses                        VER(0xC2C237u, 0xC2C1D9u)  /* u8[16]: poses 2 to 5 by the way a member goes, eight for each way he can face */
#define effect_piece_lists               VER(0xC2C3E4u, 0xC2C386u)  /* u16[32]: sprite lists in work RAM of the effect pictures */
#define effect_piece_lists_mirrored      VER(0xC2C424u, 0xC2C3C6u)  /* u16[32]: the same, mirrored */
#define enemy_mirror_lists               VER(0xC2C464u, 0xC2C406u)  /* u16[8]: for each mirroring its attribute bits and where the list of its six sprite lists is */
#define enemy_sprite_layouts             VER(0xC2C474u, 0xC2C416u)  /* u16[6]: address in work RAM of each enemy's plain sprite layout */
#define enemy_block_streams              VER(0xC2C4A4u, 0xC2C446u)  /* u16[6]: for each layout the six enemies' lists of blocks, in the first layout */
#define party_shared_colours             VER(0xC2C689u, 0xC2C62Bu)  /* u16[16]: last four colours of each of the party's sprite palettes */
#define member_pose_rows                 VER(0xC2C6A9u, 0xC2C64Bu)  /* u8[60]: rows of four poses the members go through */
#define look_pose_tiles                  VER(0xC2C745u, 0xC2C6E7u)  /* u16[256]: for each of 32 poses the offsets of its eight tiles, $FFFF for an empty one */
#define angle_table                      VER(0xC2C945u, 0xC2C8E7u)  /* u8[1024]: angle of a line within a quarter turn, 32 columns by 32 rows */
#define look_colour_set                  VER(0xC2CE2Bu, 0xC2CDCDu)  /* u8[24]: which set of colours each look has */
#define look_tiles                       VER(0xC2CE43u, 0xC2CDE5u)  /* u24[24]: where the tiles of each look start */
#define battler_slots                    VER(0xC2CE8Bu, 0xC2CE2Du)  /* u16[10]: offset of the first of each battler's eight animation slots, members first, then enemies */
#define member_layouts                   VER(0xC2CEA3u, 0xC2CE45u)  /* u8[64]: two sprites of four bytes, standing and lying, for each mirroring */
#define back_row_steps                   VER(0xC2CEE3u, 0xC2CE85u)  /* u16[16]: for each kind of formation how far back each member in the back row stands */
#define member_lines                     VER(0xC2CF03u, 0xC2CEA5u)  /* u8[20]: for each kind of formation the line of each member */
#define member_ground_places             VER(0xC2CF17u, 0xC2CEB9u)  /* u16[16]: for each kind of formation the place of each member across the ground */
#define armour_tiles_vram                VER(0xC2CF37u, 0xC2CED9u)  /* u16[16]: places in video memory of the armour's tiles, four for each member */
#define member_sprite_tile               VER(0xC2CF57u, 0xC2CEF9u)  /* u8[4]: first sprite tile of each member */
#define member_record_offset             VER(0xC2CF5Bu, 0xC2CEFDu)  /* u8[4]: offset of each member's record of 32 bytes */
#define armour_pictures                  VER(0xC2CF5Fu, 0xC2CF01u)  /* u16[10]: place and bank of the five pictures of the Magitek armour */
#define armour_steps                     VER(0xC2CF73u, 0xC2CF15u)  /* u8[16]: picture of the armour for each way of moving and each of four steps */
#define armour_sprites                   VER(0xC2CF83u, 0xC2CF25u)  /* u8[16]: steps across and down, tile and attributes of each member's armour */
#define number_jump                      VER(0xC2CF93u, 0xC2CF35u)  /* u8[64]: height of a damage number for each step */
#define spare_palette_colours            VER(0xC2CFD4u, 0xC2CF76u)  /* u16[12]: colours put into the spare sprite palette */
#define petrify_colours                  VER(0xC2CFECu, 0xC2CF8Eu)  /* u16[11]: a petrified member's colours */
#define freeze_colours                   VER(0xC2D004u, 0xC2CFA6u)  /* u16[11]: a frozen member's colours */
#define formation_layout_addresses       VER(0xC2D01Au, 0xC2CFBCu)  /* u16: address of each formation layout's list */
#define scroll_table_addresses           VER(0xC2D150u, 0xC2D0F2u)  /* u16: where each line by line scroll table is */
#define window_row_vram_steps            VER(0xC2D294u, 0xC2D236u)  /* u16[8]: how far on in video memory each of a window's eight rows goes */
#define ready_map_row_vram               VER(0xC2D2A4u, 0xC2D246u)  /* u16[8]: places in video memory for the eight rows of a ready made screen map */
#define map_row_offsets                  VER(0xC2D2B4u, 0xC2D256u)  /* u16[8]: offset of each of eight map rows in work RAM */
#define tile_quarter_from_a              VER(0xC2D2C4u, 0xC2D266u)  /* u16[4]: sources of the first half of each tile quarter */
#define tile_quarter_from_b              VER(0xC2D2CCu, 0xC2D26Eu)  /* u16[4]: sources of the second half */
#define tile_quarter_vram_a              VER(0xC2D2D4u, 0xC2D276u)  /* u16[4]: places in video memory of the first half */
#define tile_quarter_vram_b              VER(0xC2D2DCu, 0xC2D27Eu)  /* u16[4]: places in video memory of the second half */
#define figure_piece_from                VER(0xC2D2E4u, 0xC2D286u)  /* u16[32]: sources in bank $7F of the 32 pieces sent in turn */
#define figure_piece_vram                VER(0xC2D324u, 0xC2D2C6u)  /* u16[32]: places in video memory of the 32 pieces */
#define name_rows                        VER(0xC2D364u, 0xC2D306u)  /* u8[4]: offset of each name's row in the drawn party window */
#define battle_hdma_setups               VER(0xC2D368u, 0xC2D30Au)  /* u8[55]: HDMA setups of five bytes: mode, register, table address and bank */
#define bend_line_counts                 VER(0xC2D39Fu, 0xC2D341u)  /* u8[54]: for how many lines each line of a bent picture is held, few at the ends, five in the middle */
#define running_enemy_palettes           VER(0xC2D499u, 0xC2D43Bu)  /* u8[160]: five palettes of 16 colours, moved on from one to the next */
#define frame_map_vram                   VER(0xC2DD8Cu, 0xC2DD2Eu)  /* u16[9]: places in video memory for the maps with window frames */
#define window_frame_list                VER(0xC2DD9Eu, 0xC2DD40u)  /* u8[60]: window frames: width, height and place in work RAM */
#define outline_motions                  VER(0xC2DDDAu, 0xC2DD7Cu)  /* u16[44]: window outlines: from, to, steps and a word not used */
#define scroll_motion_lines              VER(0xC2DE32u, 0xC2DDD4u)  /* u16[56]: for each scroll motion where in the table it begins and its steps */
#define scroll_motion_values             VER(0xC2DEA2u, 0xC2DE44u)  /* u16[56]: scroll that each motion sets, across and down */
#define fixed_text_places                VER(0xC2DF12u, 0xC2DEB4u)  /* u8[140]: for each fixed text where it is drawn, its width and a byte not used */
#define text_blocks                      VER(0xC2DF9Eu, 0xC2DF40u)  /* u16[76]: blocks of drawn text: from, to, bytes to a line, lines */
#define spell_row_text                   VER(0xC2E036u, 0xC2DFEDu)  /* u8[15]: codes of a row of the magic list (US) */
#define lore_row_text                    VER(0xC2E045u, 0xC2DFF3u)  /* u8[8]: codes of a row of the lore list (US) */
#define magitek_row_text                 VER(0xC2E04Du, 0xC2DFFBu)  /* u8[13]: codes of a row of the Magitek list */
#define dance_row_text                   VER(0xC2E05Au, 0xC2E008u)  /* u8[13]: codes of a row of the dance list */
#define rage_row_text                    VER(0xC2E067u, 0xC2E015u)  /* u8[13]: codes of a row of the rage list */
#define item_row_text                    VER(0xC2E074u, 0xC2E022u)  /* u8[15]: codes of a row of the item list */
#define esper_row_text                   VER(0xC2E083u, 0xC2E035u)  /* u8[23]: codes of the row that shows the esper */
#define fixed_text_list                  VER(0xC2E09Au, 0xC2E04Cu)  /* u16[35]: addresses of the fixed texts' codes */
#define background_colours_a             VER(0xC2E288u, 0xC2E24Au)  /* u16[48]: first set of palettes an animation can give the background */
#define background_colours_b             VER(0xC2E2E8u, 0xC2E2AAu)  /* u16[48]: second set of palettes an animation can give the background */
#define menu_step_lists                  VER(0xC2E348u, 0xC2E30Au)  /* u8[76]: lists of four steps for the battle menu */
#define row_number_tiles                 VER(0xC2E394u, 0xC2E356u)  /* u8[4]: first tile of each number of hits in a row */
#define number_tiles                     VER(0xC2E398u, 0xC2E35Au)  /* u8[10]: first tile of each figure's damage number */
#define float_heights                    VER(0xC2E3A2u, 0xC2E364u)  /* s8[8]: how far a floating member bobs above his place */
#define glow_member_step                 VER(0xC2E3AAu, 0xC2E36Cu)  /* u8[4]: sets the glow of the four members apart */
#define status_skin_colours              VER(0xC2E3AEu, 0xC2E370u)  /* u16[6]: two skin colours each for poison, zombie and berserk */
#define glow_colours                     VER(0xC2E3BAu, 0xC2E37Cu)  /* u16[8]: colours an outline glows in: reflect, safe, shell, haste, slow, change, none, stop */
#define extra_sprite_mirror_shift        VER(0xC2E3CAu, 0xC2E38Cu)  /* u16[8]: how far a mirrored member's extra sprite moves across */
#define extra_sprite_layouts             VER(0xC2E3DAu, 0xC2E39Cu)  /* u8[56]: place, tile and attributes of the extra sprites, a second set for two poses */
#define member_other_picture_way         VER(0xC2E412u, 0xC2E3D4u)  /* u16[4]: for each member the way from his tiles to the picture he changes from */
#define member_pose_block                VER(0xC2E41Au, 0xC2E3DCu)  /* u16[4]: where in bank $7F each member's pose is built */
#define member_pictures_at               VER(0xC2E422u, 0xC2E3E4u)  /* u16[4]: where in bank $7F each member's pictures are unpacked */
#define formation_flips                  VER(0xC2E43Eu, 0xC2E400u)  /* u8[16]: for each kind of formation the mirroring of each member */
#define formation_sides                  VER(0xC2E44Eu, 0xC2E410u)  /* u8[16]: for each kind of formation the side of each member */
#define member_sprite_palettes           VER(0xC2E45Eu, 0xC2E420u)  /* u8[4]: attribute bits of each member's sprite palette */
#define background_kept_by_dance         VER(0xC2E462u, 0xC2E424u)  /* u8[56]: not 0: Dance does not change this battle background */
#define command_poses                    VER(0xC2E49Au, 0xC2E45Cu)  /* u8[42]: pose of a party member for each battle command */
#define crumble_part_vram                VER(0xC2E4C3u, 0xC2E485u)  /* u16[8]: where each eighth of the crumbling enemy's pictures goes in video memory */
#define crumble_part_from                VER(0xC2E4D3u, 0xC2E495u)  /* u16[8]: where each eighth comes from */
#define crumble_part_bank                VER(0xC2E4E3u, 0xC2E4A5u)  /* u8[8]: the bank it comes from */
#define enemies_leave_scripts            VER(0xC2E4EBu, 0xC2E4ADu)  /* u16[18]: scripts for the ways in which enemies leave */
#define enemies_come_scripts             VER(0xC2E50Fu, 0xC2E4D1u)  /* u16[18]: scripts for the ways in which enemies come when nobody leaves */
#define enemy_effect_scripts             VER(0xC2E5D3u, 0xC2E595u)  /* u16[14]: scripts of the effects of display command 20 */
#define flicker_waits_old                VER(0xC2E84Cu, 0xC2E80Eu)  /* u8[32]: frames the old enemies are shown in each turn of the flickering */
#define flicker_waits_new                VER(0xC2E86Cu, 0xC2E82Eu)  /* u8[32]: frames the new ones are shown */
#define chosen_esper_pictures            VER(0xC2EA9Du, 0xC2EA5Fu)  /* u16[5]: pictures of five espers for screen effect $79 */
#define trail_copies                     VER(0xC2F654u, 0xC2F60Fu)  /* u8[7]: copies of the animation by the number of targets, 0 to 6 */
#define trail_records                    VER(0xC2F65Bu, 0xC2F616u)  /* u8[7]: effect records for each figure by the number of targets */
#define sine_words                       0xC2FC6Du  /* u16[256]: sine of 256 angles as signed fractions of $8000 */
#define sine_table                       0xC2FE6Du  /* s8[256]: sine, 256 to a turn, 127 the largest */
#define menu_frame_tile_list             VER(0xC3044Eu, 0xC304D1u)  /* u16[28]: window tiles of the first style, in the same order */
#define menu_units_byte                  VER(0xC3052Bu, 0xC305AEu)  /* u8[3]: 100, 10 and 1 */
#define menu_units_word                  VER(0xC30578u, 0xC305FBu)  /* u16[5]: 10000 down to 1 */
#define menu_units_long_low              VER(0xC305DEu, 0xC30661u)  /* u16[8]: 10000000 down to 1, low words */
#define menu_units_long_high             VER(0xC305EEu, 0xC30671u)  /* u16[8]: the same, high words */
#define menu_list_arrow_pictures         VER(0xC309DBu, 0xC30A46u)  /* u16[4]: pictures of the list arrow: which ways it points */
#define menu_portrait_pictures           VER(0xC30AE9u, 0xC30B54u)  /* u16[4]: pictures of the portraits, by place in the party */
#define other_sprite_large_bits          VER(0xC31334u, 0xC3139Fu)  /* u8[4]: bit that makes a sprite large, for each of the four in a byte, last one first */
#define saved_game_offsets               VER(0xC3155Eu, 0xC315C7u)  /* u16[4]: where each saved game begins in the cartridge RAM, by its number */
#define saved_figure_across              VER(0xC3197Fu, 0xC319E8u)  /* u8[12]: place across of each figure on the screen of saved games */
#define saved_figure_down                VER(0xC3198Bu, 0xC319F4u)  /* u8[12]: place down of each figure on the screen of saved games */
#define saved_figure_palettes_none       VER(0xC31997u, 0xC31A00u)  /* u8[12]: their palettes when no saved game is chosen */
#define saved_figure_palettes_first      VER(0xC319A3u, 0xC31A0Cu)  /* u8[12]: their palettes when the first is chosen */
#define saved_figure_palettes_second     VER(0xC319AFu, 0xC31A18u)  /* u8[12]: their palettes when the second is chosen */
#define saved_figure_palettes_third      VER(0xC319BBu, 0xC31A24u)  /* u8[12]: their palettes when the third is chosen */
#define member_screen_steps              VER(0xC31E49u, 0xC31EAFu)  /* u8[5]: the menu step that opens the screen chosen in the main menu */
#define arrange_kinds                    VER(0xC326F5u, 0xC32768u)  /* u8[17]: order of the kinds of items when the bag is sorted, by the picture before the name */
#define member_hand_places               VER(0xC33042u, 0xC330DDu)  /* u8[13]: layout of the hand beside the party members, then X and Y of its four places */
#define flicker_mosaics                  VER(0xC33097u, 0xC33132u)  /* u8[8]: mosaic sizes of the short blur after a wrong choice */
#define menu_member_first_lines          VER(0xC335D0u, 0xC33698u)  /* u8[4]: first screen line of each member's box on the main menu */
#define text_dead                        VER(0xC3371Bu, 0xC337E3u)  /* u8[8]: word shown for a dead party member */
#define config_arrow_pictures            VER(0xC339C7u, 0xC33A9Bu)  /* u16[2]: picture lists of the arrow for the first and second page of the settings */
#define config_battle_speed_places       VER(0xC33BE6u, 0xC33CBAu)  /* u16[6]: tile map places of the battle speeds 1 to 6 */
#define config_message_speed_places      VER(0xC33C27u, 0xC33CFBu)  /* u16[6]: tile map places of the message speeds 1 to 6 */
#define config_magic_order_places        VER(0xC3402Fu, 0xC3414Fu)  /* u16[6]: tile map places of the magic orders 1 to 6 */
#define config_magic_kind_places         VER(0xC340CCu, 0xC341ADu)  /* u16[3]: tile map places of the three kinds of magic, bottom line first */
#define config_magic_kind_orders         VER(0xC340D2u, 0xC341B3u)  /* u8[24]: for each magic order the offsets of the three kinds' names, 4 bytes to an order */
#define config_design_places             VER(0xC34123u, 0xC34204u)  /* u16[8]: tile map places of the window designs 1 to 8 */
#define config_colour_arrow_texts        VER(0xC3418Du, 0xC3426Eu)  /* u16[8]: texts of the arrow over the window colour being changed, blank for the letters */
#define config_bar_ends                  VER(0xC342BEu, 0xC3439Fu)  /* u8[4]: tile that ends a colour bar for 0 to 3 points left over */
#define magic_kind_names                 VER(0xC34AD3u, 0xC34FA7u)  /* u8[30]: names of the kinds of magic: healing, attack, effect; 10 letters each, 4 in the Japanese version */
#define button_1_texts                   VER(0xC34B69u, 0xC3503Du)  /* u16[6]: texts of the first line of buttons by the number chosen, from 1; the entry for number 6 lies in the next list */
#define button_2_texts                   VER(0xC34B75u, 0xC35049u)  /* u16[6]: the same for the second line of buttons */
#define button_3_texts                   VER(0xC34B81u, 0xC35055u)  /* u16[6]: the same for the third line of buttons */
#define button_4_texts                   VER(0xC34B8Du, 0xC35061u)  /* u16[6]: the same for the fourth line of buttons */
#define button_5_texts                   VER(0xC34B99u, 0xC3506Du)  /* u16[6]: the same for the fifth line of buttons */
#define button_6_texts                   VER(0xC34BA5u, 0xC35079u)  /* u16[6]: the same for the sixth line of buttons */
#define button_7_texts                   VER(0xC34BB1u, 0xC35085u)  /* u16[7]: the same for the seventh line of buttons, with its own entry for number 6 */
#define skill_kind_commands              VER(0xC34D78u, 0xC35438u)  /* u8[7]: battle command that goes with each kind of skill */
#define menu_sideways_table_rom          VER(0xC34E72u, 0xC35538u)  /* u8[13]: start of the per-line table that moves layer 1 sideways */
#define menu_list_scroll_table_rom       VER(0xC34E7Fu, 0xC35545u)  /* u8[94]: start of the per-line table that scrolls a list */
#define magic_orders                     VER(0xC34F49u, 0xC35618u)  /* u8[24]: six orders of the three kinds of magic: first spell of each, then $FF */
#define blitz_button_tiles               VER(0xC35C1Cu, 0xC36274u)  /* u16[15]: tile and attribute for each code of a Blitz */
#define esper_worn_text                  VER(0xC35CD9u, 0xC3633Bu)  /* u8[9]: has it!, behind the name of who wears the esper */
#define esper_bonus_label                VER(0xC35CF7u, 0xC36357u)  /* u8[14]: label in front of what an esper gives at a new level */
#define command_choice_windows           VER(0xC35F85u, 0xC365DBu)  /* u8[8]: the two windows of the list of commands: place, width, height; the heights are filled in */
#define relic_changed_commands           VER(0xC36198u, 0xC367EEu)  /* u8[5]: commands that relics change */
#define relic_new_commands               VER(0xC3619Du, 0xC367F3u)  /* u8[5]: what relics change them into, in the same order */
#define name_table_scroll_start          VER(0xC36896u, 0xC36FBDu)  /* u8[13]: first contents of the naming screen's line by line scroll */
#define name_caret_places                VER(0xC368DDu, 0xC37066u)  /* u8[6]: place across of the caret for each letter of a name, eight dots apart */
#define character_record_addresses       VER(0xC36969u, 0xC370DBu)  /* u16[16]: address in work RAM of each of the 16 character records */
#define menu_plain_tile_rows             VER(0xC36B9Cu, 0xC37330u)  /* u16[16]: eight plain tiles in all pairs of colours, one word for each half, written eight times */
#define shop_figure_tile_order           VER(0xC36E07u, 0xC3759Bu)  /* u8[32]: for each sprite tile of a pair of characters: its entry in the next table */
#define shop_figure_tiles                VER(0xC36E27u, 0xC375BBu)  /* u16[32]: offset of each tile in the pair's graphics, $FFFF for an empty one */
#define portrait_palette_numbers         VER(0xC36F00u, 0xC37694u)  /* u8[27]: which set of colours each portrait has */
#define portrait_tile_offsets            VER(0xC36F1Bu, 0xC376AFu)  /* u16[27]: where each portrait's tiles are, from ED:1D00 on */
#define portrait_vram_places             VER(0xC36F51u, 0xC376E5u)  /* u16[4]: word address of each party member's portrait */
#define name_page_mark_lists             0xC37011u  /* u16[2]: sprite list of the mark for each page of letters on the name screen */
#define group_place_flags                VER(0xC373AFu, 0xC37B43u)  /* u8[44]: party forming: flags of a character who comes to each place */
#define group_columns_down               VER(0xC37466u, 0xC37BFAu)  /* u8[16]: pairs: column outside the groups, column among three groups under it */
#define group_columns_up                 VER(0xC37476u, 0xC37C0Au)  /* u8[12]: pairs: column among the groups, column outside them over it */
#define group_pool_figures_x             VER(0xC376CAu, 0xC37E5Eu)  /* u8[16]: where the figures outside the groups stand, across */
#define group_pool_figures_y             VER(0xC376DAu, 0xC37E6Eu)  /* u8[16]: where the figures outside the groups stand, down */
#define group_order_table                VER(0xC377E6u, 0xC37F7Au)  /* u16[14]: for each group where its ordered members go and which list entry the gathered ones begin at */
#define group_figures_x                  VER(0xC378E3u, 0xC38077u)  /* u8[4]: where the four figures of a group stand in it, across */
#define group_figures_y                  VER(0xC378E7u, 0xC3807Bu)  /* u8[4]: where the four figures of a group stand, down */
#define party_character_bits             VER(0xC37C0Fu, 0xC38396u)  /* u16[16]: a word with one bit for each character */
#define item_across_table                VER(0xC37EDAu, 0xC38689u)  /* u8[13]: horizontal scroll table of the item screen */
#define list_scroll_table_start          VER(0xC37EE7u, 0xC38696u)  /* u8[112]: vertical scroll table of a list that stands at its top */
#define list_slide_upper                 VER(0xC3815Fu, 0xC388E0u)  /* s16[6]: how far the upper lines of a row slide in each of three frames, for both directions */
#define list_slide_middle                VER(0xC3816Bu, 0xC388ECu)  /* s16[6]: the same for the middle lines */
#define list_slide_lower                 VER(0xC38177u, 0xC388F8u)  /* s16[6]: the same for the lower lines */
#define menu_item_user_cells             VER(0xC38653u, 0xC38DDDu)  /* u16[14]: tile map place for the name of each character who can use an item */
#define menu_evasion_texts               VER(0xC38854u, 0xC38FDEu)  /* u8[44]: what an item adds to an evasion, four letters for each of eleven steps */
#define menu_added_texts                 VER(0xC38880u, 0xC3900Au)  /* u8[32]: what an item adds to a figure, two letters for each of sixteen steps */
#define menu_element_tiles               VER(0xC38927u, 0xC390B1u)  /* u16[8]: first tile of each element's picture */
#define menu_text_can_be_used_by         VER(0xC38D34u, 0xC394BDu)  /* u8[17]: the words behind the name of an item */
#define menu_worn_columns                VER(0xC38FD5u, 0xC3977Eu)  /* u8[6]: column of each thing worn on the screen with everyone's gear */
#define menu_worn_lines                  VER(0xC38FDBu, 0xC39784u)  /* u8[6]: line of each thing worn, below the member's name */
#define menu_figure_places               VER(0xC39369u, 0xC39B52u)  /* u8[8]: where among the sums each of eight figures is */
#define menu_gear_across_lines           VER(0xC39564u, 0xC39D53u)  /* u8[13]: line table for the first layer's place across, copied to work RAM */
#define menu_gear_list_lines             VER(0xC39571u, 0xC39D60u)  /* u8[103]: line table for the rows of the gear screens, copied to work RAM */
#define character_bits                   VER(0xC39C67u, 0xC3A456u)  /* u16[16]: one bit for each character, lowest first */
#define party_member_bits                VER(0xC3A53Du, 0xC3AD68u)  /* u8[4]: 1, 2, 4 and 8 */
#define button_works                     VER(0xC3A5B4u, 0xC3ADDFu)  /* u16[8]: bits of Start, A, B, X, Y, L, R and Select, by their number in the button layout */
#define small_technique_tile_rows        VER(0xC3A60Fu, 0xC3AE3Au)  /* u16[48]: two tile rows for each of the eight sword techniques' names: end and beginning in the map, first tile; Japanese version */
#define last_battle_hand_layout          VER(0xC3AC63u, 0xC3B48Eu)  /* u8[5]: hand layout of the order screen for the last battle */
#define last_battle_hand_places          VER(0xC3AC68u, 0xC3B493u)  /* u16[14]: hand places of that screen */
#define colosseum_hand_layout            VER(0xC3B332u, 0xC3C28Fu)  /* u8[5]: hand layout of the screen where the colosseum's fighter is chosen */
#define colosseum_hand_places            VER(0xC3B337u, 0xC3C294u)  /* u16[4]: hand places of that screen */
#define shop_goods_lines                 VER(0xC3B9FCu, 0xC3C959u)  /* u16[8]: places in the tile map where the names of the goods go */
#define technique_scroll_table_rom       0xC3BDF3u  /* u8[13]: start of the line by line scroll of the letters on the screen that names a sword technique */
#define shop_kind_texts                  VER(0xC3C00Cu, 0xC3CF67u)  /* u16[6]: addresses of the texts that name the kind of shop, in bank C3; the first is 0 */
#define shop_figure_across               VER(0xC3C0EDu, 0xC3D048u)  /* u8[14]: place across of each character's figure in a shop */
#define shop_figure_down                 VER(0xC3C0FBu, 0xC3D056u)  /* u8[14]: place down of each character's figure in a shop */
#define technique_letter_rows            0xC3C18Au  /* u16[32]: sixteen rows of letters on that screen: place in the map and first tile */
#define technique_gauge_pieces           0xC3C231u  /* u8[7]: filled pieces of the gauge that shows which sword technique is named */
#define technique_page_mark_lists        0xC3C39Fu  /* u16[2]: sprite list of the mark for each page of letters on the sword technique screen */
#define ending_swayer_angles             VER(0xC3CB68u, 0xC3DAE3u)  /* u8[128]: bytes of the program from the swaying sprites' task on, taken as the angles the sprites begin at */
#define ending_flyer_legs                VER(0xC3CE6Eu, 0xC3DDECu)  /* s16[28]: seven legs of the flying sprites: speed across, speed down, frames, unused */
#define map_trigger_lists                0xC40000u  /* u16[417]: offset in the bank of each map's list of tiles that start scripts, five bytes an entry */
#define map_object_lists                 0xC41A10u  /* u8[20571]: for each map the offset of its object records from here, 417 words; then the records, nine bytes each */
#define attack_records                   0xC46AC0u  /* u8[3584]: attacks, 14 bytes each */
#define attack_menu_flags                0xC46AC3u  /* u8: bit 0: can be cast from the menu; 14 bytes apart */
#define attack_cost                      0xC46AC5u  /* u8: magic points an attack costs; 14 bytes apart */
#define character_names                  0xC478C0u  /* u8[384]: names of six letters */
#define blitz_codes                      0xC47A40u  /* u8[96]: twelve bytes to a Blitz: codes of what to press, and at 11 twice how many */
#define starting_rages                   0xC47AA0u  /* u8[32]: one bit for each rage known at the start */
#define shop_data                        0xC47AC0u  /* u8[1152]: nine bytes for each of 128 shops: kind in bits 0 to 2 and price rule in bits 3 to 5, then eight items */
#define change_to_items                  0xC47F40u  /* u8[128]: items enemies can be changed into, 32 groups of four */
#define menu_letter_tiles                0xC47FC0u  /* u8[4096]: letters for the menu's layer of four colours, 16 bytes each */
#define small_font_digits                VER(0xC48B00u, 0xC484F0u)  /* u8[160]: digits of the small font, 16 bytes each */
#define small_font_colon                 VER(0xC48BD0u, 0xC48CB0u)  /* u8[16]: colon of the small font */
#define dialog_font                      VER(0xC48E00u, 0xC49200u)  /* u8[22]: the dialogue letters, 11 words each */
#define letter_widths                    0xC48FC0u  /* u8[256]: width in dots of each letter of the message font */
#define battle_letters                   VER(0xC490C0u, 0xC494C0u)  /* u8[22]: font of the battle messages, eleven lines of two bytes a letter */
#define sound_program_start              0xC50000u  /* u8[2]: first bytes of the sound program, read as chance */
#define sound_boot_blocks                0xC50010u  /* u16[6]: offsets in bank C5 of the blocks sent at reset */
#define sound_boot_targets               0xC5001Cu  /* u16[6]: where they go in the sound processor's memory */
#define sound_song_requests              0xC506B9u  /* u8[64]: requests that commands $30 to $3F stand for, four bytes each */
#define sound_songs_that_interrupt       0xC506F9u  /* u8[5]: songs that keep the one before aside, then $FF */
#define sound_fixed_samples_length       0xC51EC7u  /* u16: length of the samples that are always loaded, which follow */
#define sound_effects_length             0xC5205Cu  /* u16: length of the effects' sequences, which follow */
#define sound_effects_data               0xC5205Eu  /* u8[7168]: track addresses and sequences of the game's effects */
#define sound_song_count                 0xC53C5Eu  /* u8: how many songs there are */
#define sound_sample_pointers            0xC53C5Fu  /* u24[63]: where each sample is in ROM, its length in front */
#define sound_sample_loops               0xC53D1Cu  /* u16[63]: where each sample's loop starts, counted from its start */
#define sound_sample_tunings             0xC53D9Au  /* u16[63]: tuning of each sample */
#define sound_sample_envelopes           0xC53E18u  /* u16[63]: envelope of each sample */
#define sound_song_pointers              0xC53E96u  /* u24[85]: where each song is in ROM, its length in front */
#define sound_song_sample_lists          0xC53F95u  /* u16[1360]: the 16 samples of each song, counted from 1, 0 for none */
#define the_end_picture_palette          0xC9FF60u  /* u16[16]: full colours of the picture behind THE END */
#define the_end_star_palette             0xC9FF80u  /* u16[16]: full colours of the stars on the last screen */
#define message_second_bank_first        0xCCE600u  /* u16: first message whose text is in bank CE */
#define message_offsets                  0xCCE602u  /* u16[3084]: offset in its bank of each message's text */
#define rare_item_text_offsets           0xCEFB60u  /* u16[32]: where each rare item's description begins */
#define rare_item_names                  0xCEFBA0u  /* u8[13]: names of the rare items, thirteen letters each; eight in the Japanese version */
#define rare_item_texts                  0xCEFCB0u  /* u8: descriptions of the rare items */
#define monster_records                  0xCF0000u  /* u8[12288]: monsters, 32 bytes each */
#define monster_loot                     0xCF3000u  /* u8[1536]: for each of 384 monsters the two items to steal and the two it leaves, the rare one first */
#define monster_spoils                   0xCF3002u  /* u16: the rare and the common item each monster leaves, 4 bytes apart */
#define enemy_foot_offsets               0xCF3600u  /* u8: by enemy number, what is added to its lower edge */
#define battle_replacements              0xCF3780u  /* u16[16]: pairs: a battle, and the one that takes its place once its event is done */
#define monster_attack_looks             0xCF37C0u  /* u8[256]: picture of each monster's special attack, for a member in a rage */
#define character_titles                 0xCF3B40u  /* u8[315]: title of each character's calling, seven letters each, in the Japanese version */
#define starting_technique_names         VER(0xCF3C40u, 0xD1F9D0u)  /* u8[48]: names of the sword techniques */
#define control_attacks                  0xCF3D00u  /* u8[1536]: four attacks for each monster while it is controlled */
#define sketch_attacks                   0xCF4300u  /* u8[768]: two attacks for each monster when it is sketched */
#define rage_attacks                     0xCF4600u  /* u8[512]: two attacks for each rage */
#define encounter_groups                 0xCF4800u  /* u16[4]: four formations for each group */
#define event_battle_groups              0xCF5000u  /* u16[512]: pairs of formations for battles a script asks for */
#define world_encounter_groups           0xCF5400u  /* u8[512]: formation group for each square and class of ground, FF for any met before */
#define map_encounter_groups             0xCF5600u  /* u8[512]: formation group of each map */
#define world_encounter_zones            0xCF5800u  /* u8[128]: four 2-bit rates for each square of the world maps */
#define map_encounter_zones              0xCF5880u  /* u8[128]: 2-bit rate of each map */
#define battle_records                   0xCF5900u  /* u8[2304]: four bytes a battle: ways to stand, options, song, guests */
#define battle_formations                0xCF6200u  /* u8[8640]: formations of 15 bytes: layout, enemies there, their numbers and places */
#define monster_script_offsets           0xCF8400u  /* u16[384]: where each monster's script starts from CF:8700 */
#define monster_scripts                  0xCF8700u  /* u8[14672]: the monsters' scripts, one after the other */
#define monster_names                    VER(0xCFC050u, 0xCFC800u)  /* u8[4160]: ten letters each (US) or eight (JP) */
#define enemy_attack_names               VER(0xCFD0D0u, 0xCFD0F0u)  /* u8[10]: names of the enemies' own attacks, 10 letters each */
#define enemy_text_pointers              VER(0xCFDFE0u, 0xCFE000u)  /* u16[256]: texts that enemies' scripts show */
#define ending_hop_steps                 VER(0xCFF55Eu, 0xCFF50Eu)  /* s8[16]: dots down for each frame of a small figure's hop, negative for up */
#define ending_swayers_1                 VER(0xCFF7B5u, 0xCFF765u)  /* u8[24]: six swaying sprites: list of pictures, middle across, place down */
#define ending_swayers_2                 VER(0xCFF7CDu, 0xCFF77Du)  /* u8[24]: the same for the designers' scene */
#define ending_swayers_3                 VER(0xCFF7E5u, 0xCFF795u)  /* u8[24]: the same for the engineers' scene */
#define figure_row_offsets               VER(0xCFF8DFu, 0xCFF88Fu)  /* u16[3]: where the three rows of a figure's standing picture are in its graphics */
#define figure_tile_places               VER(0xCFF8E5u, 0xCFF895u)  /* u16[22]: video memory address for each map figure in the menu */
#define figure_tile_sources              VER(0xCFF911u, 0xCFF8C1u)  /* u16[44]: for each map figure: the bank of its graphics, then the address */
#define command_data                     0xCFFE00u  /* u8[60]: two bytes for each command: bit 1 Mimic can repeat it, bit 2 imps can give it; then its aiming byte */
#define dance_steps                      0xCFFE80u  /* u8[32]: four attacks for each dance, the commonest first */
#define esper_bonus_names                0xCFFEAEu  /* u8[153]: what espers give at a new level, nine letters each, eight in the Japanese version */
#define animation_records                VER(0xD07FB2u, 0xD07F8Fu)  /* u8[14]: records of the animations of spells, skills and items, 14 bytes each */
#define battle_scene_places              0xD09800u  /* u16: where in bank D0 each battle scene's commands begin */
#define scene_text_pointers              VER(0xD0D000u, 0xD0FC00u)  /* u16[256]: texts of the battle scenes */
#define party_battle_records             VER(0xD0FD00u, 0xD0F800u)  /* u8[24]: records of 24 bytes: flags, background, enemies seen, song, four members */
#define item_animations                  0xD10000u  /* u16[32]: offset of the animation record for items $E0 on, $FFFF for none */
#define item_battle_looks                0xD10040u  /* u8[256]: how each item looks when thrown or jumped with, one place on from the item's number */
#define animation_scripts                0xD1EAD8u  /* u16[1024]: where each animation script is in bank $D0 */
#define battle_message_pointers          VER(0xD1F7A0u, 0xCF3940u)  /* u16[256]: messages of the battle */
#define dance_grounds                    0xD1F9ABu  /* u8[8]: the ground each dance brings with it */
#define esper_list_order                 0xD1F9B5u  /* u8[27]: place of each esper in the menu's list, counted from 1 */
#define map_entrance_scripts             0xD1FA00u  /* u24: offset from CA:0000 of each map's entrance script */
#define enemy_shape_bank                 0xD20000u  /* u8: start of bank $D2, from which the addresses of the enemies' shapes are counted */
#define animation_colours                0xD26000u  /* u16[8]: palettes of animations, 8 colours each */
#define item_kind_names                  0xD26F00u  /* u8[224]: words for the kinds of items, seven letters each (US) */
#define enemy_pictures                   0xD27000u  /* u8[2080]: entries of five bytes: place of the tiles, colours and flags, shape */
#define enemy_palette_colours            0xD27820u  /* u8[12288]: palettes of 8 colours, 16 bytes each */
#define small_shapes_address             0xD2A820u  /* u16: where in the bank the shapes of 8 by 8 tiles are */
#define large_shapes_address             0xD2A822u  /* u16: where in the bank the shapes of 16 by 16 tiles are */
#define item_names                       VER(0xD2B300u, 0xE6F700u)  /* u8[3328]: names of the items, thirteen letters each; nine in the Japanese version */
#define world_color_sets                 0xD2EC00u  /* u16[512]: colors: ground of the first and the second world, then sprites of each */
#define menu_shading_sum_tables          0xD4CA71u  /* u16[3]: for each arrangement of windows the line table that adds the shading's grey or takes it away */
#define menu_shading_grey_tables         0xD4CA7Cu  /* u16[3]: for each arrangement of windows the line table of the shading's grey */
#define ending_ground_whole_tables       0xD4CBE7u  /* u8[21]: three line tables that point at the matrix numbers for a ground that fills the picture */
#define ending_horizon_haze              0xD4CC98u  /* u8[141]: line table of the haze above the horizon: CGWSEL, CGADSUB, COLDATA and SETINI */
#define ending_ground_split_tables       0xD4CD25u  /* u8[21]: three line tables that point at the matrix numbers for a ground below an upright part */
#define ending_split_scroll_table        0xD4CD3Au  /* u8[7]: line table that points at the scroll of the upper and the lower part */
#define ending_split_centre_table        0xD4CD41u  /* u8[7]: line table that points at the matrix centre of the upper and the lower part */
#define animation_headers                0xD4D000u  /* u8[6]: headers of animation pictures, 6 bytes each */
#define frame_pointers                   VER(0xD4DF3Cu, 0xD4DF36u)  /* u16[2948]: where in bank $D1 each animation frame's list begins; the next entry is where it ends */
#define item_data                        0xD85000u  /* u8[7680]: 30 bytes for each item */
#define esper_data                       VER(0xD86E00u, 0xE6F567u)  /* u8[11]: 11 bytes for each esper: five pairs of speed and spell, then the bonus at a new level */
#define command_names                    VER(0xD8CEA0u, 0xECE300u)  /* u8[7]: names of the battle commands, seven letters each */
#define menu_text_colours                0xD8E800u  /* u16[80]: colours of the menu's letters and windows */
#define config_bar_colours               0xD8E880u  /* u16[16]: colours 64 to 79 of the settings screen */
#define menu_second_sprite_colours       0xD8E8A0u  /* u16[16]: second sprite palette in the main menu */
#define menu_last_sprite_colours         0xD8E8B8u  /* u16[4]: last four colours of the eighth sprite palette in the menu */
#define menu_hand_colours                0xD8E8C0u  /* u16[4]: last four colours of the seventh sprite palette in the menu */
#define name_letters                     0xD8E8C8u  /* u8[70]: letters a name may be made of, ten to a row */
#define owned_word                       VER(0xD8E90Eu, 0xD8E990u)  /* u8[9]: the word shown beside the count in the item list, ended by 0 */
#define figure_pictures                  VER(0xD8E917u, 0xD8E9A1u)  /* u16[23]: list of pictures for each walking figure in the menu */
#define shop_sign_across                 VER(0xD8EBB1u, 0xD8EC3Bu)  /* u8[14]: place across of the sign beside each figure in a shop */
#define shop_sign_down                   VER(0xD8EBBFu, 0xD8EC49u)  /* u8[14]: place down of the sign beside each figure in a shop */
#define ailment_pictures                 VER(0xD8EC25u, 0xD8ECAFu)  /* u16[7]: list of pictures for each ailment shown beside a party member */
#define page_mark_pictures               VER(0xD8EC6Bu, 0xD8ECF5u)  /* u16[2]: the two pictures of the mark at the left edge of an item's pages */
#define tile_properties_offsets          0xD9CD10u  /* u16[42]: offset of each packed set of tile properties from D9:A800 */
#define map_layout_offsets               0xD9CD90u  /* u24[351]: offset of each packed layout from D9:D1B0 */
#define battle_magic_points              VER(0xDFB400u, 0xD0FE00u)  /* u8[512]: magic points for learning that each battle gives */
#define colosseum_matches                VER(0xDFB600u, 0xD0F200u)  /* u8[1024]: 4 bytes for each item bet: monster, one not used by the menu, prize, whether the prize is secret */
#define map_tile_set_offsets             0xDFBA00u  /* u24[76]: offset of each packed tile set from DE:0000 */
#define tile_exits_offsets               0xDFBB00u  /* u16[512]: where each map's single tile exits begin, from the table's start; the exits follow */
#define map_graphics_offsets             0xDFDA00u  /* u24[82]: offset of each set of map graphics from DF:DB00 */
#define flight_shake_noise               0xE00000u  /* u8: start of a bank of other data, read as chance by the shaken flight */
#define moving_tile_pictures             0xE60000u  /* u8[32768]: pictures of the map tiles that move, 128 bytes to each picture of a group */
#define object_colour_sets               0xE68000u  /* u16[592]: sets of sixteen colours; the first eight are the objects' palettes */
#define layer3_graphics_offsets          0xE6CD60u  /* u24[19]: offset of each packed set of layer 3 graphics from E6:8780 */
#define layer3_anim_packed               0xE6CDA0u  /* u24[7]: where each packed moving picture starts, counted from E6:CDC0 */
#define palette_cycle_colors             0xE6F200u  /* u16: colours of the moving groups, 32 bytes to a step */
#define sword_skill_levels               0xE6F490u  /* u8[8]: levels at which Cyan learns */
#define blitz_levels                     0xE6F498u  /* u8[8]: levels at which Sabin learns */
#define level_hp_gains                   0xE6F4A0u  /* u8[98]: hit points gained at each level */
#define level_mp_gains                   0xE6F502u  /* u8[98]: magic points gained at each level */
#define starting_lores                   0xE6F564u  /* u8[3]: one bit for each lore known at the start */
#define spell_names                      VER(0xE6F567u, 0xED7400u)  /* u8[378]: names of the spells, seven letters each, the first a little picture (US) */
#define esper_names                      VER(0xE6F6E1u, 0xED750Eu)  /* u8[216]: names of the espers, eight letters each */
#define attack_names                     VER(0xE6F7B9u, 0xED75E6u)  /* u8[500]: names of the attacks from $51 on, ten letters each (US) */
#define magitek_names                    VER(0xE6F9ADu, 0xED7776u)  /* u8[80]: names of the eight Magitek attacks */
#define lore_names                       VER(0xE6F9FDu, 0xED7400u)  /* u8[240]: 24 lores, ten letters each (US) */
#define summon_act_names                 VER(0xE6FE8Fu, 0xED7B5Eu)  /* u8[270]: names of the Espers' acts, 10 letters each, 9 in the Japanese version */
#define dance_names                      VER(0xE6FF9Du, 0xED7C6Cu)  /* u8[96]: 8 dances, twelve letters each (US) */
#define battle_background_records        0xE70000u  /* u8[6]: three tile sets, two maps, colours; six bytes to a background */
#define battle_background_colours        0xE70150u  /* u16[48]: three palettes to a set, 96 bytes */
#define background_tile_addresses        0xE71650u  /* u24: address of each tile set */
#define arena_tiles_first                0xE7168Cu  /* u24: address of the packed first half of the arena's tiles */
#define arena_tiles_second               0xE71692u  /* u24: address of the packed second half of the arena's tiles */
#define background_map_addresses         0xE71848u  /* u16: address of each packed map in the bank */
#define arena_map_address                0xE7187Au  /* u16: address in bank $E7 of the arena's packed tile map */
#define enemy_tiles                      0xE97000u  /* u8: tiles of the enemies' pictures */
#define terra_spell_levels               0xECE3C0u  /* u8[32]: pairs of spell and level */
#define celes_spell_levels               0xECE3E0u  /* u8[32]: pairs of spell and level */
#define weapon_animations                0xECE400u  /* u8[8]: records of weapon animations, 8 bytes each */
#define weapon_animations_second         0xECE6E8u  /* u8[8]: the second table of them */
#define size_placed_step_choice          0xECE800u  /* u8[256]: by enemy number, which step battle $23F uses; 0 for the top of the screen */
#define window_graphics                  0xED0000u  /* u8[7168]: graphics of the eight window styles, 28 characters each */
#define starting_window_colours          0xED1C02u  /* u8[14]: window colours at the start */
#define portraits                        0xED1D00u  /* u8[15200]: 25 tiles for each portrait */
#define portrait_palettes                0xED5860u  /* u16[304]: 32 bytes for each character portrait */
#define menu_sprite_tiles                0xED5AC0u  /* u8[5120]: tiles of the menu's sprites */
#define letter_colours_start             0xED62C0u  /* u16[16]: colours for the battle's texts */
#define text_block_colours_start         0xED62E8u  /* u16[12]: usual colours of the 12 at text_block_colours */
#define look_colours                     0xED6300u  /* u8[192]: sets of colours for the party, 32 bytes apart */
#define item_texts                       0xED6400u  /* u8: descriptions of the items */
#define lore_names_jp                    0xED77B6u  /* u8[192]: names of the 24 lores in the Japanese version, eight letters each */
#define item_text_offsets                0xED7AA0u  /* u16[256]: where each item's description begins */
#define character_starting_data          0xED7CA0u  /* u8[1408]: starting figures, 22 bytes each */
#define start_attack                     0xED7CAAu  /* u8: attack a character has by himself; 22 bytes apart */
#define start_defences                   0xED7CABu  /* u8[2]: his own defence and magic defence */
#define start_evasions                   0xED7CADu  /* u8[2]: his own evasion and magic evasion */
#define start_run_factor                 0xED7CB5u  /* u8: low two bits: how well he runs away */
#define level_experience                 0xED8220u  /* u16[98]: experience for each level in eighths */
#define items_not_chosen                 0xED82E4u  /* u8[10]: items the choice of the best equipment passes over */
#define map_chest_offsets                0xED82F4u  /* u16[416]: where each map's chests begin in map_chests */
#define map_chests                       0xED8634u  /* u8[1430]: chests, five bytes each: x, y, flag number with the kind, contents */
#define ground_dance                     0xED8E5Bu  /* u8: the dance each battle ground teaches, top bit set for none */
#define map_property_records             0xED8F00u  /* u8[13695]: 33 bytes for each of 415 maps */
#define map_palettes                     0xEDC480u  /* u16[6144]: background colours of the maps, 128 each */
#define long_exits_offsets               0xEDF480u  /* u16[512]: where each map's long exits begin, from the table's start; the exits follow */
#define world_program_start              0xEE0000u  /* u8: first bytes of the world map's program, read as chance */
#define blast_records                    0xEE100Eu  /* u16[54]: nine blasts of six words: middle across and down, radius, growth, limit, frames to wait */
#define trench_battle_mosaic             0xEE1907u  /* u8[41]: mosaic of each frame when a battle comes in the trench, ended by $FF */
#define walk_battle_zoom                 VER(0xEE224Eu, 0xEE2248u)  /* u8[68]: ground scale and brightness of each frame when a battle comes on foot */
#define trench_row_scales                VER(0xEE29D1u, 0xEE29CBu)  /* u8[40]: scale of each row of the tunnel by its distance */
#define trench_bend_scales               VER(0xEE29F9u, 0xEE29F3u)  /* u8[25]: how much of the depth each row of the tunnel takes, by its distance */
#define trench_shapes                    VER(0xEE2B32u, 0xEE2B2Cu)  /* u8[960]: shapes of the tunnel's rows: twelve dots of across, down and the offset of the picture */
#define trench_course                    VER(0xEE2EF2u, 0xEE2EECu)  /* u8[260]: the course of the Serpent Trench: steps of bend down, bend across, shapes, bend parts and order */
#define trench_turn_times                VER(0xEE324Fu, 0xEE3249u)  /* u8[8]: frames for an order that turns the picture to smaller angles */
#define world_airship_attitudes          VER(0xEE4566u, 0xEE4560u)  /* u8[12]: airship picture by turning (from 1, 5 and 9) and by climbing */
#define world_walk_poses                 VER(0xEE4842u, 0xEE483Cu)  /* u8[16]: 4 poses for each way the leader faces */
#define world_pose_first_half            VER(0xEE4852u, 0xEE484Cu)  /* u8[128]: for each pose, whether its first half is drawn the other way */
#define world_pose_second_half           VER(0xEE48D2u, 0xEE48CCu)  /* u8[128]: for each pose, whether its second half is drawn the other way */
#define world_line_of_distance           VER(0xEE4952u, 0xEE494Cu)  /* u8[178]: line of the screen for a place from 122 dots above the party to 55 below */
#define world_leap_airship_pictures      VER(0xEE4DE3u, 0xEE4DDDu)  /* u8[5]: pictures of the airship when the figure falls from it: four shown in turn while it sinks, and one before that */
#define world_spray_pictures             VER(0xEE5196u, 0xEE5190u)  /* u8[43]: picture of a drop or puff: six stages for each step of the airship's height */
#define beam_puff_pictures               VER(0xEE51A8u, 0xEE51A2u)  /* u8[7]: pictures of the puffs in the beam scene, by turn */
#define lone_flyer_pictures              VER(0xEE5350u, 0xEE534Au)  /* u8[4]: the four pictures of the lone flying figure */
#define world_picture_offsets_rom        VER(0xEE573Eu, 0xEE5738u)  /* u16[108]: where each sprite picture starts, copied to work RAM */
#define world_pictures_rom               VER(0xEE5816u, 0xEE5810u)  /* u8[5078]: the sprite pictures, copied to work RAM */
#define pad_cross_degrees                VER(0xEE6D2Fu, 0xEE6D29u)  /* u16[11]: which way the cross points, in degrees to the left of up */
#define world_bit_masks                  VER(0xEE7CFAu, 0xEE7CF4u)  /* u8[8]: 1, 2, 4 and so on to 128, for event flags */
#define world_dust_clouds_start          VER(0xEE8066u, 0xEE8060u)  /* u8[36]: the six clouds as they start */
#define world_songs_airship              VER(0xEE8389u, 0xEE8383u)  /* u8[4]: songs for flying: two for each world, by an event flag */
#define world_songs_chocobo              VER(0xEE838Du, 0xEE8387u)  /* u8[4]: songs for riding: two for each world, by an event flag */
#define world_songs_walking              VER(0xEE8391u, 0xEE838Bu)  /* u8[4]: songs for walking: two for each world, by an event flag */
#define tunnel_song                      VER(0xEE8395u, 0xEE838Fu)  /* u8: music of the tunnel ride */
#define sea_floor_songs                  VER(0xEE8397u, 0xEE8391u)  /* u8[2]: music of the sea floor, by bit 0 of $1EB7 */
#define boarding_view_steps              VER(0xEE98F1u, 0xEE98E8u)  /* u8[224]: how the view moves between ground and air, 32 rows: two words, three bytes */
#define tunnel_picture_dots              VER(0xEE99D1u, 0xEE99C8u)  /* u16[13]: dots in a picture of the tunnel ride by size, 3 to 16 squared; the first is not used */
#define tunnel_picture_widths            VER(0xEE99EBu, 0xEE99E2u)  /* u16[13]: dots in a row of a picture of the tunnel ride by size; the first is not used */
#define world_tile_kinds                 VER(0xEE9B14u, 0xEE9B0Bu)  /* u16[512]: bits of each tile of the two worlds: 1 bars a mount, $10 bars walking, $20 overgrown, $40 battles, high byte the battle ground */
#define backdrop_tiles_pointer           0xEEB206u  /* u24: pointer to the packed tiles of the backdrop above the ground */
#define backdrop_map_pointer             0xEEB209u  /* u24: pointer to the packed map of that backdrop */
#define world_party_sprites_1            0xEEB20Cu  /* u24: packed sprites for the airship and the walking party, first world */
#define world_map_packed_1               0xEEB20Fu  /* u24: packed map of the first world */
#define world_tiles_packed_1             0xEEB212u  /* u24: packed ground tiles of the first world */
#define tunnel_pictures_pointer          0xEEB215u  /* u24: pointer to the packed pictures of the tunnel ride */
#define tunnel_colours_pointer           0xEEB21Bu  /* u24: pointer to the 256 colors of the tunnel ride */
#define world_tiles_packed_2             0xEEB21Eu  /* u24: packed ground tiles of the second world */
#define world_map_packed_2               0xEEB224u  /* u24: packed map of the second world */
#define sea_floor_map_pointer            0xEEB227u  /* u24: pointer to the packed map of the sea floor */
#define sea_floor_tiles_pointer          0xEEB22Au  /* u24: pointer to the packed ground tiles of the sea floor */
#define world_chocobo_sprites            0xEEB230u  /* u24: packed sprites for riding a chocobo */
#define beam_scene_colours_pointer       0xEEB236u  /* u24: pointer to the 16 colors of the scene with the swinging beams */
#define world_flier_colors_pointer       0xEEB23Cu  /* u24: where the 16 colors of the flier without a shadow are */
#define world_common_sprites             0xEEB242u  /* u24: packed sprites that every way to travel uses */
#define world_more_sprites               0xEEB245u  /* u24: packed second set of sprites for the airship and the walking party */
#define world_more_chocobo_sprites       0xEEB248u  /* u24: packed second set of sprites for riding a chocobo */
#define world_sprites_1                  0xEEB24Bu  /* u24: packed sprites that go with the first world */
#define world_sprites_2                  0xEEB24Eu  /* u24: packed sprites that go with the second world */
#define world_party_sprites_2            0xEEB251u  /* u24: pointer to packed sprites for the airship and the walking party, second world; scenes and a script command use them too */
#define far_flight_colours_pointer       0xEEB254u  /* u24: pointer to the background colors of the flight seen from afar */
#define world_map_change_lists           0xEEB260u  /* u24[3]: for each world the list of map changes made by event bits; the third is only an end */
#define airship_deck_script              0xEEB269u  /* u24: script started by X on the airship, counted from CA:0000 */
#define world_script_after_menu          0xEEB26Cu  /* u24: world script to run when the menu has answered 2 */
#define airship_tile_script              0xEEB26Fu  /* u24: script that A starts on the airship's tile instead of boarding, counted from CA:0000 */
#define world_landing_script_second      0xEEB272u  /* u24: script at the second marked landing place, counted from CA:0000 */
#define world_landing_script_first       0xEEB275u  /* u24: script at the first marked landing place, counted from CA:0000 */
#define world_script_walk_battle         0xEEB278u  /* u24: event to run after a battle on foot, when bit 7 of $1DD1 is set */
#define world_script_flight_battle       0xEEB27Bu  /* u24: event to run after a battle in the air, when bit 0 of $1DD2 is set */
#define world_sine_table                 0xEFFEF1u  /* u8[90]: size of the sine of 0 to 89 degrees; the next table goes on from it */
#define world_cosine_table               0xEFFF4Bu  /* u8[181]: size of the cosine of each degree of a half turn, 255 for one */
#endif
