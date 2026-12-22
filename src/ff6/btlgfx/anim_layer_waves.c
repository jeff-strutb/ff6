/* Battle animations: waves running through the lines of the background layers. */
#include "ff6.h"

/*
 * Each layer has two waves, one that moves its lines sideways and one that moves them up
 * and down. A wave has a height, 0 to 14 by twos, which picks one of eight tables of 32
 * words, a place in that table to start from, and a speed, by which the place moves on each
 * time the script asks. The layers' line tables have an entry of 4 bytes for each line: the
 * scroll across, then down.
 */
struct wave {
    u32 height;
    u32 start;
    u32 speed;
};

struct layer_waves {
    struct wave across;
    struct wave down;
};

static const struct layer_waves LAYER_1 = {
    { layer1_wave_height, layer1_wave_start, layer1_wave_speed }, { layer1_wave_height + 1, layer1_wave_start + 1, (layer1_wave_speed + 1) }
};
static const struct layer_waves LAYER_2 = {
    { layer2_wave_height, layer2_wave_start, layer2_wave_speed }, { layer2_wave_height + 1, layer2_wave_start + 1, (layer2_wave_speed + 1) }
};
static const struct layer_waves LAYER_3 = {
    { layer3_wave_height, layer3_wave_start, layer3_wave_speed }, { layer3_wave_height + 1, layer3_wave_start + 1, (layer3_wave_speed + 1) }
};

/* The scroll across of the first line in each layer's table; the scroll down is 2 on. */
enum {
    LINES_LAYER_1 = VER(0x63B0, 0x6380),
    LINES_LAYER_2 = VER(0x6330, 0x6300),
    LINES_LAYER_3 = 0x4AF5
};

/* In the scripts' parameters. */
enum { WAVE_DOWN = 0x80, WAVE_ACROSS = 0x40 };

enum { WAVE_LINES = 0x20, WAVE_BYTES_MASK = 0x3F };

static u8 script_byte(u16 i)
{
    return rd8(rd24(anim_script_at) + i);
}

/* Puts what the wave routines need in place. Returns the last byte read. */
static u8 load_wave(const struct wave *wave)
{
    u8 start;

    wr8(display_scratch_11, rd8(wave->height));
    wr8(display_scratch_3, rd8(wave->speed));
    start = rd8(wave->start);
    wr8(display_scratch_4, start);
    return start;
}

static u8 move_wave_on(const struct wave *wave)
{
    u8 start = rd8(wave->start);

    start += rd8(wave->speed);
    wr8(wave->start, start);
    return start;
}

/* Writes a wave into a line table and moves it on. */
static u8 run_wave(const struct wave *wave, u16 lines, u8 high)
{
    u8 start = load_wave(wave);

    wr16(display_scratch_1, lines);
    (void)BattleGfxAnimWriteWave(W(high, start));
    return move_wave_on(wave);
}

/* The same for layer 3, whose scroll is worked out here and added: where the layer should
   be less where its picture stands. */
static u8 run_wave_with_scroll(const struct wave *wave, u16 lines, u32 layer_at, u32 picture_at)
{
    u16 scroll;

    (void)load_wave(wave);
    wr16(display_scratch_1, lines);
    scroll = rd16(layer_at);
    scroll -= rd16(picture_at);
    wr16(display_scratch_5, scroll);
    (void)BattleGfxAnimWriteWaveWithScroll(0);
    return move_wave_on(wave);
}

/*
 * @routine C1:ED99 BattleGfxAnimRunWaves
 * WHAT IT DOES: Script command: writes the layers' waves into their line tables and moves
 * them on by one step.
 * HOW: The parameter's bits 2, 1 and 0 name layers 1, 2 and 3, bit 7 the waves down and
 * bit 6 the waves across. Layer 3's table holds whole scroll values, so its own scroll is
 * added to the wave; the other two get theirs added elsewhere.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: A as the last test or step leaves it, and the slot.
 */
struct r_a16_x16 BattleGfxAnimRunWaves(u16 acc)
{
    enum { ON_LAYER_1 = 0x04, ON_LAYER_2 = 0x02, ON_LAYER_3 = 0x01 };
    u8 high = HI(acc);
    u8 low = 0;

    if ((script_byte(0) & ON_LAYER_1) != 0) {
        if ((script_byte(0) & WAVE_DOWN) != 0) {
            (void)run_wave(&LAYER_1.down, LINES_LAYER_1 + 2, high);
            high = 0;
        }
        if ((script_byte(0) & WAVE_ACROSS) != 0) {
            (void)run_wave(&LAYER_1.across, LINES_LAYER_1, high);
            high = 0;
        }
    }
    if ((script_byte(0) & ON_LAYER_2) != 0) {
        if ((script_byte(0) & WAVE_DOWN) != 0) {
            (void)run_wave(&LAYER_2.down, LINES_LAYER_2 + 2, high);
            high = 0;
        }
        if ((script_byte(0) & WAVE_ACROSS) != 0) {
            (void)run_wave(&LAYER_2.across, LINES_LAYER_2, high);
            high = 0;
        }
    }
    if ((script_byte(0) & ON_LAYER_3) != 0) {
        if ((script_byte(0) & WAVE_DOWN) != 0) {
            (void)run_wave_with_scroll(&LAYER_3.down, LINES_LAYER_3 + 2, layer3_middle_y, layer3_map_y);
            high = 0;
        }
        if ((script_byte(0) & WAVE_ACROSS) != 0) {
            low = run_wave_with_scroll(&LAYER_3.across, LINES_LAYER_3, layer3_middle_x, layer3_map_x);
            high = 0;
        }
    }
    return (struct r_a16_x16){ W(high, low), rd16(animation_slot) };
}

