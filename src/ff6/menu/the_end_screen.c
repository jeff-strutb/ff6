/* The last screen of the game: the words THE END with a picture behind them, and stars flying past. */
#include "ff6.h"

enum {
    VBLANK_HANDLER = 0xE5FCDF,  /* sends the sprites and both fading colour sets, moves the stars */
    TIMER_HANDLER = 0xE5FE15,   /* a bare return */
    JUMP_LONG = 0x5C,

    LETTER_TILES = 0xE96300,    /* the letters, the stars and most of the picture */
    LAST_TILES = 0xC9FE00,      /* the end of the picture's last row */
    COLOURS = 0xC9FF00,

    LETTER_MAP = 0x4000,
    PICTURE_MAP = 0x5000,
    MAP_ROW = 0x20,
    LETTER_WIDTH = 13,
    PICTURE_WIDTH = 14,
    LETTER_LOOK = 0x24,         /* in front, palette 1 */
    PICTURE_LOOK = 0x2C,        /* in front, palette 3 */
    SOLID_TILE = 0x06,          /* all black, hides the picture */

    LETTERS_DOWN = 0xA8,        /* layer 1's scroll with the letters under their box */
    LETTERS_IN_PLACE = 0xC0,

    STAR_LAST = 0x200,          /* 128 stars, four bytes apart, counted down to 4 */
    STAR_SIZE = 4,

    PLAY_SONG = 0x10,
    SONG_AFTER = 0x01,
    NO_SONG = 0xFF
};

/* Sixteen colours that come up from black. Each colour has three words, for red,
   green and blue: what is added a frame, and the level reached, in 256ths. */
struct fade {
    u32 colours;    /* the full colours in ROM */
    u8 shift;       /* 2 comes up in 64 frames, 1 in 128 */
    u32 steps;
    u32 levels;
    u32 shown;      /* the colours as they are now, sent in each vertical blank */
};
static const struct fade star_fade = { the_end_star_palette, 2, the_end_star_steps, the_end_star_levels, the_end_star_colours };
static const struct fade picture_fade = { the_end_picture_palette, 1, the_end_picture_steps, the_end_picture_levels, the_end_picture_colours };

enum { FADE_COLOURS = 16, FADE_ENTRY = 6, RED = 0, GREEN = 2, BLUE = 4 };

/* Moves a bit of the colour's high byte into the top of the scratch byte, for the green part. */
static void take_green_bit(u8 bit)
{
    u8 scratch = rd8(the_end_scratch);

    wr8(the_end_scratch, (u8)((bit & 1) << 7 | scratch >> 1));
}

/* Works out the steps of a fade and starts it from black. */
static void fade_prepare(const struct fade *fade)
{
    for (u16 i = 0; i < FADE_COLOURS; i++) {
        u16 entry = (u16)(i * FADE_ENTRY);
        u16 colour = (u16)(i * 2);
        u8 low = rd8(fade->colours + colour);

        wr8(the_end_scratch, low);
        wr8(fade->steps + entry + RED, (u8)((low & 0x1F) << fade->shift));
        u8 high = rd8(fade->colours + 1 + colour);
        take_green_bit(high);
        take_green_bit(high >> 1);
        wr8(fade->steps + entry + BLUE, (u8)((high >> 2) << fade->shift));
        u8 green_times_8 = rd8(the_end_scratch) & 0xF8;
        wr8(fade->steps + entry + GREEN, (u8)(green_times_8 >> (3 - fade->shift)));

        for (u16 b = 0; b < FADE_ENTRY; b++) {
            wr8(fade->levels + entry + b, 0);
        }
        wr8(fade->shown + colour, 0);
        wr8(fade->shown + 1 + colour, 0);
    }
}

/* One part of one colour, a frame on: its level in whole steps. */
static u8 fade_part(const struct fade *fade, u16 at)
{
    u8 step = rd8(fade->steps + at);
    u16 level = (u16)(rd16(fade->levels + at) + step);

    wr16(fade->levels + at, level);
    return HI(level);
}

