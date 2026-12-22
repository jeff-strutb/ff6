/* ram.h: work RAM and cartridge RAM.
   Written by tools/ff6/gen.py; do not edit. */
#ifndef FF6_RAM_H
#define FF6_RAM_H
#define saved_games                      0x306000u  /* u8[7680]: three saved games, 2560 bytes each */
#define saved_last_place                 0x307FF0u  /* u8: which place was saved to last, 1 to 3 */
#define saved_random_start               0x307FF1u  /* u8: moves on by 13 each time a game is loaded, starts the random numbers */
#define save_memory_mark                 0x307FF8u  /* u16[4]: $E41B four times once the cartridge RAM has been written */
#define misread_exit_byte                0x65F001u  /* u8: not a table: the byte that misread code compares with after an exit that notes the way back, found at the exit's offset from here */
#define battle_work_ram                  0x7E0000u  /* u8[4]: the first bytes of work RAM, only used with an address as index: a menu's or a spell list's entry */
#define world_direct_page                0x7E0000u  /* u8[4]: start of the world map's direct page, for clearing it or copying it whole; the unpacker counts its window at the top of the bank from it too */
#define zero_word                        0x7E0000u  /* u16: always 0; loaded to clear a register or an index */
#define all_ones_word                    0x7E0002u  /* u16: always $FFFF on the field; used to turn all bits of a number round, as for making a speed negative */
#define record_name_letters              0x7E0002u  /* u8: only used with a character record's address as index, for the letters of the name in it */
#define battle_pad_repeating             0x7E0004u  /* u16: the pad's buttons as the battle menus take them, with repeats while held */
#define cutscene_pad_held                0x7E0004u  /* u16: in a cutscene, the first pad's buttons held now */
#define pads_bare_buttons                0x7E0004u  /* u16: buttons held on either pad, before the player's layout is applied; in the ending recorded buttons that move the camera */
#define world_pad_held                   0x7E0004u  /* u16: buttons held now on either pad, before the player's layout: low byte $80 A, $40 X, $20 L, $10 R; high byte $80 B, $40 Y, $10 Start, then up, down, left, right */
#define battle_pad_held                  0x7E0006u  /* u16: buttons held now, by the player's own layout */
#define cutscene_pad_pressed             0x7E0006u  /* u16: in a cutscene, buttons newly pressed, a frame late */
#define menu_buttons_held                0x7E0006u  /* u16: buttons held now, by the player's own layout */
#define pad_pressed_low                  0x7E0006u  /* u8: buttons just pressed, low byte: bit 7 is A */
#define world_buttons_held               0x7E0006u  /* u16: buttons held now by the player's own layout; the pad reading sets it, the world map only clears it */
#define pad_high                         0x7E0007u  /* u8: buttons, high byte: bits 0 to 3 right, left, down, up */
#define battle_pad_new                   0x7E0008u  /* u16: buttons pressed since the frame before, by the player's own layout */
#define cutscene_pad_before              0x7E0008u  /* u16: in a cutscene, the buttons held a frame ago */
#define menu_buttons_new                 0x7E0008u  /* u16: buttons pressed since the last frame, by the player's own layout */
#define world_buttons_new                0x7E0008u  /* u16: buttons newly pressed, by the player's own layout */
#define battle_pad_bare                  0x7E000Au  /* u16: buttons held on either pad, before the player's own layout is applied */
#define cutscene_sprite_next             0x7E000Au  /* u16: where in the sprite list the next sprite goes */
#define menu_buttons_repeating           0x7E000Au  /* u16: the same, but a button held down comes again and again */
#define world_buttons_repeating          0x7E000Au  /* u16: buttons with repeats while held; the world map only clears it */
#define cutscene_sprite_bits_next        0x7E000Cu  /* u16: where the size bits of the present four sprites go */
#define menu_buttons_before              0x7E000Cu  /* u16: buttons held at the last reading */
#define world_buttons_before             0x7E000Cu  /* u16: buttons held at the last reading of the pad; the world map only clears it */
#define battle_clock                     0x7E000Eu  /* u16: the display's count of frames in which the battle is not paused; the battle's own clock steps by it */
#define cutscene_send_size               0x7E000Eu  /* u16: bytes the cutscene's vertical blank sends to video memory */
#define menu_sprite_place                0x7E000Eu  /* u16: the menu program's place for its next sprite; the world map only clears it */
#define vblank_scratch_1                 0x7E000Eu  /* u16: scratch of the vertical blank's work: low word of a person's pictures in ROM, or the strength of the tint */
#define cutscene_send_vram               0x7E0010u  /* u16: where in video memory the block goes, $FFFF for nothing to send */
#define display_call_member              0x7E0010u  /* u8: a member's number handed to a routine of the display, top bit set when he controls an enemy */
#define display_scratch_1                0x7E0010u  /* u16: scratch word 1 of the battle display's main program, which the frame interrupt leaves alone: mostly loop counts and the low word of a pointer */
#define menu_sprite_bits_place           0x7E0010u  /* u16: where the size bits of the next four sprites go */
#define vblank_scratch_2                 0x7E0010u  /* u16: scratch of the vertical blank's work: bank of a person's pictures with the length of a piece above it, or a fade's step */
#define cutscene_send_from               0x7E0012u  /* u24: address of the block that the vertical blank sends to video memory */
#define display_scratch_2                0x7E0012u  /* u16: scratch word 2 of the battle display's main program, which the frame interrupt leaves alone: mostly loop counts, second numbers and a pointer's bank */
#define menu_send_first_size             0x7E0012u  /* u16: first block for video memory: how many bytes, 0 for no block */
#define pose_list_offset                 0x7E0012u  /* u16: offset of the pose being sent in the list of its six pieces */
#define display_scratch_3                0x7E0014u  /* u16: scratch word 3 of the battle display's main program, which the frame interrupt leaves alone: mostly places and amounts in work */
#define menu_send_first_to               0x7E0014u  /* u16: first block for video memory: where it goes */
#define tile_slot_place_offset           0x7E0014u  /* u16: offset in the table of video memory places of the tile slot being sent */
#define cutscene_countdown               0x7E0015u  /* u16: frames left of the scene's step, counted down in the vertical blank */
#define display_scratch_4                0x7E0016u  /* u16: scratch word 4 of the battle display's main program, which the frame interrupt leaves alone: mostly places and amounts in work */
#define menu_send_first_from             0x7E0016u  /* u24: first block for video memory: where it is */
#define pose_second_row_vram             0x7E0016u  /* u16: video memory address of the second row of tiles of the pose being sent */
#define cutscene_frame_ready             0x7E0017u  /* u8: not 0 while a finished frame waits for the vertical blank */
#define cutscene_frame_count             0x7E0018u  /* u8: counts the cutscene's frames */
#define display_scratch_5                0x7E0018u  /* u16: scratch word 5 of the battle display's main program, which the frame interrupt leaves alone: mostly sums and loop counts */
#define tile_slots_left                  0x7E0018u  /* u16: tile slots still to send in this vertical blank */
#define cutscene_step                    0x7E0019u  /* u8: which step of the scene runs; top bit set ends the scene */
#define menu_send_second_size            0x7E0019u  /* u16: second block for video memory: how many bytes */
#define world_leave_asked                0x7E0019u  /* u16: not 0 when the world map is to be left: $FF for another map, bit 0 while the airship sinks, bit 2 when it is down */
#define cutscene_cleared_byte            0x7E001Au  /* u8: set to 0 at the start, never read */
#define display_scratch_6                0x7E001Au  /* u16: scratch word 6 of the battle display's main program, which the frame interrupt leaves alone: mostly offsets and steps */
#define field_scratch_1                  0x7E001Au  /* u16: scratch word, mostly used as two bytes: a number put aside, a count of rounds, tile and attributes of a sprite's upper half */
#define cutscene_task_address            0x7E001Bu  /* u16: code address of the task that is running */
#define menu_send_second_to              0x7E001Bu  /* u16: second block for video memory: where it goes, 0 for no block */
#define display_scratch_7                0x7E001Cu  /* u16: scratch word 7 of the battle display's main program, which the frame interrupt leaves alone: mostly table sizes, offsets and steps */
#define field_scratch_2                  0x7E001Cu  /* u16: scratch word: tile and attributes of a sprite's lower half, or two bytes put aside */
#define world_next_map_place             0x7E001Cu  /* u16: place on the map that is opened next: across, then down */
#define cutscene_task_now                0x7E001Du  /* u16: the task at work, as its offset in the task tables */
#define menu_send_second_from            0x7E001Du  /* u24: second block for video memory: where it is */
#define display_scratch_8                0x7E001Eu  /* u16: scratch word 8 of the battle display's main program, which the frame interrupt leaves alone: mostly flags, sizes and offsets */
#define field_scratch_3                  0x7E001Eu  /* u16: scratch word: a table's end, an offset, a result, a sprite's place across, or a tile's column and row */
#define world_flight_off                 0x7E001Eu  /* u16: parts of the flight switched off: 1 pad, 2 turning, 4 backdrop, 8 leaning, $10 pitching, $40 climbing; $20 lets the ground go by a heading of its own */
#define cutscene_task_count              0x7E001Fu  /* u16: how many tasks there are */
#define display_scratch_9                0x7E0020u  /* u16: scratch word 9 of the battle display's main program, which the frame interrupt leaves alone: used by the numbers' tiles and the round and three-cornered windows */
#define field_scratch_4                  0x7E0020u  /* u16: scratch word: an offset, a level, a colour part, or a slope */
#define menu_wait_frames                 0x7E0020u  /* u16: frames until a fade, a slide or a pause is over; the vertical blank counts it down */
#define world_view_mode                  0x7E0020u  /* u16: how the party travels and the world is seen: 1 airship, 2 chocobo, 3 on foot, 4 along the sea floor */
#define cutscene_sprites_left            0x7E0021u  /* u16: sprites not yet used in this frame */
#define display_scratch_10               0x7E0022u  /* u16: scratch word 10 of the battle display's main program, which the frame interrupt leaves alone: often a factor to multiply, a place across or a value from a script */
#define field_scratch_5                  0x7E0022u  /* u16: scratch word: a sum, a count of lines, or a sprite's place down */
#define menu_swap_wait                   0x7E0022u  /* u8: frames left of the change of two party members */
#define world_brightness_wanted          0x7E0022u  /* u8: brightness the world map's screen goes toward, 0 to 15 */
#define cutscene_sprite_bits_turn        0x7E0023u  /* u8: counts four sprites down, 3 to 0, for each byte of size bits */
#define menu_blank_count                 0x7E0023u  /* u8: goes up by one in each vertical blank */
#define world_brightness                 0x7E0023u  /* u8: brightness of the world map's screen now; 0 turns it off */
#define cutscene_sprite_bits             0x7E0024u  /* u8: the size bits gathered so far */
#define display_scratch_11               0x7E0024u  /* u16: scratch word 11 of the battle display's main program, which the frame interrupt leaves alone: often the second factor, a place down or a size */
#define field_scratch_6                  0x7E0024u  /* u16: scratch word: a sum, a slope, or a sprite's place down */
#define menu_frame_ready                 0x7E0024u  /* u8: not 0 while the menu waits for the vertical blank with a finished frame */
#define world_frames_passed              0x7E0024u  /* u8: counted up in each vertical blank and cleared by who waits for it; in the tunnel ride not 0 when a drawn picture is ready to be sent */
#define cutscene_layer1_scroll_x         0x7E0025u  /* u16: layer 1's scroll across in a cutscene */
#define menu_main_choice                 0x7E0025u  /* u8: what was chosen in the main menu: 1 skills, 2 equipment, 3 relics, 4 status */
#define display_scratch_12               0x7E0026u  /* u16: scratch word 12 of the battle display's main program, which the frame interrupt leaves alone: often the product of the two before it, or the third of a set of numbers */
#define field_scratch_7                  0x7E0026u  /* u16: scratch word: a place or distance across, a width, or a sprite's lower edge */
#define menu_step                        0x7E0026u  /* u8: the step the menu or the ending's scene is at, $FF to leave */
#define world_speed                      0x7E0026u  /* u24: forward speed over the world map, in 256ths of a pixel; the third byte is only cleared */
#define cutscene_layer1_scroll_y         0x7E0027u  /* u16: layer 1's scroll down in a cutscene */
#define menu_step_next                   0x7E0027u  /* u8: the step that follows when the fade or slide is over */
#define display_scratch_13               0x7E0028u  /* u16: scratch word 13 of the battle display's main program, which the frame interrupt leaves alone: often the fourth of a set of numbers, or a part of a colour */
#define field_scratch_8                  0x7E0028u  /* u16: scratch word: a place or distance down, a height, or a count of lines */
#define menu_chosen_number               0x7E0028u  /* u8: number of what was chosen first: a member's place in the party, a place in a list, the caret in a name, the cast member; in a shop how many to buy or sell */
#define cutscene_layer2_scroll_x         0x7E0029u  /* u16: layer 2's scroll across in a cutscene */
#define menu_text_attribute              0x7E0029u  /* u8: upper tile map byte written with each letter: palette and priority */
#define world_turn_speed                 0x7E0029u  /* u16[2]: turning speed in 256ths of a degree a frame, signed, 32 bits; in the trench 24 bits, and the fourth byte is which way the sway goes */
#define display_scratch_14               0x7E002Au  /* u16: scratch word 14 of the battle display's main program, which the frame interrupt leaves alone: rarely used: a colour's parts, layer map flags, bits of targets */
#define field_scratch_pointer            0x7E002Au  /* u24: scratch pointer: a 24-bit address, or in its low word the column and row of a tile */
#define menu_list_kind                   0x7E002Au  /* u8: which routine draws the list after a page is turned: 0 items, 1 magic, 2 lores, 3 rages, 4 espers, 5 gear */
#define cutscene_layer2_scroll_y         0x7E002Bu  /* u16: layer 2's scroll down in a cutscene */
#define menu_task_routine                0x7E002Bu  /* u16: address of the task being called */
#define battle_nmi_scratch_1             0x7E002Cu  /* u16: scratch word 1 of the battle's frame interrupt, its figures and menus, and of setup that uses the same routines: a number to divide or shift, a tile or a text's flags */
#define cutscene_layer3_scroll_x         0x7E002Du  /* u16: scroll across of the third layer */
#define field_scratch_pointer_2          0x7E002Du  /* u24: second scratch pointer: a 24-bit address, or a word kept beside the first one */
#define menu_task_slot                   0x7E002Du  /* u16: slot of the task being called */
#define world_climb_speed                0x7E002Du  /* s16: what the height changes by in a frame, signed */
#define battle_nmi_scratch_2             0x7E002Eu  /* u16: scratch word 2 of the battle's frame interrupt, its figures and menus, and of setup that uses the same routines: a divisor, a step or a second value */
#define cutscene_layer3_scroll_y         0x7E002Fu  /* u16: scroll down of the third layer */
#define menu_task_count                  0x7E002Fu  /* u16: number of tasks running */
#define world_height                     0x7E002Fu  /* u16: height above the ground, 0 to $7E00 */
#define battle_nmi_scratch_3             0x7E0030u  /* u16: scratch word 3 of the battle's frame interrupt, its figures and menus, and of setup that uses the same routines: a quotient, a step or a third value */
#define beam_third_slope                 0x7E0030u  /* u16: slope of the beam of light's third side, which one edge takes on from the middle corner down */
#define cutscene_line_channels           0x7E0031u  /* u8: channels that send line by line, for HDMAEN */
#define menu_sprites_left                0x7E0031u  /* u16: sprites that are still free in the sprite list this frame */
#define world_pad_before                 0x7E0031u  /* u16: buttons that were held in the frame before */
#define battle_nmi_scratch_4             0x7E0032u  /* u16: scratch word 4 of the battle's frame interrupt, its figures and menus, and of setup that uses the same routines: a remainder, a colour or a sum in work */
#define beam_middle_line                 0x7E0032u  /* u8: line of the beam of light's middle corner, where one edge changes its slope */
#define cutscene_brightness              0x7E0032u  /* u8: screen brightness for the next frame, $80 for off */
#define cutscene_task_signals            0x7E0033u  /* u8: signs to the tasks: bit 7 ends the title's waves, bit 6 the plain picture tasks */
#define menu_sprite_bits_turn            0x7E0033u  /* u8: counts four sprites down, 3 to 0, for each byte of size bits */
#define world_place_x_fraction           0x7E0033u  /* u8: fraction of a dot below the place across, in 256ths */
#define battle_nmi_scratch_5             0x7E0034u  /* u16: scratch word 5 of the battle's frame interrupt, its figures and menus, and of setup that uses the same routines: a colour or a sum in work */
#define cutscene_random_count            0x7E0034u  /* u8: goes up with each random byte taken; the place in the random table, or added to it */
#define menu_sprite_bits                 0x7E0034u  /* u8: the size bits gathered so far */
#define world_place_x                    0x7E0034u  /* u16: place on the world map across, in dots; in the trench the offset of the next step of the course */
#define cutscene_random_first            0x7E0035u  /* u8: in the same scene, the first of the two bytes added */
#define menu_layer1_across               0x7E0035u  /* u16: place of the first layer, across */
#define battle_nmi_scratch_6             0x7E0036u  /* u16: scratch word 6 of the battle's frame interrupt, its figures and menus, and of setup that uses the same routines: mostly the place across, or an offset */
#define layer3_priority_bit              0x7E0036u  /* u16: priority bit for layer 3's tilemap words, in the high byte's place: $20 when the layer stands before everything */
#define title_flash_count                0x7E0036u  /* u8: goes up with each flash of lightning in the title */
#define trench_row                       0x7E0036u  /* u8: row of the ring of bends the party is in */
#define menu_layer1_down                 0x7E0037u  /* u16: place of the first layer, down */
#define walkers_across                   0x7E0037u  /* u8: what all the walkers' pieces share of their place across: always 0 */
#define world_place_y_fraction           0x7E0037u  /* u8: fraction of a dot below the place down, in 256ths */
#define battle_nmi_scratch_7             0x7E0038u  /* u16: scratch word 7 of the battle's frame interrupt, its figures and menus, and of setup that uses the same routines: mostly the place down, or an offset */
#define walkers_down                     0x7E0038u  /* u8: what all the walkers' pieces share of their place down: their bobbing */
#define world_place_y                    0x7E0038u  /* u16: place on the world map down, in dots; in the trench the row of the ring being worked on */
#define march_walker_x                   0x7E0039u  /* u8[3]: place across of each of the three walkers */
#define menu_layer2_across               0x7E0039u  /* u16: place of the second layer, across */
#define vram_send_length                 0x7E0039u  /* u16: bytes to send, for a routine that sends a block to video memory and that nothing calls */
#define battle_nmi_scratch_8             0x7E003Au  /* u16: scratch word 8 of the battle's frame interrupt, its figures and menus, and of setup that uses the same routines: mostly tile and attributes, or a count */
#define trench_angle_part                0x7E003Au  /* u8: part of a degree of the angle the trench's picture is turned by */
#define menu_layer2_down                 0x7E003Bu  /* u16: place of the second layer, down */
#define trench_angle                     0x7E003Bu  /* u16: angle the trench's picture is turned by, 0 to 359 degrees */
#define vram_send_to                     0x7E003Bu  /* u16: video memory address a block or an object's picture is sent to */
#define battle_nmi_scratch_9             0x7E003Cu  /* u16: scratch word 9 of the battle's frame interrupt, its figures and menus, and of setup that uses the same routines: mostly a tile's base, a count or an offset */
#define march_walker_y                   0x7E003Cu  /* u8[3]: place down of each of the three walkers */
#define world_gone_x                     0x7E003Cu  /* s16: how far the party went across since the last new column of ground, in 256ths of a dot */
#define menu_layer3_across               0x7E003Du  /* u16: place of the third layer, across */
#define trench_matrix_a                  0x7E003Du  /* u16: first and fourth number of the turned trench picture's matrix; in flight only part of the scroll that is kept and put back */
#define battle_nmi_scratch_10            0x7E003Eu  /* u16: scratch word 10 of the battle's frame interrupt, its figures and menus, and of setup that uses the same routines: a place in a list of pieces, a line or a distance */
#define menu_layer3_down                 0x7E003Fu  /* u16: place of the third layer, down */
#define mode7_centre_x                   0x7E003Fu  /* u16: centre of the mode 7 picture, across */
#define trench_matrix_b                  0x7E003Fu  /* u16: second number of the turned trench picture's matrix */
#define battle_nmi_scratch_11            0x7E0040u  /* u16: scratch word 11 of the battle's frame interrupt, its figures and menus, and of setup that uses the same routines: a row of a list, a digit or a count */
#define world_gone_y                     0x7E0040u  /* s16: how far the party went down since the last new row of ground, in 256ths of a dot */
#define menu_list_scroll_moved           0x7E0041u  /* u16: how far the list moves up or down in this frame, for the hand that stays on a chosen row; its sign tells the way */
#define mode7_centre_y                   0x7E0041u  /* u16: centre of the mode 7 picture, down */
#define trench_matrix_c                  0x7E0041u  /* u16: third number of the turned trench picture's matrix; in flight only part of the scroll that is kept and put back */
#define battle_nmi_scratch_12            0x7E0042u  /* u16: scratch word 12 of the battle's frame interrupt, its figures and menus, and of setup that uses the same routines: attributes and flips of a sprite */
#define credits_attributes               0x7E0043u  /* u8: attributes of the credits' cells being written */
#define menu_table_channels              0x7E0043u  /* u8: the table channels that are to run */
#define battle_nmi_scratch_13            0x7E0044u  /* u16: scratch word 13 of the battle's frame interrupt, its figures and menus, and of setup that uses the same routines: an offset or a count */
#define menu_brightness                  0x7E0044u  /* u8: brightness of the picture */
#define mode7_scale_x                    0x7E0044u  /* u16: scale across of the shrinking picture, in 256ths */
#define world_row_to_send                0x7E0044u  /* u16: video memory address of the new row of map to send at the vertical blank, bit 15 for none */
#define field_frame_count                0x7E0045u  /* u8: counts the field's vertical blanks; drives the moving tiles and the pictures that change by the clock */
#define menu_mode_flags                  0x7E0045u  /* u8: bit 0 the colours are sent each frame, 1 portraits all in one column, 2 the main hand is drawn, 4 no description, 5 moving the hand does not begin the description anew, 6 members shown to use something on */
#define battle_nmi_busy                  0x7E0046u  /* u8: not 0 while the battle's frame interrupt is at work; keeps it from running inside itself */
#define field_frame_count_2              0x7E0046u  /* u8: counts the field's vertical blanks too, but starts again from 0 for the blocks before a battle; drives waves, shaking and slope steps */
#define menu_hands_shown                 0x7E0046u  /* u8: which hands and list arrows are to be drawn, one bit each */
#define mode7_matrix_b                   0x7E0046u  /* u16: second number of the shrinking picture's matrix, 0 for no slant */
#define world_column_to_send             0x7E0046u  /* u16: video memory address of the new column of map to send at the vertical blank, bit 15 for none */
#define battle_frame_wait                0x7E0047u  /* u8: raised by a frame step and cleared by the interrupt when the frame has passed */
#define ending_names_end                 0x7E0047u  /* u8: in the ending's cast scenes: not 0 ends the tasks that show a full name */
#define object_frame_count               0x7E0047u  /* u8: frame count; its low two bits pick which objects move */
#define battle_text_pointer              0x7E0048u  /* u24: where the next byte of the battle message or window text being drawn is read */
#define menu_ailment_state               0x7E0048u  /* u8: first state for the tasks that draw pictures of ailments */
#define mode7_matrix_c                   0x7E0048u  /* u16: third number of the shrinking picture's matrix, 0 for no slant */
#define tile_slot_sent                   0x7E0048u  /* u16: offset of the tile slot whose object's picture is being sent */
#define world_place_before               0x7E0048u  /* u16[8]: places and scroll as they were before the last move */
#define menu_list_map_row                0x7E0049u  /* u8: line of the tile map, counted by twos, where the list's first visible row stands */
#define field_fade_step                  0x7E004Au  /* u8: picture fade: top bit set for out, low five bits the step a frame, 0 when it is done */
#define menu_list_first_row              0x7E004Au  /* u8: first row of the list that is on the screen, or which half of a screen the hand is in; in the ending the first byte of the pointer to the list of credit words */
#define mode7_scale_y                    0x7E004Au  /* u16: scale down of the shrinking picture, in 256ths */
#define window_text_upper_row            0x7E004Au  /* u16: in the battle display: upper row of the text line, for voicing marks */
#define menu_hand_number                 0x7E004Bu  /* u8: number of the choice under the hand */
#define message_dimmed                   0x7E004Bu  /* u8: 1 while the letters of a battle message are drawn dimmed */
#define tint_step                        0x7E004Bu  /* u8: how much the screen tint changes each frame; top bit set makes it grow, clear makes it fade */
#define fade_brightness                  0x7E004Cu  /* u8: the picture's brightness in the upper four bits, a fraction below */
#define menu_step_after_status           0x7E004Cu  /* u8: step that follows when the status screen opened from another one is left; in the ending the bank of the list of credit words */
#define window_text_lower_row            0x7E004Cu  /* u16: in the battle display: lower row of the text line, for the letters */
#define menu_hand_column                 0x7E004Du  /* u8: column the hand stands in, on the screen; in the ending the length of the list of credit words */
#define tint_strength                    0x7E004Du  /* u8: strength of the added or subtracted screen colour, eight times the picture chip's; 0 for none */
#define colour_math_layers               0x7E004Eu  /* u8: colour math on show: which layers, and add or subtract */
#define menu_hand_row                    0x7E004Eu  /* u8: row the hand stands in, on the screen */
#define window_text_attributes           0x7E004Eu  /* u8: in the battle display: tile attributes of the window text */
#define colour_math_layers_kept          0x7E004Fu  /* u8: the map's own colour math layers, put aside while a tint is on */
#define menu_hand_list_column            0x7E004Fu  /* u8: column the hand stands in, in the whole list */
#define row_text_pointer                 0x7E004Fu  /* u16: where the next byte of the menu row being drawn is read, in bank $7E */
#define colour_math_control              0x7E0050u  /* u8: value for the colour math control register, $22 on the field */
#define menu_hand_list_row               0x7E0050u  /* u8: row the hand stands in, in the whole list */
#define main_screen_layers               0x7E0051u  /* u8: layers on the main screen */
#define menu_hand_columns_off            0x7E0051u  /* u8: taken from the last column when the hand's column is past it; always 0 */
#define row_upper_tiles                  0x7E0051u  /* u16: where the upper line of a menu row's tiles is */
#define menu_hand_rows_off               0x7E0052u  /* u8: taken from the last row when the hand's row is past it; always 0 */
#define sub_screen_layers                0x7E0052u  /* u8: layers on the sub screen now */
#define menu_hand_columns                0x7E0053u  /* u8: number of columns of choices */
#define row_lower_tiles                  0x7E0053u  /* u16: where the lower line of a menu row's tiles is */
#define sub_screen_layers_kept           0x7E0053u  /* u8: the map's own sub screen layers, put aside while a tint is on */
#define menu_hand_rows                   0x7E0054u  /* u8: number of rows of choices */
#define tint_colour                      0x7E0054u  /* u8: screen tint: its colour in the top three bits, the strength to reach in the low five */
#define menu_hand_place_x                0x7E0055u  /* u16: where the hand is drawn, sideways */
#define row_blank_tile                   0x7E0055u  /* u16: tile put over a plain letter, with its second byte */
#define vblank_seen                      0x7E0055u  /* u8: raised by the vertical blank interrupt, cleared by who waits for it */
#define battle_wanted                    0x7E0056u  /* u8: not 0: the main loop starts a battle */
#define field_step_taken                 0x7E0057u  /* u8: set when the leader has finished a step */
#define menu_hand_place_y                0x7E0057u  /* u16: where the hand is drawn, down */
#define row_mark_tile_first              0x7E0057u  /* u16: tile of the first mark that Japanese letters carry */
#define field_same_map                   0x7E0058u  /* u8: not 0 when the map to open is the one already loaded, as after a battle, the menu or a change of party */
#define world_scratch_1                  0x7E0058u  /* u16: scratch for the step at hand: mostly a place or distance across, a size, a speed, or part of a product or color */
#define field_menu_wanted                0x7E0059u  /* u8: set when the menu is to open once the fade out is over */
#define menu_hand_stops                  0x7E0059u  /* u8: bit 7: the hand does not go round sideways; bit 0: nor up and down */
#define row_mark_tile_second             0x7E0059u  /* u16: tile of the second mark that Japanese letters carry */
#define menu_list_page_rows              0x7E005Au  /* u8: rows that a page of the list has */
#define redrawn_layers                   0x7E005Au  /* u8: bits of the layers whose other page is ready to show */
#define world_scratch_2                  0x7E005Au  /* u16: scratch for the step at hand: mostly the partner of world_scratch_1, such as a place down, a cosine, an event number or an end */
#define anim_script_at                   0x7E005Bu  /* u24: where the animation script at work is read; a command leaves it on its last byte */
#define layer_place                      0x7E005Bu  /* u32[6]: where layers 1, 2 and 3 stand, across then down for each, in 1/256 pixels */
#define menu_list_columns                0x7E005Bu  /* u8: columns that the list has */
#define layer1_scroll_x                  0x7E005Cu  /* u16: scroll of the first layer across, taken from an object's place to find its sprites */
#define menu_list_last_first_row         0x7E005Cu  /* u8: the first row shown when the list is scrolled to its end */
#define world_scratch_3                  0x7E005Cu  /* u16: scratch: the bit of an event flag, a sprite's number, a tile or an offset */
#define menu_place_kept                  0x7E005Du  /* u8: kept while the hand is elsewhere: its column among the letters, or the group that is shown first */
#define menu_member_row_kept             0x7E005Eu  /* u8: row of the hand among the members while a command is chosen */
#define world_scratch_4                  0x7E005Eu  /* u16: scratch: a radius, a sine, or a place in the map; with the next word a 24 bit pointer to the map */
#define menu_row_kept                    0x7E005Fu  /* u8: row kept to come back to while the hand is elsewhere: the place for gear being filled, the setting, the letter, the first row of a list */
#define enemy_sprite_next                0x7E0060u  /* u8: in the battle display: next place in the sprite list for an enemy's sprites */
#define layer1_scroll_y                  0x7E0060u  /* u16: how far the first map layer is scrolled down, in pixels */
#define menu_portrait_slots              0x7E0060u  /* u8[4]: task slot of each party member's portrait */
#define world_scratch_5                  0x7E0060u  /* u16: scratch: buttons a script presses, whether a result is negative, the edge of a window, a cosine, or the bank of a pointer */
#define enemy_picture_row_at             0x7E0061u  /* u16: where in bank $7E the present row of the enemy picture being put together goes */
#define world_scratch_6                  0x7E0062u  /* u16: scratch: lines of ground in a scene, or where a line of a window ends */
#define enemy_picture_tiles              0x7E0064u  /* u24: where the tiles of the enemy picture being put together are in ROM */
#define layer2_scroll_x                  0x7E0064u  /* u16: scroll of the second layer across, for objects that belong to it */
#define menu_number_kept                 0x7E0064u  /* u8: a number kept while something is chosen: how many of the item are in the bag, the member or the command slot being changed, the thing worn before; in the ending the frame at which a layer stops sliding */
#define world_scratch_7                  0x7E0064u  /* u16: scratch: mostly an offset into a table of the present world, a table of windows or the trench's course */
#define shop_worn                        0x7E0065u  /* u8: in a shop: how many of the chosen item the characters wear */
#define menu_saved_place                 0x7E0066u  /* u8: which of the three saved games is meant, 1 to 3 */
#define world_loop_count_1               0x7E0066u  /* u16: scratch: rounds left of an outer loop, or where a list ends */
#define menu_member_record               0x7E0067u  /* u16: address of the record of the character being shown */
#define multiplier_delay                 0x7E0067u  /* u8: written twice only to pass the time the multiplier takes; never read */
#define layer2_scroll_y                  0x7E0068u  /* u16: how far the second map layer is scrolled down, in pixels */
#define number_zero_tile                 0x7E0068u  /* u8: tile of the digit 0 */
#define world_loop_count_2               0x7E0068u  /* u16: scratch: rounds left of an inner loop */
#define menu_party_members               0x7E0069u  /* u8[4]: number of the character in each of the party's places, bit 7 set for none; in a shop the first two hold how many of the item the party has and how many more it may have */
#define number_digit_tiles               0x7E0069u  /* u8[8]: up to eight digits of a number as tiles, the highest first */
#define world_scratch_long_1             0x7E006Au  /* u24: scratch of three bytes: a product built from two halves, a pointer, or a place with its fraction */
#define layer3_scroll_x                  0x7E006Cu  /* u16: layer 3 scroll across in dots */
#define menu_member_records              0x7E006Du  /* u16[4]: address of each member's record, 0 for an empty place */
#define world_scratch_long_2             0x7E006Du  /* u24: scratch of three bytes: the scale of a line, or a place with its fraction */
#define layer3_scroll_y                  0x7E0070u  /* u16: layer 3 scroll down in dots */
#define world_backdrop_x                 0x7E0070u  /* u16: how far the backdrop behind the horizon is scrolled across */
#define battle_sprite_next               0x7E0071u  /* u8: in the battle display: next free place in the sprite list */
#define battle_effect_random_index       0x7E0072u  /* u8: place in the random table for the battle display's own chance */
#define world_direction_fraction         0x7E0072u  /* u8: fraction of the direction, in 256ths of a degree; the march sets it to 0 for the world map's ground routine */
#define nearest_distance                 0x7E0073u  /* u16: while the target cursor looks for the nearest enemy: least sum of squares so far */
#define scroll_speed_1_x                 0x7E0073u  /* s16: speed of the first layer across, in 1/256 dots a frame */
#define world_heading                    0x7E0073u  /* u16: heading in degrees; the march sets it to 0 for the world map's ground routine */
#define menu_party_flags                 0x7E0075u  /* u8[4]: each party member's place byte: bit 5 back row, bits 3 and 4 place in the party */
#define nearest_place                    0x7E0075u  /* u8: place in the group of the nearest enemy, $FF for none */
#define scroll_speed_1_y                 0x7E0075u  /* s16: speed of the first layer down, in 1/256 dots a frame */
#define world_ground_heading             0x7E0075u  /* u16: heading the ground moves by in degrees, while bit 5 of world_flight_off is set */
#define display_command_pointer          0x7E0076u  /* u16: the display script's command being done, in bank $7E: four bytes, its number first */
#define scroll_speed_2_x                 0x7E0077u  /* u16: speed of the second layer across, signed */
#define world_scroll_x                   0x7E0077u  /* u16: scroll of the map across, 13 bits */
#define display_action_pointer           0x7E0078u  /* u16: the action's record of 16 bytes, in bank $7E: flags, who acts, whom it is aimed at, who is struck */
#define scroll_speed_2_y                 0x7E0079u  /* u16: speed of the second layer down, signed */
#define skill_kind_attributes            0x7E0079u  /* u8[7]: text attribute of each kind of skill on the skills screen: $20 the member has it, $24 not; other screens keep hand settings in it */
#define world_scroll_y                   0x7E0079u  /* u16: scroll of the map down, 13 bits */
#define message_pen                      0x7E007Au  /* u8: where the next letter of a battle message goes, in dots; at the end the width of the text */
#define drawn_figure                     0x7E007Bu  /* u8: the figure being drawn: an enemy's number, or a party member's with bit 7 */
#define scroll_speed_3_x                 0x7E007Bu  /* u16: speed of the third layer across, signed */
#define world_centre_screen_x            0x7E007Bu  /* u16: where on the screen the view's centre lies, across */
#define window_tile_base                 0x7E007Cu  /* u8: added to every tile number of a window's frame and ground, 0 or $80 */
#define line_to                          0x7E007Du  /* u8[2]: one end of a measured line, across and down */
#define scroll_speed_3_y                 0x7E007Du  /* u16: speed of the third layer down, signed */
#define world_centre_screen_y            0x7E007Du  /* u16: where on the screen the view's centre lies, down */
#define line_from                        0x7E007Fu  /* u8[2]: the other end, across and down */
#define shake_objects                    0x7E007Fu  /* u16: how far the earthquake moves the objects' sprites */
#define menu_member_hand_layout          0x7E0080u  /* u8[5]: layout of the hand beside the party members */
#define line_across                      0x7E0081u  /* s16: how far apart the two ends of the measured line are across, with its sign */
#define vram_clear_byte                  0x7E0081u  /* u8: the zero byte that the objects' video memory is cleared from */
#define map_number                       0x7E0082u  /* u16: the map the party is on */
#define line_down                        0x7E0083u  /* s16: how far apart the two ends of the measured line are down, with its sign */
#define world_lean                       0x7E0083u  /* u16: how far the horizon leans, with its sign */
#define map_wanted                       0x7E0084u  /* u8: not 0: the main loop brings in a map once the screen is dark */
#define arrival_step_pending             0x7E0085u  /* u8: 1 from the opening of a new map until the party's first step; no exit is taken meanwhile */
#define line_angle                       0x7E0085u  /* u8: which way the measured line goes, 256 to a turn */
#define menu_all_hands_places            0x7E0085u  /* u8[8]: where a hand goes beside each party member, X and Y, X 0 for nobody; in the ending the frames a full name waits before it rises */
#define world_ground_lines_level         0x7E0085u  /* u16: lines of the picture that the ground takes when the horizon is level */
#define layer1_mask_x                    0x7E0086u  /* u8: layer 1 width in tiles less one, which wraps a column of the map */
#define line_length                      0x7E0086u  /* u16: how long the measured line is */
#define layer1_mask_y                    0x7E0087u  /* u8: layer 1 height in tiles less one, which wraps a row of the map */
#define world_ground_lines               0x7E0087u  /* u16: screen lines that the ground takes, counted from the bottom; all 224 in the march */
#define layer2_mask_x                    0x7E0088u  /* u8: layer 2 width in tiles less one */
#define line_across_size                 0x7E0088u  /* u16: the same distance across without its sign */
#define layer2_mask_y                    0x7E0089u  /* u8: layer 2 height in tiles less one */
#define world_matrix_line_count          0x7E0089u  /* u16: lines the ground's matrix is worked out for */
#define layer3_mask_x                    0x7E008Au  /* u8: layer 3 width in tiles less one */
#define line_down_size                   0x7E008Au  /* u16: the same distance down without its sign */
#define layer3_mask_y                    0x7E008Bu  /* u8: layer 3 height in tiles less one */
#define world_scale                      0x7E008Bu  /* u16: what is divided by a line's distance to give its scale */
#define line_table_entry                 0x7E008Cu  /* u16: the measured line's entry in the tables of distances and angles, 32 to a row */
#define tile_block_data                  0x7E008Cu  /* u24: pointer to a block of tiles to write into the map: width, height, tiles */
#define menu_letter_pen                  0x7E008Du  /* u8: the pen's place in the strip of letters, in dots from its left; the group screen keeps the place of the group shown first in it */
#define world_distance_first             0x7E008Du  /* u16: distance of the first line of ground, in 256ths */
#define menu_list_place_kept             0x7E008Eu  /* u16: column and row the hand had in a list, kept while another screen is open; in an ending scene the size of the first band's picture */
#define scene_script_pointer             0x7E008Fu  /* u24: where the script of the battle scene or enemy effect being played is read */
#define tile_block_x                     0x7E008Fu  /* u8: where the block of tiles goes, across; written with the row after it as one word at times */
#define world_distance_last              0x7E008Fu  /* u16: distance of the last line of ground, in 256ths */
#define menu_list_first_row_kept         0x7E0090u  /* u8: first row that list showed, kept with it */
#define tile_block_y                     0x7E0090u  /* u8: where the block of tiles goes, down */
#define layer1_row_vram                  0x7E0091u  /* u16: tilemap address that layer 1's built row or redrawn page is sent to */
#define menu_saved_first_sum             0x7E0091u  /* u16: sum of the first saved game, 0 if there is no good one; also where the colosseum's monster is laid out, and the pointer to the colour rows of the ending's ground */
#define world_scale_copy                 0x7E0091u  /* u16: the scale a view starts with, stored a second time; nothing reads it */
#define enemies_seen                     0x7E0092u  /* u8: a bit for each enemy that is there, shown and not hidden */
#define layer1_column_vram               0x7E0093u  /* u16[2]: tilemap addresses of the left and right halves of layer 1's built column */
#define menu_saved_second_sum            0x7E0093u  /* u16: sum of the second saved game, 0 if there is no good one */
#define sound_menu_opens_asked           0x7E0093u  /* u8: asks for the sound of a command menu opening */
#define world_unread_setting             0x7E0093u  /* u16: set to $20 when the world map starts, never read */
#define sound_hand_moves_asked           0x7E0094u  /* u8: asks for the sound of the menu hand moving */
#define menu_saved_third_sum             0x7E0095u  /* u16: sum of the third saved game, 0 if there is no good one */
#define sound_refused_asked              0x7E0095u  /* u8: asks for the sound of a choice that is not allowed */
#define world_distance_step              0x7E0095u  /* s16: how much the distance changes from line to line */
#define sound_chosen_asked               0x7E0096u  /* u8: asks for the sound of a choice made or a menu left */
#define layer2_row_vram                  0x7E0097u  /* u16: tilemap address that layer 2's built row or redrawn page is sent to */
#define menu_page_slide_moved            0x7E0097u  /* u16: how far the page moves sideways in this frame, for the hand that stays on a chosen place; always 0 */
#define sound_command_89_asked           0x7E0097u  /* u8: asks for sound command $89 */
#define world_line_dividend              0x7E0097u  /* u16: copy of the scale that is divided for each line of ground */
#define battle_frame_count               0x7E0098u  /* u8: counts the battle's frames; picks this frame's share of the slow transfers */
#define animation_last_slots_only        0x7E0099u  /* u8: not 0: only the last five animation slots move */
#define layer2_column_vram               0x7E0099u  /* u16[2]: tilemap addresses of the left and right halves of layer 2's built column */
#define menu_screen_value_1              0x7E0099u  /* u8: scratch that belongs to the screen on view: the esper or spell chosen, the first group shown, which page mark is shown, whether relics change the equipment, the size of a monster's stencil */
#define world_line_distance              0x7E0099u  /* u16: distance of the line of ground being worked out, in 256ths */
#define config_colour_mixed              0x7E009Au  /* u16: colour under the three bars of the settings */
#define enemy_crumbling                  0x7E009Au  /* u8: not 0 while an enemy crumbles: the interrupt sends its two pictures without end */
#define script_picture_forced            0x7E009Bu  /* u8: picture an animation script shows in place of the byte it has reached, 0 for none */
#define world_sine                       0x7E009Bu  /* u16: size of the sine of the direction in 256ths, in the low byte */
#define menu_slide_speed                 0x7E009Cu  /* u16: how far a sliding window moves each frame */
#define layer3_row_vram                  0x7E009Du  /* u16: tilemap address that layer 3's built row or redrawn page is sent to */
#define world_cosine                     0x7E009Du  /* u16: size of the cosine of the direction in 256ths, in the low byte */
#define menu_screen_value_2              0x7E009Eu  /* u8: scratch that belongs to the screen on view: the step that follows a save, whether the spell list shows costs, the strength of a thing for sale */
#define layer3_column_vram               0x7E009Fu  /* u16[2]: tilemap addresses of the left and right halves of layer 3's built column */
#define menu_step_save_left              0x7E009Fu  /* u8: step that follows when saving is given up */
#define world_matrix_a_table             0x7E009Fu  /* u8[7]: channel table for the turned layer's first factor; three more follow at 7 bytes each */
#define act_record_flags                 0x7E00A0u  /* u8: first byte of the record of an attack for the display: bit 7 an enemy acts, bit 6 nobody is aimed at */
#define menu_one_weapon_kept             0x7E00A0u  /* u8: the mark at $A1 that belongs to the kept figures */
#define act_record_actor                 0x7E00A1u  /* u8: the attacker's place, 0 to 9, in the record of an attack for the display */
#define menu_one_weapon_both_hands       0x7E00A1u  /* u8: 1 if one weapon is held in both hands, for the attack figure */
#define act_record_aimed                 0x7E00A2u  /* u16: a bit for each battler the attack was aimed at */
#define tiles_round_leader               0x7E00A3u  /* u8[12]: map tiles round the leader: three columns by four rows, its own is the eighth */
#define act_record_hit                   0x7E00A4u  /* u16: a bit for each battler the attack reaches */
#define act_record_bounced               0x7E00A6u  /* u16: a bit for each battler who throws the attack back, or who strikes again */
#define world_matrix_b_table             0x7E00A6u  /* u8[7]: channel table for the turned layer's second factor: 124 lines, 100 lines, end */
#define act_record_covered               0x7E00A8u  /* u16: in the record of an attack for the display: number of the battler another one stands in for */
#define act_record_blocks                0x7E00AAu  /* u8[4]: in the record of an attack for the display: for each member which guard is shown warding it off, 0 for none */
#define world_matrix_c_table             0x7E00ADu  /* u8[7]: channel table for the turned layer's third factor: 124 lines, 100 lines, end */
#define act_record_throwers              0x7E00AEu  /* u16: in the record of an attack for the display: a bit for each battler who throws it back, or for further strokes the attacker's */
#define menu_sound_this_frame            0x7E00AEu  /* u8: the hand's sound once it was asked for in this frame, so that it is asked for only once */
#define leader_tile_x                    0x7E00AFu  /* u8: column of the tile the party's leader stands on */
#define menu_shared_flag_1               0x7E00AFu  /* u8: not 0 once a spell on all members has been paid for; in the ending while a group of credit words has yet to fade out */
#define battle_start_marks               0x7E00B0u  /* u8: bit 6: the party has the first blow */
#define leader_tile_y                    0x7E00B0u  /* u8: row of the tile the party's leader stands on */
#define menu_relic_first_before          0x7E00B0u  /* u8: the first relic worn when the relic screen was opened; an item's use keeps a record's offset here */
#define battle_marks                     0x7E00B1u  /* u8: bit 7 a monster strikes first, bit 5 the party began badly, bit 4 the item is not used up */
#define leader_tile_levels               0x7E00B1u  /* u8: level bits of the leader's tile, noted whenever a step can begin; nothing reads them */
#define menu_relic_second_before         0x7E00B1u  /* u8: the second relic worn when the relic screen was opened */
#define act_switches                     0x7E00B2u  /* u8: all on when an act begins; bit 0 the name is still to be shown, bit 1 off no guard and a hard blow, bit 4 off a weapon's spell, bit 6 off the start is shown anew */
#define item_used_sixteenths             0x7E00B2u  /* u16: strength of the item being used: points it gives, or sixteenths of the most a member can have */
#define party_level                      0x7E00B2u  /* u8: level of the map the leader is on: 1 the upper, 2 the lower */
#define act_switches_2                   0x7E00B3u  /* u8: all on when an act begins; bit 0 off nobody is hit, bit 1 off a hard strike, bit 5 the back row does not weaken it, bit 7 vanished ones are looked for */
#define step_direction                   0x7E00B3u  /* u8: direction of the step being tried: 1 up, 2 right, 3 down, 4 left, 5 to 8 slantwise */
#define act_shown_order                  0x7E00B4u  /* u8: first byte of the act's order for the display, before the kind, the number and the detail */
#define leader_head_sprite               0x7E00B4u  /* u16: where the leader's upper half goes among the sprites: $F8 in front, $1B8 behind */
#define menu_shared_flag_2               0x7E00B4u  /* u8: not 0 once a timer that ran out has made the menu close; in the ending's scenes 1 for the second pair of letter palettes */
#define world_matrix_d_table             0x7E00B4u  /* u8[7]: channel table for the turned layer's fourth factor: 124 lines, 100 lines, end */
#define act_shown_kind                   0x7E00B5u  /* u8: the kind of act the display is told of: the command, $12 for nothing */
#define menu_mosaic                      0x7E00B5u  /* u8: the mosaic register's value for the next picture */
#define act_shown_number                 0x7E00B6u  /* u8: attack, item or weapon the display is told of; bit 7 the second hand */
#define menu_letter_width                0x7E00B6u  /* u8: width in dots of every letter drawn, used by the Japanese version */
#define tile_above_leader_floors         0x7E00B6u  /* u8: first property byte of the tile above the leader */
#define act_shown_detail                 0x7E00B7u  /* u8: last byte of the act's order for the display: the weapon, picture, ground or kind that goes with it */
#define ending_ground_centre_x           0x7E00B7u  /* u16: centre of the turning ground, across */
#define tile_above_leader_exits          0x7E00B7u  /* u8: second property byte of the tile above the leader */
#define act_targets                      0x7E00B8u  /* u16: one bit for each fighter aimed at */
#define leader_tile_floors               0x7E00B8u  /* u8: first property byte of the leader's tile: levels, bridge, drawing priority, slopes */
#define ending_ground_centre_y           0x7E00B9u  /* u16: centre of the turning ground, down */
#define leader_tile_exits                0x7E00B9u  /* u8: second property byte of the leader's tile: ways one may leave it, and the ladder bit */
#define act_aim_bits                     0x7E00BAu  /* u8: how the act may choose its targets */
#define dialog_window_state              0x7E00BAu  /* u8: 0 no window, top bit set shutting, else opening or open */
#define act_aim                          0x7E00BBu  /* u8: aiming byte of the act, from its command, item or attack */
#define dialog_window_step               0x7E00BBu  /* u8: how far the dialogue window is open, 0 to 5 */
#define ground_matrix_a                  0x7E00BBu  /* s16: first number of the turning ground's matrix, 1/256 */
#define world_sky_table                  0x7E00BBu  /* u8[4]: channel table for the sky's scroll across: how many lines, where the values are, end */
#define dialog_window_first_row          0x7E00BCu  /* u8: first row of 8 screen lines that the dialogue window covers, 1 or 18 */
#define strength_steps                   0x7E00BCu  /* u16: how many times half the strength is added on top */
#define dialog_code                      0x7E00BDu  /* u8: the dialogue script's byte being worked on */
#define ground_matrix_b                  0x7E00BDu  /* s16: second number of the matrix */
#define battle_random_place              0x7E00BEu  /* u8[2]: the battle's place in the table of random bytes; the byte behind it is only taken along by a read of two */
#define dialog_operand                   0x7E00BEu  /* u8: the dialogue script's byte after it */
#define dialog_pen                       0x7E00BFu  /* u8: where the next letter goes in the line, in pixels */
#define ground_matrix_c                  0x7E00BFu  /* s16: third number of the matrix */
#define dialog_word_width                0x7E00C0u  /* u8: width in pixels of the word ahead (US) */
#define dialog_cell                      0x7E00C1u  /* u16: the pen's place in the text's video memory, counted from word $3800 */
#define ground_matrix_d                  0x7E00C1u  /* s16: fourth number of the matrix */
#define world_tile_properties            0x7E00C2u  /* u16: bits of the tile below: 0 bars a chocobo, 1 no landing, 2 and 3 shift the airship's shadow, 13 to 15 marked places */
#define dialog_send_cell                 0x7E00C3u  /* u16: where in video memory the finished cell or the cursor to erase is, counted from word $3800 */
#define ending_ground_angle              0x7E00C3u  /* u16: the way the ending's ground is turned, 256 to a turn */
#define world_tile_number                0x7E00C4u  /* u16: number of the tile below */
#define dialog_send_ready                0x7E00C5u  /* u8: set when a drawn letter waits to be sent to video memory */
#define ending_ground_distance           0x7E00C5u  /* u16: distance of the ending's ground at the line the reckoning begins at; its high byte divides */
#define dialog_unused_word               0x7E00C6u  /* u16: set to $0700 when the dialogue is reset; nothing reads it */
#define world_tile_x                     0x7E00C6u  /* u16: place of the view across, as it was when the tile was looked up */
#define ending_ground_step               0x7E00C7u  /* u16: how much that distance shrinks from step to step; one scene keeps the next figure's place across here */
#define dialog_right_edge                0x7E00C8u  /* u8: where a line of a message ends, in dots */
#define world_tile_y                     0x7E00C8u  /* u16: place of the view down, as it was when the tile was looked up */
#define dialog_script                    0x7E00C9u  /* u24: pointer to the next byte of the dialogue script */
#define ending_ground_sine               0x7E00C9u  /* u16: half the size of the sine of the ground's angle */
#define world_picture_routines           0x7E00CAu  /* u16[4]: numbers of up to four routines that choose and move the pictures each frame, 0 for none */
#define ending_ground_cosine             0x7E00CBu  /* u16: half the size of the cosine of the ground's angle */
#define dialog_clear_step                0x7E00CCu  /* u8: counts down while a full window is cleared, one part a frame; the text waits meanwhile */
#define dialog_letter                    0x7E00CDu  /* u16: number in the font of the letter being drawn */
#define menu_two_weapons                 0x7E00CDu  /* u8: not 0 if the member may hold a weapon in each hand */
#define menu_two_weapons_kept            0x7E00CEu  /* u8: the mark at $CD that belongs to the kept figures */
#define dialog_expand_at                 0x7E00CFu  /* u8: place in the expansion buffer, $80 when letters come straight from the script */
#define ending_scene_frame               0x7E00CFu  /* u16: frames since the ending's scene began; the credits go by it */
#define dialog_message                   0x7E00D0u  /* u16: number of the message to show */
#define relic_step_before                0x7E00D1u  /* u8: step the relic screen was at, for the place of the notice about equipment */
#define world_unpack_from                0x7E00D2u  /* u24: packed data the world map's unpacker reads; also a pointer to colors */
#define dialog_key_wait                  0x7E00D3u  /* u8: wait for the A button: 1 until it is down, 2 until it is up first, 0 none */
#define middle_sprite_slot               0x7E00D4u  /* u16: offset of the slot last taken in the sprite groups at $0340 and $0400 */
#define world_unpack_to                  0x7E00D5u  /* u24: where the world map's unpacker writes */
#define front_sprite_slot                0x7E00D6u  /* u16: offset of the slot last taken in the sprite groups at $0300 and $0320, drawn over the rest */
#define back_sprite_slot                 0x7E00D8u  /* u16: offset of the slot last taken in the sprite groups at $04C0 and $04E0, drawn under the rest */
#define world_unpack_place               0x7E00D8u  /* u16: place in the packed data, kept while bytes are copied from the window */
#define current_object                   0x7E00DAu  /* u16: offset of the object whose turn it is */
#define world_unpack_copy_left           0x7E00DAu  /* u8: bytes still to be copied from the window */
#define world_unpack_length              0x7E00DBu  /* u16: length of the packed data, where the unpacker stops */
#define object_list_place                0x7E00DCu  /* u8: place in the list of objects, or of tile slots, that a loop has come to, doubled */
#define object_list_length               0x7E00DDu  /* u8: length in bytes of the list of objects, two to each */
#define world_unpack_flags_left          0x7E00DDu  /* u8: items left before the next byte of flags */
#define object_list_left                 0x7E00DEu  /* u8: rounds left in a loop over the objects */
#define world_unpack_flags               0x7E00DEu  /* u8: flags of the items to come, lowest first: 1 a plain byte, 0 a copy */
#define color_range_first                0x7E00DFu  /* u8: byte offset of the first color a palette effect changes */
#define world_party_place_x              0x7E00DFu  /* u16: the party's place across, tile in the high byte */
#define color_range_end                  0x7E00E0u  /* u8: byte offset past the last color a palette effect changes */
#define cutscene_scratch_1               0x7E00E0u  /* u16: scratch: a sprite's place across and down, the address of colors being faded, a count of rows, or the length of a row */
#define menu_scratch_byte_1              0x7E00E0u  /* u8: scratch: a counter, a number or half a word for the routine at work */
#define event_wait_for                   0x7E00E1u  /* u8: what the event waits for: $80 an object, $40 the fade, $20 the camera */
#define menu_scratch_byte_2              0x7E00E1u  /* u8: scratch: a counter, a number or the byte being exchanged */
#define world_party_place_y              0x7E00E1u  /* u16: the party's place down, tile in the high byte */
#define cutscene_scratch_2               0x7E00E2u  /* u8: scratch: a sprite's tile, or the count of the logo's lines */
#define event_wait_object                0x7E00E2u  /* u8: number of the object the event waits for, $80 for none */
#define menu_scratch_byte_3              0x7E00E2u  /* u8: scratch: a counter, a number or part of a colour */
#define cutscene_scratch_3               0x7E00E3u  /* u16: scratch: a sprite's attributes in the low byte, or the address of the colors a fade goes to */
#define event_pause                      0x7E00E3u  /* u16: frames until the event script goes on */
#define menu_scratch_byte_4              0x7E00E3u  /* u8: scratch: a counter, a number or the first byte of a word or pointer */
#define world_party_speed_x              0x7E00E3u  /* s16: how far the party goes across this frame, in 256ths of a tile */
#define ground_tile_number               0x7E00E4u  /* u16: number of the ground tile being turned into mode 7 form, its place in the table of color rows */
#define menu_scratch_byte_5              0x7E00E4u  /* u8: scratch: a counter or an offset */
#define event_pointer                    0x7E00E5u  /* u24: present command of the running event; CA:0000 when none runs */
#define menu_scratch_entry               0x7E00E5u  /* u8: scratch, most often the number of the list entry being drawn */
#define world_party_speed_y              0x7E00E5u  /* s16: how far the party goes down this frame, in 256ths of a tile */
#define cutscene_pieces_left             0x7E00E6u  /* u8: pieces of a picture still to be drawn, or rows of a tile still to be turned */
#define menu_scratch_row                 0x7E00E6u  /* u8: scratch, most often the tile map row being drawn or a count of rounds left */
#define cutscene_source                  0x7E00E7u  /* u24: scratch: mostly the address data is read from; also the logo's step for each line, and a color with the one it goes to behind it */
#define menu_scratch_address_1           0x7E00E7u  /* u16: scratch word, most often the address of a text or table being read, its bank in the next word */
#define world_party_state                0x7E00E7u  /* u8: bit 0 a script runs, 1 a step was taken, 2 the command goes on, 3 the party moves, 4 lower half hidden by the ground, 5 party or vehicle hidden, 6 top bit added to the script's bank, 7 walks freely */
#define event_stack_depth                0x7E00E8u  /* u16: depth of the event script's stack, 3 for each level */
#define scaled_product                   0x7E00E8u  /* u24: product of 24 bits in the battle's sums; its low byte takes the 256ths going in */
#define world_request_flags              0x7E00E8u  /* u8: bit 0 menu, 1 arrow of a choice shown, 2 the pad changes the choice, 3 tile dealt with, 4 battle over, 5 battle met, 6 board the airship, 7 nothing is sent to the screen */
#define menu_scratch_bank_1              0x7E00E9u  /* u16: scratch word, most often the bank of the first scratch address */
#define world_scene_flags                0x7E00E9u  /* u8: bit 0 the shade table is on, 1 the window table is on, 2 the walking view has been drawn, 3 the beam's other sweep, 4 something was found on the tile, so no menu */
#define event_command                    0x7E00EAu  /* u8[6]: the event command being run and the five bytes after it */
#define logo_picture_line                0x7E00EAu  /* u8: line of the logo's picture that has been reached; the byte before is its fraction */
#define world_script_pointer             0x7E00EAu  /* u24: start of the world map's script */
#define cutscene_target                  0x7E00EBu  /* u16: scratch: address a block or a row is written to, bytes to send, the address of a task's list, or the red of a color */
#define event_parameters                 0x7E00EBu  /* u8[5]: the five bytes after the event script's present command */
#define menu_scratch_address_2           0x7E00EBu  /* u16: scratch word, most often a second address, such as the tile map being written, its bank in the next word */
#define scaled_product_part              0x7E00ECu  /* u16: part of such a product while it is put together */
#define cutscene_scratch_4               0x7E00EDu  /* u16: scratch: number added to each word sent, tiles still to be turned, the bank of cutscene_target, or the green of a color */
#define menu_scratch_bank_2              0x7E00EDu  /* u16: scratch word, most often the bank of the second scratch address */
#define world_script_place               0x7E00EDu  /* u16: offset of the next command from the script's start */
#define battle_scratch_1                 0x7E00EEu  /* u16: scratch word 1 of the battle program: sums, bits of battlers, counts */
#define cutscene_scratch_5               0x7E00EFu  /* u16: scratch: bytes to copy, the upper two bits of a tile's dots, or the blue of a color */
#define menu_scratch_address_3           0x7E00EFu  /* u16: scratch word, most often a third address or an end to count to */
#define world_script_count               0x7E00EFu  /* u8: tiles, rounds or frames that the script's command still goes on */
#define battle_scratch_2                 0x7E00F0u  /* u16: scratch word 2 of the battle program: sums, bits of battlers, the place in a monster's script */
#define world_script_command             0x7E00F0u  /* u8: script command being done; in the trench the order of the present step */
#define cutscene_scratch_6               0x7E00F1u  /* u16: scratch: the lower two bits of a tile's dots, or the steps a fade has left */
#define menu_scratch_word_1              0x7E00F1u  /* u16: scratch word: a count, a sum or the bank of the third scratch address */
#define world_next_map_flags             0x7E00F1u  /* u16: how the next map is opened; also frames of the script's pause, and the height of the diving castle in 256ths of a dot */
#define battle_scratch_3                 0x7E00F2u  /* u16: scratch word 3 of the battle program: sums, counts, kept values */
#define cutscene_unpack_from             0x7E00F3u  /* u24: packed data for the unpacker; while a walker is set up, eight times its number and then its number */
#define menu_scratch_word_2              0x7E00F3u  /* u16: scratch word: a number to be written or reckoned with, or an address */
#define unpack_source                    0x7E00F3u  /* u24: the packed block, for the unpacker at C2:FF6D */
#define world_walk_speed                 0x7E00F3u  /* u8: walking speed in 256ths of a tile a frame */
#define states_to_clear_1                0x7E00F4u  /* u16: first word of the states to be cleared, while a battler's states are worked out */
#define world_map_number                 0x7E00F4u  /* u16: number of the present map; the next map with its flags once it is chosen */
#define menu_scratch_word_3              0x7E00F5u  /* u16: scratch word: a place, a mask, or the bank of an address in the word before; an address may also begin at its second byte */
#define cutscene_unpack_to               0x7E00F6u  /* u24: where the unpacker writes */
#define states_to_clear_2                0x7E00F6u  /* u16: second word of the states to be cleared */
#define unpack_target                    0x7E00F6u  /* u24: where the unpacked bytes go */
#define world_party_facing               0x7E00F6u  /* u8: way the party faces: 0 up, 1 right, 2 down, 3 left */
#define menu_digits                      0x7E00F7u  /* u8[8]: digits of the number to write, as tiles */
#define world_leader_pose                0x7E00F7u  /* u8: pose of the leader's picture */
#define states_held_1                    0x7E00F8u  /* u16: first word of the states a battler has, while the changes are worked out */
#define unpack_place_kept                0x7E00F9u  /* u16: place in the packed block, kept during a copy */
#define states_held_2                    0x7E00FAu  /* u16: second word of the states a battler has */
#define world_vblank_word_1              0x7E00FAu  /* u16: work of the vertical blank: on foot the view's center across, on a vehicle the channels to start; in the tunnel ride the count of frames */
#define unpack_copy_left                 0x7E00FBu  /* u8: bytes of that piece still to copy */
#define unpack_copy_length               0x7E00FBu  /* u8: bytes left of a copy */
#define states_to_set_1                  0x7E00FCu  /* u16: first word of the states to be set */
#define unpack_length                    0x7E00FCu  /* u16: length of the packed block, its first two bytes included */
#define unpack_size                      0x7E00FCu  /* u16: packed size of the block, its own two bytes included */
#define world_vblank_word_2              0x7E00FCu  /* u16: on foot the view's center down, for the vertical blank */
#define states_to_set_2                  0x7E00FEu  /* u16: second word of the states to be set */
#define tunnel_line_turn                 0x7E00FEu  /* u8: which of its two lines the tunnel ride's line interrupt is at: 0 the top, 1 the bottom */
#define unpack_flags_left                0x7E00FEu  /* u8: items to go before the next byte of flags */
#define unpack_items_left                0x7E00FEu  /* u8: items left in the byte of flags */
#define menu_scratch_byte_6              0x7E00FFu  /* u8: scratch: the member's second byte of states after an item or spell, or 1 for a monster's picture of three planes */
#define unpack_flags                     0x7E00FFu  /* u8: flags of the items to come, lowest bit first; set for a plain byte */
#define world_mosaic_left                0x7E00FFu  /* u8: size of the coarse pixels, high four bits, going down by 8 a frame */
#define list_slide_table                 0x7E0102u  /* u32[60]: scroll values of a menu list being slid, an entry for every four lines; the first word counts */
#define menu_request                     0x7E0200u  /* u8: which menu is wanted; the menu's own answer for some */
#define menu_operand                     0x7E0201u  /* u8: first operand for the menu */
#define menu_operand_second              0x7E0202u  /* u16: second operand for the menu: characters to choose from, or the shop's buyer */
#define menu_answer                      0x7E0205u  /* u8[12]: what the menu says when it is left */
#define colosseum_rival                  0x7E0206u  /* u8: the monster to fight in the colosseum */
#define menu_next_operand                0x7E0206u  /* u16: what the menu that opens next works on: a record's address or a sword technique; in the colosseum the monster the bet leads to */
#define arena_prize                      0x7E0207u  /* u8: the item won in the arena */
#define colosseum_prize                  0x7E0207u  /* u8: the item that can be won for the one bet */
#define colosseum_fighter                0x7E0208u  /* u8: the character chosen to fight */
#define colosseum_prize_secret           0x7E0209u  /* u8: not 0 if the prize is shown as question marks */
#define menu_operand_kept                0x7E020Fu  /* u8: the main menu's operand while another menu runs */
#define pads_scratch_kept                0x7E0213u  /* u16[4]: scratch words put aside while the pads are read */
#define play_time_hours                  0x7E021Bu  /* u8: hours played, 99 at most */
#define play_time_minutes                0x7E021Cu  /* u8: minutes played */
#define play_time_seconds                0x7E021Du  /* u8: seconds played */
#define play_time_frames                 0x7E021Eu  /* u8: frames of the present second */
#define last_saved_place                 0x7E021Fu  /* u8: which saved game was last saved or loaded, 0 for none */
#define button_layout                    0x7E0220u  /* u8[4]: what each button does, four bits each: A B, X Y, L R, Start Select */
#define save_cursor_place                0x7E0224u  /* u8: which place the cursor of the save screen comes back to, from 1 */
#define button_a_first_wait              0x7E0225u  /* u8: frames until a held A repeats for the first time */
#define button_a_repeat_wait             0x7E0226u  /* u8: frames until it repeats again */
#define buttons_first_wait               0x7E0227u  /* u8: frames until held buttons repeat for the first time */
#define buttons_repeat_wait              0x7E0228u  /* u8: frames until they repeat again */
#define buttons_first_wait_from          0x7E0229u  /* u8: where the first wait starts from, 8 */
#define buttons_repeat_wait_from         0x7E022Au  /* u8: where the wait between repeats starts from, 3 */
#define menu_main_hand_place             0x7E022Bu  /* u16: where the hand last stood in the main menu, column and row; first of the 31 bytes of kept places */
#define menu_party_hand_place            0x7E022Du  /* u16: where the hand last stood beside the party members */
#define item_cursor_kept                 0x7E022Fu  /* u16: column and row of the hand in the item list, kept for the next time */
#define item_top_kept                    0x7E0231u  /* u8: first row shown in the item list, kept for the next time */
#define menu_rare_hand_place             0x7E0232u  /* u16: where the hand last stood in the list of rare items */
#define menu_bag_option_place            0x7E0234u  /* u16: where the hand last stood on Use, Arrange and Rare */
#define menu_member_hand_place           0x7E0236u  /* u16[4]: where each member left the hand, column and row */
#define menu_member_list_place           0x7E023Eu  /* u16[4]: where each member left the hand in a list, column and row */
#define menu_member_list_first_row       0x7E0246u  /* u8[4]: first row shown in each member's list */
#define saved_menu_cursors               0x7E0280u  /* u8[92]: the menu cursors kept between battles: 23 bytes for each of four members, side by side */
#define saved_cursor_characters          0x7E02DCu  /* u8[4]: the characters those cursors belong to */
#define saved_cursor_checks              0x7E02E0u  /* u8[4]: check bytes: each member's column adds up to 0 with it */
#define sprite_rows_loop_base            0x7E02FDu  /* u8: 3 below the sprite table: with an offset counted from 4 up it reaches each sprite's place down */
#define world_matrix_a_base              0x7E02FFu  /* u8: the byte before world_matrix_a, for an index that has already gone on by one */
#define cutscene_sprites                 0x7E0300u  /* u8[512]: the cutscene's sprite list, 4 bytes each; the march first has the ground's Mode 7 A for each line here */
#define sprite_table                     0x7E0300u  /* u8[512]: the sprites: x, y, tile and attributes of each */
#define world_matrix_a                   0x7E0300u  /* u16[224]: Mode 7 A for each line of the ground; also D in the turned view */
#define world_matrix_b                   0x7E04C0u  /* u16[224]: Mode 7 B for each line of the ground */
#define cutscene_sprite_high_bits        0x7E0500u  /* u8[32]: the sprite list's last part: size and top bit of the place across, two bits a sprite */
#define sprite_high_bits                 0x7E0500u  /* u8[32]: two bits for each sprite: the ninth of x, and the size */
#define the_end_random_place             0x7E0500u  /* u16: place in the random table for the next star; only its low byte goes up */
#define the_end_random_number            0x7E0502u  /* u16: the random number last taken for a star, and the place of the next one; its high byte is never set */
#define the_end_unused_count             0x7E0514u  /* u8: set to 2 as the last screen begins and not looked at again */
#define map_properties                   0x7E0520u  /* u8[33]: property record of the map; its first byte is the number of the map's title */
#define map_flags                        0x7E0521u  /* u8: flags of the map: bit 7 loads the timer's digits, 5 searchlights, 4 to 2 waves on layers 1 to 3, low two bits for the menu */
#define map_battle_background            0x7E0522u  /* u8: the map's battle background in the low seven bits; bit 7 puts layer 3 before everything else */
#define map_tile_properties_no           0x7E0524u  /* u8: which set of tile properties the map uses */
#define the_end_scratch                  0x7E0524u  /* u8: scratch of the last screen: a star's speed across, or the green part of a colour */
#define the_end_star_speeds              0x7E0525u  /* u8: the bits of a new star's two speeds put together, to tell a fast one */
#define map_graphics_sets                0x7E0527u  /* u8[4]: map property; four sets of graphics for layers 1 and 2, 7 bits each, then layer 3's from bit 28 on */
#define the_end_red                      0x7E0528u  /* u8: the red part of the colour a fade is making */
#define map_tile_sets                    0x7E052Bu  /* u16: map property; tile set of layer 1 in bits 2 to 8, of layer 2 in bits 9 to 15 */
#define map_layouts                      0x7E052Du  /* u32: map property; layouts of layers 1, 2 and 3, 10 bits each */
#define map_overlay_number               0x7E0531u  /* u8: which overlay list the map uses */
#define layer2_start_x                   0x7E0532u  /* u8: tile layer 2 starts from, across */
#define layer2_start_y                   0x7E0533u  /* u8: tile layer 2 starts from, down */
#define layer3_start_x                   0x7E0534u  /* u8: tile layer 3 starts from, across */
#define the_end_wait                     0x7E0534u  /* u16: frames the last screen still waits */
#define layer3_start_y                   0x7E0535u  /* u8: tile layer 3 starts from, down */
#define map_layer_speeds_no              0x7E0536u  /* u8: which set of layer speeds the map uses */
#define map_sizes_layers_1_2             0x7E0537u  /* u8: two-bit sizes of layers 1 and 2: width and height of each */
#define map_sizes_layer_3                0x7E0538u  /* u8: two-bit sizes of layer 3 in the top four bits */
#define the_end_frame_done               0x7E0538u  /* u8: counted up by the last screen's vertical blank, cleared by its main loop */
#define map_palette                      0x7E0539u  /* u8: map property; number of the map's 128 background colours */
#define map_palette_cycle                0x7E053Au  /* u8: which set of moving colours the map has, 0 for none */
#define the_end_wave_turn                0x7E053Au  /* u16: which of the 12 turns of the picture's wave is shown */
#define map_animation                    0x7E053Bu  /* u8: the map's moving tiles: low five bits the set, high three the third layer's picture */
#define map_song                         0x7E053Cu  /* u8: the map's song, 0 for none of its own */
#define the_end_wave_wait                0x7E053Cu  /* u8: frames until the picture's wave moves on */
#define map_edge_x                       0x7E053Eu  /* u8: width the camera is held inside, zero with map_edge_y for no edges */
#define map_edge_y                       0x7E053Fu  /* u8: height the camera is held inside */
#define map_color_math_no                0x7E0540u  /* u8: which color math setting the map uses */
#define the_end_letters_scroll           0x7E0540u  /* u8: how far the letters have risen into their box */
#define camera_tile_x                    0x7E0541u  /* u8: tile in the middle of the screen, across */
#define camera_tile_y                    0x7E0542u  /* u8: tile in the middle of the screen, down */
#define layer2_tile_x                    0x7E0543u  /* u8: layer 2 tile in the middle of the screen, across */
#define layer2_tile_y                    0x7E0544u  /* u8: layer 2 tile in the middle of the screen, down */
#define the_end_fade_left                0x7E0544u  /* u8: frames the running fade still has */
#define layer3_tile_x                    0x7E0545u  /* u8: layer 3 tile in the middle of the screen, across */
#define layer3_tile_y                    0x7E0546u  /* u8: layer 3 tile in the middle of the screen, down */
#define pan_speed_1_x                    0x7E0547u  /* s16: speed the first layer has of its own across, added to scroll_speed_1_x */
#define pan_speed_1_y                    0x7E0549u  /* s16: speed the first layer has of its own down, added to scroll_speed_1_y */
#define pan_speed_2_x                    0x7E054Bu  /* s16: speed the second layer has of its own across */
#define pan_speed_2_y                    0x7E054Du  /* s16: speed the second layer has of its own down */
#define pan_speed_3_x                    0x7E054Fu  /* s16: speed the third layer has of its own across */
#define pan_speed_3_y                    0x7E0551u  /* s16: speed the third layer has of its own down */
#define scroll_share_2_x                 0x7E0553u  /* u8: share of the first layer's movement the second makes across, in sixteenths */
#define scroll_share_2_y                 0x7E0554u  /* u8: share of the first layer's movement the second makes down, in sixteenths */
#define scroll_share_3_x                 0x7E0555u  /* u8: share of the first layer's movement the third makes across, in sixteenths */
#define scroll_share_3_y                 0x7E0556u  /* u8: share of the first layer's movement the third makes down, in sixteenths */
#define pan_target_x                     0x7E0557u  /* u8: tile the camera is going to, across */
#define pan_target_y                     0x7E0558u  /* u8: tile the screen sets off to, down */
#define camera_held                      0x7E0559u  /* u8: not zero when only the camera object moves the screen and it does not follow the leader */
#define layer1_redraw_stage              0x7E055Au  /* u8: redrawing of layer 1: 5 held back, 4 and 3 build a half, 2 and 1 send a half, 0 done */
#define layer2_redraw_stage              0x7E055Bu  /* u8: redrawing of layer 2: 5 held back, 4 and 3 build a half, 2 and 1 send a half, 0 done */
#define layer3_redraw_stage              0x7E055Cu  /* u8: redrawing of layer 3: 5 held back, 4 and 3 build a half, 2 and 1 send a half, 0 done */
#define party_to_restore                 0x7E055Du  /* u8: party in play before a touch changed it, which event command $7B makes active again */
#define touch_state                      0x7E055Eu  /* u8: 0 no touch, 1 noted, 2 its event started */
#define touch_side                       0x7E055Fu  /* u8: side of the touched object the character is on: above, right, below, left */
#define touch_character                  0x7E0560u  /* u16: object of the character that touched */
#define touch_object                     0x7E0562u  /* u16: object that was touched */
#define dialog_text_only                 0x7E0564u  /* u8: not 0 for text over the map without a window */
#define window_design                    0x7E0565u  /* u8: the player's window design, 0 to 7 */
#define light_table_turn                 0x7E0566u  /* u8: its lowest bit tells which of the two window edge tables is shown */
#define map_name_clock                   0x7E0567u  /* u8: frames until the map's name is taken away */
#define dialog_state                     0x7E0568u  /* u8: bit 7 set when the dialogue text has ended, 1 while it runs */
#define dialog_pause                     0x7E0569u  /* u16: frames until the dialogue script goes on */
#define dialog_wait_limit                0x7E056Bu  /* u16: bit 15 with a countdown of frames after which the button wait ends by itself */
#define answer_key_held                  0x7E056Du  /* u8: a direction button has moved the hand and is still down */
#define dialog_answer                    0x7E056Eu  /* u8: which answer of a choice the hand is at or the player took, from 0 */
#define choice_count                     0x7E056Fu  /* u8: how many lines the choice has */
#define choice_cells                     0x7E0570u  /* u16[8]: place in video memory of the cursor of each line of the choice */
#define choice_cursor_cell               0x7E0580u  /* u16: place in video memory the choice's cursor goes to */
#define choice_cursor_ready              0x7E0582u  /* u8: set when the choice's cursor is to be sent to video memory */
#define dialog_item                      0x7E0583u  /* u8: item whose name the dialogue can show */
#define dialog_spell                     0x7E0584u  /* u8: number for the name that dialogue code $1B shows */
#define layer1_row_state                 0x7E0585u  /* u8: new row of layer 1: 1 wanted, 2 built and to be sent */
#define layer1_column_state              0x7E0586u  /* u8: new column of layer 1: 1 wanted, 2 built and to be sent */
#define layer2_row_state                 0x7E0587u  /* u8: new row of layer 2: 1 wanted, 2 built and to be sent */
#define layer2_column_state              0x7E0588u  /* u8: new column of layer 2: 1 wanted, 2 built and to be sent */
#define layer3_row_state                 0x7E0589u  /* u8: new row of layer 3: 1 wanted, 2 built and to be sent */
#define layer3_column_state              0x7E058Au  /* u8: new column of layer 3: 1 wanted, 2 built and to be sent */
#define layer_tilemap_vram               0x7E058Bu  /* u16[3]: address in video memory of the tilemap on show, for layers 1, 2 and 3 */
#define layer1_tilemap_place             0x7E058Cu  /* u8: BG1SC value of the tilemap page now shown */
#define layer2_tilemap_place             0x7E058Eu  /* u8: BG2SC value of the tilemap page now shown */
#define layer3_tilemap_place             0x7E0590u  /* u8: BG3SC value of the tilemap page now shown */
#define map_size_low_bits                0x7E0591u  /* u8[3]: the two lowest bits of map_sizes_layer_3 spread out, the second one twice; nothing reads them */
#define event_stack_return               0x7E0594u  /* u24[16]: for each level of the event script's stack, where it returns to */
#define event_stack_repeats              0x7E05C4u  /* u8[45]: for each level of the event script's stack, how often it is still to run; 3 bytes apart */
#define event_level_begin                0x7E05F1u  /* u24: event_stack_begin one level down: with the stack's depth as offset it is the beginning of the running level */
#define event_stack_begin                0x7E05F4u  /* u24[16]: for each level of the event script's stack, where its script begins */
#define ending_ground_cosine_first       0x7E0600u  /* u16: first entry of the cosine table, one before those worked out; also the size of the first band's picture */
#define ending_ground_cosines            0x7E0602u  /* u16[225]: mode 7 table for the ending: the cosine by distance, each entry twice */
#define event_entrance_caller            0x7E0624u  /* u8[8]: small event script made to call the map's entrance script */
#define scroll_limit_left                0x7E062Cu  /* u8: first tile across at which the screen follows */
#define scroll_limit_right               0x7E062Du  /* u8: tile across from which the screen stands, $FF for no limits */
#define scroll_limit_top                 0x7E062Eu  /* u8: first tile down at which the screen follows */
#define scroll_limit_bottom              0x7E062Fu  /* u8: tile down from which the screen stands, $FF for no limits */
#define work_end_dot                     0x7E0630u  /* u8: where the beam was across when the main loop's work was done */
#define work_end_line                    0x7E0631u  /* u8: the line the beam was on when the main loop's work was done */
#define work_end_line_most               0x7E0632u  /* u8: the furthest line since the frame count was 0 */
#define map_overlay_pictures             0x7E0633u  /* u8[16]: the 16 overlay pictures the map uses */
#define map_overlay_tiles                0x7E0643u  /* u8[256]: overlay of each kind of tile: 6 bits picture, 2 bits flip, FF none */
#define world_matrix_c                   0x7E0680u  /* u16[224]: Mode 7 C for each line of the ground */
#define arrival_facing                   0x7E0743u  /* u8: way the leader faces on the new map; top bit set to keep it */
#define arrival_level                    0x7E0744u  /* u8: level the party stands on when the map has been loaded */
#define map_name_wanted                  0x7E0745u  /* u8: not zero when the new map's name is to be shown, and while it is on the screen */
#define shake_order                      0x7E074Au  /* u8: earthquake: strength in bits 0 and 1, length in bits 2 and 3, layers 1 to 3 and objects in bits 4 to 7 */
#define shake_offset                     0x7E074Bu  /* u8: the earthquake's offset now */
#define shake_layer_1                    0x7E074Cu  /* u16: how far the earthquake moves layer 1 */
#define shake_layer_2                    0x7E074Eu  /* u16: how far the earthquake moves layer 2 */
#define shake_layer_3                    0x7E0750u  /* u16: how far the earthquake moves layer 3 */
#define money_digits                     0x7E0754u  /* u8[8]: decimal digits of the money found, highest first */
#define dialog_digits                    0x7E0755u  /* u8[7]: the number the dialogue can show, seven decimal digits */
#define beam_corners                     0x7E075Cu  /* u8[6]: the beam of light's three corners, x then y */
#define party_switch_ready               0x7E0762u  /* u8: 1 once the button that changes the party was seen up */
#define overlay_sprites                  0x7E0763u  /* u8[16]: four overlay sprites: across, down, picture, attributes */
#define lamp_order                       0x7E077Bu  /* u8: lamp round the party: bit 7 on, low five bits half the radius to reach */
#define lamp_radius                      0x7E077Cu  /* u8: radius of the lamp now */
#define light_middle_x                   0x7E077Du  /* u8: middle of the lamp or beam on the screen, across */
#define light_middle_y                   0x7E077Eu  /* u8: middle of the lamp or beam on the screen, down */
#define beam_object                      0x7E077Fu  /* u16: offset of the object the beam of light is over */
#define beam_on                          0x7E0781u  /* u8: not 0: the beam of light over an object is on */
#define searchlight_place_1              0x7E0783u  /* u16: place of the first searchlight in its sweep */
#define searchlight_place_2              0x7E0785u  /* u16: place of the second searchlight in its sweep */
#define treasure_battle_group            0x7E0789u  /* u8: formation group from the treasure chest opened */
#define battle_enter_flags               0x7E078Au  /* u8: bit 6 no sound, bit 7 no mosaic before the battle */
#define map_battle_count                 0x7E078Bu  /* u8: random battles since the map was opened */
#define map_step_count                   0x7E078Cu  /* u16: steps since the map was opened */
#define tile_event_started               0x7E078Eu  /* u8: set when stepping on a tile has started a script */
#define map_object_count                 0x7E078Fu  /* u8: how many objects the map's own records brought */
#define light_angle                      0x7E0790u  /* u16: count that turns the beam or swings the searchlights */
#define portrait_number                  0x7E0795u  /* u8: the character portrait an event asked to have loaded */
#define mosaic_count                     0x7E0796u  /* u16: what is left of the mosaic flash; the high byte picks the block size */
#define object_list_stale                0x7E0798u  /* u8: not 0 when the list of objects has to be made anew; the event script waits for it */
#define object_offsets                   0x7E0799u  /* u16[49]: offset in the object table of each object number */
#define ending_ground_sines              0x7E07C4u  /* u16[225]: mode 7 table for the ending: the sine by distance */
#define party_objects                    0x7E07FBu  /* u16[4]: offsets of the objects in the party's four places; $07D9 is nobody */
#define the_end_star_levels              0x7E0800u  /* u16[48]: red, green and blue reached by each star colour, in 256ths */
#define leader_object                    0x7E0803u  /* u16[49]: offsets of the objects in the order they are handled and drawn; the first, mostly read alone, is the party's leader */
#define world_matrix_d                   0x7E0840u  /* u16[224]: Mode 7 D for each line of the ground */
#define the_end_picture_levels           0x7E0860u  /* u16[48]: red, green and blue reached by each picture colour, in 256ths */
#define object_flags                     0x7E0867u  /* u8[50]: bit 7 shown, bit 6 present, bits 3 and 4 place in the party, bits 0 to 2 party; objects are 41 bytes apart */
#define object_look                      0x7E0868u  /* u8[50]: bit 0 walking pictures, 1 and 2 fixed layer, 3 and 4 kept facing, 5 and 6 vehicle, 7 rider shown or special kind; 41 bytes apart */
#define object_x_part                    0x7E0869u  /* u8[50]: parts of a pixel across; 41 bytes apart */
#define object_x                         0x7E086Au  /* u16[50]: an object's place across in dots, 41 bytes apart */
#define object_y_part                    0x7E086Cu  /* u8[50]: parts of a pixel down; 41 bytes apart */
#define object_y                         0x7E086Du  /* u16[50]: place down in pixels; 41 bytes apart */
#define object_height                    0x7E086Fu  /* u16[50]: pixels the object is off the ground; 41 bytes apart */
#define object_speed_x                   0x7E0871u  /* u16[50]: an object's movement across this frame */
#define object_speed_y                   0x7E0873u  /* u16[50]: an object's movement down this frame */
#define object_speed                     0x7E0875u  /* u8[50]: the object's speed number, 0 to 5; 41 bytes apart */
#define object_pose_drawn                0x7E0876u  /* u8[50]: pose whose tiles are sent and shown, taken over from object_pose; 41 bytes apart */
#define object_pose                      0x7E0877u  /* u8[50]: pose chosen for the object, bit 6 mirrors it; 41 bytes apart */
#define object_character                 0x7E0878u  /* u8[48]: the character an object stands for, first as its graphics number; 41 apart */
#define object_picture_set               0x7E0879u  /* u8[50]: which person's or thing's pictures are used; 41 bytes apart */
#define object_tile_x                    0x7E087Au  /* u8[50]: tile the object is on, across; 41 bytes apart */
#define object_tile_y                    0x7E087Bu  /* u8[50]: tile the object is on, down; 41 bytes apart */
#define object_movement                  0x7E087Cu  /* u8[50]: low four bits what moves the object: 0 nothing, 1 its script, 2 the player, 3 chance, 4 held by an event; flags above; 41 bytes apart */
#define object_movement_kept             0x7E087Du  /* u8[50]: the way of moving to go back to after an event; 41 bytes apart */
#define object_direction                 0x7E087Eu  /* u8[50]: direction of the walk: 0 stands, 1 up, 2 right, 3 down, 4 left, 5 to 16 slanting; 41 bytes apart */
#define object_facing                    0x7E087Fu  /* u8[50]: 0 up, 1 right, 2 down, 3 left; 41 bytes apart */
#define object_upper_attributes          0x7E0880u  /* u8[50]: sprite attributes of the object's upper half: palette and priority; 41 bytes apart */
#define object_lower_attributes          0x7E0881u  /* u8[50]: sprite attributes of the object's lower half: palette and priority; 41 bytes apart */
#define object_wait                      0x7E0882u  /* u8: turns the object's script waits */
#define object_script                    0x7E0883u  /* u24: place in the object's script */
#define object_steps_left                0x7E0886u  /* u8: tiles left of the walk */
#define object_jump_count                0x7E0887u  /* u8[50]: frames left of a jump, the curve in the top two bits; 41 bytes apart */
#define object_level                     0x7E0888u  /* u8[50]: level bits of the tile the object stands on; 41 bytes apart */
#define object_event                     0x7E0889u  /* u24[50]: the event the object starts, from CA:0000, or for the special kind how it is drawn; 41 bytes apart */
#define object_draw_flags                0x7E088Cu  /* u8[50]: bits 6 and 7 sprite group, 5 pictures by the clock, 3 and 4 how many, low three which; 41 bytes apart */
#define object_map                       0x7E088Du  /* u16[50]: map the object is on; 41 bytes apart */
#define object_tile_slot                 0x7E088Fu  /* u8[50]: which piece of video memory holds the object's tiles, doubled; 41 bytes apart */
#define the_end_star_steps               0x7E08C0u  /* u16[48]: what each star colour gains a frame; low bytes only are set */
#define the_end_picture_steps            0x7E0920u  /* u16[48]: what each picture colour gains a frame; low bytes only are set */
#define the_end_star_colours             0x7E0980u  /* u16[16]: the stars' colours as shown now */
#define ending_ground_sines_negative     0x7E0986u  /* u16[225]: mode 7 table for the ending: the sine by distance, negative */
#define the_end_picture_colours          0x7E09A0u  /* u16[16]: the picture's colours as shown now */
#define object_flags_second_eight        0x7E09AFu  /* u8: object_flags of the ninth object, for a loop over the second eight characters */
#define world_direct_page_kept           0x7E0A00u  /* u8[256]: the world map's direct page, put aside while a battle is fought */
#define map_object_records               0x7E0AF7u  /* u8[1312]: records of the 32 objects after the sixteen characters, 41 bytes each */
#define the_end_star_nearness            0x7E0AFEu  /* u8: how near each star is, 4 bytes apart; the first star is at 4 from here */
#define sky_enemy_places                 0x7E0B00u  /* u16[4]: two places of the enemy that roams the sky, across and down in steps of 64 dots */
#define ending_ground_fourth_second      0x7E0B48u  /* u16: second entry of the last of the four tables for the ground's matrix, set by the Japanese version */
#define the_end_star_speed_x             0x7E0CFCu  /* u8: speed across of each star, $FF once it is gone; 4 bytes apart, the first at 4 from here */
#define the_end_star_speed_y             0x7E0CFDu  /* u8: speed down of each star; 4 bytes apart, the first at 4 from here */
#define the_end_star_growth              0x7E0CFEu  /* u8: how fast each star comes nearer; 4 bytes apart, the first at 4 from here */
#define the_end_star_stage               0x7E0CFFu  /* u8: nearness stage (1 or 2) each star was last sped up for; 4 bytes apart, the first at 4 from here */
#define camera_speed_x                   0x7E1021u  /* s16: speed of the camera object across */
#define camera_speed_y                   0x7E1023u  /* s16: speed of the camera object down */
#define tile_anim_clock                  0x7E1069u  /* u8[104]: moving tiles: eight records of 13 bytes, first the clock (a word), of which bits 9 and 10 pick the picture */
#define tile_anim_speed                  0x7E106Bu  /* s16: what is added to the first group's clock each time */
#define tile_anim_bank                   0x7E106Du  /* u8: bank of a group's pictures */
#define tile_anim_pictures               0x7E106Eu  /* u16[4]: addresses of the first group's four pictures */
#define layer3_anim_clock                0x7E10D1u  /* u16: clock of the third layer's moving picture */
#define layer3_anim_speed                0x7E10D3u  /* u16: what is added to that clock each time */
#define layer3_anim_size                 0x7E10D5u  /* u16: bytes in each phase of the third layer's picture */
#define layer3_anim_places               0x7E10D7u  /* u16[8]: where the eight phases start in the unpacked pictures */
#define palette_cycle_frames             0x7E10E7u  /* u8: frames since the last step of each moving group of colours, records of 8 bytes */
#define palette_cycle_speed              0x7E10E8u  /* u8: frames to a step */
#define palette_cycle_step               0x7E10E9u  /* u8: the present step */
#define palette_cycle_kind               0x7E10EAu  /* u8: high four bits the kind, low four the number of steps */
#define palette_cycle_start              0x7E10EBu  /* u8: first colour, in bytes into the palette */
#define palette_cycle_length             0x7E10ECu  /* u8: bytes of colours, less 2 */
#define palette_cycle_source             0x7E10EDu  /* u16: where the colours start in the ROM table of moving colours */
#define tile_slot_objects                0x7E10F7u  /* u16[24]: object that owns each piece of video memory; $07B0 is none */
#define open_doors_length                0x7E1127u  /* u16: length in bytes of the list of opened doors */
#define open_doors                       0x7E1129u  /* u16[24]: where doors were opened on this map */
#define power_on_unused_bytes            0x7E1159u  /* u8[2]: cleared at power on; nothing reads them */
#define timer_1_flags                    0x7E1188u  /* u8: first event timer: bit 7 stands still in menus and battles, 6 shown on the map, 5 ends a battle, 4 shown in battle */
#define timer_1_frames                   0x7E1189u  /* u16: frames left on the first event timer; the other three follow, 6 bytes apart */
#define timer_script                     0x7E118Bu  /* u24: what each timer starts at the end, bank from CA; 6 bytes apart */
#define timer_2_flags                    0x7E118Eu  /* u8: flags of the second event timer */
#define timer_2_frames                   0x7E118Fu  /* u16: frames left on the second event timer */
#define timer_2_script                   0x7E1191u  /* u24: script the second event timer starts at its end, bank from CA */
#define timer_3_flags                    0x7E1194u  /* u8: flags of the third event timer */
#define timer_3_frames                   0x7E1195u  /* u16: frames left on the third event timer */
#define timer_3_script                   0x7E1197u  /* u24: script the third event timer starts at its end, bank from CA */
#define timer_4_flags                    0x7E119Au  /* u8: flags of the fourth event timer */
#define timer_4_frames                   0x7E119Bu  /* u16: frames left on the fourth event timer */
#define timer_4_script                   0x7E119Du  /* u24: script the fourth event timer starts at its end, bank from CA */
#define attack_aim                       0x7E11A0u  /* u8: the attack being carried out: its aiming byte, first of 14 bytes */
#define worn_magic_power                 0x7E11A0u  /* u8: magic power with everything worn, first of the 64 bytes of sums */
#define attack_element                   0x7E11A1u  /* u8: elements of the attack */
#define attack_flags_1                   0x7E11A2u  /* u8: bit 0 physical, 1 kills at a stroke, 5 ignores defence, 6 not weaker for many targets */
#define worn_stamina                     0x7E11A2u  /* u8: stamina with everything worn */
#define attack_flags_2                   0x7E11A3u  /* u8: bit 7 goes for magic points */
#define attack_flags_3                   0x7E11A4u  /* u8: bit 0 heals, 1 drains, 2 takes states off, 4 stamina wards it off, 5 sure to hit, 7 works by shares */
#define worn_speed                       0x7E11A4u  /* u8: speed with everything worn */
#define attack_mp_cost                   0x7E11A5u  /* u8: magic points the attack costs */
#define attack_power                     0x7E11A6u  /* u8: power of the attack */
#define worn_vigor                       0x7E11A6u  /* u8: vigor with everything worn */
#define attack_flags_4                   0x7E11A7u  /* u8: bit 0 misses one who can take none of its states, bit 1 a message of its own follows */
#define attack_hit_rate                  0x7E11A8u  /* u8: hit rate of the attack, $FF never misses */
#define worn_evasion                     0x7E11A8u  /* u8: evasion with everything worn */
#define attack_effect                    0x7E11A9u  /* u8: special effect of the attack, times two */
#define attack_states                    0x7E11AAu  /* u8[4]: the four bytes of states the attack lays on or takes off */
#define worn_magic_evasion               0x7E11AAu  /* u8: magic evasion with everything worn */
#define hand_attack                      0x7E11ACu  /* u8[2]: attack of what each hand holds, the character's own attack included; one of the 63 bytes of sums a character is worth */
#define power_first_hand                 0x7E11ACu  /* u8: battle power of the first hand, from the sum of what is worn */
#define power_second_hand                0x7E11ADu  /* u8: battle power of the second hand */
#define attack_stat                      0x7E11AEu  /* u8: strength or magic power behind the attack */
#define attack_level                     0x7E11AFu  /* u8: level behind the attack */
#define attack_strength                  0x7E11B0u  /* u16: strength of the attack before the target's defence */
#define spell_target_hp_most             0x7E11B2u  /* u16: most hit points of the member a spell from the menu is used on; while gear is added up, a byte of each hand's weapon that nothing reads */
#define hand_weapon_spell                0x7E11B4u  /* u8[2]: spell the weapon in each hand may cast, with the bits that say how */
#define worn_absorbs                     0x7E11B6u  /* u8: elements the equipment lets a character absorb */
#define worn_immune                      0x7E11B7u  /* u8: elements the equipment makes him immune to */
#define worn_weak                        0x7E11B8u  /* u8: elements the equipment makes him weak against */
#define worn_resists                     0x7E11B9u  /* u8: elements the equipment halves */
#define worn_defence                     0x7E11BAu  /* u8: defence with everything worn, at most 255 */
#define worn_magic_defence               0x7E11BBu  /* u8: magic defence with everything worn, at most 255 */
#define worn_states                      0x7E11BCu  /* u8: states the equipment keeps on him */
#define worn_block_bytes                 0x7E11BEu  /* u8[6]: last byte of the record of each of the six things worn: which way it blocks */
#define worn_items                       0x7E11C6u  /* u8[6]: the six things worn, the two hands first */
#define hands_hold                       0x7E11CEu  /* u16: bit 1 a weapon in the second hand, bit 2 in the first, bits 3 and 4 the same for bare hands */
#define worn_block_kinds                 0x7E11D0u  /* u8[2]: a bit for each of four ways of blocking, against blows and against magic */
#define worn_states_barred               0x7E11D2u  /* u16: states that things worn keep off */
#define worn_states_given                0x7E11D4u  /* u8: third byte of the states that things worn put on the wearer; bit 0 makes him float */
#define relic_effects_figures            0x7E11D5u  /* u8: what relics do to his figures: the low bits raise damage, bits 2 to 4 the most hit points, bits 5 to 7 the most magic points */
#define relic_effects_commands           0x7E11D6u  /* u8: what relics do in battle: bits 2 to 6 each turn one command into another, the low bits hold for the party */
#define relic_effects_magic              0x7E11D7u  /* u8: what relics do for sketching, controlling, sure hits, the cost of magic (bit 6 one point, bit 5 half) and strength */
#define relic_effects_equipment          0x7E11D8u  /* u8: what relics allow in a fight: more strikes, counterattacks, cover, bit 3 one weapon in both hands, bit 4 two weapons, bit 5 heavy things */
#define relic_effects_near_death         0x7E11D9u  /* u8: what relics do near death and after a win: spells cast, more experience and money; bit 7 makes him one of the undead */
#define worn_weapon_effects              0x7E11DAu  /* u8[2]: what the weapon in each hand allows: bit 7 Runic, bit 1 the sword techniques */
#define worn_run_speed                   0x7E11DCu  /* u8: how much the things worn add to the speed of running away */
#define party_worn_effects               0x7E11DFu  /* u8: what the party's relics do on the map: low two bits the rate of random battles, $20 a faster walk */
#define battle_formation                 0x7E11E0u  /* u16: formation of the battle asked for */
#define battle_number                    0x7E11E0u  /* u16: number of the battle being fought */
#define battle_background                0x7E11E2u  /* u16: background of the battle asked for, in the low byte */
#define battle_ground                    0x7E11E2u  /* u8: the ground the battle is fought on, which a dance can change */
#define battle_request_flags             0x7E11E4u  /* u8: flags the battle asked for begins with; bit 3 keeps the song that plays */
#define mosaic_speed                     0x7E11F0u  /* u8: speed of the mosaic flash, 0 for none */
#define reload_wanted                    0x7E11F1u  /* u8: not 0: the main loop brings back the last saved game */
#define world_start_heading              0x7E11F2u  /* u16: heading to start flying or riding with; bit 15 set when there is one */
#define world_start_height               0x7E11F4u  /* u16: height to start flying with */
#define world_flags                      0x7E11F6u  /* u8: bit 0 small map hidden, 1 battle asked for or just over, 2 map still loaded, 3 tiles still loaded, 4 show the change of travel, 5 event after a battle, 6 set the view anew, 7 the trench sways */
#define world_ground_kind                0x7E11F9u  /* u8: kind of ground under the party on the world map, low 3 bits */
#define map_open_flags                   0x7E11FAu  /* u8: bit 7 run the entrance script, bit 6 no fade in, bit 5 keep the scroll places */
#define world_transport                  0x7E11FAu  /* u8: how the party travels on the world map; low two bits 0 on foot, 1 airship, 2 chocobo */
#define world_leader_pictures            0x7E11FBu  /* u8: whose pictures the leader has on the world map */
#define world_leader_colors              0x7E11FCu  /* u8: whose colours the leader has on the world map, low 3 bits */
#define map_change_event                 0x7E11FDu  /* u24: event or script to go on with after a change between field and world map */
#define direct_page_kept                 0x7E1200u  /* u8[256]: the field's first 256 bytes while another part of the game runs */
#define sound_area_base                  0x7E12FFu  /* u8: the byte before sound_command, for clearing the sound program's 256 bytes from the top down */
#define sound_command                    0x7E1300u  /* u8: request to the sound program: $10 song, $18 effect, others change volume or side */
#define sound_operand_1                  0x7E1301u  /* u8: the request's first operand: the song or effect, or the time a change takes */
#define sound_operand_2                  0x7E1302u  /* u8: the request's second operand: volume or side */
#define sound_operand_3                  0x7E1303u  /* u8: its third operand */
#define sound_playing_command            0x7E1304u  /* u8: command that started the song now playing */
#define sound_playing_song               0x7E1305u  /* u8: song now playing, $FF for none */
#define sound_playing_operands           0x7E1306u  /* u16: volume and third operand of the song now playing */
#define sound_before_command             0x7E1308u  /* u8: command that started the song before this one */
#define sound_song_before                0x7E1309u  /* u8: the song that played before this one */
#define sound_before_operands            0x7E130Au  /* u16: volume and third operand of the song before */
#define sound_data_pointer               0x7E1310u  /* u24: ROM data being sent to the sound processor */
#define sound_length_scratch             0x7E131Cu  /* u16: scratch: length or end of the block being sent, total length of the missing samples, or where a list ends */
#define sound_port_count                 0x7E131Eu  /* u8: count for the next step of a transfer; $F0 ends the block */
#define sound_loaded_samples_base        0x7E131Fu  /* u8: the byte before sound_loaded_samples, for clearing the list from the top down */
#define sound_loaded_samples             0x7E1320u  /* u16[32]: numbers of the samples the sound processor holds for songs, 0 for none */
#define sound_loaded_lengths             0x7E1360u  /* u16[32]: length of each of those samples */
#define sound_loaded_addresses           0x7E13A0u  /* u16[33]: address of each in the sound processor's memory, and the first free one after them */
#define sound_looked_up_number           0x7E13E2u  /* u16: number of the song, or of the sample less one, whose address was looked up last; only written */
#define sound_echo_delay                 0x7E13F0u  /* u8: echo delay, 0 to 15 times 16 ms */
#define sound_echo_start                 0x7E13F1u  /* u16: where the echo buffer starts, which samples must not reach */
#define sound_effects_gone               0x7E13F3u  /* u8: not 0 when a long song was loaded over the effects */
#define sound_song_samples_start         0x7E13F8u  /* u16: where songs' samples start in the sound processor's memory, after the fixed ones */
#define sound_start_mark_low             0x7E13FAu  /* u8: set to 0 at the start, never read by the game */
#define sound_start_mark_high            0x7E13FBu  /* u8: set to $C5 at the start, never read by the game */
#define sound_song_samples               0x7E1400u  /* u16[16]: samples the new song uses, 0 for none */
#define sound_missing_samples            0x7E1420u  /* u16[16]: those of them that have still to be sent */
#define sound_song_directory             0x7E1480u  /* u16[32]: start and loop address of each of the song's samples */
#define interrupt_jump_vblank            0x7E1500u  /* u8[4]: long jump that the vertical blank interrupt goes through */
#define vblank_jump                      0x7E1500u  /* u8[4]: long jump to the vertical blank interrupt in use */
#define interrupt_jump_timer             0x7E1504u  /* u8[4]: long jump that the screen timer's interrupt goes through */
#define timer_jump                       0x7E1504u  /* u8[4]: long jump to the screen timer interrupt in use */
#define character_records_from_1         0x7E15DBu  /* u8[37]: where the character records of 37 bytes would begin for numbers counted from 1 */
#define character_number                 0x7E1600u  /* u8: character records of 37 bytes: whose starting figures were used */
#define character_sprite                 0x7E1601u  /* u8: picture set */
#define character_name                   0x7E1602u  /* u8[6]: name */
#define character_level                  0x7E1608u  /* u8: level */
#define character_hp                     0x7E1609u  /* u16[16]: hit points now, 37 bytes apart */
#define character_hp_most                0x7E160Bu  /* u16: most hit points; top two bits a bonus from equipment; 37 bytes apart */
#define character_mp                     0x7E160Du  /* u16: magic points of each character; 37 bytes apart */
#define character_mp_most                0x7E160Fu  /* u16: most magic points; top two bits a bonus from equipment; 37 bytes apart */
#define character_experience             0x7E1611u  /* u24: experience */
#define character_status                 0x7E1614u  /* u8[16]: lasting states: $04 poison, $C2 those that stop healing by steps; 37 apart */
#define character_commands               0x7E1616u  /* u8[4]: the four battle commands of each character; 37 bytes apart */
#define character_strengths              0x7E161Au  /* u8[4]: vigor, speed, stamina, magic power */
#define character_step_healing_stat      0x7E161Cu  /* u8[16]: the stat a quarter of which a healing relic gives back each step; 37 apart */
#define character_esper                  0x7E161Eu  /* u8: esper each character wears, FF none; 37 bytes apart */
#define character_gear                   0x7E161Fu  /* u8[6]: six places for gear, $FF for empty */
#define character_relic_1                0x7E1623u  /* u8[16]: first relic, 37 bytes apart */
#define character_relic_2                0x7E1624u  /* u8[16]: second relic, 37 bytes apart */
#define party_money_base                 0x7E1763u  /* u8: the party's money, reached with an index that begins at $FD */
#define the_end_star_x                   0x7E17FCu  /* u8: place across of each star's sprite; 4 bytes apart, the first at 4 from here */
#define the_end_star_y                   0x7E17FDu  /* u8: place down of each star's sprite; 4 bytes apart, the first at 4 from here */
#define the_end_star_tile                0x7E17FEu  /* u8: tile of each star's sprite; 4 bytes apart, the first at 4 from here */
#define the_end_star_look                0x7E17FFu  /* u8: palette and priority of each star's sprite; 4 bytes apart, the first at 4 from here */
#define character_flags                  0x7E1850u  /* u8[16]: each character: bit 7 shown, bit 6 present, 5 back row, 3 and 4 place in the party, 0 to 2 party */
#define party_money                      0x7E1860u  /* u24: the party's money, up to 9999999 */
#define hours_played                     0x7E1863u  /* u8: hours of the time played */
#define saved_play_time                  0x7E1863u  /* u16: hours and minutes played, in the saved game */
#define minutes_played                   0x7E1864u  /* u8: minutes of the time played */
#define saved_play_seconds               0x7E1865u  /* u8: seconds played, in the saved game */
#define party_steps                      0x7E1866u  /* u24: steps taken, up to 9999999 */
#define bag_items                        0x7E1869u  /* u8[256]: items in the bag, $FF for an empty place */
#define bag_counts                       0x7E1969u  /* u8[256]: how many of each item in the bag */
#define espers_owned                     0x7E1A69u  /* u8[4]: one bit for each esper */
#define party_number                     0x7E1A6Du  /* u8: the party the player moves, 1 to 3 */
#define spells_known                     0x7E1A6Eu  /* u8[648]: 54 bytes for each of twelve characters: how well each spell is known, $FF is learned */
#define the_end_window_table             0x7E1B00u  /* u8[10]: window edges down the last screen: shut, 24 lines of box, shut */
#define celes_spells                     0x7E1BB2u  /* u8[54]: how well Celes knows each spell, $FF in full */
#define morph_time                       0x7E1CF6u  /* u8: how much morph time is saved up */
#define sword_techniques_known           0x7E1CF7u  /* u8: a bit for each of Cyan's sword skills */
#define sword_technique_names            0x7E1CF8u  /* u8[48]: names of the eight sword techniques, six letters each, as the Japanese version uses them */
#define swordtech_names                  0x7E1CF8u  /* u8[48]: names of the eight SwdTechs, six letters each; used by the Japanese version */
#define blitzes_known                    0x7E1D28u  /* u8: a bit for each of Sabin's blitzes */
#define lores_known                      0x7E1D29u  /* u8[3]: a bit for each of the 24 lores known */
#define rages_known                      0x7E1D2Cu  /* u8[32]: a bit for each of 256 monsters whose rage Gau knows */
#define dances_known                     0x7E1D4Cu  /* u8: a bit for each of eight dances */
#define config_battle                    0x7E1D4Du  /* u8: settings: battle speed in bits 0 to 2, bit 3 wait mode, message speed in bits 4 to 6, bit 7 short command menu */
#define config_display                   0x7E1D4Eu  /* u8: settings: window design in bits 0 to 3, bit 4 relics leave equipment empty, 5 mono, 6 cursor memory, 7 gauge off */
#define second_pad_members               0x7E1D4Fu  /* u8: a bit for each party member the second pad steers; bit 6 is copied for the battle too */
#define config_button_layout             0x7E1D50u  /* u8[4]: the player's own buttons, a number 1 to 6 in each half byte, seven in all */
#define config_other                     0x7E1D54u  /* u8: settings: magic order in bits 0 to 2, colour being changed in bits 3 to 5, bit 6 own buttons, bit 7 two controllers */
#define text_colour_chosen               0x7E1D55u  /* u16: colour of the text in windows */
#define window_colours_chosen            0x7E1D57u  /* u16[56]: the player's own seven colours for each of the eight window looks, saved */
#define window_colours_own               0x7E1D57u  /* u8[112]: the player's colours for the eight window styles, 14 bytes each */
#define window_design_colours            0x7E1D57u  /* u16[56]: 7 colours for each of the 8 window designs */
#define times_saved                      0x7E1DC7u  /* u16: how often this game was saved */
#define battle_flags                     0x7E1DC9u  /* u8[20]: flags that battles keep; scripts can set and ask for them */
#define morph_learnt_flag                0x7E1DD1u  /* u8: bit 2: Terra has learnt to Morph; one of the bytes of flags that battles keep */
#define timer_messages                   0x7E1DD1u  /* u8: bit 6: show the timer, bit 5: time is up */
#define formations_met                   0x7E1DDDu  /* u8[64]: one bit for each of 512 formations met */
#define chest_flags                      0x7E1E40u  /* u8[64]: one bit for each of 512 chests: opened; a new game clears only the first 48 bytes */
#define event_flags                      0x7E1E80u  /* u8[224]: one bit for each thing that has happened */
#define event_case_word                  0x7E1EB4u  /* u16: answers of the commands that ask, one bit for each case; event flags 1A0 to 1AF */
#define event_leader_flags               0x7E1EB6u  /* u8: bits 0-3 the way the leader looks, bit 4 the A button; event flags 1B0 to 1B4 */
#define rare_items_held                  0x7E1EBAu  /* u8[4]: a bit for each rare item, lowest first */
#define event_roster_first               0x7E1EDCu  /* u16: one bit for each character; event flags 2E0 to 2EF */
#define event_roster_second              0x7E1EDEu  /* u16: one bit for each character whose level counts for a new one's; event flags 2F0 to 2FF */
#define battler_joined_marks             0x7E1EDFu  /* u8: bit 3: a battler has joined the party for good in a battle */
#define object_shown_flags               0x7E1EE0u  /* u8[128]: one bit for each map object that can come and go */
#define world_party_place                0x7E1F60u  /* u8[2]: the party's place on the world map in tiles, across and down */
#define world_airship_place              0x7E1F62u  /* u8[2]: where the airship stands on the world map in tiles, across and down */
#define map_next                         0x7E1F64u  /* u16: map to load, or on the world map the world one is on, in the low nine bits; flags above */
#define map_number_with_flags            0x7E1F64u  /* u16: number of the map in the low nine bits: 0 and 1 the two worlds, 2 the sea floor */
#define camera_start_place               0x7E1F66u  /* u8[2]: camera's place when the next map starts, across and down */
#define camera_start_x                   0x7E1F66u  /* u8: camera's place when the map starts, across */
#define camera_start_y                   0x7E1F67u  /* u8: camera's place when the map starts, down */
#define return_facing                    0x7E1F68u  /* u8: way the leader faces when the party comes back to a map; top bit set after going back to a parent map */
#define parent_map                       0x7E1F69u  /* u16: map to go back to from an exit that leads to $1FF */
#define parent_map_place                 0x7E1F6Bu  /* u8[2]: tile to come back to on the parent map, across and down */
#define field_random_index               0x7E1F6Du  /* u8: place in the table of random bytes for events and movement, saved with the game */
#define encounter_danger                 0x7E1F6Eu  /* u16: grows with each step until a random battle comes */
#define saved_palettes                   0x7E1F70u  /* u8[16]: palette bits of each character */
#define song_now                         0x7E1F80u  /* u8: the song that plays on the map, kept to be taken up again */
#define saved_maps                       0x7E1F81u  /* u16[16]: map each character is on */
#define danger_random_index              0x7E1FA1u  /* u8: place in the random table for whether a battle comes */
#define formation_random_index           0x7E1FA2u  /* u8: place in the random table for which formation is met */
#define formation_random_shift           0x7E1FA3u  /* u8: added to the random byte for which formation is met; moves on each time round the table */
#define danger_random_shift              0x7E1FA4u  /* u8: added to the random byte for whether a battle comes; moves on each time round the table */
#define formations_met_index             0x7E1FA5u  /* u8: byte of the list of formations met that was last used */
#define saved_leader_object              0x7E1FA6u  /* u16: offset of the leader's object */
#define saved_event_timers               0x7E1FA8u  /* u8[24]: the four event timers, in the saved game */
#define arrival_tile_x                   0x7E1FC0u  /* u8: column of the tile the party enters the map on */
#define arrival_tile_y                   0x7E1FC1u  /* u8: row of the tile the party enters the map on */
#define event_numbers                    0x7E1FC2u  /* u16[8]: numbers that scripts count with */
#define parent_map_facing                0x7E1FD2u  /* u8: way the party faced when it left the map to come back to */
#define saved_squares                    0x7E1FD3u  /* u8[32]: square of each character, across then down */
#define saved_party_levels               0x7E1FF3u  /* u8[4]: level of the map each party stands on, by party number */
#define monster_number_by_slot           0x7E1FF9u  /* u16[10]: which monster each battler is, reached by the battler's own number; the first four places not used */
#define saved_game_sum                   0x7E1FFEu  /* u16: sum of the saved game's other bytes */
#define tunnel_pictures_base             0x7E1FFFu  /* u8: the byte before tunnel_pictures, from which rows are copied backward */
#define formation_layout                 0x7E2000u  /* u8: number of the formation's layout; the battle program only fills the memory from here on with $FF */
#define object_on_tile                   0x7E2000u  /* u8[16384]: twice the number of the object on each tile of the map, $FF for nobody */
#define tunnel_pictures                  0x7E2000u  /* u8[31813]: the 29 pictures of the tunnel ride in twelve sizes, a byte a dot */
#define formation_enemy_numbers          0x7E2001u  /* u16[6]: number of each enemy in the formation, $FFFF for none */
#define monster_number                   0x7E2001u  /* u16[6]: which monster is in each of six places, $FFFF for none */
#define enemy_window_monsters            0x7E200Du  /* u16[4]: kinds of monster in the enemy window, $FFFF for none; compared together with the counts right behind them */
#define enemy_window_counts              0x7E2015u  /* u16[4]: how many there are of each */
#define members_in_battle                0x7E201Du  /* u8: a bit for each party member who is there and shown */
#define enemies_in_battle                0x7E201Eu  /* u8: a bit for each enemy that is there and shown */
#define battle_formation_kind            0x7E201Fu  /* u8: how party and enemies stand: 0 front attack, 1 back attack, 2 pincer attack, 3 side attack */
#define sides_stand                      0x7E201Fu  /* u8: 0 face to face, 1 taken from behind, 2 party between, 3 enemies between */
#define swordtechs_beyond_first          0x7E2020u  /* u8: how many SwdTechs are known beyond the first */
#define gauges_on                        0x7E2021u  /* u8: bit 0: show the time gauges instead of the most hit points */
#define member_wait_gauge                0x7E2022u  /* u8[4]: each member's waiting gauge as the battle program gives it */
#define member_morph_gauge               0x7E2026u  /* u8[4]: each member's Morph gauge, 0 for none */
#define member_countdown                 0x7E202Au  /* u8[4]: for each member the number counting down over his head plus one, 0 for none */
#define member_commands                  0x7E202Eu  /* u8[48]: battle commands: 4 entries of 3 bytes for each member, number and flags first; bit 7 of the flags for gray */
#define control_commands                 0x7E205Eu  /* u8[48]: commands of a member who controls an enemy: 4 entries of 3 bytes for each member, attack, flags, targeting */
#define member_spell_lists               0x7E208Eu  /* u8[1264]: for each member 316 bytes: esper, 54 spells and 24 lores of 4 bytes each: number, flags, targeting, cost */
#define spell_list_first                 0x7E208Eu  /* u8[316]: the first character's spell list, four bytes an entry: number, flag, aim, cost */
#define jp_spell_entries                 0x7E2092u  /* u8[216]: first member's 54 spells as the Japanese version reads them, four bytes each: number, flags (bit 7 bars it), targeting, cost */
#define spell_entries                    VER(0x7E2092u, 0x7E216Au)  /* u8[216]: first member's 54 spells, four bytes each: number, flags (bit 7 bars it), targeting, cost */
#define lore_entries                     0x7E216Au  /* u8[96]: first member's 24 lores, four bytes each: number, flags (bit 7 bars it), targeting, cost */
#define spell_list_second                0x7E21CAu  /* u8[316]: the second character's spell list */
#define spell_list_third                 0x7E2306u  /* u8[316]: the third character's spell list */
#define spell_list_fourth                0x7E2442u  /* u8[316]: the fourth character's spell list */
#define rage_list                        0x7E257Eu  /* u8[256]: enemies' numbers in the Rage list, $FF for none */
#define dance_list                       0x7E267Eu  /* u8[8]: dances' numbers in the Dance list, bit 7 set for none */
#define battle_inventory                 0x7E2686u  /* u8[1280]: 256 entries of five bytes: item, flags, targeting, how many, and a bit for each member who cannot hold it */
#define battle_items                     0x7E2686u  /* u8[1280]: the bag in battle, five bytes an item: number, flags, aim, count, who cannot equip it */
#define right_hand_items                 0x7E2B86u  /* u8[20]: what each member has in the right hand, an entry of five bytes as in the inventory */
#define left_hand_items                  0x7E2B9Au  /* u8[20]: what each member has in the left hand, an entry of five bytes as in the inventory */
#define command_records                  0x7E2BAEu  /* u8[32]: queue of chosen commands, four of eight bytes: member, then twice command, what with, targets (two bytes) */
#define menu_commands                    0x7E2BAEu  /* u8[32]: ring of four commands chosen in the menus, eight bytes each: who, command, what of it, targets */
#define number_sets                      0x7E2BCEu  /* u8[160]: damage numbers waiting to be shown, 20 bytes a set: a word for each of ten battlers */
#define display_actions                  0x7E2C6Eu  /* u8[256]: records of 16 bytes for the actions of the display script and of scenes: who acts, on whom, who is struck */
#define display_script                   0x7E2D6Eu  /* u8[256]: commands of four bytes for the battle display, ended by $FF */
#define money_won_base                   0x7E2E41u  /* u8: the money won, kept with the message's values, reached with an index that begins at $FD */
#define two_weapons_allowed              0x7E2E6Eu  /* u8[4]: for each member, not 0 if both hands may hold a weapon */
#define item_change_entry                0x7E2E72u  /* u8[5]: inventory entry the battle program hands over for the queue */
#define item_described                   0x7E2E72u  /* u8[5]: one entry of the battle's item list being made */
#define panel_hp                         0x7E2E78u  /* u16[4]: hit points as shown */
#define panel_hp_most                    0x7E2E80u  /* u16[4]: most hit points as shown */
#define panel_mp                         0x7E2E88u  /* u16[4]: magic points as shown */
#define panel_mp_most                    0x7E2E90u  /* u16[4]: most magic points as shown */
#define panel_ailments                   0x7E2E98u  /* u16[4]: first word of ailments as shown */
#define panel_states                     0x7E2EA0u  /* u16[4]: second word of ailments as shown */
#define enemies_on_left                  0x7E2EACu  /* u8: a bit for each enemy in the left column, for the battle program */
#define enemies_on_right                 0x7E2EADu  /* u8: a bit for each enemy in the column right of a party column, for the battle program */
#define party_display_records            0x7E2EAEu  /* u8[128]: four records of 32 bytes: the character's number first, $FF for nobody */
#define member_roulette_barred           0x7E2EBDu  /* u8: in each display record of 32 bytes: bit 7 keeps the roulette's hand off the member */
#define member_row                       0x7E2EC5u  /* u8: in each display record of 32 bytes: bit 0 set for the back row */
#define member_character                 0x7E2EC6u  /* u8: the character's own number; $2F for a member not shown; 32 bytes apart */
#define member_has_own_place             0x7E2EC7u  /* u16: 1 when the battle's record gives the member a place; 32 bytes apart */
#define command_menu_short               0x7E2F2Eu  /* u8: not 0: the player has set the short command menu, a cross with one direction for each command */
#define enemies_left                     0x7E2F2Fu  /* u8: a bit for each enemy that the battle program still has */
#define hands_changed                    0x7E2F30u  /* u8[4]: for each member, 1 after what he holds was changed in battle */
#define window_look                      0x7E2F34u  /* u8: number of the window look the player chose, 0 to 7 */
#define message_values                   0x7E2F35u  /* u24[4]: what a battle message names, three bytes each: numbers, or the number of an item, attack, command or member */
#define battle_menu_open                 0x7E2F41u  /* u8: not 0 while a menu is open that can stop the clock */
#define roulette_target                  0x7E2F42u  /* u16: the target the roulette stopped at: members' bits, then enemies' */
#define monsters_not_drawn               0x7E2F44u  /* u16: a bit for each monster that has vanished */
#define party_running                    0x7E2F45u  /* u8: not 0 while the party tries to run */
#define party_runs                       0x7E2F45u  /* u8: 1 while L and R are held to run from the battle */
#define btlgfx_enemies_seen              0x7E2F46u  /* u8: a bit for each enemy who can be seen */
#define monsters_in_reach                0x7E2F46u  /* u8: a bit for each monster that can be seen and aimed at */
#define members_turned_round             0x7E2F47u  /* u8: a bit for each member who faces the other way */
#define enemy_arrival_way                0x7E2F48u  /* u8: low half: the way the formation's enemies come into the battle */
#define formation_ways_allowed           0x7E2F48u  /* u8: high half: one bit for each way the sides may stand */
#define battle_options                   0x7E2F49u  /* u8: flags of this battle: bit 1 no tune or scene after a win, bit 2 no luck for Slot symbol 0, bit 3 no leaping, bit 7 a record sets up the party */
#define battle_guest_record              0x7E2F4Au  /* u8: which record of people the battle brings itself */
#define party_record_number              0x7E2F4Au  /* u8: number of the record at D0:FD00 that sets up the party for this battle */
#define battle_song_options              0x7E2F4Bu  /* u8: flags of this battle: bits 3 to 5 pick the song, bit 7 leaves the song alone, bit 0 no running and no poses for ailments, bits 1 and 2 are the battle program's */
#define battlers_going                   0x7E2F4Cu  /* u16: a bit for each battler about to leave */
#define members_to_leave                 0x7E2F4Cu  /* u8: a bit for each member a battle scene takes away */
#define battlers_coming                  0x7E2F4Eu  /* u16: a bit for each battler about to come in */
#define members_to_come                  0x7E2F4Eu  /* u8: a bit for each member a battle scene brings in */
#define members_facing_bits              0x7E2F50u  /* u8: a bit for each member, which way his figure faces; for the battle program */
#define enemies_facing_bits              0x7E2F51u  /* u8: a bit for each enemy, which way it looks; for the battle program */
#define script_cleared_flag              0x7E2F52u  /* u8: an animation command clears its bit 0; nothing found sets or reads it */
#define battlers_turned_round            0x7E2F53u  /* u16: a bit for each battler whose figure is turned round, as when he is muddled or controlled */
#define enemy_mirror_asked               0x7E2F54u  /* u8: a bit for each enemy whose look is to change with $617E */
#define cutscene_colours                 0x7E3000u  /* u16[256]: all colours, sent each frame */
#define menu_figures_kept                0x7E3000u  /* u8[64]: the sums from $11A0 with what the member wears now, for comparing */
#define slot_of_character                0x7E3000u  /* u8[16]: the slot each character has in the battle, top bit set when not here */
#define dancer_slot                      0x7E300Au  /* u8: where the dancer stands in the party, top bit set if away */
#define member_record                    0x7E3010u  /* u16[4]: where each party member's record in the saved game begins, from $7E1600 */
#define battler_bit                      0x7E3018u  /* u16[10]: each battler's own bit, characters low byte, monsters high byte */
#define member_spell_list                0x7E302Cu  /* u16[4]: address of each party member's spell list, 79 entries of 4 bytes; entries 2 bytes apart */
#define spell_order                      0x7E3034u  /* u8[78]: which spell each entry of the common spell list is, lores from $36 on */
#define menu_figure_colours              0x7E3040u  /* u8[9]: letter attribute for each figure compared: better, worse or the same */
#define menu_colours                     0x7E3049u  /* u16[256]: all colours of the menu's picture */
#define spell_place                      0x7E3084u  /* u8[163]: the place of each spell in the spell lists, $FF for none */
#define colosseum_monster_colours        0x7E30A9u  /* u16[16]: the monster's 16 colours in the menu's colours */
#define colosseum_arena_colours          0x7E30C9u  /* u16[48]: the arena's 48 colours in the menu's colours */
#define menu_portrait_colours            0x7E3149u  /* u16[16]: colours of the first portrait, sent to the sprite palettes */
#define action_next                      0x7E3184u  /* u8[128]: for each place of the action tables the next in the same queue; $FF ends it */
#define cutscene_task_routine            0x7E3200u  /* u16[128]: address of each cutscene task's routine, 0 for a free place */
#define battler_requests                 0x7E3204u  /* u8[20]: what is to be done for each battler after the act, 2 bytes apart: 7 spell list, 6 queue emptied, 5 and 4 the condemned's count, 3 commands, 2 speed, 1 Morph, 0 Jump */
#define battler_turn_bits                0x7E3205u  /* u8: bit 1 relics have still to answer near death, bit 2 up from a Jump, bit 7 off while his turn is not over; 2 bytes apart */
#define battler_gauge                    0x7E3218u  /* u16[10]: each battler's time gauge; it is full when it wraps */
#define fighter_gauge                    0x7E3219u  /* u8[10]: high byte of each gauge, 2 bytes apart */
#define act_wait                         0x7E322Cu  /* u8[10]: how long each battler waits between choosing and acting, $FF for no action; 2 bytes apart */
#define special_attack                   0x7E322Du  /* u8[10]: each monster's special attack, 2 bytes apart */
#define script_resume_part               0x7E3240u  /* u8[10]: which part of its main script each monster goes on with, 2 bytes apart */
#define answer_resume_part               0x7E3241u  /* u8[10]: which part of its script for being attacked each monster goes on with, 2 bytes apart */
#define menu_task_routines               0x7E3249u  /* u16[64]: routine of each task, 0 for a free slot; the slots are two bytes apart */
#define script_start                     0x7E3254u  /* u16[10]: where each fighter's main script starts, from CF:8700 */
#define answer_script_start              0x7E3268u  /* u16[10]: where the script for being attacked starts */
#define hurt_by                          0x7E327Cu  /* u8[10]: who took hit points or magic points from each battler last, 2 bytes apart */
#define attacked_by                      0x7E3290u  /* u8[10]: who attacked each battler with a command last, 2 bytes apart */
#define spelled_by                       0x7E3291u  /* u8[10]: who used an attack with a number on each battler last, 2 bytes apart */
#define item_used_by                     0x7E32A4u  /* u8[10]: who used an item on each battler last, 2 bytes apart */
#define element_used_by                  0x7E32A5u  /* u8[10]: who struck each battler with the element at $3D5D, 2 bytes apart */
#define control_whom                     0x7E32B8u  /* u8[10]: battler this one controls, $FF nobody, bit 7 to be ended; 2 bytes apart */
#define controlled_by                    0x7E32B9u  /* u8[10]: the member who controls each enemy, top bit set for none, 2 bytes apart */
#define menu_task_animation              0x7E32C9u  /* u16[64]: for each task of the menu, where its animation is */
#define turn_queue                       0x7E32CCu  /* u8[20]: first waiting act of each battler's turns, $FF for none, 2 bytes apart; the odd bytes are for counterattacks */
#define counter_queue                    0x7E32CDu  /* u8[10]: the same for counterattacks */
#define last_hit_by                      0x7E32E0u  /* u8[10]: who hit each battler last, top bit set when it was by this act; 2 bytes apart */
#define dance_chosen                     0x7E32E1u  /* u8[10]: the dance each battler is dancing, top bit set for none, 2 bytes apart */
#define battler_item_held                0x7E32F4u  /* u8[10]: item each battler has taken out or gained and that may go back in the bag, $FF for none; 2 bytes apart */
#define marked_target                    0x7E32F5u  /* u8[10]: the target each battler has marked for later attacks, 2 bytes apart */
#define cutscene_task_x                  0x7E3300u  /* u16[128]: each task's x, in parts of 256 of a dot; a fading task's palette */
#define rare_loot                        0x7E3308u  /* u8[10]: what can seldom be stolen from each battler, $FF for nothing, 2 bytes apart */
#define common_loot                      0x7E3309u  /* u8[10]: what can usually be stolen from each battler, $FF for nothing, 2 bytes apart */
#define open_states_1                    0x7E331Cu  /* u16[10]: first two state bytes: a clear bit cannot be laid on the fighter */
#define open_states_2                    0x7E3330u  /* u16[10]: last two state bytes: a clear bit cannot be laid on the fighter */
#define member_esper                     0x7E3344u  /* u8: the esper each party member wears, 2 bytes apart, for the summons */
#define member_esper_aim                 0x7E3345u  /* u8: whom each party member's summons is aimed at, 2 bytes apart */
#define menu_task_counter                0x7E3349u  /* u16[64]: steps each task has left */
#define seized_one                       0x7E3358u  /* u8[10]: whom each battler has seized, top bit set for nobody, 2 bytes apart */
#define seized_by                        0x7E3359u  /* u8[10]: who has seized each member, top bit set for nobody, 2 bytes apart */
#define protected_by                     0x7E336Cu  /* u8[10]: battler who takes this one's blows by a love token, $FF nobody; 2 bytes apart */
#define protected_one                    0x7E336Du  /* u8[10]: whom each battler protects, top bit set for nobody, 2 bytes apart */
#define shared_name_monster              0x7E3380u  /* u16[10]: monster under whose name each one is listed */
#define monster_name                     0x7E3388u  /* u16[6]: the name of each monster */
#define charmed_one                      0x7E3394u  /* u8[10]: whom each battler has charmed, top bit set for nobody, 2 bytes apart */
#define charmed_by                       0x7E3395u  /* u8[10]: who has charmed each battler, top bit set for nobody, 2 bytes apart */
#define rage_monster                     0x7E33A8u  /* u16[10]: monster a member rages as, low byte, $FF none yet */
#define menu_task_across_fine            0x7E33C9u  /* u16[64]: for each task, its place across in 256ths of a dot, the whole dots in the next byte; a palette fade keeps an address in it */
#define menu_task_across                 0x7E33CAu  /* u16[63]: for each task, its place across in dots */
#define damage_waiting                   0x7E33D0u  /* u16[10]: damage about to be taken by each battler, $FFFF for none */
#define healing_waiting                  0x7E33E4u  /* u16[10]: healing about to be taken by each battler, $FFFF for none */
#define monster_gone_inside              0x7E33F8u  /* u8: monster that has gone into a party member, $FF none */
#define member_entered                   0x7E33F9u  /* u8: the member that monster has gone into */
#define hp_kept_monster                  0x7E33FAu  /* u16: the monster whose hit points are kept for the next time it is met, $FFFF for none */
#define answer_scripts_left              0x7E33FCu  /* u16: a bit for each battler who may still run his script for being attacked */
#define fall_answers_given               0x7E33FEu  /* u16: a bit for each battler whose answer to his own fall has been given */
#define attack_waiting                   0x7E3400u  /* u8: attack to carry out next in the same act, $FF for none */
#define cutscene_task_y                  0x7E3400u  /* u16[128]: each task's y, in parts of 256 of a dot; the colours a fading task goes to */
#define act_message                      0x7E3401u  /* u8: message to show after the strike, $FF for none */
#define quick_turns                      0x7E3402u  /* u8: turns left to the battler who acts while the others stand still, top bit set for none */
#define members_in_reach                 0x7E3403u  /* u8: a bit for each member who can be aimed at */
#define quick_battler                    0x7E3404u  /* u8: the battler who acts while the others stand still */
#define strokes_left                     0x7E3405u  /* u8: further strokes of an attack that hits several times, top bit set when done */
#define turn_battler                     0x7E3406u  /* u8: battler whose turn goes on because his queue has more, bit 7 nobody */
#define answer_battler                   0x7E3407u  /* u8: battler who has more answers to give, top bit set for nobody */
#define battlers_in_play                 0x7E3408u  /* u16: a bit for each battler who counts in the battle */
#define forced_action                    0x7E340Au  /* u8: entry of the next action that is carried out before any turn, $FF for none */
#define attack_used                      0x7E3410u  /* u8: number of the spell or skill at work, $FF for none */
#define item_used                        0x7E3411u  /* u8: number of the item at work, $FF for none */
#define announce_kind                    0x7E3412u  /* u8: how the attack's name is announced, $FF not at all; 6 a monster's special attack */
#define blow_command                     0x7E3413u  /* u8: command whose strikes are blows with the weapon, $FF for none */
#define damage_varies                    0x7E3414u  /* u8: 0: the damage is taken as it is, without chance, defence or drain's limit */
#define targets_as_aimed                 0x7E3415u  /* u8: 0 when the act's targets were put in anew and are not to be drawn by chance, $FF otherwise */
#define dog_answers_for                  0x7E3416u  /* u8: the member whose dog took the blow and may answer it, top bit set for nobody */
#define attack_lender                    0x7E3417u  /* u8: fighter whose level and magic the attack uses, $FF for the attacker's */
#define members_unhurt                   0x7E3419u  /* u8: a bit for each member, off once another has hurt him in this act */
#define answers_allowed                  0x7E341Au  /* u8: 0: nobody answers the act */
#define leave_out_off_ground             0x7E341Bu  /* u8: 0: those off the ground can be aimed at too */
#define misses_shown                     0x7E341Cu  /* u8: 0: a miss is not shown */
#define empty_act_shown                  0x7E341Du  /* u8: 0: an act that reaches nobody is not shown */
#define action_command                   0x7E3420u  /* u16[128]: command of each waiting action, with its spell or item in the high byte */
#define menu_task_down_fine              0x7E3449u  /* u16[64]: for each task, its place down in 256ths of a dot, the whole dots in the next byte; a palette fade keeps an address in it */
#define menu_task_down                   0x7E344Au  /* u16[63]: for each task, its place down in dots */
#define menu_task_speed_across           0x7E34C9u  /* u16[64]: for each task, how far it moves across in a frame, in 256ths of a dot */
#define menu_task_bar_begin              0x7E34CAu  /* u16[63]: for a scroll bar's task, where on the screen the bar begins */
#define cutscene_task_list               0x7E3500u  /* u16[128]: address of the list a cutscene task plays: pictures, colors or pages */
#define action_targets                   0x7E3520u  /* u16[128]: targets of each action waiting */
#define menu_task_speed_down             0x7E3549u  /* u16[64]: for each task, how far it moves down in a frame, in 256ths of a dot */
#define menu_task_bar_step               0x7E354Au  /* u16[63]: for a scroll bar's task, how far it moves for a row, in 256ths of a line */
#define menu_task_own                    0x7E35C9u  /* u8: for each task, a byte of its own: the character a figure stands for, his place in a shop's line, a count; 2 bytes apart */
#define menu_task_animation_bank         0x7E35CAu  /* u8: for each task, the bank of its animation; 2 bytes apart */
#define cutscene_task_wait               0x7E3600u  /* u16[128]: each task's counter of frames or steps left */
#define action_mp_cost                   0x7E3620u  /* u8[256]: for each waiting action its cost in magic points, 2 bytes apart */
#define menu_task_state                  0x7E3649u  /* u8: for each task, the state it is in; 2 bytes apart */
#define menu_task_look                   0x7E364Au  /* u8: for each task: bit 0 moves with the first layer, bit 1 turned sideways; 2 bytes apart */
#define menu_task_animation_step         0x7E36C9u  /* u8: for each task, how far its animation is; 2 bytes apart */
#define menu_task_step_frames            0x7E36CAu  /* u8: for each task, frames until the next step; 2 bytes apart */
#define cutscene_task_speed_x            0x7E3700u  /* u16[128]: each task's speed across, in parts of 256 of a dot */
#define ready_list                       0x7E3720u  /* u8[256]: battlers whose gauge is full, a list that goes round */
#define menu_task_palette                0x7E3749u  /* u8: for each task, the palette in place of the picture's own, 0 for none; 2 bytes apart */
#define menu_task_started_by             0x7E374Au  /* u8: for each task, the slot of the task that started it; 2 bytes apart */
#define menu_task_rest_animation         0x7E37C9u  /* u16[64]: for each task, where its animation for standing still is */
#define menu_task_fade_frames            0x7E37CAu  /* u8: for each palette fade's task, frames between two of its steps; 2 bytes apart */
#define cutscene_task_speed_y            0x7E3800u  /* u16[128]: each task's speed down, in parts of 256 of a dot */
#define turn_list                        0x7E3820u  /* u8[256]: battlers whose turn has come, a list that goes round */
#define menu_layer1_map                  0x7E3849u  /* u16[4096]: the first layer's tile map, four screens of 32 by 32, before it is sent */
#define cutscene_task_work               0x7E3900u  /* u16[128]: each task's own number; a fading task's frame counter and rate */
#define counter_list                     0x7E3920u  /* u8[256]: battlers who counterattack, a list that goes round */
#define cutscene_task_state              0x7E3A00u  /* u8[256]: for each task its state, then its marks: bit 0 moves with the first layer, bit 1 pieces turned sideways */
#define member_character_bit             0x7E3A20u  /* u16[4]: for each member the bit of his character, for who may wear an item; the top bit is for heavy things */
#define display_order                    0x7E3A28u  /* u8[4]: the display order being made */
#define script_step                      0x7E3A2Cu  /* u8[4]: the step of a monster's script being carried out: the order and its three bytes */
#define targets_kept                     0x7E3A30u  /* u16: targets of the attack kept for the one after it */
#define act_records_end                  0x7E3A32u  /* u8: length of the act records in bytes */
#define number_set_count                 0x7E3A34u  /* u8: how many sets of ten damage numbers wait to be shown */
#define golem_hit_points                 0x7E3A36u  /* u16: hit points left to the golem that takes blows for the party */
#define ready_to_run                     0x7E3A38u  /* u8: a bit for each member who has run far enough */
#define members_gone                     0x7E3A39u  /* u8: a bit for each member who has left the battle */
#define monsters_fallen                  0x7E3A3Au  /* u8: a bit for each monster that has fallen */
#define run_distance                     0x7E3A3Bu  /* u8: how far a member must run to leave */
#define safe_from_damage                 0x7E3A3Cu  /* u16: battlers to whom damage does nothing, a bit each */
#define clock_steps                      0x7E3A3Eu  /* u16: steps the battle's clock has made */
#define party_as_enemies                 0x7E3A40u  /* u16: those of the party who fight on the monsters' side, a bit each */
#define party_enemies_standing           0x7E3A42u  /* u16: those of them who still stand, a bit each */
#define battle_time                      0x7E3A44u  /* u16: counts the battle's time */
#define aim_exceptions                   0x7E3A46u  /* u16: bit 1 lets the next act be aimed at anyone, once */
#define target_missed                    0x7E3A48u  /* u16: not 0 when an effect or states of no use make the hit on this target a miss */
#define members_changed                  0x7E3A4Au  /* u16: a bit for each member whose choice of commands must be looked at again */
#define act_mp_cost                      0x7E3A4Cu  /* u16: magic points the act takes from the attacker */
#define targets_spare                    0x7E3A4Eu  /* u16: targets to fall back on when none is left */
#define struck_in_back                   0x7E3A54u  /* u16: battlers whom a blow would strike in the back, a bit each */
#define fell_just_now                    0x7E3A56u  /* u16: a bit for each battler that has fallen since its script last ran */
#define menus_to_refresh                 0x7E3A58u  /* u8: a bit for each member whose command menu is to be drawn again */
#define targets_missed                   0x7E3A5Au  /* u16: battlers who are missed, a bit each */
#define targets_drawn                    0x7E3A5Cu  /* u16[4]: targets drawn by chance, one state for each */
#define ready_list_first                 0x7E3A64u  /* u8: next to be taken from the list of full gauges */
#define ready_list_end                   0x7E3A65u  /* u8: where the next goes in the list of full gauges */
#define turn_list_first                  0x7E3A66u  /* u8: next to be taken from the list of turns */
#define turn_list_end                    0x7E3A67u  /* u8: where the next goes in the list of turns */
#define counter_list_first               0x7E3A68u  /* u8: next to be taken from the list of counterattacks */
#define counter_list_end                 0x7E3A69u  /* u8: where the next goes in the list of counterattacks */
#define menu_commands_place              0x7E3A6Au  /* u8: which place of the ring of chosen commands is read next */
#define clock_frame                      0x7E3A6Cu  /* u8: frame counter when the battle's clock last made a step */
#define party_relic_bits                 0x7E3A6Du  /* u8: what relics do for all: bit 0 more first blows, bit 1 not taken from behind or both ends */
#define battle_end_way                   0x7E3A6Eu  /* u8: how the battle is to end, an offset into the table of ways; 0 goes on */
#define dance_picked                     0x7E3A6Fu  /* u8: the dance picked for one who has none yet */
#define strikes_left                     0x7E3A70u  /* u8: strikes still to come in this act */
#define display_order_rewritten          0x7E3A71u  /* u8: place in the display orders of the attack last added, to write over it */
#define display_orders_end               0x7E3A72u  /* u8: length of the display orders in bytes */
#define formation_monsters               0x7E3A73u  /* u8: one bit for each place of the formation that has a monster */
#define members_able                     0x7E3A74u  /* u8: a bit for each member standing on the party's side */
#define monsters_able                    0x7E3A75u  /* u8: a bit for each monster standing */
#define members_able_count               0x7E3A76u  /* u8: how many characters stand on the party's side */
#define foes_able_count                  0x7E3A77u  /* u8: how many monsters and turned characters stand */
#define battlers_here                    0x7E3A78u  /* u16: a bit for each battler who is there, fallen or not */
#define action_to_queue                  0x7E3A7Au  /* u16: command about to be put in line, with its spell or item in the high byte */
#define command_given                    0x7E3A7Cu  /* u16: command being carried out as it was given, with its spell or item in the high byte */
#define blitz_count                      0x7E3A80u  /* u8: how many blitzes are known */
#define unused_before_golem_shields      0x7E3A81u  /* u8: only taken along by a read of a word with the byte behind it */
#define golem_shields                    0x7E3A82u  /* u8: battler for whom the golem takes the strike, top bit set for nobody */
#define dog_shields                      0x7E3A83u  /* u8: member for whom the dog takes the strike, top bit set for nobody */
#define lores_seen                       0x7E3A84u  /* u8[3]: a bit for each lore learned in this battle */
#define lores_known_count                0x7E3A87u  /* u8: how many lores the party knows */
#define members_lost_for_good            0x7E3A88u  /* u8: a bit for each member who leaves the party for good with this battle */
#define blow_spell                       0x7E3A89u  /* u8: spell the weapon casts with this blow in the low 6 bits; bit 6 casts it by chance */
#define members_swallowed                0x7E3A8Au  /* u8: a bit for each character that was swallowed */
#define items_to_hand_back               0x7E3A8Cu  /* u8: a bit for each member whose item goes back in the bag */
#define members_all                      0x7E3A8Du  /* u8: a bit for each character that came into the battle */
#define jump_goes_on                     0x7E3A8Eu  /* u8: not 0 while a jump has several blows */
#define clock_stops_for_menu             0x7E3A8Fu  /* u8: not 0 if an open menu stops the battle's clock */
#define monster_gauge_speed              0x7E3A90u  /* u8: 255 - 24 times the battle speed option */
#define clock_tick                       0x7E3A91u  /* u8: counts the ticks of the battle's clock; the low 4 bits choose who is served */
#define last_rager                       0x7E3A93u  /* u8: the battler who raged last */
#define end_held_off                     0x7E3A95u  /* u8: not 0 while the battle must not end */
#define held_buttons_done                0x7E3A96u  /* u8: not 0 once the buttons held at the battle's start were dealt with */
#define colosseum_match                  0x7E3A97u  /* u8: not 0 in a match of the colosseum */
#define script_asks_only                 0x7E3A98u  /* u8: not 0 when a script is only read for its questions */
#define rage_count                       0x7E3A9Au  /* u8: how many rages are known */
#define tools_owned                      0x7E3A9Bu  /* u8: a bit for each of the eight tools the party has */
#define fighter_marks                    0x7E3AA0u  /* u8[10]: bit 0 is there; 2 bytes apart */
#define fighter_marks_2                  0x7E3AA1u  /* u8[10]: bit 5 back row, bit 2 safe from sudden death; 2 bytes apart */
#define act_wait_count                   0x7E3AB4u  /* u16[10]: how much of the wait before acting has gone by for each battler */
#define turn_wait                        0x7E3AB5u  /* u8[10]: how far the wait before the chosen action has come, 2 bytes apart */
#define gauge_step                       0x7E3AC8u  /* u16[10]: what each step of the clock adds to a battler's gauge */
#define battler_clock                    0x7E3ADCu  /* u8: each battler's share of time, served when it wraps, 2 bytes apart */
#define battler_clock_speed              0x7E3ADDu  /* u8: what is added to each battler's share of time, 2 bytes apart */
#define battler_clock_step               0x7E3AF0u  /* u8: low 3 bits choose what each battler's next turn of the clock does, 2 bytes apart */
#define stop_timer                       0x7E3AF1u  /* u8[10]: how long stop still lasts for each battler, 2 bytes apart */
#define cutscene_task_list_place         0x7E3B00u  /* u8[256]: for each task the place in its list, then the frames left of that entry */
#define task_list_frames                 0x7E3B01u  /* u8: frames left of the list's entry, two bytes apart */
#define member_morph_left                0x7E3B04u  /* u8: each member's morph gauge, 2 bytes apart */
#define doom_timer                       0x7E3B05u  /* u8: each battler's doom count, 0 for none, 2 bytes apart */
#define fighter_level                    0x7E3B18u  /* u8[10]: level, 2 bytes apart */
#define fighter_speed                    0x7E3B19u  /* u8[10]: speed, 2 bytes apart */
#define fighter_strength                 0x7E3B2Cu  /* u8[10]: strength twice over, 2 bytes apart */
#define fighter_stamina                  0x7E3B40u  /* u8[10]: stamina, 2 bytes apart */
#define fighter_magic                    0x7E3B41u  /* u8[10]: magic power, 2 bytes apart */
#define evasion_let_through              0x7E3B54u  /* u8[10]: share of physical attacks let through, of 256; 2 bytes apart */
#define magic_let_through                0x7E3B55u  /* u8[10]: share of other attacks let through, of 256; 2 bytes apart */
#define weapon_power                     0x7E3B68u  /* u8[20]: power of what each hand holds */
#define weapon_hit_rate                  0x7E3B7Cu  /* u8[20]: hit rate of what each hand holds */
#define weapon_element                   0x7E3B90u  /* u8[20]: elements of what each hand holds */
#define weapon_abilities                 0x7E3BA4u  /* u8[20]: for each hand what its weapon can do: bit 1 sword techniques */
#define fighter_defences                 0x7E3BB8u  /* u16[10]: defence and magic defence */
#define elements_absorbed                0x7E3BCCu  /* u8[10]: elements that heal each battler, 2 bytes apart */
#define elements_without_effect          0x7E3BCDu  /* u8[10]: elements that do nothing to each battler, 2 bytes apart */
#define elements_doubled                 0x7E3BE0u  /* u8[10]: elements that do twice the damage to each battler, 2 bytes apart */
#define elements_halved                  0x7E3BE1u  /* u8[10]: elements that do half the damage to each battler, 2 bytes apart */
#define fighter_hp                       0x7E3BF4u  /* u16[10]: hit points now */
#define cutscene_task_look               0x7E3C00u  /* u8[256]: for each task a number added to its sprites' attributes, then the slot of the task that started it */
#define fighter_mp                       0x7E3C08u  /* u16[10]: magic points now */
#define fighter_hp_most                  0x7E3C1Cu  /* u16[10]: most hit points */
#define fighter_mp_most                  0x7E3C30u  /* u16[10]: most magic points */
#define damage_relics                    0x7E3C44u  /* u16[10]: relics that raise damage: bit 0 blows by a quarter, bit 1 magic by a half, bit 9 magic by a quarter */
#define fight_relics                     0x7E3C58u  /* u16[10]: what relics let each battler do in a fight: more strikes, counterattacks, cover, two hands, two weapons; high byte what they do near death */
#define near_death_relics                0x7E3C59u  /* u8[10]: spells cast when near death: bit 0 Safe, bit 1 Shell, bit 2 Reflect; 2 bytes apart */
#define lasting_states                   0x7E3C6Cu  /* u16[10]: second and third byte of the states each battler has from gear or by nature */
#define monster_traits                   0x7E3C80u  /* u8[20]: 2 bytes apart: bit 7 no control, 5 no sketch, 4 no scan, 3 no running from it, 2 some attacks pass it by, 1 strikes first, 0 harder to run from */
#define special_attack_picture           0x7E3C81u  /* u8: picture of each battler's special attack, 2 bytes apart */
#define change_item_kind                 0x7E3C94u  /* u8[10]: what each monster can be changed into: low 5 bits the group of items, top 3 the chance; 2 bytes apart */
#define battler_nature                   0x7E3C95u  /* u8[10]: bit 7 one of the undead, 2 bytes apart */
#define weapon_held                      0x7E3CA8u  /* u8[20]: item in each hand */
#define weapon_effect                    0x7E3CBCu  /* u8[20]: for each hand what its weapon does: high half its special effect */
#define relics_worn                      0x7E3CD0u  /* u8[20]: the two relics each battler wears */
#define block_kinds                      0x7E3CE4u  /* u8[20]: ways each battler can ward an attack off: a byte for blows, a byte for other attacks */
#define member_spells_known              0x7E3CF8u  /* u8: how many spells each party member has, 2 bytes apart */
#define sleep_timer                      0x7E3CF9u  /* u8[10]: how long sleep still lasts for each battler, 2 bytes apart */
#define cutscene_layer1_lines            0x7E3D00u  /* u16[448]: layer 1 for each line: scroll across and down, or two of the ground's slant numbers */
#define script_resume                    0x7E3D0Cu  /* u16[10]: what is kept of each battler's main script from turn to turn */
#define answer_script_resume             0x7E3D20u  /* u16[10]: what is kept of each battler's script for being attacked from time to time */
#define weapon_spell                     0x7E3D34u  /* u8[20]: spell each hand's weapon may cast */
#define suffered_command                 0x7E3D48u  /* u8[10]: command last used on each battler, 2 bytes apart */
#define suffered_attack                  0x7E3D49u  /* u8[10]: attack number last used on each battler, 2 bytes apart */
#define suffered_item                    0x7E3D5Cu  /* u8[10]: item last used on each battler, 2 bytes apart */
#define suffered_element                 0x7E3D5Du  /* u8[10]: elements last used on each battler, 2 bytes apart */
#define run_progress                     0x7E3D70u  /* u8: how far each member has run, 2 bytes apart */
#define run_speed                        0x7E3D71u  /* u8: how much each member's run grows by at most, 2 bytes apart */
#define battler_experience               0x7E3D84u  /* u16[10]: experience each enemy is worth, the first four places not used */
#define monster_experience               0x7E3D8Cu  /* u16[6]: experience each monster is worth */
#define battler_money                    0x7E3D98u  /* u16[10]: money each enemy carries, the first four places not used */
#define monster_money                    0x7E3DA0u  /* u16[6]: money each monster is worth */
#define script_own_variable              0x7E3DACu  /* u8[10]: each monster's own script variable, 2 bytes apart */
#define battler_time                     0x7E3DC0u  /* u16[10]: counts the time of each battler who is up */
#define states_set_marked_1              0x7E3DD4u  /* u16[10]: first word of the states an attack is to set on each battler */
#define states_set_marked_2              0x7E3DE8u  /* u16[10]: second word of the same */
#define states_clear_marked_1            0x7E3DFCu  /* u16[10]: first word of the states an attack is to clear on each battler */
#define states_clear_marked_2            0x7E3E10u  /* u16[10]: second word of the same */
#define poison_strength                  0x7E3E24u  /* u8[10]: how hard poison hits each battler: rises by 2 up to 14 each time; 2 bytes apart */
#define battler_act_marks                0x7E3E4Cu  /* u8[20]: 2 bytes apart: bit 0 Retort, 1 and 2 ready to catch a spell, 3 sap or regeneration is due, 4 poison is due, 7 from a monster's record */
#define battler_lasting_marks            0x7E3E4Du  /* u8: 2 bytes apart: bit 0 controls an enemy (US), bit 1 rises as a zombie instead of falling, bit 6 loses hit points all the time */
#define states_answered_1                0x7E3E60u  /* u16[10]: first word of the states an attacked battler had right after the attack, for scripts that answer */
#define states_answered_2                0x7E3E74u  /* u16[10]: second word of the same */
#define script_variables                 0x7E3EB0u  /* u8[36]: variables that all monsters' scripts share */
#define cursed_shield_battles            0x7E3EC0u  /* u8: battles won with the cursed shield worn; at 256 the curse breaks */
#define elements_switched_off            0x7E3EC8u  /* u8: elements that do nothing for the rest of the battle */
#define target_count                     0x7E3EC9u  /* u8: how many fighters the strike is aimed at */
#define panel_name_total                 0x7E3ECAu  /* u16: how many names are in the list of monsters */
#define first_battle                     0x7E3ED4u  /* u16: number of the battle the chain began with */
#define battler_character                0x7E3ED8u  /* u8[8]: which character each party member is, $FF for none; 2 bytes apart */
#define place_record                     0x7E3ED9u  /* u8[4]: which of the 16 saved records he has; 2 bytes apart */
#define not_last_battle                  0x7E3EE0u  /* u8: 0 during the stages of the last battle */
#define stage_change_way                 0x7E3EE1u  /* u8: how the scene changes to the battle's next stage, $FF for no next stage */
#define morphed_battler                  0x7E3EE2u  /* u8: the battler who is in her other form, $FF for none */
#define before_fighter_states            0x7E3EE3u  /* u8: only taken along when words are read whose high byte is a battler's first state byte */
#define fighter_states_1                 0x7E3EE4u  /* u16[10]: first two state bytes */
#define fighter_states_2                 0x7E3EF8u  /* u16[10]: last two state bytes */
#define reflect_timer                    0x7E3F0Cu  /* u8[10]: how long reflect still lasts for each battler, 2 bytes apart */
#define freeze_timer                     0x7E3F0Du  /* u8[10]: how long each battler stays frozen, 2 bytes apart */
#define mimic_action                     0x7E3F20u  /* u16: command and attack remembered for Mimic, $12 none */
#define mimic_targets                    0x7E3F22u  /* u16: its targets */
#define mimic_second_action              0x7E3F24u  /* u16: the second one, of an X-Magic, $12 none */
#define mimic_second_targets             0x7E3F26u  /* u16: its targets */
#define mimic_jump_command               0x7E3F28u  /* u16: a jump kept for Mimic to repeat, $12 for none */
#define mimic_jump_targets               0x7E3F2Au  /* u16: the targets of that jump */
#define battlers_off_ground              0x7E3F2Cu  /* u16: battlers who can be left out of the targets, a bit each */
#define summons_used                     0x7E3F2Eu  /* u16: a bit for each member who has used his summons in this battle */
#define last_stand_used                  0x7E3F2Fu  /* u8: a bit for each member who has made his desperate attack in this battle */
#define battle_morph_time                0x7E3F30u  /* u16: how long Terra can still stay in her other form */
#define morph_time_step                  0x7E3F32u  /* u16: what each step of the clock takes off it */
#define formation_record                 0x7E3F44u  /* u8[16]: the formation of this battle: bits of those there, low bytes, places, high bits */
#define menu_queue_member                0x7E4000u  /* u8: the member being put into the queue for the command menu */
#define menu_queue_place                 0x7E4001u  /* u8[4]: each member's place in the queue for the command menu, $FF for not in it */
#define picked_items                     0x7E4005u  /* u8[768]: items picked out for Throw or Tools, three bytes each: number ($FF for none), how many, targeting */
#define cutscene_layer2_lines            0x7E4080u  /* u16[448]: layer 2 for each line: scroll across and down, or the other two slant numbers */
#define list_scroll_start                0x7E4305u  /* u16[120]: line by line scroll that list windows start from: across and down for each line */
#define scroll_table_a                   0x7E43F5u  /* u16[448]: line by line scroll of the battle's first layer, 224 lines: across and down for each line */
#define cutscene_layer3_lines            0x7E4400u  /* u16[448]: layer 3 for each line: scroll across and down; the credits' map during the march */
#define fall_speeds                      0x7E4475u  /* u16[64]: speed of each falling line; every second word is used */
#define line_effect_table                0x7E44F5u  /* u16[128]: in the middle of scroll_table_a, free while the table's first 64 lines are repeated: a wave that bends the lines, or frames until each line starts to fall */
#define scroll_table_b                   0x7E4775u  /* u16[448]: line by line scroll of the battle background, 224 lines: across and down for each line */
#define title_revealed_cells             0x7E4780u  /* u16[32]: row of 32 map cells that the Japanese title shows from left to right, ready to be sent */
#define scroll_table_c                   0x7E4AF5u  /* u16[448]: line by line scroll of the battle's third layer, 224 lines, the last 73 for the menu windows: across and down for each line */
#define list_slide_shown                 0x7E4D83u  /* u32[48]: the four rows' scroll values as the display takes them */
#define command_scroll_table             0x7E4E75u  /* u16[128]: line by line scroll that shows the command window, copied into scroll_table_c while the window opens or closes */
#define side_scroll_table                0x7E4F75u  /* u16[144]: line by line scroll, copied into scroll_table_c while its window opens or closes: the windows of Row, Def. and SwdTech */
#define conditions_scroll_table          0x7E5095u  /* u16[160]: line by line scroll, copied into scroll_table_c while its window opens or closes: the window with the party's conditions */
#define list_scroll_table                0x7E51D5u  /* u8[256]: line by line scroll of the third layer's list windows */
#define list_scroll_kept                 0x7E52D5u  /* u8[256]: scroll table put aside while the dialogue window is open */
#define cost_scroll_table                0x7E53D5u  /* u16[80]: line by line scroll, copied into scroll_table_c while its window opens or closes: the window with an esper's name and cost */
#define hands_scroll_table               0x7E5475u  /* u16[96]: line by line scroll, copied into scroll_table_c while its window opens or closes: the window with what a member holds in his hands */
#define window_lines_kept                0x7E55D5u  /* u8[256]: lines that an opening menu window covers */
#define fixed_text_codes                 0x7E56D5u  /* u8[64]: codes of the fixed text being drawn */
#define lightning_shapes                 VER(0x7E5746u, 0x7E56FAu)  /* u16[4]: sprite list of each shape of the lightning bolt, from 1 on */
#define list_row_codes                   0x7E5755u  /* u8[23]: codes of the list row being drawn */
#define message_buffer                   0x7E57D5u  /* u8[11]: a battle text that is put together before it is shown */
#define party_window_map                 0x7E5855u  /* u16[320]: map in which the battle's main window and the command window are put together */
#define colosseum_arena_map              0x7E5949u  /* u16[704]: the arena's tile map, 22 rows, before it is sent */
#define drawn_enemy_names                VER(0x7E5AD5u, 0x7E5A89u)  /* u16[96]: drawn names of the enemies, 12 tiles wide, 8 rows */
#define march_walker_pieces              VER(0x7E5B45u, 0x7E5AF9u)  /* u8[24]: for each of a walker's six pieces: address of its pictures, offset across, offset down */
#define drawn_party_names                0x7E5B95u  /* u16[56]: drawn names of the party, 7 tiles wide, 8 rows */
#define credits_scroll_table             VER(0x7E5C01u, 0x7E5BB5u)  /* u8[13]: channel table for the text layer's scroll across: four parts of a line count and a scroll, then the end */
#define drawn_party_hp                   VER(0x7E5C05u, 0x7E5BB9u)  /* u16[32]: drawn hit points, 4 tiles wide, 8 rows */
#define party_hp_tiles                   0x7E5C0Du  /* u16[32]: drawn hit points in the party window, 8 words to a line of which 4 are sent */
#define drawn_party_gauges               0x7E5C45u  /* u16[48]: drawn waiting gauges, 6 tiles wide, 8 rows */
#define party_gauge_tiles                0x7E5C51u  /* u16[48]: drawn gauges in the party window, 12 words to a line of which 6 are sent */
#define drawn_party_both_hp              0x7E5CA5u  /* u16[56]: drawn hit points and maximum, 7 tiles wide, 8 rows */
#define name_line_tiles                  0x7E5D15u  /* u16[7]: tiles of the name shown with the number at $6178 */
#define number_line_tiles                VER(0x7E5D23u, 0x7E5D27u)  /* u16[3]: tiles of the number at $6178 */
#define drawn_word_row                   0x7E5D31u  /* u16[35]: the drawn word Row */
#define drawn_word_defend                0x7E5D77u  /* u16[35]: the drawn word Def. */
#define drawn_tech_gauge                 0x7E5DBDu  /* u16[72]: the drawn scale of the SwdTech window, 12 tiles wide */
#define swordtech_bar_upper              0x7E5DD9u  /* u16[8]: upper row of tiles of the SwdTech bar */
#define list_row_tiles                   0x7E5E4Du  /* u16[64]: tiles of the list row being written, two lines of 32 */
#define drawn_conditions                 VER(0x7E5ECDu, 0x7E5E78u)  /* u16[80]: the drawn conditions of the party, 10 tiles wide */
#define credits_line_offsets             VER(0x7E5F07u, 0x7E5EB2u)  /* u8[32]: eight sets of four: half a letter or none for each line of credits */
#define swing_angle_across               VER(0x7E5F6Du, 0x7E5F3Du)  /* u8[16]: for each of 16 swinging things its angle for sideways, 256 to a turn; the first is also the swirl's angle for the way down and the angle of an enemy's vanishing */
#define snowflake_shapes                 VER(0x7E5F6Eu, 0x7E5F19u)  /* u16[8]: sprite list of each of the eight kinds of snowflake */
#define jp_column_scroll_table           0x7E5F7Du  /* u16[64]: scroll of single columns of the picture, sent to the map at $4000: 32 words for across, then 32 for down; the Slot reels turn by it, four columns to a reel */
#define swing_angle_down                 VER(0x7E5F7Du, 0x7E5F4Du)  /* u8[16]: for each of 16 swinging things its angle for up and down; the first is also the swirl's angle for the way across */
#define swing_size_across                VER(0x7E5F8Du, 0x7E5F5Du)  /* u8[16]: for each swinging thing how far it goes sideways */
#define swirl_middle_down                VER(0x7E5F8Eu, 0x7E5F5Eu)  /* u16: the middle the swirl turns about, down */
#define swing_size_down                  VER(0x7E5F9Du, 0x7E5F6Du)  /* u8[16]: for each swinging thing how far it goes up and down */
#define swirl_middle_across              VER(0x7E5F9Eu, 0x7E5F6Eu)  /* u16: the same, across */
#define swing_wave_phase                 VER(0x7E5FA1u, 0x7E5F71u)  /* u8: counts how far the wave of layer A's lines has run on */
#define column_scroll_table              VER(0x7E5FADu, 0x7E5F7Du)  /* u16[64]: scroll of single columns of the picture, sent to the map at $4000: 32 words for across, then 32 for down; the Slot reels turn by it, four columns to a reel */
#define world_shade_table                0x7E6000u  /* u8[7]: channel table for the added colour: 124 lines, 100 lines, end */
#define world_shade_colors               0x7E6007u  /* u8[512]: fixed colors for each screen line, two bytes: blue, then red with green */
#define item_change_queue                VER(0x7E602Du, 0x7E5FFDu)  /* u8[80]: ring of 16 inventory entries of five bytes on their way into the battle inventory */
#define message_kept_897D                VER(0x7E607Du, 0x7E604Du)  /* u8: what $897D was before the message window opened */
#define targets_struck                   VER(0x7E607Eu, 0x7E604Eu)  /* u16: bits of the targets an attack strikes, members in 0 to 3, enemies in 4 to 9; while beaten enemies vanish, a count of them and the bits of those struck */
#define targets_apart                    VER(0x7E6080u, 0x7E6050u)  /* u16: bits of the targets shown with an animation other than the attack's */
#define targets_blocked                  VER(0x7E6082u, 0x7E6052u)  /* u16: bits of the targets with something in front of them that the animation has to show; only members ever have it */
#define targets_loop_rounds              VER(0x7E6084u, 0x7E6054u)  /* u8: 1, and 8 more for each target's animation started: rounds of the loop that waits for them */
#define colour_turn_frames               VER(0x7E6085u, 0x7E6055u)  /* u8[16]: for each palette, frames until its row of colours turns by one place */
#define layer1_wave_height               VER(0x7E6095u, 0x7E6065u)  /* u8[2]: height of the waves in layer 1's lines, 0 to 14 by twos: the one across, then the one down */
#define layer1_wave_start                VER(0x7E6097u, 0x7E6067u)  /* u8[2]: place in the table those two waves start from */
#define layer1_wave_speed                VER(0x7E6099u, 0x7E6069u)  /* u8[2]: how far those two move on each time */
#define layer2_wave_height               VER(0x7E609Bu, 0x7E606Bu)  /* u8[2]: height of the waves in layer 2's lines: across, then down */
#define layer2_wave_start                VER(0x7E609Du, 0x7E606Du)  /* u8[2]: place in the table those two waves start from */
#define layer2_wave_speed                VER(0x7E609Fu, 0x7E606Fu)  /* u8[2]: how far those two move on each time */
#define layer3_wave_height               VER(0x7E60A1u, 0x7E6071u)  /* u8[2]: height of the waves in layer 3's lines: across, then down */
#define layer3_wave_start                VER(0x7E60A3u, 0x7E6073u)  /* u8[2]: place in the table those two waves start from */
#define layer3_wave_speed                VER(0x7E60A5u, 0x7E6075u)  /* u8[2]: how far those two move on each time */
#define animation_a_keep_map             VER(0x7E60A7u, 0x7E6077u)  /* u8: not 0: the first animation layer only moves, its map is not sent */
#define animation_b_keep_map             VER(0x7E60A8u, 0x7E6078u)  /* u8: not 0: the second animation layer only moves, its map is not sent */
#define thread_pause_step                VER(0x7E60A9u, 0x7E6079u)  /* u8: how much longer each started animation thread waits than the one before */
#define effect_records_in_turns          VER(0x7E60AAu, 0x7E607Au)  /* u8: not 0: only two effect records of each figure are drawn in every other frame */
#define enemies_drawn_mask               VER(0x7E60ABu, 0x7E607Bu)  /* u8: a bit for each enemy who may be drawn on the layer */
#define layer1_animation_held            VER(0x7E60ACu, 0x7E607Cu)  /* u8: not 0: the animation on layer 1 is not drawn until it is let go */
#define layer3_animation_held            VER(0x7E60ADu, 0x7E607Du)  /* u8: not 0: the animation on layer 3 is not drawn until it is let go */
#define animation_tiles_kept             VER(0x7E60AEu, 0x7E607Eu)  /* u8: not 0: the animation's tiles are in video memory already and are not sent */
#define anim_turn_speed                  VER(0x7E60AFu, 0x7E607Fu)  /* u8: how fast a homing animation may turn toward its goal */
#define anim_turn_count                  VER(0x7E60B0u, 0x7E6080u)  /* u8: counts frames until the turning speed grows */
#define kept_owner_mirrored              VER(0x7E60B1u, 0x7E6081u)  /* u8: what the owner's $7B10 was, for the script to put back */
#define kept_owner_facing                VER(0x7E60B2u, 0x7E6082u)  /* u8: what the owner's $61BE was, for the script to put back */
#define single_number_tiles              VER(0x7E60B3u, 0x7E6083u)  /* u8[128]: four tiles where one number is put together */
#define aimed_members                    VER(0x7E613Du, 0x7E610Du)  /* u8: a bit for each member the action is aimed at */
#define aimed_enemies                    VER(0x7E613Eu, 0x7E610Eu)  /* u8: bits of the enemies the action is aimed at */
#define animation_target                 VER(0x7E613Fu, 0x7E610Fu)  /* u8: the target the next animation starts on */
#define animation_actor                  VER(0x7E6140u, 0x7E6110u)  /* u8: who acts in the animation; bit 7 for an enemy */
#define numbered_figure                  VER(0x7E6141u, 0x7E6111u)  /* u8: the figure whose damage numbers are being drawn */
#define blow_targets                     VER(0x7E6142u, 0x7E6112u)  /* u8[10]: for each of the ten places in a list of blows, whom it is aimed at: an enemy from 0, a member with bit 7 set */
#define line_start                       VER(0x7E614Cu, 0x7E611Cu)  /* u8[2]: where the line being measured starts, across then down */
#define line_end                         VER(0x7E614Eu, 0x7E611Eu)  /* u8[2]: where that line ends, across then down */
#define line_directions                  VER(0x7E6150u, 0x7E6120u)  /* u8[2]: which way that line goes, across then down: 1, 0 or $FF */
#define line_lengths                     VER(0x7E6152u, 0x7E6122u)  /* u8[2]: how far that line goes, across then down */
#define anim_mark_across                 VER(0x7E6154u, 0x7E6124u)  /* u8: place marked by an animation script, across */
#define anim_mark_down                   VER(0x7E6155u, 0x7E6125u)  /* u8: the same, down */
#define triangle_size                    VER(0x7E6156u, 0x7E6126u)  /* u8: from its middle to a corner */
#define triangle_angle                   VER(0x7E6157u, 0x7E6127u)  /* u8: how far it is turned, 256 to a turn */
#define triangle_corners                 VER(0x7E615Bu, 0x7E612Bu)  /* u8[6]: its three corners, across and down for each, counted from a middle at $80 */
#define triangle_top_corner              VER(0x7E6161u, 0x7E6131u)  /* u16: the highest corner */
#define triangle_left_corner             VER(0x7E6163u, 0x7E6133u)  /* u16: the left one of the other two */
#define triangle_right_corner            VER(0x7E6165u, 0x7E6135u)  /* u16: the right one of the other two */
#define layer1_animation_palette         VER(0x7E6167u, 0x7E6137u)  /* u8: number of the colours the animation has on layer 1 */
#define blitz_entered                    VER(0x7E6168u, 0x7E6138u)  /* u8: the Blitz that the buttons made, $FF for none */
#define picture_colours                  VER(0x7E6169u, 0x7E6139u)  /* u16: offset of that picture's colours, 16 bytes for each number */
#define shown_picture_width              VER(0x7E616Bu, 0x7E613Bu)  /* u8: width in tiles of the enemy picture drawn last */
#define shown_picture_height             VER(0x7E616Cu, 0x7E613Cu)  /* u8: its height in tiles */
#define name_letters_left                VER(0x7E616Du, 0x7E613Du)  /* u8: letters of a name still to write */
#define battler_palettes_kept            VER(0x7E616Eu, 0x7E613Eu)  /* u8[10]: each battler's palette and sprite flags from before the animation: four members, then six enemies */
#define cost_shown                       VER(0x7E6178u, 0x7E6148u)  /* u8: magic points that the spell or lore under the cursor costs, 0 for nothing to show */
#define slot_luck                        VER(0x7E6179u, 0x7E6149u)  /* u8: random bits that decide whether the Slot reels may agree */
#define slot_wanted_second               VER(0x7E617Bu, 0x7E614Bu)  /* u8: symbol the second reel looks for, $FF for any */
#define slot_wanted_third                VER(0x7E617Cu, 0x7E614Cu)  /* u8: symbol the third reel looks for, bit 7 set to avoid it, $FF for any */
#define slot_slips_left                  VER(0x7E617Du, 0x7E614Du)  /* u8: symbols a reel may still slip on */
#define enemy_mirror_now                 VER(0x7E617Eu, 0x7E614Eu)  /* u8[12]: for each enemy, two bytes apart, the bit from $2F54 */
#define second_weapon_records            VER(0x7E618Au, 0x7E615Au)  /* u8: not 0: weapon animations come from the second table of records */
#define enemy_has_flashed                VER(0x7E618Bu, 0x7E615Bu)  /* u8[6]: not 0 once an enemy has flashed before acting */
#define enemies_not_hidden               VER(0x7E6191u, 0x7E6161u)  /* u8: a bit for each enemy that is not held back while others leave or come */
#define members_seen                     VER(0x7E6192u, 0x7E6162u)  /* u8: a bit for each member who can be seen */
#define members_targetable_c             VER(0x7E6193u, 0x7E6163u)  /* u8: party members who may be targeted, one of three masks beside members_in_battle */
#define member_as_enemy_bit              VER(0x7E6195u, 0x7E6165u)  /* u8: $20 while a party member stands in as the sixth enemy, else 0 */
#define strike_extra_picture             VER(0x7E6196u, 0x7E6166u)  /* u8: not 0: the strike has a picture on the third layer besides */
#define window_restore_asked             VER(0x7E6197u, 0x7E6167u)  /* u16: asks for the second window's edges to be set back from the clean table */
#define member_menu_sound                VER(0x7E6198u, 0x7E6168u)  /* u8[4]: for each member, which of the menu opening sounds is its own */
#define members_reflected                VER(0x7E619Cu, 0x7E616Cu)  /* u8: a bit for each member drawn a second time upside down below himself */
#define enemies_reflected                VER(0x7E619Du, 0x7E616Du)  /* u8: a bit for each enemy drawn a second time upside down below itself */
#define shown_wait_gauge                 VER(0x7E619Eu, 0x7E616Eu)  /* u8[4]: how full each member's waiting gauge is, as it is drawn */
#define shown_morph_gauge                VER(0x7E61A2u, 0x7E6172u)  /* u8[4]: how full each member's Morph gauge is, as it is drawn */
#define third_gauges                     VER(0x7E61A6u, 0x7E6176u)  /* u8[4]: how full each member's third gauge is */
#define formation_enemies                VER(0x7E61AAu, 0x7E617Au)  /* u8: a bit for each enemy there when the formation begins */
#define enemies_shown                    VER(0x7E61ABu, 0x7E617Bu)  /* u8: a bit for each enemy that is shown */
#define members_targetable_a             VER(0x7E61ACu, 0x7E617Cu)  /* u8: party members who may be targeted, one of three masks beside members_in_battle */
#define members_targetable_b             VER(0x7E61ADu, 0x7E617Du)  /* u8: party members who may be targeted, one of three masks beside members_in_battle */
#define member_stepped_out               VER(0x7E61AEu, 0x7E617Eu)  /* u8[4]: for each member, not 0 once he has stepped out of his place to act */
#define member_step_facing               VER(0x7E61B2u, 0x7E6182u)  /* u8[4]: which way a member looked when he stepped out, 1 right, $FF none */
#define member_records                   VER(0x7E61B6u, 0x7E6186u)  /* u8[128]: display records of the four members, 32 bytes each; the first byte is only cleared */
#define member_x                         VER(0x7E61B7u, 0x7E6187u)  /* u16: place across the screen of the first member; the four members' records are 32 bytes apart */
#define member_y                         VER(0x7E61B9u, 0x7E6189u)  /* u16: line the member stands on */
#define member_act_pose                  VER(0x7E61BBu, 0x7E618Bu)  /* u8: pose the member takes for a command; the members are 32 bytes apart */
#define member_palette                   VER(0x7E61BCu, 0x7E618Cu)  /* u8: the member's sprite palette, as attribute bits */
#define member_priority                  VER(0x7E61BDu, 0x7E618Du)  /* u8: sprite priority of the first member's figure, as attribute bits; the members are 32 bytes apart */
#define member_flips                     VER(0x7E61BEu, 0x7E618Eu)  /* u8: bit 6 a member's figure is mirrored, bit 7 upside down; 32 bytes apart */
#define member_usual_pose_row            VER(0x7E61BFu, 0x7E618Fu)  /* u8: row of four poses the member goes through when nothing else is asked, by his status; the members are 32 bytes apart */
#define member_asked_pose_row            VER(0x7E61C0u, 0x7E6190u)  /* u8: row of four poses asked for, 0 for none */
#define member_forced_pose               VER(0x7E61C1u, 0x7E6191u)  /* u8: the one pose the member is held in, 0 for none */
#define member_step_count                VER(0x7E61C2u, 0x7E6192u)  /* u8: counts the frames of the member's movement */
#define member_pose                      VER(0x7E61C3u, 0x7E6193u)  /* u8: pose drawn; from $30 on it is mirrored */
#define member_pose_built                VER(0x7E61C4u, 0x7E6194u)  /* u8: pose whose tiles were built last */
#define member_leap_x                    VER(0x7E61C5u, 0x7E6195u)  /* u16: how far an animation has moved the member from his place, across; the members are 32 bytes apart */
#define member_leap_y                    VER(0x7E61C7u, 0x7E6197u)  /* u16: how far an animation has moved the member from his place, down; the members are 32 bytes apart */
#define member_ground_x                  VER(0x7E61C9u, 0x7E6199u)  /* u16: the member's place across the ground, $100 in the middle; the members are 32 bytes apart */
#define member_ground_x_shown            VER(0x7E61CBu, 0x7E619Bu)  /* u16: the ground place member_x was last worked out for */
#define member_change_count              VER(0x7E61CDu, 0x7E619Du)  /* u8: counts down by two while the member's figure vanishes or comes back; the members are 32 bytes apart */
#define member_picture_held              VER(0x7E61CEu, 0x7E619Eu)  /* u8: not 0 while a member's figure must not be redrawn, first of four 32 bytes apart */
#define member_status_sign               VER(0x7E61CFu, 0x7E619Fu)  /* u8: sign over the member's head, 0 none: 1 poison, 2 muddled, 3 dark, 4 berserk, 5 mute, 6 asleep; the members are 32 bytes apart */
#define member_fast_steps                VER(0x7E61D0u, 0x7E61A0u)  /* u8: not 0: the member goes through his poses twice as fast */
#define member_float_held                VER(0x7E61D1u, 0x7E61A1u)  /* u8: not 0 from when the member acts until he steps back: he does not bob up and down with the float status; the members are 32 bytes apart */
#define member_shift_y_b                 VER(0x7E61D2u, 0x7E61A2u)  /* u16: added to the member's place down */
#define member_shift_x_b                 VER(0x7E61D4u, 0x7E61A4u)  /* u16: added to the member's place across */
#define member_1_x                       VER(0x7E61D7u, 0x7E61A7u)  /* u16: place across the screen of member 1, counted from 0 */
#define member_1_y                       VER(0x7E61D9u, 0x7E61A9u)  /* u16: line that member 1 stands on */
#define jp_member_2_ground_x_shown       0x7E61DBu  /* u16: the ground place member 2's place on the screen was last worked out for */
#define member_1_palette                 VER(0x7E61DCu, 0x7E61ACu)  /* u8: sprite palette of member 1, as attribute bits */
#define member_1_priority                VER(0x7E61DDu, 0x7E61ADu)  /* u8: sprite priority of member 1's figure, as attribute bits */
#define member_1_flips                   VER(0x7E61DEu, 0x7E61AEu)  /* u8: bit 6 member 1's figure is mirrored, bit 7 upside down */
#define member_1_usual_pose_row          VER(0x7E61DFu, 0x7E61AFu)  /* u8: row of four poses member 1 goes through when nothing else is asked */
#define member_1_asked_pose_row          VER(0x7E61E0u, 0x7E61B0u)  /* u8: row of four poses asked for from member 1, 0 for none; the byte behind it is his forced pose */
#define member_1_step_count              VER(0x7E61E2u, 0x7E61B2u)  /* u8: counts the frames of member 1's movement */
#define member_1_ground_x                VER(0x7E61E9u, 0x7E61B9u)  /* u16: place of member 1 across the ground, $100 in the middle */
#define member_1_ground_x_shown          VER(0x7E61EBu, 0x7E61BBu)  /* u16: the ground place member 1's place on the screen was last worked out for */
#define member_1_shift_y_b               VER(0x7E61F2u, 0x7E61C2u)  /* u16: a shift added to member 1's place down */
#define member_2_x                       VER(0x7E61F7u, 0x7E61C7u)  /* u16: place across the screen of member 2, counted from 0 */
#define member_2_y                       VER(0x7E61F9u, 0x7E61C9u)  /* u16: line that member 2 stands on */
#define member_2_palette                 VER(0x7E61FCu, 0x7E61CCu)  /* u8: sprite palette of member 2, as attribute bits */
#define member_2_priority                VER(0x7E61FDu, 0x7E61CDu)  /* u8: sprite priority of member 2's figure, as attribute bits */
#define member_2_flips                   VER(0x7E61FEu, 0x7E61CEu)  /* u8: bit 6 member 2's figure is mirrored, bit 7 upside down */
#define member_2_usual_pose_row          VER(0x7E61FFu, 0x7E61CFu)  /* u8: row of four poses member 2 goes through when nothing else is asked */
#define member_2_asked_pose_row          VER(0x7E6200u, 0x7E61D0u)  /* u8: row of four poses asked for from member 2, 0 for none; the byte behind it is his forced pose */
#define member_2_step_count              VER(0x7E6202u, 0x7E61D2u)  /* u8: counts the frames of member 2's movement */
#define world_window_table               0x7E6207u  /* u8[7]: channel table for the window edges: 124 lines, 100 lines, end */
#define member_2_ground_x                VER(0x7E6209u, 0x7E61D9u)  /* u16: place of member 2 across the ground, $100 in the middle */
#define member_2_ground_x_shown          0x7E620Bu  /* u16: the ground place member 2's place on the screen was last worked out for */
#define world_window_edges               0x7E620Eu  /* u8[1792]: two window tables that take turns: left and right edge of both windows for 224 lines */
#define member_2_shift_y_b               VER(0x7E6212u, 0x7E61E2u)  /* u16: a shift added to member 2's place down */
#define member_3_x                       VER(0x7E6217u, 0x7E61E7u)  /* u16: place across the screen of member 3, counted from 0 */
#define member_3_y                       VER(0x7E6219u, 0x7E61E9u)  /* u16: line that member 3 stands on */
#define member_3_palette                 VER(0x7E621Cu, 0x7E61ECu)  /* u8: sprite palette of member 3, as attribute bits */
#define member_3_priority                VER(0x7E621Du, 0x7E61EDu)  /* u8: sprite priority of member 3's figure, as attribute bits */
#define member_3_flips                   VER(0x7E621Eu, 0x7E61EEu)  /* u8: bit 6 member 3's figure is mirrored, bit 7 upside down */
#define member_3_usual_pose_row          VER(0x7E621Fu, 0x7E61EFu)  /* u8: row of four poses member 3 goes through when nothing else is asked */
#define member_3_asked_pose_row          VER(0x7E6220u, 0x7E61F0u)  /* u8: row of four poses asked for from member 3, 0 for none; the byte behind it is his forced pose */
#define member_3_step_count              VER(0x7E6222u, 0x7E61F2u)  /* u8: counts the frames of member 3's movement */
#define member_3_ground_x                VER(0x7E6229u, 0x7E61F9u)  /* u16: place of member 3 across the ground, $100 in the middle */
#define member_3_ground_x_shown          VER(0x7E622Bu, 0x7E61FBu)  /* u16: the ground place member 3's place on the screen was last worked out for */
#define member_3_shift_y_b               VER(0x7E6232u, 0x7E6202u)  /* u16: a shift added to member 3's place down */
#define member_kept_across               VER(0x7E6236u, 0x7E6206u)  /* u16: place set aside by the scripts, across; 4 bytes to a member */
#define member_kept_down                 VER(0x7E6238u, 0x7E6208u)  /* u16: the same, down; 4 bytes to a member */
#define member_places_given              VER(0x7E6246u, 0x7E6216u)  /* u16[8]: for each member a place across the ground, $FFFF for none, and a line */
#define carried_member_x                 VER(0x7E6256u, 0x7E6226u)  /* u16[4]: where a member an animation carries off stood, across */
#define carried_member_y                 VER(0x7E625Eu, 0x7E622Eu)  /* u16[4]: the same, down */
#define battle_pad_before                VER(0x7E6266u, 0x7E6236u)  /* u16: the pad as it was in the frame before */
#define battle_pad_pressed               VER(0x7E6268u, 0x7E6238u)  /* u16: buttons that went down in this frame, and the directions as they are */
#define animation_record_number          VER(0x7E626Au, 0x7E623Au)  /* u8: number of the spell, skill or item whose animation record is loaded */
#define weapon_animation                 VER(0x7E626Bu, 0x7E623Bu)  /* u8[8]: record of the weapon's animation: sprites for each way of looking, sprite palette, burst, layer palette, and more */
#define weapon_hit_script                VER(0x7E626Eu, 0x7E623Eu)  /* u8: the weapon's animation at who is struck */
#define weapon_effect_kind               VER(0x7E6270u, 0x7E6240u)  /* u8: what the weapon's animation needs of the screen, 0 to 4; bit 7 keeps the hit off the layer */
#define weapon_sound                     VER(0x7E6271u, 0x7E6241u)  /* u8: the weapon's sound */
#define animation_sprites                VER(0x7E6273u, 0x7E6243u)  /* u16: first word of the animation record's 14 bytes: the animation drawn as sprites on each target, $FFFF for none */
#define animation_layer1                 VER(0x7E6275u, 0x7E6245u)  /* u16: the animation drawn on layer 1, $FFFF for none */
#define animation_layer3                 VER(0x7E6277u, 0x7E6247u)  /* u16: the animation drawn on layer 3, $FFFF for none */
#define animation_sprite_colours         VER(0x7E6279u, 0x7E6249u)  /* u8: number of the colours of the sprites */
#define animation_layer1_colours         VER(0x7E627Au, 0x7E624Au)  /* u8: number of the colours of layer 1 */
#define animation_layer3_colours         VER(0x7E627Bu, 0x7E624Bu)  /* u8: number of the colours of layer 3 */
#define animation_sound                  VER(0x7E627Cu, 0x7E624Cu)  /* u8: sound that goes with the animation */
#define animation_screen_effect          VER(0x7E627Du, 0x7E624Du)  /* u8: number of the screen effect that goes with the animation; bit 7 picks the way the layers are made ready */
#define animation_extra                  VER(0x7E627Eu, 0x7E624Eu)  /* u16: an extra sprite animation, shown on who acts or with bit 15 set on the whole screen, $FFFF for none */
#define animation_target_pause           VER(0x7E6280u, 0x7E6250u)  /* u8: pause between the animation's start on one target and on the next */
#define sound_command_2c_asked           VER(0x7E6281u, 0x7E6251u)  /* u8: not 0: asks for sound command $2C */
#define battle_begins_empty              VER(0x7E6282u, 0x7E6252u)  /* u8: not 0 in the formation that begins without enemies: none are allowed to be drawn until the last background comes */
#define background_wave_on               VER(0x7E6283u, 0x7E6253u)  /* u8: not 0: the battle background ripples */
#define win_tune_started                 VER(0x7E6284u, 0x7E6254u)  /* u8: not 0 once the tune after a won battle was started */
#define screen_shake                     VER(0x7E6285u, 0x7E6255u)  /* u8: 0 for none, $80 for sideways alone, anything else for both ways */
#define hands_locked                     VER(0x7E6286u, 0x7E6256u)  /* u8[4]: for each member, not 0 if what he holds cannot be changed */
#define pause_forbidden                  VER(0x7E628Au, 0x7E625Au)  /* u8: not 0: Start does not pause this battle (US) */
#define menus_forbidden                  VER(0x7E628Bu, 0x7E625Bu)  /* u8: not 0: no command menu may be queued or opened */
#define battle_opening                   VER(0x7E628Cu, 0x7E625Cu)  /* u8: not 0 while the start of the battle is being shown */
#define after_win_begun                  VER(0x7E628Du, 0x7E625Du)  /* u8: not 0 once the scene after a won battle began; the party is then posed as if it were out of its magitek armour */
#define battle_timer_wait                VER(0x7E628Fu, 0x7E625Fu)  /* u8: frames until the event timer is drawn again */
#define battle_timer_tiles               VER(0x7E6290u, 0x7E6260u)  /* u16[5]: tiles of the event timer shown in battle */
#define running_forbidden                VER(0x7E629Au, 0x7E626Au)  /* u8: not 0 while the display lets nobody run away, as after a win or while the scene is emptied */
#define window_row_sent                  VER(0x7E629Bu, 0x7E626Bu)  /* u8: raised when a row of a menu window went to video memory in this frame; the gauge sent next then goes by the frame count */
#define config_1d4f_bit6                 VER(0x7E629Cu, 0x7E626Cu)  /* u8: bit 6 of the player's setting at $1D4F, copied at the start of a battle */
#define battle_song_asked                VER(0x7E629Du, 0x7E626Du)  /* u8: song the battle's record asks for, $FF for the usual choice */
#define message_opened                   VER(0x7E629Eu, 0x7E626Eu)  /* u8: not 0 once the message window was opened */
#define member_has_acted                 VER(0x7E62A0u, 0x7E6270u)  /* u8[4]: for each member, 1 from when he acts until he steps back; he is not shown running */
#define action_not_counted               VER(0x7E62A4u, 0x7E6274u)  /* u8: not 0: a member's action is not counted at $61AE */
#define member_blockers                  VER(0x7E62A5u, 0x7E6275u)  /* u8[4]: for each member, what he stops the blow with, from the result entry, 0 for nothing; one who does is not shown running */
#define layer1_shakes_along              VER(0x7E62A9u, 0x7E6279u)  /* u8: not 0: the first layer shakes with the screen and does not stand at the animation's place; the low four bits of the colour arithmetic a script set */
#define window_rows_left                 VER(0x7E62AAu, 0x7E627Au)  /* u8: rows of the drawn menu window still to go to video memory, from 8 down */
#define battle_paused                    VER(0x7E62ABu, 0x7E627Bu)  /* u8: 1 while Start holds the battle */
#define text_at_once                     VER(0x7E62ACu, 0x7E627Cu)  /* u8: not 0: a battle text is shown when it is drawn whole, not letter by letter */
#define colour_wave_at                   VER(0x7E62ADu, 0x7E627Du)  /* u8: where the wave of coloured lines starts, one more each frame */
#define colour_wave_darkness             VER(0x7E62AEu, 0x7E627Eu)  /* u8: taken from the strength of the coloured lines; its top bits pick the first colour */
#define enemies_targeted                 VER(0x7E62AFu, 0x7E627Fu)  /* u8: a bit for each enemy the attack under way is aimed at */
#define loose_effect_behind              VER(0x7E62B0u, 0x7E6280u)  /* u8: not 0: the first effect record that belongs to nobody is drawn behind everybody */
#define roulette_slowing                 VER(0x7E62B1u, 0x7E6281u)  /* u8: not 0 once the target cursor that goes round by itself has been told to stop */
#define roulette_count                   VER(0x7E62B2u, 0x7E6282u)  /* u8: slow steps it still goes, then frames it rests */
#define roulette_figure                  VER(0x7E62B3u, 0x7E6283u)  /* u8: figure it is on, bit 3 for the party */
#define roulette_resting                 VER(0x7E62B4u, 0x7E6284u)  /* u8: 1 while it rests on the figure where it stopped */
#define roulette_on                      VER(0x7E62B5u, 0x7E6285u)  /* u8: not 0 while the hand that picks a target by chance runs */
#define roulette_slow                    VER(0x7E62B6u, 0x7E6286u)  /* u8: not 0 once the roulette's hand moves slowly */
#define roulette_steps_left              VER(0x7E62B7u, 0x7E6287u)  /* u8: slow moves still to come, then frames of rest */
#define roulette_place                   VER(0x7E62B8u, 0x7E6288u)  /* u8: where the roulette's hand is: bit 3 for the members, bits 0 to 2 which */
#define roulette_stopped                 VER(0x7E62B9u, 0x7E6289u)  /* u8: not 0 once the roulette's hand rests on its target */
#define roulette_quick_passes            VER(0x7E62BAu, 0x7E628Au)  /* u8: frames of quick running still to come */
#define roulette_member                  VER(0x7E62BBu, 0x7E628Bu)  /* u8: bit of the member the roulette's hand is at */
#define roulette_enemy                   VER(0x7E62BCu, 0x7E628Cu)  /* u8: bit of the enemy the roulette's hand is at */
#define figure_transfers_off             VER(0x7E62BDu, 0x7E628Du)  /* u8: not 0: the interrupt leaves out the pieces of bank $7F and the tile quarters */
#define member_cursor_off                VER(0x7E62BEu, 0x7E628Eu)  /* u8: not 0: no marker over the member at the menu */
#define party_figures_off                VER(0x7E62BFu, 0x7E628Fu)  /* u8: not 0: the party's figures are not drawn */
#define animation_on_actor               VER(0x7E62C0u, 0x7E6290u)  /* u8: not 0 while the animation played is the actor's own, before the attack */
#define background_shake_off             VER(0x7E62C1u, 0x7E6291u)  /* u8: not 0: the background stands still while the screen shakes */
#define enemy_changed                    VER(0x7E62C2u, 0x7E6292u)  /* u8[6]: for each enemy, not 0 while it is drawn with the picture of the imp it was changed into */
#define animation_a_map_quarter          VER(0x7E62C8u, 0x7E6298u)  /* u8: quarter of the first animation layer's map that the next picture goes into */
#define animation_b_map_quarter          VER(0x7E62C9u, 0x7E6299u)  /* u8: the same for the second animation layer */
#define menu_member                      VER(0x7E62CAu, 0x7E629Au)  /* u16: the party member whose command menu is open */
#define menu_kind                        VER(0x7E62CCu, 0x7E629Cu)  /* u8[4]: for each member, 1 when the other kind of command menu was asked for */
#define one_striker                      VER(0x7E62D0u, 0x7E62A0u)  /* u8: not 0: every blow of the list has the same striker, named in the result entry */
#define blow_list_on                     VER(0x7E62D1u, 0x7E62A1u)  /* u8: not 0: the result entry is a list of ten blows, all played with one animation */
#define drawing_order_held               VER(0x7E62D2u, 0x7E62A2u)  /* u8: not 0: the battlers are not sorted by depth while an animation runs */
#define trail_member                     VER(0x7E62D3u, 0x7E62A3u)  /* u8: the party member who leaves a trail */
#define trail_on                         VER(0x7E62D4u, 0x7E62A4u)  /* u8: not 0 while the trail is drawn */
#define trail_frame_mask                 VER(0x7E62D5u, 0x7E62A5u)  /* u8: the trail moves on in frames that have none of these bits */
#define trail_sprites                    VER(0x7E62D6u, 0x7E62A6u)  /* u16[32]: the trail's eight past places, two sprites each, the newest first */
#define ground_map_pieces                VER(0x7E62FBu, 0x7E62A6u)  /* u16[16]: for each of the ground's eight map pieces: where it comes from and where it goes */
#define tile_strip_asked                 VER(0x7E6316u, 0x7E62E6u)  /* u8: asks for the 128 bytes at $60B3 to be sent to video memory */
#define tile_strip_vram                  VER(0x7E6317u, 0x7E62E7u)  /* u16: where in video memory they go */
#define single_number_shown              VER(0x7E631Au, 0x7E62EAu)  /* u8[4]: for each of four single numbers: bit 0 it is on the screen, bit 7 it is healing */
#define single_number_target             VER(0x7E631Eu, 0x7E62EEu)  /* u8[4]: over whom each single number stands: 0 to 3 the party, 4 to 9 the enemies */
#define single_number_step               VER(0x7E6322u, 0x7E62F2u)  /* u8[4]: how far each is in its jump, up to $40 */
#define single_number_width              VER(0x7E6326u, 0x7E62F6u)  /* u8[4]: half the width of each single number in dots, four for each digit */
#define single_number_unused             VER(0x7E632Au, 0x7E62FAu)  /* u8[4]: cleared with each new single number and never read */
#define single_number_next               VER(0x7E632Eu, 0x7E62FEu)  /* u8: which of the four single numbers is used next */
#define menu_arrow_on                    VER(0x7E632Fu, 0x7E62FFu)  /* u8: 1 while a command menu is open, for the arrow over the member it belongs to */
#define layer2_line_shifts               VER(0x7E6330u, 0x7E6300u)  /* u16[64]: shift of each of 32 lines of layer 2, the background: across, then down */
#define layer1_line_shifts               VER(0x7E63B0u, 0x7E6380u)  /* u16[128]: shift of each of 64 lines of layer 1: across, then down */
#define ground_tile_colours_jp           0x7E6463u  /* u8[256]: row of colors of each tile of the march's ground, in the Japanese version */
#define shake_across                     VER(0x7E64B0u, 0x7E6480u)  /* u16: the screen shake's scroll, sideways */
#define shake_down                       VER(0x7E64B2u, 0x7E6482u)  /* u16: the screen shake's scroll, up and down */
#define animation_a_scroll_x             VER(0x7E64B4u, 0x7E6484u)  /* u16: scroll that puts the first animation layer's picture at its place, across */
#define animation_a_scroll_y             VER(0x7E64B6u, 0x7E6486u)  /* u16: the same, down */
#define ground_tile_colours              VER(0x7E64B8u, 0x7E6488u)  /* u8[256]: row of colours of each tile of the march's ground */
#define ready_map_asked                  VER(0x7E64B8u, 0x7E6488u)  /* u8: number of the ready made screen map to send, 0 for none */
#define ready_map_rows_left              VER(0x7E64B9u, 0x7E6489u)  /* u8: rows of it still to send */
#define party_in_armour                  VER(0x7E64BAu, 0x7E648Au)  /* u8: not 0: the party rides in magitek armour */
#define picture_parts_asked              VER(0x7E64BBu, 0x7E648Bu)  /* u8: asks for four pieces of a picture in bank $D8 to be sent */
#define picture_parts_from               VER(0x7E64BCu, 0x7E648Cu)  /* u16[4]: where the four pieces come from */
#define picture_parts_vram               VER(0x7E64C4u, 0x7E6494u)  /* u16[4]: where in video memory they go */
#define armour_walk                      VER(0x7E64CCu, 0x7E649Cu)  /* u8[4]: the way each member's armour moves */
#define armour_dip                       VER(0x7E64D0u, 0x7E64A0u)  /* u8[4]: 1 while the rider sits a dot lower */
#define spare_sprite_palette             VER(0x7E64D4u, 0x7E64A4u)  /* u8: sprite palette of the party's first empty place, as attribute bits */
#define dialogue_open                    VER(0x7E64D5u, 0x7E64A5u)  /* u8: not 0 while the page for the battle's dialogue is set up */
#define party_window_order               VER(0x7E64D6u, 0x7E64A6u)  /* u8[4]: the members the party window lists, in order, $FF after the last */
#define item_queue_put                   VER(0x7E64DAu, 0x7E64AAu)  /* u8: counts the entries put into the queue at $602D */
#define item_queue_taken                 VER(0x7E64DBu, 0x7E64ABu)  /* u8: counts the entries taken from the queue at $602D */
#define step_end_offset                  VER(0x7E64DCu, 0x7E64ACu)  /* u16: 0 while the figure that acts is moved step by step, 4 while it is the target */
#define slot_picture_shown               VER(0x7E64DEu, 0x7E64AEu)  /* u8: not 0: an animation slot has a picture for the sprites; the slots are 16 bytes apart; the first byte of the first of the 85 slots' four tables */
#define slot_picture_x                   VER(0x7E64DFu, 0x7E64AFu)  /* u16: where the picture is, across; 16 bytes apart */
#define slot_picture_y                   VER(0x7E64E1u, 0x7E64B1u)  /* u16: where the picture is, down; 16 bytes apart */
#define slot_picture                     VER(0x7E64E3u, 0x7E64B3u)  /* u8: the picture's number, $1F for none; 16 bytes apart */
#define slot_picture_tile                VER(0x7E64E4u, 0x7E64B4u)  /* u8: first tile of the sprites of an animation slot's picture; the slots are 16 bytes apart */
#define slot_picture_mirrored            VER(0x7E64E5u, 0x7E64B5u)  /* u8: bit 6: the picture is mirrored; 16 bytes apart */
#define slot_picture_flags               VER(0x7E64E6u, 0x7E64B6u)  /* u8: priority and palette of an animation slot's picture, as sprite attribute bits; the slots are 16 bytes apart */
#define slot_behind                      VER(0x7E64E7u, 0x7E64B7u)  /* u8: not 0: the slot's pictures are drawn behind the figure; 16 bytes apart */
#define slot_wave_angle                  VER(0x7E64E8u, 0x7E64B8u)  /* u8: angle for the wave an animation slot moves along; in an enemy's leap the word here is the left edge it started from; the slots are 16 bytes apart */
#define slot_wave_angle_b                VER(0x7E64E9u, 0x7E64B9u)  /* u8: angle of its second swing; 16 bytes apart */
#define slot_leap_start_y                VER(0x7E64EAu, 0x7E64BAu)  /* u16: upper edge that the leaping enemy who owns an animation slot started from; the slots are 16 bytes apart */
#define slot_return_place                VER(0x7E64ECu, 0x7E64BCu)  /* u16: where an animation slot's script stood when it called another part; the slots are 16 bytes apart */
#define slot_1_picture_shown             VER(0x7E64EEu, 0x7E64BEu)  /* u8: not 0: slot 1 has a picture for the sprites; with a slot's offset added, the same for the slot after it */
#define slot_2_picture_shown             VER(0x7E64FEu, 0x7E64CEu)  /* u8: not 0: slot 2 has a picture for the sprites; with a slot's offset added, the same for the slot 2 places after it */
#define world_sky_line_scrolls           0x7E690Eu  /* u16[224]: scroll across for each line of the sky */
#define previous_slot_x                  VER(0x7E6A2Au, 0x7E69FAu)  /* u16: with a slot's offset added, the place across of the slot before it */
#define previous_slot_y                  VER(0x7E6A2Cu, 0x7E69FCu)  /* u16: with a slot's offset added, the place down of the slot before it */
#define slot_kind                        VER(0x7E6A2Eu, 0x7E69FEu)  /* u8: an animation slot: 0 free, 1 an ordinary animation, 3 an attack's extra one, 2 an extra one cut down; the slots are 16 bytes apart; the first byte of the slots' second table */
#define slot_width                       VER(0x7E6A2Fu, 0x7E69FFu)  /* u8: width of an animation slot's picture in tiles; written as a word together with the height; the slots are 16 bytes apart */
#define slot_height                      VER(0x7E6A30u, 0x7E6A00u)  /* u8: height of the slot's picture in tiles; 16 bytes apart */
#define slot_script_place                VER(0x7E6A31u, 0x7E6A01u)  /* u24: where an animation slot's script goes on; the slots are 16 bytes apart */
#define slot_speed                       VER(0x7E6A34u, 0x7E6A04u)  /* u8: frames each picture of an animation slot stays; the slots are 16 bytes apart */
#define slot_countdown                   VER(0x7E6A35u, 0x7E6A05u)  /* u8: frames until an animation slot's next picture; the slots are 16 bytes apart */
#define slot_copy_number                 VER(0x7E6A36u, 0x7E6A06u)  /* u8: which copy of its animation an animation slot is, 0 for the first; a script can go different ways by it; the slots are 16 bytes apart */
#define slot_first_tile                  VER(0x7E6A37u, 0x7E6A07u)  /* u8: first tile that an animation slot's pictures use as sprites; the slots are 16 bytes apart */
#define slot_owner                       VER(0x7E6A38u, 0x7E6A08u)  /* u8: battler an animation slot belongs to, bit 7 set for an enemy; the slots are 16 bytes apart */
#define slot_target                      VER(0x7E6A39u, 0x7E6A09u)  /* u8: battler an animation slot is aimed at, bit 7 set for an enemy; the slots are 16 bytes apart */
#define slot_x                           VER(0x7E6A3Au, 0x7E6A0Au)  /* u16: place an animation slot's picture is tied to, across; the slots are 16 bytes apart */
#define slot_y                           VER(0x7E6A3Cu, 0x7E6A0Cu)  /* u16: place an animation slot's picture is tied to, down; the slots are 16 bytes apart */
#define slot_1_kind                      VER(0x7E6A3Eu, 0x7E6A0Eu)  /* u8: slot 1: 0 free, 1 an ordinary animation, 3 an attack's extra one, 2 an extra one cut down; with a slot's offset added, the same for the slot after it */
#define slot_1_countdown                 VER(0x7E6A45u, 0x7E6A15u)  /* u8: frames until slot 1's next picture; with a slot's offset added, the same for the slot after it */
#define slot_1_copy_number               VER(0x7E6A46u, 0x7E6A16u)  /* u8: which copy of its animation slot 1 is, 0 for the first; a script can go different ways by it; with a slot's offset added, the same for the slot after it */
#define slot_2_kind                      VER(0x7E6A4Eu, 0x7E6A1Eu)  /* u8: slot 2: 0 free, 1 an ordinary animation, 3 an attack's extra one, 2 an extra one cut down; with a slot's offset added, the same for the slot 2 places after it */
#define slot_2_countdown                 VER(0x7E6A55u, 0x7E6A25u)  /* u8: frames until slot 2's next picture; with a slot's offset added, the same for the slot 2 places after it */
#define slot_3_kind                      VER(0x7E6A5Eu, 0x7E6A2Eu)  /* u8: slot 3: 0 free, 1 an ordinary animation, 3 an attack's extra one, 2 an extra one cut down; with a slot's offset added, the same for the slot 3 places after it */
#define slot_3_countdown                 VER(0x7E6A65u, 0x7E6A35u)  /* u8: frames until slot 3's next picture; with a slot's offset added, the same for the slot 3 places after it */
#define slot_4_kind                      VER(0x7E6A6Eu, 0x7E6A3Eu)  /* u8: slot 4: 0 free, 1 an ordinary animation, 3 an attack's extra one, 2 an extra one cut down; with a slot's offset added, the same for the slot 4 places after it */
#define slot_4_countdown                 VER(0x7E6A75u, 0x7E6A45u)  /* u8: frames until slot 4's next picture; with a slot's offset added, the same for the slot 4 places after it */
#define slot_5_kind                      VER(0x7E6A7Eu, 0x7E6A4Eu)  /* u8: slot 5: 0 free, 1 an ordinary animation, 3 an attack's extra one, 2 an extra one cut down; with a slot's offset added, the same for the slot 5 places after it */
#define slot_5_countdown                 VER(0x7E6A85u, 0x7E6A55u)  /* u8: frames until slot 5's next picture; with a slot's offset added, the same for the slot 5 places after it */
#define slot_6_kind                      VER(0x7E6A8Eu, 0x7E6A5Eu)  /* u8: slot 6: 0 free, 1 an ordinary animation, 3 an attack's extra one, 2 an extra one cut down; with a slot's offset added, the same for the slot 6 places after it */
#define slot_7_kind                      VER(0x7E6A9Eu, 0x7E6A6Eu)  /* u8: slot 7: 0 free, 1 an ordinary animation, 3 an attack's extra one, 2 an extra one cut down; with a slot's offset added, the same for the slot 7 places after it */
#define beam_scene_frames_left           0x7E6B2Eu  /* u16: frames that the scene with the swinging beams still runs */
#define world_sprites                    0x7E6B30u  /* u8[544]: sprites to send in the vertical blank */
#define world_sprite_sizes               0x7E6D30u  /* u8[32]: size and ninth bit of each sprite, two bits each */
#define world_new_row_tiles              0x7E6D50u  /* u8[256]: characters of the new row of ground, 128 above and 128 below */
#define world_new_column_left            0x7E6E50u  /* u8[128]: left half of the new column of ground, waiting for video memory */
#define world_new_column_right           0x7E6ED0u  /* u8[128]: right of two columns of map tiles waiting for VRAM */
#define cutscene_crack_places            VER(0x7E6EE9u, 0x7E6E75u)  /* u8[20]: x and y of the ten flashes along the crack */
#define slot_80_kind                     VER(0x7E6F2Eu, 0x7E6EFEu)  /* u8: slot 80: 0 free, 1 an ordinary animation, 3 an attack's extra one, 2 an extra one cut down */
#define slot_80_x                        VER(0x7E6F3Au, 0x7E6F0Au)  /* u16: place slot 80's picture is tied to, across */
#define slot_81_kind                     VER(0x7E6F3Eu, 0x7E6F0Eu)  /* u8: slot 81: 0 free, 1 an ordinary animation, 3 an attack's extra one, 2 an extra one cut down */
#define slot_82_kind                     VER(0x7E6F4Eu, 0x7E6F1Eu)  /* u8: slot 82: 0 free, 1 an ordinary animation, 3 an attack's extra one, 2 an extra one cut down */
#define world_tile_quarters              0x7E6F50u  /* u8[1024]: for each ground tile the numbers of its four small tiles */
#define slot_82_countdown                VER(0x7E6F55u, 0x7E6F25u)  /* u8: frames until slot 82's next picture */
#define slot_82_copy_number              VER(0x7E6F56u, 0x7E6F26u)  /* u8: which copy of its animation slot 82 is, 0 for the first; a script can go different ways by it */
#define slot_83_kind                     VER(0x7E6F5Eu, 0x7E6F2Eu)  /* u8: slot 83: 0 free, 1 an ordinary animation, 3 an attack's extra one, 2 an extra one cut down */
#define slot_83_countdown                VER(0x7E6F65u, 0x7E6F35u)  /* u8: frames until slot 83's next picture */
#define slot_83_copy_number              VER(0x7E6F66u, 0x7E6F36u)  /* u8: which copy of its animation slot 83 is, 0 for the first; a script can go different ways by it */
#define slot_84_kind                     VER(0x7E6F6Eu, 0x7E6F3Eu)  /* u8: slot 84: 0 free, 1 an ordinary animation, 3 an attack's extra one, 2 an extra one cut down; with a slot's offset added, the start across of the slot before it */
#define previous_slot_start_y            VER(0x7E6F70u, 0x7E6F40u)  /* u16: with a slot's offset added, the start down of the slot before it */
#define previous_slot_end_x              VER(0x7E6F72u, 0x7E6F42u)  /* u16: with a slot's offset added, the end across of the slot before it */
#define previous_slot_end_y              VER(0x7E6F74u, 0x7E6F44u)  /* u16: with a slot's offset added, the end down of the slot before it */
#define slot_84_countdown                VER(0x7E6F75u, 0x7E6F45u)  /* u8: frames until slot 84's next picture */
#define slot_84_copy_number              VER(0x7E6F76u, 0x7E6F46u)  /* u8: which copy of its animation slot 84 is, 0 for the first; a script can go different ways by it */
#define previous_slot_facing             VER(0x7E6F77u, 0x7E6F47u)  /* u8: with a slot's offset added, the facing of the slot before it */
#define cutscene_burst_places            VER(0x7E6F7Bu, 0x7E6F07u)  /* u8[8]: x and y of four places for large flashes */
#define slot_start_x                     VER(0x7E6F7Eu, 0x7E6F4Eu)  /* u16: where an animation slot's flight starts, at its owner, across; the slots are 16 bytes apart; the first word of the slots' third table */
#define slot_start_y                     VER(0x7E6F80u, 0x7E6F50u)  /* u16: where an animation slot's flight starts, at its owner, down; the slots are 16 bytes apart */
#define slot_end_x                       VER(0x7E6F82u, 0x7E6F52u)  /* u16: where an animation slot's flight ends, at its target, across; the slots are 16 bytes apart */
#define slot_end_y                       VER(0x7E6F84u, 0x7E6F54u)  /* u16: where an animation slot's flight ends, at its target, down; the slots are 16 bytes apart */
#define slot_layers                      VER(0x7E6F86u, 0x7E6F56u)  /* u8: bit 0 the slot draws on the first layer, bit 1 on the third, bits 4 and 5 sprite priority; 16 bytes apart */
#define slot_facing                      VER(0x7E6F87u, 0x7E6F57u)  /* u8: which way an animation slot's pictures face, 0 for as drawn, bit 6 for mirrored; the slots are 16 bytes apart */
#define slot_hand                        VER(0x7E6F88u, 0x7E6F58u)  /* u8: hand the slot's blow is struck with; 16 bytes apart */
#define slot_loop_place                  VER(0x7E6F89u, 0x7E6F59u)  /* u16: where in the script the slot's loop begins; 16 bytes apart */
#define slot_loop_rounds                 VER(0x7E6F8Bu, 0x7E6F5Bu)  /* u8: how many times the loop still goes back; 16 bytes apart */
#define slot_picture_added               VER(0x7E6F8Cu, 0x7E6F5Cu)  /* u8: added to the picture numbers of an animation slot's script; the slots are 16 bytes apart */
#define slot_picture_frames              VER(0x7E6F8Du, 0x7E6F5Du)  /* u8: frames until the picture numbers move on by one; 16 bytes apart */
#define slot_1_start_x                   VER(0x7E6F8Eu, 0x7E6F5Eu)  /* u16: where slot 1's flight starts, at its owner, across; with a slot's offset added, the same for the slot after it */
#define slot_2_start_x                   VER(0x7E6F9Eu, 0x7E6F6Eu)  /* u16: where slot 2's flight starts, at its owner, across; with a slot's offset added, the same for the slot 2 places after it */
#define slot_2_picture_added             VER(0x7E6FACu, 0x7E6F7Cu)  /* u8: added to the picture numbers of slot 2's script; with a slot's offset added, the same for the slot 2 places after it */
#define slot_3_picture_added             VER(0x7E6FBCu, 0x7E6F8Cu)  /* u8: added to the picture numbers of slot 3's script; with a slot's offset added, the same for the slot 3 places after it */
#define slot_4_picture_added             VER(0x7E6FCCu, 0x7E6F9Cu)  /* u8: added to the picture numbers of slot 4's script; with a slot's offset added, the same for the slot 4 places after it */
#define slot_5_picture_added             VER(0x7E6FDCu, 0x7E6FACu)  /* u8: added to the picture numbers of slot 5's script; with a slot's offset added, the same for the slot 5 places after it */
#define slot_8_facing                    VER(0x7E7007u, 0x7E6FD7u)  /* u8: which way slot 8's pictures face, 0 for as drawn, bit 6 for mirrored */
#define slot_16_facing                   VER(0x7E7087u, 0x7E7057u)  /* u8: which way slot 16's pictures face, 0 for as drawn, bit 6 for mirrored */
#define slot_24_facing                   VER(0x7E7107u, 0x7E70D7u)  /* u8: which way slot 24's pictures face, 0 for as drawn, bit 6 for mirrored */
#define background_colours_kept          0x7E7200u  /* u16[128]: background palettes as they should be, which effects start from and go back to */
#define dialog_window_colours            0x7E72F2u  /* u16[7]: the dialogue window's colours in the first copy of the palettes */
#define object_colours_kept              0x7E7300u  /* u16[128]: the objects' palettes as they should be, which effects start from and go back to */
#define world_ground_pixels              0x7E7350u  /* u8[8192]: 256 ground tiles, four bits to a pixel */
#define background_colours               0x7E7400u  /* u16[128]: background palettes on show; all 256 colours from here on are sent to the picture chip every frame */
#define slot_80_hand                     VER(0x7E7488u, 0x7E7458u)  /* u8: hand slot 80's blow is struck with; bit 7 is set for a target that is not struck */
#define slot_81_hand                     VER(0x7E7498u, 0x7E7468u)  /* u8: hand slot 81's blow is struck with; bit 7 is set for a target that is not struck */
#define slot_82_start_x                  VER(0x7E749Eu, 0x7E746Eu)  /* u16: where slot 82's flight starts, at its owner, across */
#define slot_82_hand                     VER(0x7E74A8u, 0x7E7478u)  /* u8: hand slot 82's blow is struck with; bit 7 is set for a target that is not struck */
#define slot_83_hand                     VER(0x7E74B8u, 0x7E7488u)  /* u8: hand slot 83's blow is struck with; bit 7 is set for a target that is not struck */
#define previous_slot_offset_x           VER(0x7E74BEu, 0x7E748Eu)  /* u16: with a slot's offset added, the offset across of the slot before it */
#define previous_slot_offset_y           VER(0x7E74C0u, 0x7E7490u)  /* u16: with a slot's offset added, the offset down of the slot before it */
#define slot_84_hand                     VER(0x7E74C8u, 0x7E7498u)  /* u8: hand slot 84's blow is struck with; bit 7 is set for a target that is not struck */
#define slot_offset_x                    VER(0x7E74CEu, 0x7E749Eu)  /* u16: added to an animation slot's place, across; the slots are 16 bytes apart; the first word of the slots' fourth table */
#define slot_offset_y                    VER(0x7E74D0u, 0x7E74A0u)  /* u16: added to an animation slot's place, down; the slots are 16 bytes apart */
#define slot_target_size                 VER(0x7E74D2u, 0x7E74A2u)  /* u8[2]: in each animation thread: the target's width and height in tiles */
#define slot_target_struck               VER(0x7E74D4u, 0x7E74A4u)  /* u8: 1 when an animation slot's target is struck by the attack; written when the slot starts and never read; the slots are 16 bytes apart */
#define slot_picture_attributes          VER(0x7E74D5u, 0x7E74A5u)  /* u8: attribute bits that go with the priority of the slot's pictures; 16 bytes apart */
#define slot_line_remainder              VER(0x7E74D6u, 0x7E74A6u)  /* u8: what an animation slot's steps along a line leave over, for telling when the shorter way takes a step; the slots are 16 bytes apart */
#define slot_distance_across             VER(0x7E74D7u, 0x7E74A7u)  /* u8: how far apart start and goal of the flight are, across; 16 bytes apart */
#define jp_slot_3_orbit_angle            0x7E74D8u  /* u8: angle of slot 3's circle; with a slot's offset added, the same for the slot 3 places after it */
#define slot_orbit_angle                 VER(0x7E74D8u, 0x7E74A8u)  /* u8: angle of its circle; 16 bytes apart */
#define slot_distance_gone               VER(0x7E74D9u, 0x7E74A9u)  /* u16: distance gone on its flight, or a circle's radius in the low byte; 16 bytes apart */
#define slot_direction                   VER(0x7E74DBu, 0x7E74ABu)  /* u8: direction of its flight, 256 to the circle; 16 bytes apart */
#define slot_distance                    VER(0x7E74DCu, 0x7E74ACu)  /* u16: whole distance of its flight; 16 bytes apart */
#define slot_1_offset_x                  VER(0x7E74DEu, 0x7E74AEu)  /* u16: added to slot 1's place, across; with a slot's offset added, the same for the slot after it */
#define slot_1_orbit_angle               VER(0x7E74E8u, 0x7E74B8u)  /* u8: angle of slot 1's circle; with a slot's offset added, the same for the slot after it */
#define slot_1_distance_gone             VER(0x7E74E9u, 0x7E74B9u)  /* u16: distance slot 1 has gone on its flight, or its circle's radius in the low byte; with a slot's offset added, the same for the slot after it */
#define slot_2_offset_x                  VER(0x7E74EEu, 0x7E74BEu)  /* u16: added to slot 2's place, across; with a slot's offset added, the same for the slot 2 places after it */
#define dialog_window_colours_shown      0x7E74F2u  /* u16[7]: the dialogue window's colours in the second copy of the palettes */
#define slot_2_orbit_angle               VER(0x7E74F8u, 0x7E74C8u)  /* u8: angle of slot 2's circle; with a slot's offset added, the same for the slot 2 places after it */
#define slot_2_distance_gone             VER(0x7E74F9u, 0x7E74C9u)  /* u16: distance slot 2 has gone on its flight, or its circle's radius in the low byte; with a slot's offset added, the same for the slot 2 places after it */
#define object_colours                   0x7E7500u  /* u16[128]: the objects' palettes on show */
#define slot_3_orbit_angle               0x7E7508u  /* u8: angle of slot 3's circle; with a slot's offset added, the same for the slot 3 places after it */
#define slot_3_distance_gone             VER(0x7E7509u, 0x7E74D9u)  /* u16: distance slot 3 has gone on its flight, or its circle's radius in the low byte; with a slot's offset added, the same for the slot 3 places after it */
#define slot_4_distance_gone             VER(0x7E7519u, 0x7E74E9u)  /* u16: distance slot 4 has gone on its flight, or its circle's radius in the low byte; with a slot's offset added, the same for the slot 4 places after it */
#define slot_5_orbit_angle               VER(0x7E7528u, 0x7E74F8u)  /* u8: angle of slot 5's circle; with a slot's offset added, the same for the slot 5 places after it */
#define slot_5_distance_gone             VER(0x7E7529u, 0x7E74F9u)  /* u16: distance slot 5 has gone on its flight, or its circle's radius in the low byte; with a slot's offset added, the same for the slot 5 places after it */
#define tile_floors                      0x7E7600u  /* u8[256]: first property byte of each kind of map tile: levels, bridge, which halves of an object it brings forward, slopes */
#define cutscene_size_bits               VER(0x7E768Bu, 0x7E7617u)  /* u8[4]: size bit of a large sprite for each of the four in a byte, last first */
#define tile_exits                       0x7E7700u  /* u8[256]: second property byte of each kind of map tile: ways one may leave it, bit 7 lets wandering objects step on it */
#define sprite_high_byte                 0x7E7800u  /* u8[256]: for a sprite's offset, the byte that holds its two high bits */
#define sprite_high_clear                0x7E7900u  /* u8[256]: for a sprite's offset, the mask that clears its ninth column bit */
#define slot_82_offset_x                 VER(0x7E79EEu, 0x7E79BEu)  /* u16: added to slot 82's place, across */
#define sprite_ninth_bit                 0x7E7A00u  /* u8[256]: for a sprite's offset, its ninth column bit in the byte of high bits */
#define item_from_hand                   VER(0x7E7A1Eu, 0x7E79EEu)  /* u8: not 0: the item chosen is out of the member's hand */
#define figures_by_depth                 VER(0x7E7A1Fu, 0x7E79EFu)  /* u16[20]: the ten figures by the line of their feet, furthest down first: the line, then the figure */
#define draw_order                       VER(0x7E7A47u, 0x7E7A17u)  /* u8[40]: the order the figures are drawn in, the third byte of each being the figure */
#define menu_hand_tiles                  VER(0x7E7A6Fu, 0x7E7A3Fu)  /* u8[4]: first sprite tile of each of the first four pointing hands */
#define swordtech_bar_lower              VER(0x7E7A73u, 0x7E7A43u)  /* u16[8]: lower row of tiles of the SwdTech bar */
#define step_after_targets               VER(0x7E7A83u, 0x7E7A53u)  /* u8: menu step to go on at once targets are chosen or given up */
#define targeting_flags                  VER(0x7E7A84u, 0x7E7A54u)  /* u8: how the command may be aimed: 1 cursor moves, 2 one side only, 4 both sides, 8 whole group, $10 no choice, $20 may spread, $40 enemies first, $80 goes round by itself */
#define chosen_action                    VER(0x7E7A85u, 0x7E7A55u)  /* u8: spell, item, attack or other thing that goes with the chosen command, $FF for none */
#define target_groups                    VER(0x7E7A86u, 0x7E7A56u)  /* u8[24]: figures in the four groups from left to right, six places each, $FF for none; groups 0 and 2 are enemies, 1 and 3 members */
#define column_2_party                   VER(0x7E7A8Cu, 0x7E7A5Cu)  /* u8[6]: numbers of the party members in the second column, $FF for none */
#define column_3_enemies                 VER(0x7E7A92u, 0x7E7A62u)  /* u8[6]: numbers of the enemies in the third column, $FF for none */
#define column_4_party                   VER(0x7E7A98u, 0x7E7A68u)  /* u8[6]: numbers of the party members in the rightmost column, $FF for none */
#define enemies_by_left_edge             VER(0x7E7A9Eu, 0x7E7A6Eu)  /* u8[6]: enemy numbers sorted by left edge, leftmost first, $FF for none */
#define enemies_by_right_edge            VER(0x7E7AA4u, 0x7E7A74u)  /* u8[6]: enemy numbers sorted by right edge, rightmost first, $FF for none */
#define enemies_by_top_edge              VER(0x7E7AAAu, 0x7E7A7Au)  /* u8[6]: enemy numbers sorted by upper edge, highest first */
#define enemies_by_bottom_edge           VER(0x7E7AB0u, 0x7E7A80u)  /* u8[6]: enemy numbers sorted by lower edge, lowest on the screen first */
#define party_forward_a                  VER(0x7E7AB6u, 0x7E7A86u)  /* u8[6]: member numbers 0 to 3 in order, then $FF */
#define party_backward_a                 VER(0x7E7ABCu, 0x7E7A8Cu)  /* u8[6]: member numbers 3 to 0, then $FF */
#define party_forward_b                  VER(0x7E7AC2u, 0x7E7A92u)  /* u8[6]: a second list of member numbers 0 to 3, then $FF */
#define party_backward_b                 VER(0x7E7AC8u, 0x7E7A98u)  /* u8[6]: a second list of member numbers 3 to 0, then $FF */
#define target_group                     VER(0x7E7ACEu, 0x7E7A9Eu)  /* u8: group the target cursor is in, 0 to 3 from left to right */
#define target_place                     VER(0x7E7ACFu, 0x7E7A9Fu)  /* u8: the target cursor's place in the group it is in */
#define target_sort_pairs                VER(0x7E7AD0u, 0x7E7AA0u)  /* u16[12]: six pairs of a place and an enemy's number, while they are sorted */
#define two_targets_wanted               VER(0x7E7AE8u, 0x7E7AB8u)  /* u8: not 0: the command takes two choices, each with targets of its own */
#define first_target_taken               VER(0x7E7AE9u, 0x7E7AB9u)  /* u8: 1 once the first of the two is in the command record */
#define frames_and_tiles                 VER(0x7E7AEAu, 0x7E7ABAu)  /* u16: header of an animation's pictures: number of frames in the low six bits, kind of tiles in the next two, list of tiles in the high byte */
#define first_frame                      VER(0x7E7AECu, 0x7E7ABCu)  /* u16: number of the animation's first frame */
#define frame_size                       VER(0x7E7AEEu, 0x7E7ABEu)  /* u8[2]: width and height of the animation's frames, in tiles of 16 dots */
#define flashing_enemy_palette           VER(0x7E7AF0u, 0x7E7AC0u)  /* u8: the sprite palette an enemy has beside the one it flashes with before it acts */
#define step_back_frames_left            VER(0x7E7AF1u, 0x7E7AC1u)  /* u8: frames still to go while members walk back to their places */
#define strike_hand                      VER(0x7E7AF4u, 0x7E7AC4u)  /* u8: top bit set: the strike is made with the left hand */
#define strike_weapon                    VER(0x7E7AF5u, 0x7E7AC5u)  /* u8: number of the weapon the strike is with */
#define animation_slot                   VER(0x7E7AF6u, 0x7E7AC6u)  /* u16: offset of the animation slot at work, 16 bytes to a slot */
#define anim_owner_record                VER(0x7E7AF8u, 0x7E7AC8u)  /* u16: offset of its owner's record */
#define effect_record_drawn              VER(0x7E7AFAu, 0x7E7ACAu)  /* u16: the effect record being drawn */
#define effect_records_left              VER(0x7E7AFCu, 0x7E7ACCu)  /* u8: effect records still to go through */
#define list_ring_row                    VER(0x7E7AFDu, 0x7E7ACDu)  /* u8: which of the five rows that a list's window goes round in is drawn next */
#define list_scroll_carried              VER(0x7E7AFEu, 0x7E7ACEu)  /* u16: scroll of the row at one end, kept while the others move up or down by one */
#define held_from                        VER(0x7E7B00u, 0x7E7AD0u)  /* u8: where the held item is from: 0 the list, 1 and 2 the hands */
#define lamp_widths                      VER(0x7E7B00u, 0x7E7AD0u)  /* u8[64]: half width of the lamp by the distance from its middle */
#define item_held                        VER(0x7E7B02u, 0x7E7AD2u)  /* u8: not 0 while an item is held to be moved */
#define held_place                       VER(0x7E7B03u, 0x7E7AD3u)  /* u16: where the held item is, in the inventory or in the hands' entries */
#define second_place                     VER(0x7E7B05u, 0x7E7AD5u)  /* u16: the place chosen after it */
#define moved_entry                      VER(0x7E7B07u, 0x7E7AD7u)  /* u8[5]: the entry that is on its way when two change places */
#define depth_order_ready                VER(0x7E7B0Cu, 0x7E7ADCu)  /* u8: not 0 when a new depth order is made and not yet drawn from */
#define effect_records_wanted            VER(0x7E7B0Du, 0x7E7ADDu)  /* u8: how many effect records to draw next, bit 7 for none */
#define effect_records_enemy             VER(0x7E7B0Eu, 0x7E7ADEu)  /* u8: how many effect records each enemy has */
#define effect_records_member            VER(0x7E7B0Fu, 0x7E7ADFu)  /* u8: how many effect records each party member has */
#define member_facing_right              VER(0x7E7B10u, 0x7E7AE0u)  /* u8[4]: for each party member, 1 when he looks to the right */
#define animation_slots_running          VER(0x7E7B14u, 0x7E7AE4u)  /* u8: slots that ran this frame */
#define layer1_map_asked                 VER(0x7E7B15u, 0x7E7AE5u)  /* u8: asks for a picture map to be sent to the first layer */
#define layer1_middle_x                  VER(0x7E7B16u, 0x7E7AE6u)  /* u16: the point of layer 1's frames that belongs on the target, across */
#define layer1_middle_y                  VER(0x7E7B18u, 0x7E7AE8u)  /* u16: the same, down */
#define layer1_map_from                  VER(0x7E7B1Au, 0x7E7AEAu)  /* u24: where that map is */
#define layer1_map_x                     VER(0x7E7B1Du, 0x7E7AEDu)  /* u16: where the first layer's picture is to stand, across */
#define layer1_map_y                     VER(0x7E7B1Fu, 0x7E7AEFu)  /* u16: where the first layer's picture is to stand, down */
#define layer3_map_asked                 VER(0x7E7B21u, 0x7E7AF1u)  /* u8: asks for a picture map to be sent to the third layer */
#define layer3_middle_x                  VER(0x7E7B22u, 0x7E7AF2u)  /* u16: the point of layer 3's frames that belongs on the target, across */
#define layer3_middle_y                  VER(0x7E7B24u, 0x7E7AF4u)  /* u16: the same, down */
#define layer3_map_from                  VER(0x7E7B26u, 0x7E7AF6u)  /* u24: where that map is */
#define layer3_map_x                     VER(0x7E7B29u, 0x7E7AF9u)  /* u16: where the third layer's picture is to stand, across */
#define layer3_map_y                     VER(0x7E7B2Bu, 0x7E7AFBu)  /* u16: where the third layer's picture is to stand, down */
#define weapon_frame_size                VER(0x7E7B2Du, 0x7E7AFDu)  /* u8[2]: size of the weapon's sprite frames */
#define burst_frame_size                 VER(0x7E7B2Fu, 0x7E7AFFu)  /* u8[2]: size of the burst's frames */
#define layer1_frame_size                VER(0x7E7B31u, 0x7E7B01u)  /* u8[2]: width and height of the frames of the animation on layer 1 */
#define layer3_frame_size                VER(0x7E7B33u, 0x7E7B03u)  /* u8[2]: width and height of the frames of the animation on layer 3 */
#define sprite_frame_size                VER(0x7E7B35u, 0x7E7B05u)  /* u8[2]: width and height of the frames of the sprite animation on the targets */
#define actor_frame_size                 VER(0x7E7B37u, 0x7E7B07u)  /* u8[2]: width and height of the frames of the extra sprite animation, on the one who acts */
#define hand_try_item                    VER(0x7E7B39u, 0x7E7B09u)  /* u8[2]: item and flags to be tried in one hand */
#define hand_try_other                   VER(0x7E7B3Bu, 0x7E7B0Bu)  /* u8[2]: item and flags of the other hand */
#define number_row                       VER(0x7E7B3Du, 0x7E7B0Du)  /* u8: which row of the lists of numbers is shown next */
#define numbers_ready                    VER(0x7E7B3Eu, 0x7E7B0Eu)  /* u8: not 0 once the tiles of the numbers shown together are in video memory */
#define number_shown                     VER(0x7E7B3Fu, 0x7E7B0Fu)  /* u8[10]: for each battler, bit 0: a number is on the screen, bit 7: it is healing */
#define unused_colour_table              0x7E7B40u  /* u8[82]: HDMA table that no channel is set to; its entries point at eight greys */
#define number_step                      VER(0x7E7B49u, 0x7E7B19u)  /* u8[10]: how far each is in its jump, up to $40 */
#define number_half_width                VER(0x7E7B53u, 0x7E7B23u)  /* u8[10]: half the width of each battler's number in dots, four for each digit, 0 for a miss */
#define number_age                       VER(0x7E7B5Du, 0x7E7B2Du)  /* u8[10]: started at 0 with a battler's number */
#define draw_figures_way                 VER(0x7E7B67u, 0x7E7B37u)  /* u8: 0 to draw every enemy, 1 to leave out the marked ones */
#define image_turn                       VER(0x7E7B68u, 0x7E7B38u)  /* u8: the party member whose second picture Image may draw this frame */
#define image_pass                       VER(0x7E7B69u, 0x7E7B39u)  /* u8: 1 while a member with the image status is drawn the second time */
#define member_change_busy               VER(0x7E7B6Au, 0x7E7B3Au)  /* u8: not 0 while some member vanishes or comes back */
#define targets_first_set                VER(0x7E7B6Bu, 0x7E7B3Bu)  /* u8: counted up when the first targets of a choice are set, cleared every frame; nothing reads it */
#define jp_party_hp_send_asked           0x7E7B6Cu  /* u8: asks for the line of hit points drawn last to be sent */
#define member_look_shown                VER(0x7E7B6Cu, 0x7E7B3Cu)  /* u8[4]: the look each member's tiles were unpacked for */
#define jp_pick_items_to                 0x7E7B6Fu  /* u16: where in the picked out list the next item goes */
#define member_outlined                  VER(0x7E7B70u, 0x7E7B40u)  /* u8[4]: 1 for a member drawn as an outline, vanished */
#define status_picture_turn              VER(0x7E7B78u, 0x7E7B48u)  /* u8: its two low bits are the member whose picture is looked at next */
#define column_masks                     VER(0x7E7B79u, 0x7E7B49u)  /* u8[4]: for each of the four columns, a bit for each figure in it */
#define target_members                   VER(0x7E7B7Du, 0x7E7B4Du)  /* u8: a bit for each member that is chosen as a target */
#define target_enemies                   VER(0x7E7B7Eu, 0x7E7B4Eu)  /* u8: a bit for each enemy that is chosen as a target */
#define several_targets_chosen           VER(0x7E7B7Fu, 0x7E7B4Fu)  /* u8: not 0 when a whole group or both sides are chosen; the hands on members and enemies then take turns */
#define command_records_filled           VER(0x7E7B80u, 0x7E7B50u)  /* u8: counts the command records filled; the low two bits pick the next one */
#define swordtech_bar_send               VER(0x7E7B81u, 0x7E7B51u)  /* u8: asks for the SwdTech bar to be sent */
#define swordtech_bar                    VER(0x7E7B82u, 0x7E7B52u)  /* u8: how far the SwdTech bar has run, 32 to a technique */
#define colour_fade_taken                VER(0x7E7B83u, 0x7E7B53u)  /* u8: how much the fade takes off the colours; $80 before it begins */
#define window_motion_fast               VER(0x7E7B85u, 0x7E7B55u)  /* u8: not 0: windows move at double speed */
#define layer3_scroll_table_add          VER(0x7E7B8Au, 0x7E7B5Au)  /* u8: added to the number of the third layer's scroll table: 12 while the slot machine shows, else 0 */
#define slots_display_on                 VER(0x7E7B8Bu, 0x7E7B5Bu)  /* u8: 1 while the display is set up for the slot machine; nothing reads it */
#define slot_reel_place                  VER(0x7E7B8Cu, 0x7E7B5Cu)  /* u8[3]: where each Slot reel stands, 16 lines to a symbol */
#define slot_reel_stopped                VER(0x7E7B8Fu, 0x7E7B5Fu)  /* u8[3]: not 0 once the reel stands */
#define slot_reel_asked                  VER(0x7E7B92u, 0x7E7B62u)  /* u8[3]: not 0 once the reel was asked to stop */
#define hdma3_asked                      VER(0x7E7B95u, 0x7E7B65u)  /* u8: asks for a new table for HDMA channel 3 */
#define hdma5_asked                      VER(0x7E7B96u, 0x7E7B66u)  /* u8: asks for a new table for HDMA channel 5 */
#define hdma6_asked                      VER(0x7E7B97u, 0x7E7B67u)  /* u8: asks for a new table for HDMA channel 6 */
#define party_window_held                VER(0x7E7B98u, 0x7E7B68u)  /* u8: not 0: the party window's hit points are not brought up to date */
#define party_hp_step                    VER(0x7E7B99u, 0x7E7B69u)  /* u8: which of eight steps comes next in keeping the hit points up to date */
#define party_gauge_step                 VER(0x7E7B9Au, 0x7E7B6Au)  /* u8: which of the four gauges was drawn last */
#define party_gauge_line                 VER(0x7E7B9Bu, 0x7E7B6Bu)  /* u8: line of the gauge drawn last, to be sent */
#define tilemap_table                    VER(0x7E7B9Bu, 0x7E7B6Bu)  /* u8[82]: HDMA table for mosaic and the tilemap registers */
#define party_hp_send_asked              0x7E7B9Cu  /* u8: asks for the line of hit points at $7B9D to be sent */
#define party_hp_line                    VER(0x7E7B9Du, 0x7E7B6Du)  /* u8: line of the hit points drawn last */
#define pick_items_part                  VER(0x7E7B9Eu, 0x7E7B6Eu)  /* u8: which quarter of the items is gone through next for Throw or Tools */
#define pick_items_to                    0x7E7B9Fu  /* u16: where in the picked out list the next item goes */
#define pick_items_from                  VER(0x7E7BA1u, 0x7E7B71u)  /* u16: how far the items have been gone through */
#define pick_items_place                 VER(0x7E7BA3u, 0x7E7B73u)  /* u8: number of the item gone through next */
#define pick_items_flag                  VER(0x7E7BA4u, 0x7E7B74u)  /* u8: bit an item needs to be picked: $20 for Throw, $40 for Tools */
#define jp_tilemap_table_end             0x7E7BA5u  /* u16: place in the map name window's table of tilemaps that the Japanese version saves */
#define list_rows_count                  VER(0x7E7BA5u, 0x7E7B75u)  /* u8: rows of a list: those done, with the top bit set, while it is first drawn; those left when the item list is drawn again */
#define list_next_row                    VER(0x7E7BA6u, 0x7E7B76u)  /* u8: the row that comes next: a line of the list while it is first drawn, a row of the window's ring when the item list is drawn again */
#define redraw_line                      VER(0x7E7BA7u, 0x7E7B77u)  /* u8: line of the inventory it shows */
#define list_scroll_frames               VER(0x7E7BA8u, 0x7E7B78u)  /* u8: frames that a list, or a scene's text, still takes to scroll */
#define list_row_send                    VER(0x7E7BA9u, 0x7E7B79u)  /* u8: asks for a drawn row of a list to be sent to video memory */
#define list_row_vram                    VER(0x7E7BAAu, 0x7E7B7Au)  /* u16: where in video memory that row goes */
#define tile_quarter_asked               VER(0x7E7BADu, 0x7E7B7Du)  /* u8: quarter of a tile block to send at once, $FF for none */
#define window_frame_attributes          VER(0x7E7BAEu, 0x7E7B7Eu)  /* u8: attributes of the tiles of the window frame being drawn */
#define held_mark_on                     VER(0x7E7BAFu, 0x7E7B7Fu)  /* u8: not 0: a second hand marks the held item in the list */
#define held_mark_x                      VER(0x7E7BB0u, 0x7E7B80u)  /* u8: where that second hand stands, across */
#define held_mark_y                      VER(0x7E7BB1u, 0x7E7B81u)  /* u16: where that second hand stands, down; it moves with the list */
#define list_top_line                    VER(0x7E7BB3u, 0x7E7B83u)  /* u16: highest line at which that hand shows */
#define hand_mark_on                     VER(0x7E7BB5u, 0x7E7B85u)  /* u8: not 0: a third hand marks the member's own hand that was chosen */
#define hand_mark_x                      VER(0x7E7BB6u, 0x7E7B86u)  /* u8: where that third hand stands, across */
#define hand_mark_y                      VER(0x7E7BB7u, 0x7E7B87u)  /* u8: where that third hand stands, down */
#define window_send_asked                VER(0x7E7BBBu, 0x7E7B8Bu)  /* u8: not 0 while a drawn menu window is on its way to video memory */
#define window_send_bytes                VER(0x7E7BBCu, 0x7E7B8Cu)  /* u16: length of the window map to send */
#define window_send_vram                 VER(0x7E7BBEu, 0x7E7B8Eu)  /* u16: where in video memory the window goes */
#define window_send_from                 VER(0x7E7BC0u, 0x7E7B90u)  /* u16: where in work RAM the window was drawn */
#define menu_steps                       VER(0x7E7BC2u, 0x7E7B92u)  /* u8[8]: steps of the battle menu, the present one first and those that follow */
#define menu_open                        VER(0x7E7BCAu, 0x7E7B9Au)  /* u8: not 0 while a command menu is open */
#define menu_close_asked                 VER(0x7E7BCBu, 0x7E7B9Bu)  /* u8: 1 asks the open command menu to close */
#define menu_left_how                    VER(0x7E7BCCu, 0x7E7B9Cu)  /* u8: how the command menu was left: 0 an order was given, 1 by X to the next member, 2 by Y to the member before */
#define window_scroll_moving             VER(0x7E7BD1u, 0x7E7BA1u)  /* u8: not 0 while the scroll of an opening or closing window changes */
#define window_scroll_x                  VER(0x7E7BD2u, 0x7E7BA2u)  /* u16: scroll an opening or closing window gets, across */
#define window_scroll_y                  VER(0x7E7BD4u, 0x7E7BA4u)  /* u16: scroll down that the lines get */
#define window_scroll_steps              VER(0x7E7BD6u, 0x7E7BA6u)  /* u8: steps of the scroll's change still to do */
#define window_scroll_up_at              VER(0x7E7BD7u, 0x7E7BA7u)  /* u16: where in the scroll table the next step upward writes */
#define window_scroll_down_at            VER(0x7E7BD9u, 0x7E7BA9u)  /* u16: where in the scroll table the next step downward writes */
#define window_scroll_table              VER(0x7E7BDBu, 0x7E7BABu)  /* u16: which scroll table the motion is in: 0 the battle background's, else the first layer's */
#define window_outline_moving            VER(0x7E7BDDu, 0x7E7BADu)  /* u8: not 0 while the outline of an opening or closing window changes */
#define outline_up_from                  VER(0x7E7BDEu, 0x7E7BAEu)  /* u16: source of the next piece of outline copied going up */
#define outline_up_to                    VER(0x7E7BE0u, 0x7E7BB0u)  /* u16: target of the next piece of outline copied going up */
#define outline_down_from                VER(0x7E7BE2u, 0x7E7BB2u)  /* u16: source of the next piece of outline copied going down */
#define outline_down_to                  VER(0x7E7BE4u, 0x7E7BB4u)  /* u16: target of the next piece of outline copied going down */
#define outline_steps                    VER(0x7E7BE6u, 0x7E7BB6u)  /* u8: steps of the outline's change still to do */
#define outline_kept_to                  VER(0x7E7BE7u, 0x7E7BB7u)  /* u16: where the outline that was put aside goes at the end */
#define outline_kept_from                VER(0x7E7BE9u, 0x7E7BB9u)  /* u16: where the outline that is put aside is taken from */
#define outline_kept                     VER(0x7E7BEBu, 0x7E7BBBu)  /* u8: not 0 once the outline under the moving window was put aside */
#define outline_kept_size                VER(0x7E7BECu, 0x7E7BBCu)  /* u16: bytes of the outline that is put aside, less one */
#define outline_wait_step                VER(0x7E7BEEu, 0x7E7BBEu)  /* u8: not 0: the outline leaves out the next step */
#define battle_hdma_channels             VER(0x7E7BEFu, 0x7E7BBFu)  /* u8: HDMA channels that run, as HDMAEN takes them */
#define menu_jobs                        VER(0x7E7BF0u, 0x7E7BC0u)  /* u8[16]: jobs of the battle menu's windows, the present one first and those that wait */
#define layer1_scroll_table              0x7E7BF6u  /* u8[82]: HDMA table for layer 1 scroll */
#define battle_colours_kept              VER(0x7E7C00u, 0x7E7BD0u)  /* u16[256]: copy of the battle's colours to change from */
#define layer2_scroll_table              0x7E7C51u  /* u8[82]: HDMA table for layer 2 scroll */
#define layer_palettes_copy              VER(0x7E7C60u, 0x7E7C30u)  /* u16[32]: copy of the first two palettes at $7E60 */
#define background_palettes_copy         VER(0x7E7CA0u, 0x7E7C70u)  /* u16[48]: copy of the battle background's three palettes, to bring them back from */
#define layer3_scroll_table              0x7E7CACu  /* u8[82]: HDMA table for layer 3 scroll */
#define menu_new_figures_map             0x7E7CBFu  /* u16[3]: map place of the first of the figures the item under the hand would give */
#define fixed_colour_table               0x7E7D07u  /* u8[82]: HDMA table for the fixed colour */
#define window_shape_table               0x7E7D62u  /* u8[82]: HDMA table for window 2's edges */
#define layers_table                     0x7E7DBDu  /* u8[82]: HDMA table for the layers on the main and sub screens */
#define last_sprite_palette_clean        VER(0x7E7DE0u, 0x7E7DB0u)  /* u8[32]: clean copy of the last sprite palette */
#define battle_colours                   VER(0x7E7E00u, 0x7E7DD0u)  /* u16[256]: the battle's colours as they go to colour memory */
#define colour_math_table                0x7E7E18u  /* u8[82]: HDMA table for colour math */
#define text_block_colours               VER(0x7E7E28u, 0x7E7DF8u)  /* u16[12]: 12 colours that can be faded */
#define jp_layer_palettes                0x7E7E30u  /* u16[32]: palettes of what is drawn on a layer: enemies, or the next background */
#define window_look_colours              VER(0x7E7E42u, 0x7E7E12u)  /* u16[7]: the chosen window look's colours, lightened */
#define grey_block_colours               VER(0x7E7E50u, 0x7E7E20u)  /* u16[8]: eight colours that can be faded */
#define layer_palettes                   VER(0x7E7E60u, 0x7E7E30u)  /* u16[32]: palettes of what is drawn on a layer: enemies, or the next background */
#define tilemap_table_saved              0x7E7E74u  /* u8[90]: pointers of tilemap_table put aside while a text window is open */
#define background_palettes              VER(0x7E7EA0u, 0x7E7E70u)  /* u16[48]: the battle background's three palettes, as they are shown */
#define layer1_scroll_table_saved        0x7E7ECEu  /* u8[90]: pointers of layer1_scroll_table put aside while a text window is open */
#define enemy_palettes                   VER(0x7E7F00u, 0x7E7ED0u)  /* u16[48]: the enemies' three palettes, as they are shown */
#define jp_member_palettes               0x7E7F50u  /* u16[64]: the four party members' palettes as they are shown, 16 colours each; animations borrow them */
#define animation_palette_half_a         VER(0x7E7F60u, 0x7E7F30u)  /* u16[8]: first half of the animation's palette */
#define animation_palette_half_b         VER(0x7E7F70u, 0x7E7F40u)  /* u16[8]: second half of the animation's palette */
#define member_palettes                  VER(0x7E7F80u, 0x7E7F50u)  /* u16[64]: the four party members' palettes as they are shown, 16 colours each; animations borrow them */
#define layer3_scroll_table_saved        0x7E7F82u  /* u8[90]: pointers of layer3_scroll_table put aside while a text window is open */
#define fixed_colour_table_saved         0x7E7FDCu  /* u8[90]: pointers of fixed_colour_table put aside while a text window is open */
#define video_piece_waiting              VER(0x7E8000u, 0x7E7FD0u)  /* u8: not 0 while a piece of a long transfer waits for the interrupt */
#define video_piece_from                 VER(0x7E8001u, 0x7E7FD1u)  /* u16: address of the piece */
#define video_piece_bank                 VER(0x7E8003u, 0x7E7FD3u)  /* u8: bank of the piece */
#define video_piece_vram                 VER(0x7E8004u, 0x7E7FD4u)  /* u16: where in video memory the piece goes */
#define video_piece_bytes                VER(0x7E8006u, 0x7E7FD6u)  /* u16: length of the piece, 1024 at most */
#define video_bytes_left                 VER(0x7E8008u, 0x7E7FD8u)  /* u16: what is left of the whole transfer, this piece too */
#define video_last_piece                 VER(0x7E800Au, 0x7E7FDAu)  /* u8: not 0 when the piece is the last one */
#define jp_member_middle_y               0x7E800Bu  /* u16[4]: each party member's middle, down */
#define scroll_table_choice              VER(0x7E800Cu, 0x7E7FDCu)  /* u8[3]: scroll table of each of three layers; bit 7 says it is in its channel already */
#define enemy_middle_x                   VER(0x7E800Fu, 0x7E7FDFu)  /* u16[6]: each enemy's middle, across */
#define enemy_middle_y                   VER(0x7E801Bu, 0x7E7FEBu)  /* u16[6]: each enemy's middle, down */
#define enemy_feet_y                     VER(0x7E8027u, 0x7E7FF7u)  /* u16[6]: each enemy's lower edge */
#define member_middle_x                  VER(0x7E8033u, 0x7E8003u)  /* u16[4]: each party member's middle, across */
#define window_shape_table_saved         0x7E8036u  /* u8[90]: pointers of window_shape_table put aside while a text window is open */
#define member_middle_y                  VER(0x7E803Bu, 0x7E800Bu)  /* u16[4]: each party member's middle, down */
#define member_feet_y                    VER(0x7E8043u, 0x7E8013u)  /* u16[4]: each party member's lower edge */
#define enemy_depth_line                 VER(0x7E804Bu, 0x7E801Bu)  /* u16[6]: the line each enemy is sorted by when it is settled who stands in front: his lower edge and enemy_foot_offset */
#define enemy_foot_offset                VER(0x7E8057u, 0x7E8027u)  /* u16[6]: for each enemy, what is added to its lower edge */
#define enemy_hand_x                     VER(0x7E8063u, 0x7E8033u)  /* u16[6]: where a hand pointing at each enemy stands, across */
#define enemy_hand_y                     VER(0x7E806Fu, 0x7E803Fu)  /* u16[6]: the same, down */
#define enemy_hand_offset                VER(0x7E807Bu, 0x7E804Bu)  /* u16[6]: for each enemy, how far right of its left edge the hand stands; not 0 also turns the hand */
#define member_hand_x                    VER(0x7E8087u, 0x7E8057u)  /* u16[4]: where a hand pointing at each member stands, across */
#define layers_table_saved               0x7E8090u  /* u8[90]: pointers of layers_table put aside while a text window is open */
#define member_hand_y                    VER(0x7E8093u, 0x7E8063u)  /* u16[4]: the same, down */
#define member_hand_offset               VER(0x7E809Fu, 0x7E806Fu)  /* u16[4]: for each member, how far to the right the hand is moved; not 0 also turns the hand */
#define enemy_leap_across                VER(0x7E80ABu, 0x7E807Bu)  /* u16[6]: how far each enemy has leapt from its place, across */
#define enemy_leap_down                  VER(0x7E80B7u, 0x7E8087u)  /* u16[6]: the same, down */
#define enemy_left_x                     VER(0x7E80C3u, 0x7E8093u)  /* u16[6]: each enemy's left edge */
#define enemy_top_y                      VER(0x7E80CFu, 0x7E809Fu)  /* u16[6]: each enemy's upper edge */
#define enemy_sprite_flags               VER(0x7E80DBu, 0x7E80ABu)  /* u8[12]: two bytes for each enemy: the palette, then the priority, of its sprites */
#define enemy_layer                      VER(0x7E80DCu, 0x7E80ACu)  /* u8: sprite priority of an enemy in bits 4 and 5; 2 bytes apart */
#define enemy_sprite_flags_mask          VER(0x7E80E8u, 0x7E80B8u)  /* u8[11]: which sprite attributes each enemy and its number may show, two bytes apart; always $FF */
#define colour_math_table_saved          0x7E80EAu  /* u8[89]: pointers of colour_math_table put aside while a text window is open */
#define enemy_facing                     VER(0x7E80F3u, 0x7E80C3u)  /* u8[12]: bit 0 is set when an enemy looks to the left, two bytes apart */
#define enemy_layer_looks                VER(0x7E80FFu, 0x7E80CFu)  /* u8[12]: two bytes for each enemy when it is drawn on a layer: which of the layer's palettes it has, then its priority bit */
#define enemy_looks_kept                 VER(0x7E810Bu, 0x7E80DBu)  /* u8[12]: copy of the enemies' palettes and priorities */
#define enemy_palette_numbers            VER(0x7E8117u, 0x7E80E7u)  /* u16[6]: number of the colours of each enemy's picture, $FFFF for nobody */
#define palettes_in_use                  VER(0x7E8123u, 0x7E80F3u)  /* u16[6]: the different numbers among them, in the order they come */
#define enemy_size_tiles                 VER(0x7E812Fu, 0x7E80FFu)  /* u8[12]: each enemy's width and height in tiles */
#define figure_corners_kept              VER(0x7E813Bu, 0x7E810Bu)  /* u16[20]: across and down of four members and six enemies while somebody steps in the way */
#define unused_colour_lines              0x7E8143u  /* u8[32]: eight greys for the unused colour table, with 16 stray bytes after them */
#define layers_set_map                   0x7E8163u  /* u8[16]: 8 lines of the map's own layers */
#define figure_middles_kept              VER(0x7E816Bu, 0x7E813Bu)  /* u16[30]: copy of the table of middles and feet for the same time */
#define layers_set_none                  0x7E8173u  /* u8[16]: 8 lines without a layer */
#define layers_set_window                0x7E8183u  /* u8[16]: 8 lines of the dialogue window's layers */
#define layers_set_all                   VER(0x7E8193u, 0x7E8163u)  /* u8[16]: 8 lines with every layer */
#define layers_set_text                  VER(0x7E81A3u, 0x7E8173u)  /* u8[16]: 8 lines of layer 3 alone */
#define picture_enemy                    VER(0x7E81A7u, 0x7E8177u)  /* u8: place in the formation of the enemy whose picture is looked up */
#define picture_tiles_at                 VER(0x7E81A8u, 0x7E8178u)  /* u16: where an enemy picture's tiles are, in units of 8 bytes */
#define picture_shape                    VER(0x7E81AAu, 0x7E817Au)  /* u16: number of the shape of an enemy's picture */
#define picture_flags                    VER(0x7E81ACu, 0x7E817Cu)  /* u8: bit 7 for three bits a dot, bit 6 for a template of 16 by 16 */
#define member_colours_plain             VER(0x7E81ADu, 0x7E817Du)  /* u8[128]: each member's own 12 colours, untouched by his status, 32 bytes apart */
#define tilemap_set_window               0x7E81B3u  /* u8[32]: 8 lines of mosaic and tilemap places for the dialogue window */
#define tilemap_set_text                 0x7E81D3u  /* u8[32]: the same for text over the map */
#define tilemap_set_window_mosaic        0x7E81F3u  /* u8[32]: the same for the dialogue window with mosaic allowed; no use of it was found */
#define tilemap_set_map_plain            0x7E8213u  /* u8[32]: the same for the map without mosaic */
#define shape_rows                       VER(0x7E822Du, 0x7E81FDu)  /* u8[32]: the shape, two bytes to a row, left half first; a bit for each tile that is there */
#define tilemap_set_map                  0x7E8233u  /* u8[32]: the same for the map, with mosaic allowed; its mosaic bytes make the flash and the blocks before a battle */
#define shape_bits_left                  VER(0x7E824Du, 0x7E821Du)  /* u8: bits still to read in the row */
#define shape_row_next                   VER(0x7E824Eu, 0x7E821Eu)  /* u8: place of the next row in the shape */
#define shape_row_low                    0x7E824Fu  /* u8: the row being read, its low byte */
#define shape_row_high                   VER(0x7E8250u, 0x7E8220u)  /* u8: the row being read, its high byte */
#define picture_width                    VER(0x7E8251u, 0x7E8221u)  /* u8: width of the picture in tiles */
#define picture_columns_left             VER(0x7E8252u, 0x7E8222u)  /* u8: tiles still to do in the row */
#define picture_height                   VER(0x7E8253u, 0x7E8223u)  /* u8: height of the picture in tiles, counted down while it is built */
#define tilemap_set_text_below           VER(0x7E8253u, 0x7E8223u)  /* u8[32]: the same for text below the picture */
#define tilemap_set_text_below_jp        0x7E8253u  /* u8[32]: the same for text below the picture, in the Japanese version */
#define picture_read_place               VER(0x7E8254u, 0x7E8224u)  /* u16: how far into the picture's tiles the reading is */
#define picture_width_limit              VER(0x7E8256u, 0x7E8226u)  /* u8: widest the picture may be in tiles; picture_height_limit comes behind it and is set with it */
#define picture_height_limit             VER(0x7E8257u, 0x7E8227u)  /* u8: highest the picture may be here */
#define picture_enemy_loop               VER(0x7E8258u, 0x7E8228u)  /* u8: place in the formation of the enemy whose picture is being loaded */
#define enemy_sprites_plain              VER(0x7E8259u, 0x7E8229u)  /* u8[408]: for each of six enemies up to 17 sprites of four bytes, ended by $FF */
#define layer1_scroll_lines              0x7E8273u  /* u16[32]: 16 lines of layer 1 scroll, across then down */
#define layer2_scroll_lines              0x7E82B3u  /* u16[32]: 16 lines of layer 2 scroll, across then down */
#define layer3_scroll_lines              0x7E82F3u  /* u16[16]: 8 lines of layer 3 scroll, across then down */
#define frame_scroll_open                0x7E8313u  /* u16[16]: 8 lines of no scroll for the frame of the fully open dialogue window */
#define frame_scroll_squeezed            0x7E8333u  /* u16[256]: 128 lines of scroll that squeeze the dialogue window's frame while it opens, across then down */
#define enemy_sprites_mirrored           VER(0x7E83F1u, 0x7E83C1u)  /* u8[408]: the same lists mirrored across */
#define title_frame_scroll               0x7E8533u  /* u16[32]: 16 lines of scroll for the frame round a map's name, across then down */
#define title_text_scroll                0x7E8573u  /* u16[64]: 32 lines of scroll for the text of a map's name, across then down */
#define enemy_sprites_upturned           VER(0x7E8589u, 0x7E8559u)  /* u8[408]: the same lists mirrored down */
#define dialog_text_scroll               0x7E85F3u  /* u16[144]: 72 lines of scroll that space out the lines of dialogue text, across then down */
#define spare_text_scroll                0x7E8713u  /* u16[16]: 8 lines of even scroll for text elsewhere on the screen; no use of it was found */
#define enemy_sprites_both               VER(0x7E8721u, 0x7E86F1u)  /* u8[408]: the same lists mirrored both ways */
#define low_text_scroll                  0x7E8733u  /* u16[16]: 8 lines of even scroll for text below the cut off picture */
#define fixed_colour_none                0x7E8753u  /* u8[16]: 8 lines without a fixed colour */
#define enemy_sprite_count               VER(0x7E88B9u, 0x7E8889u)  /* u8[6]: how many sprites each enemy has */
#define layer3_colour_levels             VER(0x7E88BFu, 0x7E888Fu)  /* u8[3]: how much an animation adds to or takes from the red, green and blue of its colours on layer 3 */
#define background_colour_levels         VER(0x7E88C2u, 0x7E8892u)  /* u8[3]: the same for the battle background */
#define layer1_colour_levels             VER(0x7E88C5u, 0x7E8895u)  /* u8[3]: the same for the animation on layer 1 */
#define sprite_colour_levels             VER(0x7E88C8u, 0x7E8898u)  /* u8[3]: the same for the animation's sprites */
#define sprite_colours_darker            VER(0x7E88CBu, 0x7E889Bu)  /* u8[3]: how much an animation takes off or adds to the red, green and blue of three sprite palettes */
#define party_colour_levels              VER(0x7E88CEu, 0x7E889Eu)  /* u8[3]: the same for the party */
#define enemies_to_draw                  VER(0x7E88D1u, 0x7E88A1u)  /* u8: a bit for each enemy to draw this frame */
#define enemy_drawn                      VER(0x7E88D2u, 0x7E88A2u)  /* u8: number of the enemy being drawn */
#define frame_width                      VER(0x7E88D3u, 0x7E88A3u)  /* u8: width in tiles of the window frame being drawn */
#define frame_height                     VER(0x7E88D4u, 0x7E88A4u)  /* u8: height in tiles of the window frame being drawn */
#define frame_map_at                     VER(0x7E88D5u, 0x7E88A5u)  /* u16: where in work RAM the frame goes */
#define window_text_address              VER(0x7E88D7u, 0x7E88A7u)  /* u16: where the codes of the text or message to draw are */
#define window_text_map_place            VER(0x7E88D9u, 0x7E88A9u)  /* u16: where in work RAM a window text is drawn; for a message the bank of its codes */
#define window_text_width                VER(0x7E88DBu, 0x7E88ABu)  /* u8: tiles to a row of the window text; doubled when the drawing begins */
#define window_text_attributes_start     VER(0x7E88DCu, 0x7E88ACu)  /* u8: tile attributes the window text begins with */
#define list_row_text_address            VER(0x7E88DDu, 0x7E88ADu)  /* u16: where the codes of the list row to draw are */
#define list_row_map_place               VER(0x7E88DFu, 0x7E88AFu)  /* u16: where in work RAM the list row's tiles go */
#define list_row_width                   VER(0x7E88E1u, 0x7E88B1u)  /* u8: tiles to a line of the list row; doubled when the drawing begins */
#define list_row_attributes              VER(0x7E88E2u, 0x7E88B2u)  /* u8: tile attributes of the list row */
#define hand_cursors                     VER(0x7E88E3u, 0x7E88B3u)  /* u8[40]: ten hands of four bytes: shown, x, y, attributes; four of the menus, six at targets */
#define menu_hand_x                      VER(0x7E88E4u, 0x7E88B4u)  /* u8: where the hand is across */
#define menu_hand_y                      VER(0x7E88E5u, 0x7E88B5u)  /* u8: where the hand is down */
#define scroll_mark_shown                VER(0x7E88EFu, 0x7E88BFu)  /* u8: not 0 while the mark beside a scrolling list is shown */
#define list_bar_x                       VER(0x7E88F0u, 0x7E88C0u)  /* u8: where it is, across */
#define list_bar_y                       VER(0x7E88F1u, 0x7E88C1u)  /* u8: where it is, down */
#define list_bar_kind                    VER(0x7E88F2u, 0x7E88C2u)  /* u8: 0 between, 1 at the head of the list, 2 at its end */
#define fixed_colour_weaker              VER(0x7E8903u, 0x7E88D3u)  /* u8[32]: 16 lines of a fixed colour that weakens */
#define animation_target_count           VER(0x7E890Bu, 0x7E88DBu)  /* u8: counts the ten targets while their animations are started */
#define list_shows_pairs                 VER(0x7E890Cu, 0x7E88DCu)  /* u8: not 0: the item list shows what goes with the hand's item */
#define list_pair_item                   VER(0x7E890Du, 0x7E88DDu)  /* u8[2]: item and flags of the member's other hand, for that */
#define hand_swap_other_flags            VER(0x7E890Eu, 0x7E88DEu)  /* u8: flags of what the other hand holds */
#define command_cursor                   VER(0x7E890Fu, 0x7E88DFu)  /* u8[4]: command each member's cursor is on */
#define spell_list_top                   VER(0x7E8913u, 0x7E88E3u)  /* u8[4]: top row on show of each member's spell list */
#define spell_list_column                VER(0x7E8917u, 0x7E88E7u)  /* u8[4]: cursor's column in the spell list */
#define spell_list_row                   VER(0x7E891Bu, 0x7E88EBu)  /* u8[4]: cursor's row in the spell list's window */
#define lore_list_top                    VER(0x7E891Fu, 0x7E88EFu)  /* u8[4]: top row on show of each member's Lore list */
#define fixed_colour_stronger            VER(0x7E8923u, 0x7E88F3u)  /* u8[32]: 16 lines of a fixed colour that grows */
#define lore_list_column                 VER(0x7E8923u, 0x7E88F3u)  /* u8[4]: cursor's column in the Lore list */
#define lore_list_row                    VER(0x7E8927u, 0x7E88F7u)  /* u8[4]: cursor's row in the Lore list's window */
#define rage_list_top                    VER(0x7E892Bu, 0x7E88FBu)  /* u8[4]: top row on show of each member's Rage list */
#define rage_list_column                 VER(0x7E892Fu, 0x7E88FFu)  /* u8[4]: cursor's column in the Rage list */
#define rage_list_row                    VER(0x7E8933u, 0x7E8903u)  /* u8[4]: cursor's row in the Rage list's window */
#define dance_list_column                VER(0x7E8937u, 0x7E8907u)  /* u8[4]: cursor's column in the Dance list */
#define dance_list_row                   VER(0x7E893Bu, 0x7E890Bu)  /* u8[4]: cursor's row in the Dance list */
#define magitek_list_column              VER(0x7E893Fu, 0x7E890Fu)  /* u8[4]: cursor's column in the Magitek list */
#define magitek_list_row                 VER(0x7E8943u, 0x7E8913u)  /* u8[4]: cursor's row in the Magitek list */
#define window_shades                    VER(0x7E8943u, 0x7E8913u)  /* u8[400]: fixed colours of the dialogue window at 5 sizes, two bytes a line */
#define item_menu_top                    VER(0x7E8947u, 0x7E8917u)  /* u8[4]: for each member, the line at the top of the item list */
#define item_menu_column                 VER(0x7E894Bu, 0x7E891Bu)  /* u8[4]: for each member, the hand's column in the item menu, which also tells the left hand from the right */
#define item_menu_row                    VER(0x7E894Fu, 0x7E891Fu)  /* u8[4]: for each member, the hand's row in the item menu */
#define throw_list_top                   VER(0x7E8953u, 0x7E8923u)  /* u8[4]: top row on show of each member's list of things to throw */
#define throw_list_column                VER(0x7E8957u, 0x7E8927u)  /* u8[4]: cursor's column in the throwing list */
#define throw_list_row                   VER(0x7E895Bu, 0x7E892Bu)  /* u8[4]: cursor's row in the throwing list's window */
#define tools_list_top                   VER(0x7E895Fu, 0x7E892Fu)  /* u8[4]: top line of each member's list for Tools */
#define tool_list_column                 VER(0x7E8963u, 0x7E8933u)  /* u8[4]: cursor's column in the tool list */
#define tool_list_row                    VER(0x7E8967u, 0x7E8937u)  /* u8[4]: cursor's row in the tool list */
#define cursor_characters                VER(0x7E896Bu, 0x7E893Bu)  /* u8[4]: number of each member's character, kept with the menu cursors */
#define battle_mode_top                  VER(0x7E896Fu, 0x7E893Fu)  /* u8: BGMODE for the battle picture; bits 4 and 6 give layers 1 and 3 big tiles */
#define battle_picture_mosaic            VER(0x7E8970u, 0x7E8940u)  /* u8: the mosaic setting of the battle picture */
#define battle_layer1_map_reg            VER(0x7E8971u, 0x7E8941u)  /* u8: BG1SC for the battle picture: where layer 1's map is */
#define battle_layer2_map_reg            VER(0x7E8972u, 0x7E8942u)  /* u8: BG2SC for the battle picture: where the background's map is */
#define menu_screen_setup                VER(0x7E8973u, 0x7E8943u)  /* u8[4]: BGMODE, MOSAIC, BG1SC and BG2SC for the lines of the battle menus */
#define slots_screen_setup               VER(0x7E8977u, 0x7E8947u)  /* u8[4]: BGMODE, MOSAIC, BG1SC and BG2SC for the lines of the slot machine */
#define battle_layer3_4_map_regs         VER(0x7E897Bu, 0x7E894Bu)  /* u8[2]: BG3SC and BG4SC for the battle picture */
#define battle_layer1_2_tiles_reg        VER(0x7E897Du, 0x7E894Du)  /* u8: BG12NBA for the battle picture: where the tiles of layers 1 and 2 are */
#define battle_layer3_4_tiles_reg        VER(0x7E897Eu, 0x7E894Eu)  /* u8: BG34NBA for the battle picture: where the tiles of layers 3 and 4 are */
#define menu_layer_places                VER(0x7E897Fu, 0x7E894Fu)  /* u8[4]: BG3SC, BG4SC, BG12NBA and BG34NBA for the lines of the battle menus */
#define slots_layer_places               VER(0x7E8983u, 0x7E8953u)  /* u8[4]: BG3SC, BG4SC, BG12NBA and BG34NBA for the lines of the slot machine */
#define edge_lines_layers                VER(0x7E8987u, 0x7E8957u)  /* u8[4]: WBGLOG, WOBJLOG, TM and TS for the screen's first and last few lines, where nothing is shown */
#define battle_main_layers               VER(0x7E898Du, 0x7E895Du)  /* u8: layers on the battle's main screen */
#define battle_sub_layers                VER(0x7E898Eu, 0x7E895Eu)  /* u8: layers on the subscreen in the lines of the battle picture */
#define menu_main_layers                 VER(0x7E8991u, 0x7E8961u)  /* u8: layers on the main screen in the lines of the battle menus */
#define menu_sub_layers                  VER(0x7E8992u, 0x7E8962u)  /* u8: layers on the subscreen in the lines of the battle menus: the first while the slot machine is open, else none */
#define battle_line_arithmetic           VER(0x7E8993u, 0x7E8963u)  /* u8[896]: for each of 224 lines four bytes that HDMA sends: TSW, CGWSEL, CGADSUB and COLDATA */
#define colour_math_lines                VER(0x7E8994u, 0x7E8964u)  /* u8[600]: colour arithmetic of the battle's lines: two registers, the fixed colour and a spare byte */
#define fixed_colour_lines               VER(0x7E8996u, 0x7E8966u)  /* u8[601]: the fixed colour of each of the battle picture's 151 lines, one byte of every four */
#define window_shade_math                0x7E8AD3u  /* u8[400]: colour math of the dialogue window at 5 sizes, two bytes a line */
#define colour_math_set_map              0x7E8C63u  /* u8[16]: 8 lines of the map's own colour math */
#define colour_math_set_none             0x7E8C73u  /* u8[16]: 8 lines of colour math for no layer */
#define colour_math_set_add              0x7E8C83u  /* u8[16]: 8 lines that add to every layer */
#define colour_math_set_subtract         0x7E8C93u  /* u8[16]: 8 lines that subtract from every layer */
#define shape_set_full                   0x7E8CA3u  /* u8[16]: 8 lines of a full width window */
#define shape_copy_even                  0x7E8CB3u  /* u8[416]: window outline, first copy, 208 lines of left and right edge */
#define frame_map                        VER(0x7E8D13u, 0x7E8CE3u)  /* u16[384]: map in which the window frames, and later the side windows, are drawn */
#define shape_copy_odd                   0x7E8E53u  /* u8[416]: window outline, second copy */
#define shape_set_empty                  0x7E8FF3u  /* u8[16]: 8 lines of an empty window */
#define letter_shifted                   0x7E9003u  /* u8[128]: the letter being drawn, shifted into place: bits, overflow, shadow, its overflow */
#define ready_map_other                  0x7E9013u  /* u16[256]: ready screen map for the other kind of command window */
#define letter_tiles                     0x7E9083u  /* u8[64]: four tiles ready for video memory: a letter's cell, or the choice's cursor and blanks */
#define letter_strip                     0x7E9103u  /* u8[128]: the cell of text being filled and the next one, then the same for their shadow */
#define dialog_expansion                 0x7E9183u  /* u8[128]: names, numbers and phrases spelt out in letters, ended by a zero */
#define ready_map_usual                  VER(0x7E9213u, 0x7E91E3u)  /* u16[256]: ready screen map for the usual command window */
#define world_ground_tile_colors         0x7E9350u  /* u8[128]: color group of each ground tile, two tiles to a byte */
#define world_picture_offsets            0x7E93D0u  /* u16[256]: where each picture's parts begin in the parts */
#define ready_map_short                  VER(0x7E9413u, 0x7E93E3u)  /* u16[256]: ready screen map for the short command setting */
#define world_picture_parts              0x7E95D0u  /* u8[5078]: each picture: a count, then across, down, tile and attributes for each part */
#define round_window_size                VER(0x7E9613u, 0x7E95E3u)  /* u8: size of the round window */
#define round_window_across              VER(0x7E9614u, 0x7E95E4u)  /* u8: its middle, across */
#define round_window_down                VER(0x7E9615u, 0x7E95E5u)  /* u8: its middle, down */
#define round_window_size_limit          VER(0x7E9616u, 0x7E95E6u)  /* u8: the most the size grows to */
#define round_window_across_limit        VER(0x7E9617u, 0x7E95E7u)  /* u8: the most the middle goes across */
#define round_window_down_limit          VER(0x7E9618u, 0x7E95E8u)  /* u8: the most the middle goes down */
#define round_window_second_size         VER(0x7E9619u, 0x7E95E9u)  /* u8: a second measure, for some of the window's forms */
#define round_window_angle               VER(0x7E961Au, 0x7E95EAu)  /* u8: an angle, for some of the window's forms */
#define effect_window_shape              VER(0x7E961Bu, 0x7E95EBu)  /* u8: which of nine shapes the effect's window has */
#define window_wave_frame_turn           VER(0x7E961Cu, 0x7E95ECu)  /* u8: how far the waves turn from frame to frame */
#define window_wave_line_turn            VER(0x7E961Du, 0x7E95EDu)  /* u8: how far the waves turn from line to line */
#define window_wave_size                 VER(0x7E961Eu, 0x7E95EEu)  /* u8: size of the waves */
#define window_shape_edges               VER(0x7E961Fu, 0x7E95EFu)  /* u8[512]: left and right edge of the window shape on 256 lines, the middle at line 128 */
#define window_lines_above_screen        VER(0x7E9821u, 0x7E97F1u)  /* u8[510]: room for the 128 lines above the screen, where the top of a window shape may fall */
#define menu_list_scroll_table           0x7E9849u  /* u8[112]: line counts and vertical scroll of layer 1 that make the list's window; in the ending two tile numbers that flicker */
#define menu_layer_line_table            0x7E9A09u  /* u8[223]: line by line table for a transfer channel: how layer 1 is moved sideways, or which layers are shown */
#define menu_sideways_list_part          0x7E9A10u  /* u16: word of that table for the list part: $0100 shows the second map */
#define window_table_clean               VER(0x7E9A1Fu, 0x7E99EFu)  /* u8[1024]: clean copy of the window table at $9F1F */
#define effect_window_lines              VER(0x7E9A21u, 0x7E99F1u)  /* u8[604]: left and right edge of the effect's window for each line, four bytes a line */
#define menu_line_scroll_table           0x7E9BC9u  /* u8[13]: line by line scroll of one layer: number of lines, then a word, four times, then 0 */
#define monster_stencil_base             0x7E9D88u  /* u8: one byte before the list that follows, so that a monster's stencil can be counted from 1 */
#define menu_list_entries                0x7E9D89u  /* u8[256]: what each place of the list on view holds, $FF for nothing; for lists that begin one byte further on, how many there are */
#define menu_counted_list                0x7E9D8Au  /* u8[255]: the same list where the byte before it tells its length: places in the bag of things to wear, commands to lend, or the members for the last battle */
#define group_members                    0x7E9D99u  /* u8[28]: party forming: the character in each place of the groups, four to a group, $FF for nobody */
#define group_gathered                   0x7E9DB9u  /* u8[112]: party forming: members of each group as they are found, 16 bytes to a group, and in order 8 bytes further on */
#define shop_goods_in_bag                0x7E9DC9u  /* u8[8]: how many of each of the goods are in the bag */
#define espers_by_number                 0x7E9DEDu  /* u8[32]: the espers owned, by number, before they are put in the menu's order */
#define shop_party                       0x7E9E01u  /* u8[4]: numbers of the characters in the party's four places, $FF for none */
#define menu_second_list                 0x7E9E09u  /* u8[64]: list that goes with the one on view: text attributes of the spells, characters who can use the item or stand in a shop, or commands to choose from */
#define circle_half_widths               VER(0x7E9E1Fu, 0x7E9DEFu)  /* u8[256]: half width of the circle on the lines of its first eighth, 0 at the end */
#define group_of_place                   0x7E9E51u  /* u8[44]: party forming: group number that goes with each place, 0 for the first 16 */
#define menu_built_text                  0x7E9E89u  /* u8[20]: text put together in work RAM: place in the tile map, letters, 0; in the ending a cast member's name */
#define menu_letter_text                 0x7E9EC9u  /* u8[256]: text that is waiting to be drawn in proportional letters, 1 for a new line, 0 at its end */
#define shop_prices                      0x7E9F09u  /* u16[8]: what each of the goods costs in this shop */
#define menu_frame_tiles                 0x7E9F19u  /* u16[28]: tiles of the window style in use: pattern of 4 by 4, top and bottom edges, sides, corners */
#define window_table_live                VER(0x7E9F1Fu, 0x7E9EEFu)  /* u8[608]: window table that HDMA reads: left and right edges of both windows, four bytes a line */
#define menu_empty_portrait              0x7E9F51u  /* u8[800]: the picture for a place with nobody in it, all 0 */
#define tunnel_pictures_packed           0x7EA000u  /* u8: the pictures of the tunnel ride, two dots a byte after a palette byte */
#define sprite_high_group                VER(0x7EA17Fu, 0x7EA14Fu)  /* u8[512]: for each byte of the sprite list, the byte of the packed high bits its sprite is in */
#define menu_letter_strip                0x7EA271u  /* u8[1792]: strip of tiles that proportional and small letters are drawn into, two lines of $380 bytes */
#define sprite_high_large                VER(0x7EA37Fu, 0x7EA34Fu)  /* u8[512]: for each byte of the sprite list, the bit that makes its sprite large */
#define sprite_high_large_left           VER(0x7EA57Fu, 0x7EA54Fu)  /* u8[512]: the same with the ninth bit of the place across */
#define sprite_high_left                 VER(0x7EA77Fu, 0x7EA74Fu)  /* u8[512]: the ninth bit of the place across alone */
#define enemy_layer_map                  VER(0x7EA97Fu, 0x7EA94Fu)  /* u16[608]: map of 19 rows of 32 tiles in which enemies are drawn as part of a layer */
#define menu_saved_figures               0x7EAA71u  /* u8[12]: map picture of each party member of the three saved games, $FF for none */
#define menu_party_at_opening            0x7EAA89u  /* u8[4]: who was in the party when the menu was opened */
#define menu_work_list                   0x7EAA8Du  /* u8[256]: scratch list: the bag's items while they are sorted, signs for a shop's goods, an item's elements, or text attributes of the members for the last battle */
#define arrange_counts                   0x7EAB8Du  /* u8[256]: copy of the bag's counts while it is sorted */
#define menu_work_area                   0x7EAC8Du  /* u8[2560]: scratch area: the present game while saved ones are looked at, marks for characters who may not be moved, or strengths while a list is sorted */
#define tile_work_buffer                 VER(0x7EAE3Fu, 0x7EAE0Fu)  /* u8[8192]: where tiles of enemies and effects, or an empty map, are put together before they are sent */
#define world_picture_list               0x7EB5D0u  /* u8[128]: sixteen pictures to draw, 8 bytes each: number, place across, place down, spare */
#define world_picture_work               0x7EB650u  /* u8[16]: what the scene or routine that moves the pictures keeps between frames */
#define world_picture_records            0x7EB660u  /* u8[128]: records of the drops, puffs, pieces, clouds, beams or discs that a scene moves, or other numbers it keeps */
#define menu_unpacked                    0x7EB68Du  /* u8[4096]: where the menu unpacks packed pictures; in one ending scene the places of two bands of the picture */
#define world_sea_tile_upper             0x7EB750u  /* u8[128]: upper half of the moving sea tile, a byte to a pixel */
#define world_sea_tile_lower             0x7EB7D0u  /* u8[128]: lower half of the moving sea tile, a byte to a pixel */
#define world_sea_line_counts            0x7EB850u  /* u8[16]: counter of each line of the sea tile; the line moves when it overflows */
#define world_colour_turn_wait           0x7EB860u  /* u16: frames until three colours of the World of Balance change places */
#define world_slopes                     0x7EB862u  /* u8[1024]: height of a slope at 32 places across, a line for each lean */
#define world_circle_half_widths         0x7EBC62u  /* u8[256]: half the width of a circle by the distance from its centre line */
#define world_palette_red                0x7EBE62u  /* u8[128]: red of each color of the palette, for dimming */
#define world_palette_green              0x7EBEE2u  /* u8[128]: green of each color of the palette, for dimming */
#define world_palette_blue               0x7EBF62u  /* u8[128]: blue of each color of the palette, for dimming */
#define credit_letters_spread            0x7EC400u  /* u8[2048]: the credits' letters with an empty tile behind each */
#define frame_lists_plain                VER(0x7ECE3Fu, 0x7ECE0Fu)  /* u8[2688]: sprite lists of the animation's frames, 84 bytes each */
#define frame_lists_mirrored             VER(0x7ED8BFu, 0x7ED88Fu)  /* u8[2688]: the same looking the other way */
#define world_colours                    0x7EE000u  /* u16[256]: colors sent to the screen in each vertical blank */
#define world_sprite_colors              0x7EE100u  /* u16[128]: colors of the sprites */
#define message_picture                  VER(0x7EE33Fu, 0x7EE30Fu)  /* u8[1024]: picture of one line of battle message text */
#define message_map                      VER(0x7EE73Fu, 0x7EE70Fu)  /* u16[64]: two rows of the map with the message line's letters */
#define wave_tables                      VER(0x7EE7BFu, 0x7EE78Fu)  /* u16[256]: eight sine waves of 32 words, heights 0 to 14 in steps of 2 */
#define text_page_vram                   VER(0x7EE9BFu, 0x7EE98Fu)  /* u16: where in video memory the drawn line of text goes */
#define message_line_next                VER(0x7EE9C1u, 0x7EE991u)  /* u8: which of four lines in video memory comes next */
#define message_lines_full               VER(0x7EE9C2u, 0x7EE992u)  /* u8: lines written of a scene's text, up to 2; from then on it slides */
#define message_kind                     VER(0x7EE9C3u, 0x7EE993u)  /* u8: top bit set for a scene's text of several lines, clear for a message of one */
#define mode7_values                     VER(0x7EE9C4u, 0x7EE994u)  /* u16[6]: what goes to mode 7's registers each frame: A, B, C, D and the middle */
#define smear_edge_line                  VER(0x7EE9D0u, 0x7EE9A0u)  /* u16: line where the smeared part of a picture begins or ends */
#define countdown_tiles_from             VER(0x7EE9D2u, 0x7EE9A2u)  /* u16[4]: where in bank $7F the countdown tiles that go on each member's picture come from */
#define member_drawn_layout              VER(0x7EE9DAu, 0x7EE9AAu)  /* u8: which sprite layout the member drawn last has: bit 3 lying, bits 4 and 5 the mirroring */
#define countdown_turn                   VER(0x7EE9DBu, 0x7EE9ABu)  /* u8: counts frames; bits 2 and 3 are the member whose countdown is drawn next */
#define background_by_frames             VER(0x7EE9DCu, 0x7EE9ACu)  /* u8: not 0: background pieces go through the frame interrupt */
#define background_tiles_short           VER(0x7EE9DDu, 0x7EE9ADu)  /* u8: not 0: a tile set is sent 32 bytes short */
#define background_is_next               VER(0x7EE9DEu, 0x7EE9AEu)  /* u8: not 0: the background is loaded beside the one on the screen */
#define background_keep_map_2            VER(0x7EE9DFu, 0x7EE9AFu)  /* u8: not 0: the background's second map is not loaded */
#define blitz_press_count                VER(0x7EE9E1u, 0x7EE9B1u)  /* u8: presses kept so far while a Blitz is entered */
#define blitz_press_before               VER(0x7EE9E2u, 0x7EE9B2u)  /* u16: what was pressed in the frame before */
#define blitz_press_time                 VER(0x7EE9E4u, 0x7EE9B4u)  /* u8: frames left until the entry spoils without a new press */
#define blitz_pad_let_go                 VER(0x7EE9E5u, 0x7EE9B5u)  /* u8: 1 once nothing was pressed for a frame while a Blitz is entered; nothing reads it */
#define enemies_not_vanished             VER(0x7EE9E6u, 0x7EE9B6u)  /* u8: a bit for each enemy that has not vanished and was not taken off the screen by an animation */
#define animation_own_sound              VER(0x7EE9E7u, 0x7EE9B7u)  /* u8: the sound an animation plays when its script names none */
#define sound_ports_waiting              VER(0x7EE9E8u, 0x7EE9B8u)  /* u8[3]: values for sound ports 0 to 2, sent when $E9EC asks */
#define sound_ports_asked                VER(0x7EE9ECu, 0x7EE9BCu)  /* u8: asks the interrupt to send them */
#define sound_command_busy               VER(0x7EE9EDu, 0x7EE9BDu)  /* u8: not 0 while a sound command is under way; the interrupt keeps off the ports */
#define effect_slots_settled             VER(0x7EE9EEu, 0x7EE9BEu)  /* u8: not 0: the screen effect has set the animation slots itself, they are not changed for who is missed */
#define battle_held                      VER(0x7EE9EFu, 0x7EE9BFu)  /* u8: not 0: a scene has the display and the battle program does not run */
#define plane_spin_scale                 VER(0x7EE9F0u, 0x7EE9C0u)  /* u8: scale of the spinning mode 7 picture */
#define menu_open_forbidden              VER(0x7EE9F1u, 0x7EE9C1u)  /* u8: not 0: queued command menus wait */
#define background_tiles_from            VER(0x7EE9F2u, 0x7EE9C2u)  /* u24: where the tile set to send is */
#define text_waited                      VER(0x7EE9F5u, 0x7EE9C5u)  /* u8: not 0 if the battle text had a wait of its own */
#define opening_effect_on                VER(0x7EE9F6u, 0x7EE9C6u)  /* u8: not 0 while the picture opens at the start of a battle */
#define opening_upper_edge               VER(0x7EE9F7u, 0x7EE9C7u)  /* u8: line the lit part has reached in the upper table, down to 0 */
#define opening_lower_edge               VER(0x7EE9F8u, 0x7EE9C8u)  /* u8: line the lit part has reached in the lower table */
#define battle_brightness                VER(0x7EE9F9u, 0x7EE9C9u)  /* u8: the screen's brightness as INIDISP takes it */
#define enemies_before_change            VER(0x7EE9FAu, 0x7EE9CAu)  /* u8: enemies there before some leave or come */
#define enemies_leaving                  VER(0x7EE9FBu, 0x7EE9CBu)  /* u8: a bit for each enemy who leaves */
#define enemies_coming                   VER(0x7EE9FCu, 0x7EE9CCu)  /* u8: a bit for each enemy who comes, or on whom an enemy effect is shown */
#define enemies_after_change             VER(0x7EE9FDu, 0x7EE9CDu)  /* u8: enemies there afterwards */
#define blitz_presses                    VER(0x7EE9FEu, 0x7EE9CEu)  /* u16[16]: the presses kept */
#define blitz_wanted                     VER(0x7EEA1Eu, 0x7EE9EEu)  /* u16[10]: the presses of the Blitz they are compared with, as button masks */
#define opening_light_lines              VER(0x7EEA32u, 0x7EEA02u)  /* u8[448]: CGADSUB and COLDATA for each of 224 lines, while the picture opens at the start of a battle */
#define leap_moves_battler_only          VER(0x7EEBFAu, 0x7EEBCAu)  /* u8: not 0: a leap moves the battler and not the slot's picture */
#define dice_faces                       VER(0x7EEBFBu, 0x7EEBCBu)  /* u8[3]: the faces the thrown dice came up with; $0F for the first when only two are thrown */
#define enemy_window_drawn               VER(0x7EEBFFu, 0x7EEBCFu)  /* u8[16]: what the enemy window was last drawn from */
#define pause_held_off                   VER(0x7EEC0Fu, 0x7EEBDFu)  /* u8: not 0 while the scene is set up, cleared or changed: Start does not pause the battle */
#define jump_blows_to_come               VER(0x7EEC10u, 0x7EEBE0u)  /* u8: not 0: more blows of the same jump follow, so its animation leaves a part out */
#define background_colours_now           VER(0x7EEC11u, 0x7EEBE1u)  /* u16[48]: the background's three palettes with this frame's changes */
#define cycled_colours                   VER(0x7EEC71u, 0x7EEC41u)  /* u16[32]: background colours that go round, written twice in a row to be read from a moving place */
#define figure_place_scratch             VER(0x7EECB1u, 0x7EEC81u)  /* u16: scratch while a picture is put at a figure: the figure's number, or dots to his side */
#define enemy_flicker_turn               VER(0x7EECB3u, 0x7EEC83u)  /* u8: turn of the flickering between two sets of enemies, 0 to 31 */
#define moved_enemy_y                    VER(0x7EECB4u, 0x7EEC84u)  /* u16: upper edge of an enemy an animation has moved off the screen */
#define moved_enemy                      VER(0x7EECB6u, 0x7EEC86u)  /* u16: that enemy's number times 2 */
#define battle_background_shown          VER(0x7EECB8u, 0x7EEC88u)  /* u16: number of the battle background on the screen */
#define target_list_behind               VER(0x7EECBAu, 0x7EEC8Au)  /* u8: list behind the window of target names: 0 the items, 1 the magic */
#define extra_sounds_on                  VER(0x7EECBBu, 0x7EEC8Bu)  /* u8: not 0: animations play the sounds meant for Rage, Dance and the other weapon set */
#define crumble_row_wait                 VER(0x7EECBCu, 0x7EEC8Cu)  /* u8[16]: for each row of tiles from the bottom: steps until it begins to crumble */
#define crumble_row_stage                VER(0x7EECCCu, 0x7EEC9Cu)  /* u8[16]: for each row of tiles from the bottom: how far it has crumbled, 24 at the end */
#define crumble_mask                     VER(0x7EECDCu, 0x7EECACu)  /* u16[8]: the points a row keeps in this step, one word for each line of a half tile */
#define crumble_step                     VER(0x7EECECu, 0x7EECBCu)  /* u16: steps the crumbling has gone, 90 in all */
#define crumble_sink_rest                VER(0x7EECEEu, 0x7EECBEu)  /* u8: counts from 4; the sinking rests each time it runs out */
#define battle_timer_flags               VER(0x7EECEFu, 0x7EECBFu)  /* u8: copy of the event timer's flags for the battle; bit 6: the timer is shown */
#define message_letter                   VER(0x7EECF0u, 0x7EECC0u)  /* u8: letter being drawn, for its width (US) */
#define world_field_state_kept           VER(0x7EF120u, 0x7EF0F0u)  /* u8[1760]: the field program's variables at $0520 to $0BFF while the world map runs */
#define distance_table                   0x7EF800u  /* u16[1024]: length of a line, 32 columns by 32 rows in steps of eight dots */
#define layer1_layout                    0x7F0000u  /* u8[16384]: tiles of layer 1, 64 lines of 256; the kind of ground of each place */
#define picture_ram                      0x7F0000u  /* u8[32768]: bank $7F, from whose start places are counted; its first half holds the pictures of the four party members, 8 KB each */
#define world_map                        0x7F0000u  /* u8[65536]: tiles of the world map, 256 rows of 256; in the tunnel ride the drawing list and its tables lie here */
#define trench_dots                      0x7F01E0u  /* u8[1056]: list of the tunnel's dots: across, down and the offset of the picture */
#define shrink_picture_map               0x7F07C0u  /* u8[320]: the shrinking picture's map, 10 rows of 32 tiles, unpacked behind its tiles */
#define tunnel_picture_table             0x7F0800u  /* u16[12]: where each picture of the tunnel ride is, largest size first; 12 words a row */
#define trench_middle_x                  0x7F0AB8u  /* u8[64]: middle of each row of the tunnel across */
#define trench_middle_y                  0x7F0AF8u  /* u8[64]: middle of each row of the tunnel down */
#define trench_bend_down                 0x7F0B38u  /* s8[64]: bend of each row ahead down */
#define trench_depth                     0x7F0B78u  /* s8[64]: how far down the tunnel starts for each row ahead */
#define trench_bend_across               0x7F0BB8u  /* s8[64]: bend across for each row ahead */
#define march_ground_maps                0x7F0BC0u  /* u8[4096]: unpacked maps the march's ground is laid from, four pieces of 32 by 32 tiles */
#define trench_bend_parts                0x7F0BF8u  /* s8[32]: part of the bend across each of the rows in view takes */
#define trench_row_shapes                0x7F0C18u  /* u8[64]: shape of each row ahead */
#define tunnel_draw_entry                0x7F0C5Cu  /* u16: entry of the drawing list being drawn */
#define ending_memory_kept               0x7F4000u  /* u8[1356]: the work RAM from $0600 on, kept while the ending uses it for its tables */
#define layer2_layout                    0x7F4000u  /* u8[16384]: tiles of layer 2, 64 lines of 256 */
#define tunnel_dot_origins               0x7F7FF9u  /* u8[16]: where the leftmost dot of a picture is counted from when its middle is at place 0, by the picture's width; the other dots of a row follow */
#define layer3_layout                    0x7F8000u  /* u8[16384]: tiles of layer 3, 64 lines of 256; bits 6 and 7 mirror a tile */
#define title_revealed_source            0x7F8CA0u  /* u16[32]: the same row of map cells in the unpacked graphics, before their tiles and colors are added */
#define tunnel_frame                     0x7F9618u  /* u8[80]: picture of the tunnel ride being drawn, 80 by 80 dots, 256 bytes a row */
#define ground_tiles                     0x7F9800u  /* u8[8192]: 256 tiles of the turning ground, four bits a dot */
#define member_pose_tiles                0x7FA000u  /* u8[1024]: the poses of the four members as put together for video memory, 16 tiles to a row */
#define distance_steps                   0x7FA400u  /* u8[1024]: steps of distance along each row, unpacked to make the table at $F800 */
#define ground_half                      0x7FB800u  /* u16[8192]: half a turning ground: tile numbers in the low bytes, dots in the high bytes */
#define mode7_picture_words              0x7FB800u  /* u8[16384]: words made for a mode 7 picture: tile number of the map in the low byte, a dot of a tile in the high byte */
#define miss_tiles                       0x7FBC00u  /* u8[64]: the two tiles of the word for a miss */
#define layer1_tile_words                0x7FC000u  /* u16[1024]: tilemap words of layer 1's 256 tiles: all upper left ones, upper right, lower left, lower right */
#define layer1_frame_maps                0x7FC400u  /* u16[4096]: maps of the animation's frames on layer 1, 512 bytes each */
#define layer2_tile_words                0x7FC800u  /* u16[1024]: tilemap words of layer 2's 256 tiles: all upper left ones, upper right, lower left, lower right */
#define layer3_tile_palettes             0x7FD000u  /* u8[64]: palette bits of layer 3's 64 tiles */
#define map_unpack_buffer                0x7FD040u  /* u8[2048]: packed map data is unpacked here first; larger pieces run on over the buffers behind it while a map loads */
#define layer1_column_buffer             0x7FD840u  /* u16[64]: built column of layer 1: 32 left words, 32 right words */
#define layer2_column_buffer             0x7FD8C0u  /* u16[64]: built column of layer 2: 32 left words, 32 right words */
#define layer3_column_buffer             0x7FD940u  /* u16[64]: built column of layer 3: 32 left words, 32 right words */
#define layer1_tilemap_buffer            0x7FD9C0u  /* u16[1024]: built row or whole tilemap of layer 1 */
#define layer2_tilemap_buffer            0x7FE1C0u  /* u16[1024]: built row or whole tilemap of layer 2 */
#define layer3_frame_maps                0x7FE400u  /* u16[2560]: maps of the animation's frames on layer 3, 512 bytes each; numbers and other tiles are built here too */
#define layer3_tilemap_buffer            0x7FE9C0u  /* u16[1024]: built row or whole tilemap of layer 3 */
#define kept_character                   0x7FF1C0u  /* u8[16]: character numbers put aside while a save is loaded */
#define kept_level                       0x7FF1D0u  /* u8[16]: levels put aside while a save is loaded */
#define kept_experience_low              0x7FF1E0u  /* u8[16]: experience put aside while a save is loaded, low byte */
#define kept_experience_middle           0x7FF1F0u  /* u8[16]: experience put aside while a save is loaded, middle byte */
#define kept_experience_high             0x7FF200u  /* u8[16]: experience put aside while a save is loaded, high byte */
#define unpack_window                    0x7FF800u  /* u8[2048]: the last bytes unpacked, which later pieces are copied from */
#endif