/* Gives a layer's waves the height and speed in the script's two bytes. */
static void set_waves(const struct layer_waves *layer)
{
    enum { HEIGHT = 0x3F, SPEED = 0x1F };
    u8 which = script_byte(1);

    if ((which & WAVE_DOWN) != 0) {
        wr8(layer->down.height, which & HEIGHT);
        wr8(layer->down.speed, script_byte(0) & SPEED);
    }
    if ((script_byte(1) & WAVE_ACROSS) != 0) {
        wr8(layer->across.height, script_byte(1) & HEIGHT);
        wr8(layer->across.speed, script_byte(0) & SPEED);
    }
}

/*
 * @routine C1:EEAF BattleGfxAnimSetWaves
 * WHAT IT DOES: Script command: chooses the height and the speed of the layers' waves.
 * HOW: First parameter: bits 7, 6 and 5 for layers 1, 2 and 3, the speed in the low five.
 * Second: bit 7 for the wave down, bit 6 for the one across, the height in the low six, of
 * which only bits 1 to 3 count.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimSetWaves(void)
{
    enum { ON_LAYER_1 = 0x80, ON_LAYER_2 = 0x40, ON_LAYER_3 = 0x20 };

    if ((script_byte(0) & ON_LAYER_1) != 0) {
        set_waves(&LAYER_1);
    }
    if ((script_byte(0) & ON_LAYER_2) != 0) {
        set_waves(&LAYER_2);
    }
    if ((script_byte(0) & ON_LAYER_3) != 0) {
        set_waves(&LAYER_3);
    }
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 1));
    return rd16(animation_slot);
}

/* Looks up the wave's table in the list of eight at C1:EF37. Returns the place in it to
   start from, in bytes. */
static u16 find_wave(u8 high)
{
    u16 table = W(high, rd8(display_scratch_11) & 0x0E);

    wr16(display_scratch_10, rd16(wave_table_places + table));
    return (u16)((rd16(display_scratch_4) & 0xFF) << 1) & WAVE_BYTES_MASK;
}

/*
 * @routine C1:EF47 BattleGfxAnimWriteWave
 * WHAT IT DOES: Writes one turn of a wave into every line of a layer's table.
 * HOW: 32 words from the wave's table, round and round, into every other word of the 32
 * entries. The count runs down at $12.
 * WAITS: no.
 * Entry: acc: high byte 0; the height at $24, the start at $16, the address of the first
 * word to write at $10. Exit: 0.
 */
u16 BattleGfxAnimWriteWave(u16 acc)
{
    u16 from = find_wave(HI(acc));
    u16 to;

    wr16(display_scratch_2, WAVE_LINES);
    to = rd16(display_scratch_1);
    do {
        wr16(zero_word + to, rd16(AT(0x7E, rd16(display_scratch_10)) + from));
        to += 4;
        from = (from + 2) & WAVE_BYTES_MASK;
    } while (dec16(display_scratch_2) != 0);
    return 0;
}

/*
 * @routine C1:EF7D BattleGfxAnimWriteWaveWithScroll
 * WHAT IT DOES: Writes one turn of a wave into a layer's line table, with a scroll value
 * added to every line.
 * HOW: As the routine before, but for the word at $18 that is added.
 * WAITS: no.
 * Entry: acc: high byte 0; the height at $24, the start at $16, the scroll at $18, the
 * address of the first word to write at $10. Exit: 0.
 */
u16 BattleGfxAnimWriteWaveWithScroll(u16 acc)
{
    u16 from = find_wave(HI(acc));
    u16 to;

    wr16(display_scratch_2, WAVE_LINES);
    to = rd16(display_scratch_1);
    do {
        u16 scroll = rd16(AT(0x7E, rd16(display_scratch_10)) + from);

        scroll += rd16(display_scratch_5);
        wr16(zero_word + to, scroll);
        to += 4;
        from = (from + 2) & WAVE_BYTES_MASK;
    } while (dec16(display_scratch_2) != 0);
    return 0;
}

/*
 * @routine C1:EFB6 BattleGfxAnimChooseScrollTable
 * WHAT IT DOES: Script command: chooses the scroll table one of the layers is drawn by.
 * HOW: The parameter's top two bits are the layer, 0 to 2 (3 counts as 2), the rest the
 * table's number. The frame routine sees that bit 7 is clear and sets the channel up.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimChooseScrollTable(void)
{
    enum { TABLE = 0x3F };
    u16 slot = rd16(animation_slot);
    u8 layer = script_byte(0) >> 6;

    if (layer == 0) {
        wr8(scroll_table_choice, script_byte(0) & TABLE);
    } else if (layer == 1) {
        wr8(scroll_table_choice + 1, script_byte(0) & TABLE);
    } else {
        wr8(scroll_table_choice + 2, script_byte(0) & TABLE);
    }
    return slot;
}