/* A whole fade, a frame on. */
static void fade_step(const struct fade *fade)
{
    for (u16 i = 0; i < FADE_COLOURS; i++) {
        u16 entry = (u16)(i * FADE_ENTRY);
        u32 shown = fade->shown + i * 2u;

        wr8(the_end_red, fade_part(fade, entry + RED));
        wr8(shown + 1, fade_part(fade, entry + BLUE));
        u8 green = fade_part(fade, entry + GREEN);
        /* green's upper two bits go in below blue one at a time */
        for (u8 bit = 4; bit >= 3; bit--) {
            u8 high = rd8(shown + 1);
            wr8(shown + 1, (u8)(high << 1 | (green >> bit & 1)));
        }
        wr8(shown, (u8)(green << 5 | rd8(the_end_red)));
    }
}

/* Black screen, no interrupts, and every register of the picture set. */
static void set_registers(void)
{
    static const struct {
        u32 reg;
        u8 value;
    } settings[] = {
        { OBSEL, 0 }, { BGMODE, 1 }, { MOSAIC, 0 },
        { BG1SC, HI(LETTER_MAP) }, { BG2SC, HI(PICTURE_MAP) }, { BG3SC, 0x60 }, { BG4SC, 0x60 },
        { BG12NBA, 0 }, { BG34NBA, 0 },
        { BG1HOFS, 0xB6 }, { BG1HOFS, 0 }, { BG1VOFS, LETTERS_DOWN }, { BG1VOFS, 0 },
        { BG2HOFS, 0xB2 }, { BG2HOFS, 0 }, { BG2VOFS, 0xAD }, { BG2VOFS, 0 },
        { BG3HOFS, 0 }, { BG3HOFS, 0 }, { BG3VOFS, 0 }, { BG3VOFS, 0 },
        { BG4HOFS, 0 }, { BG4HOFS, 0 }, { BG4VOFS, 0 }, { BG4VOFS, 0 },
        { VMAIN, 0x80 },
        { M7SEL, 0 }, { M7A, 0 }, { M7A, 0 }, { M7B, 0 }, { M7B, 0 }, { M7C, 0 }, { M7C, 0 },
        { M7D, 0 }, { M7D, 0 }, { M7X, 0 }, { M7X, 0 }, { M7Y, 0 }, { M7Y, 0 },
        /* the layers show inside window 1 only, the sprites outside window 2 only */
        { W12SEL, 0x33 }, { W34SEL, 0 }, { WOBJSEL, 0x08 },
        { WH0, 0x4E }, { WH1, 0xB1 }, { WH2, 0 }, { WH3, 0 }, { WBGLOG, 0 }, { WOBJLOG, 0 },
        { TM, 0x13 }, { TS, 0 }, { TMW, 0x13 }, { TSW, 0 },
        { CGWSEL, 0x02 }, { CGADSUB, 0 }, { COLDATA, 0xE0 }, { SETINI, 0 },
        { WRIO, 0xFF }, { WRMPYA, 0 }, { WRMPYB, 0 }, { WRDIVL, 0 }, { WRDIVH, 0 }, { WRDIVB, 0 },
        { HTIMEL, 0 }, { HTIMEH, 0 }, { VTIMEL, 0 }, { VTIMEH, 0 }, { MDMAEN, 0 }, { HDMAEN, 0 }
    };

    for (u16 i = 0; i < sizeof settings / sizeof settings[0]; i++) {
        wr8(settings[i].reg, settings[i].value);
    }
}

/* Where the two interrupts jump to. */
static void set_interrupt_jumps(void)
{
    wr8(vblank_jump, JUMP_LONG);
    wr8(vblank_jump + 1, LO(VBLANK_HANDLER));
    wr8(vblank_jump + 2, HI(VBLANK_HANDLER));
    wr8(vblank_jump + 3, BANK(VBLANK_HANDLER));
    wr8(timer_jump, JUMP_LONG);
    wr8(timer_jump + 1, LO(TIMER_HANDLER));
    wr8(timer_jump + 2, HI(TIMER_HANDLER));
    wr8(timer_jump + 3, BANK(TIMER_HANDLER));
}

