/* Sending the pictures of walking people to video memory. */
#include "ff6.h"

/*
 * A pose is six pieces of $40 bytes (two tiles each), listed as six offsets,
 * 12 bytes to a pose, from the start of the person's pictures. Two tables give
 * that start for each set of pictures: the low 16 bits, and a word whose low
 * byte is the bank and whose high byte is the length of a piece.
 */

/* Transfer channel 0: words to the video memory port, one after another. */
static void set_up_transfer(void)
{
    wr8(DMAP0, 0x41);
    wr8(VMAIN, 0x80);
    wr8(BBAD0, 0x18);
}

/* Notes where a set of pictures starts, at $0E to $10, and its length byte at $11. */
static void find_pictures(u16 set)
{
    u16 at = (u16)(set << 1);
    wr16(vblank_scratch_1, rd16(picture_set_low + at));
    wr16(vblank_scratch_2, rd16(picture_set_bank + at));
}

/* Sends one piece of a pose. The bank takes the carry of the address, and is
   written together with the length. */
static void send_piece(u32 piece, u16 pose)
{
    bool carry = false;
    u16 offset = rd16(piece + pose);
    wr16(A1T0L, add16(offset, rd16(vblank_scratch_1), &carry));
    wr16(A1B0, add16(0, rd16(vblank_scratch_2), &carry));
    wr16(MDMAEN, 1);
}

/*
 * @routine C0:677B ObjectSendPictures
 * WHAT IT DOES: Sends the present poses of six of the 24 objects that own a piece
 * of video memory; four calls in a row do them all.
 * HOW: The frame counter's low two bits pick the quarter. Each object has a
 * number of 12 bytes to a pose, and its six pieces go to two rows of video
 * memory, four to the first and two to the second, $100 words on. A slot that
 * holds the empty object ($07B0) is passed over. Every write to the transfer
 * switch is 16 bits wide and so also clears the switch of the line by line
 * transfers.
 * WAITS: no; it has to be called in the vertical blank.
 * Entry: a, only its high byte counts (high byte of two table indexes).
 * Exit: 0.
 */
u16 ObjectSendPictures(u16 a)
{
    enum { NO_OBJECT = 0x07B0, SLOTS_A_CALL = 6 };

    wr8(HDMAEN, 0);
    set_up_transfer();
    u8 quarter = rd8(object_frame_count) & 3;
    wr8(tile_slot_sent, rd8(frame_first_slot + W(HI(a), quarter)));
    wr8(tile_slot_sent + 1, 0);
    wr16(tile_slot_place_offset, rd16(tile_place_quarters + W(HI(a), quarter << 1)));
    wr16(tile_slots_left, SLOTS_A_CALL);

    do {
        wr16(MDMAEN, 0);
        u16 object = rd16(tile_slot_objects + rd16(tile_slot_sent));
        if (object != NO_OBJECT) {
            find_pictures(rd16(object_picture_set + object) & 0xFF);
            u16 to = rd16(tile_slot_places + rd16(tile_slot_place_offset));
            wr16(VMADDL, to);
            wr16(pose_second_row_vram, (u16)(to + 0x100));

            u16 pose = (u16)((rd16(object_pose_drawn + object) & 0x3F) << 2);
            wr16(pose_list_offset, pose);
            pose = (u16)((pose << 1) + rd16(pose_list_offset));
            send_piece(pose_pieces, pose);
            send_piece(pose_pieces + 2, pose);
            send_piece(pose_pieces + 8, pose);
            send_piece(pose_pieces + 10, pose);
            wr16(VMADDL, rd16(pose_second_row_vram));
            send_piece(pose_pieces + 4, pose);
            send_piece(pose_pieces + 6, pose);
        }
        inc16(tile_slot_place_offset);
        inc16(tile_slot_place_offset);
        inc16(tile_slot_sent);
        inc16(tile_slot_sent);
    } while (dec16(tile_slots_left) != 0);
    return 0;
}

/*
 * @routine C0:6879 ObjectSendOnePose
 * WHAT IT DOES: Sends one pose of the person whose picture set is at $11FB to a
 * given place in video memory.
 * HOW: The same tables as for the objects of the map, but the six pieces go one
 * after another, in the order the pose lists them.
 * WAITS: no; the screen has to be off or in the vertical blank.
 * Entry: the pose in the low six bits; the video memory address in words.
 * Exit: nothing.
 */
void ObjectSendOnePose(u8 pose_number, u16 to)
{
    wr8(HDMAEN, 0);
    wr16(VMADDL, to);
    u16 pose = (u16)((pose_number & 0x3F) << 2);
    wr16(pose_list_offset, pose);
    wr16(pose_list_offset, (u16)((pose << 1) + rd16(pose_list_offset)));
    find_pictures(rd16(world_leader_pictures) & 0xFF);
    wr8(MDMAEN, 0);
    set_up_transfer();

    pose = rd16(pose_list_offset);
    send_piece(pose_pieces, pose);
    send_piece(pose_pieces + 2, pose);
    send_piece(pose_pieces + 4, pose);
    send_piece(pose_pieces + 6, pose);
    send_piece(pose_pieces + 8, pose);
    send_piece(pose_pieces + 10, pose);
}