static void video_address(u16 word)
{
    wr8(VMADDL, LO(word));
    wr8(VMADDH, HI(word));
}

static void channel_sends_to(u8 mode, u8 port)
{
    wr8(DMAP0, mode);
    wr8(BBAD0, port);
}

static void channel_send(u32 from, u16 count)
{
    wr8(A1T0L, LO(from));
    wr8(A1T0H, HI(from));
    wr8(A1B0, BANK(from));
    wr8(DAS0L, LO(count));
    wr8(DAS0H, HI(count));
    wr8(MDMAEN, 1);
}

static void send_tiles_and_colours(void)
{
    enum { WORDS = 1, TO_VIDEO = 0x18, BYTES = 0, TO_COLOURS = 0x22 };

    video_address(0);
    channel_sends_to(WORDS, TO_VIDEO);
    channel_send(LETTER_TILES, 0x0D00);
    channel_send(LAST_TILES, 0x0100);

    /* the same 128 colours for the layers, then for the sprites */
    wr8(CGADD, 0);
    channel_sends_to(BYTES, TO_COLOURS);
    channel_send(COLOURS, 0x0100);
    channel_sends_to(BYTES, TO_COLOURS);
    channel_send(COLOURS, 0x0100);
}

/* One row of a tile map; each tile is `next` on from the one before. */
static void map_row(u16 at, u8 tile, u8 next, u8 look, u8 width)
{
    video_address(at);
    for (u8 i = 0; i < width; i++) {
        wr8(VMDATAL, tile);
        wr8(VMDATAH, look);
        tile = (u8)(tile + next);
    }
}

/* Three black rows, the letters under them, and the picture. */
static void send_maps(void)
{
    for (u8 row = 0; row < 3; row++) {
        map_row((u16)(LETTER_MAP + row * MAP_ROW), SOLID_TILE, 0, LETTER_LOOK, LETTER_WIDTH);
    }
    for (u8 row = 0; row < 3; row++) {
        map_row((u16)(LETTER_MAP + (3 + row) * MAP_ROW), (u8)(row << 4), 1, LETTER_LOOK, LETTER_WIDTH);
    }
    for (u8 row = 0; row < 4; row++) {
        map_row((u16)(PICTURE_MAP + row * MAP_ROW), (u8)(0x30 + (row << 4)), 1, PICTURE_LOOK, PICTURE_WIDTH);
    }
}

/* The windows' edges down the screen: shut, 24 lines of box, shut. */
static void set_window_table(void)
{
    static const u8 table[] = { 0x57, 0x18, 0x10, 0x18, 0x4E, 0xB1, 0x01, 0x18, 0x10, 0x00 };

    for (u16 i = 0; i < sizeof table; i++) {
        wr8(the_end_window_table + i, table[i]);
    }
}

/* Until the next vertical blank has been counted. */
static void wait_frame(void)
{
    while (rd8(the_end_frame_done) == 0) {
    }
    wr8(the_end_frame_done, 0);
}

/* One frame with nothing but the stars. */
static void star_frame(void)
{
    wait_frame();
    EndingStarsRenew();
}

/* Brings the letters up into their box, a line every second frame. */
static void raise_letters(void)
{
    u8 scroll;

    do {
        do {
            wait_frame();
        } while (dec8(the_end_wait) != 0);
        wr8(the_end_wait, 2);
        wr8(BG1VOFS, rd8(the_end_letters_scroll));
        wr8(BG1VOFS, 0);
        scroll = inc8(the_end_letters_scroll);
    } while (scroll != LETTERS_IN_PLACE + 1);
}

/* Runs a fade to its end with the stars going on. */
static void run_fade(const struct fade *fade)
{
    do {
        wait_frame();
        fade_step(fade);
        EndingStarsRenew();
    } while (dec8(the_end_fade_left) != 0);
}

static void play_song_after(u8 volume)
{
    wr8(sound_command, PLAY_SONG);
    wr8(sound_operand_1, SONG_AFTER);
    wr8(sound_operand_2, volume);
    SoundDoorRequest();
}

/*
 * @routine E5:F400 EndingTheEnd
 * WHAT IT DOES: The last screen of the game. On a black screen the words THE END rise into a box
 * in the middle; a picture comes up inside the letters; the ending's song runs out; some twenty
 * seconds later song 1 is heard and stars come up, flying out from the middle. They have flown
 * since the start, but in black. It stays there until the machine is turned off.
 * HOW: Takes the whole machine over: its own direct page at $0500, data bank 0, its own vertical
 * blank interrupt at E5:FCDF by way of the jump at $1500. That interrupt sends the sprites and the
 * two fading sets of 16 colours, makes the picture wave, moves a quarter of the stars and counts
 * the frame in $0538. The letters are holes in the black front layer, so the picture behind shows
 * through them. The windows are opened for the 24 lines of the box alone by a table at $1B00.
 * Each colour is brought up by adding a step for red, green and blue, in 256ths, each frame: 128
 * frames for the picture and 64 for the stars. Song 1 is asked for twice, at volume 0 and 1,200
 * frames later at full volume; the note of the song now playing is set to none in between, so
 * that the second request does not count as the song that is playing already.
 * The first 128 stars are made before the place in the random table ($0500, a word) is cleared,
 * so its high byte is what the map left there, and the first stars depend on it.
 * WAITS: for the vertical blank throughout; for the song to reach its marks 1 and 2 (APUIO1) and
 * to end (APUIO3 is 0); then for ever.
 * Entry: nothing. Exit: none.
 */
void EndingTheEnd(void)
{
    wr8(INIDISP, 0x80);
    wr8(NMITIMEN, 0);
    set_interrupt_jumps();
    set_registers();
    send_tiles_and_colours();
    fade_prepare(&star_fade);
    fade_prepare(&picture_fade);
    send_maps();

    for (u16 star = STAR_LAST; star != 0; star -= STAR_SIZE) {
        EndingStarStart(star);
    }
    for (u16 i = 0x20; i != 0; i--) {
        wr8(bag_counts + 150 + i, 0);
    }
    set_window_table();

    wr16(the_end_wait, 2);
    wr8(the_end_unused_count, 2);
    wr8(NMITIMEN, 0x80);
    wr8(the_end_letters_scroll, LETTERS_DOWN);
    wr8(the_end_wave_turn, 0);
    wr8(the_end_wave_turn + 1, 0);
    wr8(the_end_wave_wait, 1);
    wr8(the_end_random_place, 0);
    wr8(the_end_random_place + 1, 0);
    wr8(the_end_frame_done, 0);

    /* this frame is not taken off the count, so the first wait below ends at once */
    while (rd8(the_end_frame_done) == 0) {
    }
    wr8(INIDISP, 0x0F);

    do {
        star_frame();
    } while (rd8(APUIO1) == 0);
    raise_letters();

    do {
        star_frame();
    } while (rd8(APUIO1) != 2);
    wr8(the_end_fade_left, 0x80);
    run_fade(&picture_fade);

    do {
        star_frame();
    } while (rd8(APUIO3) != 0);
    play_song_after(0x00);
    wr8(sound_playing_song, NO_SONG);

    wr16(the_end_wait, 1200);
    wr8(the_end_fade_left, 0x40);
    do {
        star_frame();
    } while (dec16(the_end_wait) != 0);
    play_song_after(0xFF);

    wr8(the_end_fade_left, 0x40);
    run_fade(&star_fade);

    for (;;) {
        star_frame();
    }
}
