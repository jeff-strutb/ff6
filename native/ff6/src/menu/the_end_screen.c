/*
 * the_end_screen.c: the last screen of the game: the words THE END with a
 * picture behind them, and stars flying past.
 */
#include <string.h>

#include "input/pads.h"
#include "menu/ending_scenes.h"
#include "sound/sound.h"
#include "system/state.h"
#include "system/system.h"

enum {
    LETTERS_WIDTH = 13, LETTERS_HEIGHT = 3, PICTURE_WIDTH = 14, PICTURE_HEIGHT = 4,     /* cells */
    PICTURE_TILES = 0x30, SOLID_TILE = 0x06,    /* solid: black, hides the picture */
    TILES_A_ROW = 16,
    BOX_TOP = 87, BOX_HEIGHT = 24, BOX_LEFT = 0x4E, BOX_RIGHT = 0xB1,       /* the letters' box: dots */
    LETTERS_DOWN = 0xA8, LETTERS_IN_PLACE = 0xC0        /* layer 1's scroll with the letters under the box, and in it */
};

static TileSet the_end_tiles = TILES(16, THE_END_TILES);
static TileMap letters_map = MAP(32, 32);
static TileMap picture_map = MAP(32, 32);

static u8 wave_wait;                    /* $053C: frames until the wave moves on */
static u8 wave_turn;                    /* $053A */

/* The two palettes that come up from black. */
enum { FADE_COLOURS = 16, PICTURE_COLOURS = 48, STAR_COLOURS = 192, PICTURE_FADE = 128, STAR_FADE = 64 };

/* One of them as it is `at` of so many frames after black. */
static void fade_show(unsigned palette, unsigned at, unsigned frames)
{
    for (unsigned n = palette; n < palette + FADE_COLOURS; n++) {
        u16 full = the_end_colours[n % THE_END_COLOURS];
        unsigned red = (full & 31) * at / frames;
        unsigned green = (full >> 5 & 31) * at / frames;
        unsigned blue = (full >> 10 & 31) * at / frames;

        picture.colours[n] = (u16)(red | green << 5 | blue << 10);
    }
}

/* The picture waves inside the letters. */
static void wave(void)
{
    enum { TURNS = 12, FRAMES_A_TURN = 6, LINE_OF_TURN_0 = 80 };
    static const u8 scrolls[TURNS] = {
        0xAC, 0xAD, 0xAE, 0xAE, 0xAE, 0xAD, 0xAC, 0xAB, 0xAA, 0xAA, 0xAA, 0xAB
    };
    s32 *down;

    if (--wave_wait != 0) {
        return;
    }
    wave_wait = FRAMES_A_TURN;
    down = picture_lines(NSHVC_LINE_SCROLL_Y + LAYER_2);
    for (unsigned line = BOX_TOP; line < BOX_TOP + BOX_HEIGHT; line++) {
        down[line] = scrolls[(wave_turn + line - LINE_OF_TURN_0) % TURNS];
    }
    wave_turn = (wave_turn + 1) % TURNS;
}

/* What goes on in every frame, whatever the screen is at: the stars as they were left are shown, and a quarter of them
   moves. */
static void the_end_frame(void)
{
    ending_stars_show();
    ending_stars_move();
    wave();
}

static void put_cells(TileMap *map, u32 y, u32 width, u32 height, u16 tile, u8 palette)
{
    for (u32 row = 0; row < height; row++) {
        for (u32 x = 0; x < width; x++) {
            *map_at(map, x, y + row) = (Cell){
                .tile = (u16)(tile + row * TILES_A_ROW + x), .palette = palette, .priority = 1
            };
        }
    }
    map_changed(map, y, height);
}

/* Three black rows with the letters under them, and the picture. The letters are holes in the black. */
static void put_maps(void)
{
    enum { LETTERS_LOOK = 1, PICTURE_LOOK = 3 };        /* palettes */
    const Cell solid = { .tile = SOLID_TILE, .palette = LETTERS_LOOK, .priority = 1 };

    map_fill(&letters_map, 0, 0, letters_map.width, letters_map.height, (Cell){ 0 });
    map_fill(&letters_map, 0, 0, LETTERS_WIDTH, LETTERS_HEIGHT, solid);
    put_cells(&letters_map, LETTERS_HEIGHT, LETTERS_WIDTH, LETTERS_HEIGHT, 0, LETTERS_LOOK);
    map_fill(&picture_map, 0, 0, picture_map.width, picture_map.height, (Cell){ 0 });
    put_cells(&picture_map, 0, PICTURE_WIDTH, PICTURE_HEIGHT, PICTURE_TILES, PICTURE_LOOK);
}

/* The layers show inside the box alone, the sprites outside it. */
static void put_box(void)
{
    static const struct { nshvc_line_field left, right; } edges[2] = {
        { NSHVC_LINE_WIN1_LEFT, NSHVC_LINE_WIN1_RIGHT }, { NSHVC_LINE_WIN2_LEFT, NSHVC_LINE_WIN2_RIGHT }
    };

    for (unsigned n = 0; n < 2; n++) {
        s32 *left = picture_lines(edges[n].left), *right = picture_lines(edges[n].right);

        for (unsigned line = BOX_TOP; line < BOX_TOP + BOX_HEIGHT; line++) {
            left[line] = BOX_LEFT;
            right[line] = BOX_RIGHT;
        }
    }
    picture.window_use[LAYER_1] = NSHVC_WIN1 | NSHVC_WIN1_INVERT;
    picture.window_use[LAYER_2] = NSHVC_WIN1 | NSHVC_WIN1_INVERT;
    picture.window_use[LAYER_SPRITES] = NSHVC_WIN2;
    picture.window_main = SHOW_1 | SHOW_2 | SHOW_SPRITES;
}

static void put_picture(void)
{
    picture_reset();                    /* all windows are empty, and the screen is off */
    tiles_write(&the_end_tiles, 0, the_end_art, THE_END_TILES);
    put_maps();
    picture.wide = true;
    picture.tall = true;
    picture.mode = 1;
    picture.main = SHOW_1 | SHOW_2 | SHOW_SPRITES;
    picture.layer[LAYER_1] = (Layer){
        .tiles = &the_end_tiles, .map = &letters_map, .scroll_x = 0xB6, .scroll_y = LETTERS_DOWN
    };
    picture.layer[LAYER_2] = (Layer){ .tiles = &the_end_tiles, .map = &picture_map, .scroll_x = 0xB2 };
    picture.sprite_tiles = &the_end_tiles;
    memcpy(&picture.colours[0], the_end_colours, THE_END_COLOURS * sizeof(u16));
    memcpy(&picture.colours[THE_END_COLOURS], the_end_colours, THE_END_COLOURS * sizeof(u16));
    fade_show(PICTURE_COLOURS, 0, PICTURE_FADE);
    fade_show(STAR_COLOURS, 0, STAR_FADE);
    put_box();
    wave_wait = 1;
    wave_turn = 0;
}

/* The rest of what is to be done begins in the next frame. */
static Flow go_on(FlowStep *step, u16 at)
{
    step->at = at;
    return flow_wait();
}

/* Whether a button was pressed that is not held since before. */
static bool leaves(Buttons *held_before)
{
    Buttons held = pad_held(0), pressed = held & (Buttons)~*held_before;

    *held_before = held;
    return (pressed & (BUTTON_A | BUTTON_B | BUTTON_START)) != 0;
}

/* Whose work of each frame rests while the screen is shown. */
static const FrameWork *callers_work;
STATE_LINK(callers_work);

/*
 * @routine E5:F400 EndingTheEnd
 * WHAT IT DOES: The last screen of the game. On a black screen the words THE END rise into a box in the middle at the
 * song's first mark; at its second a picture comes up inside the letters; the ending's song runs out; some twenty
 * seconds later song 1 is heard and stars come up, flying out from the middle. They have flown since the start, but in
 * black. The original stays there until the game is left; here a button, a touch or half a minute ends it, once the
 * song is over, and the picture goes out.
 * HOW: Song 1 is asked for twice, in silence and 1200 frames later at full volume. The song now playing is forgotten in
 * between, so that the second request does not count as the song that is playing already.
 */
Flow EndingTheEnd(void)
{
    static const FrameWork work = { .run = the_end_frame, .frames_late = 0 };
    enum {
        START, SHOW, FIRST_MARK, LETTERS_RISE, SECOND_MARK, PICTURE_COMES, SONG_ENDS, SILENCE, STARS_COME, STARS,
        GOES_OUT
    };
    enum { SONG_AFTER = 1, SILENCE_FRAMES = 1200, STARS_FRAMES = 1800, FRAMES_A_LINE = 2, FRAMES_A_STEP = 4 };
    struct { u16 left; Buttons held; } *k;      /* frames of the step; the buttons of the frame before */
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        put_picture();
        ending_stars_begin();
        callers_work = system_frame_work(&work);
        return go_on(step, SHOW);
    case SHOW:
        picture.off = false;
        picture.brightness = 15;
        step->at = FIRST_MARK;
        // fall through
    case FIRST_MARK:
        EndingStarsRenew();
        if (SoundSongMark() == 0) {
            return flow_wait();
        }
        k->left = 2 * FRAMES_A_LINE;
        return go_on(step, LETTERS_RISE);
    case LETTERS_RISE:                  /* the stars that leave the screen are not renewed here */
        if (--k->left != 0) {
            return flow_wait();
        }
        if (++picture.layer[LAYER_1].scroll_y != LETTERS_IN_PLACE) {
            k->left = FRAMES_A_LINE;
            return flow_wait();
        }
        return go_on(step, SECOND_MARK);
    case SECOND_MARK:
        EndingStarsRenew();
        if (SoundSongMark() != 2) {
            return flow_wait();
        }
        return go_on(step, PICTURE_COMES);
    case PICTURE_COMES:
        EndingStarsRenew();
        fade_show(PICTURE_COLOURS, ++k->left, PICTURE_FADE);
        return k->left != PICTURE_FADE ? flow_wait() : go_on(step, SONG_ENDS);
    case SONG_ENDS:
        EndingStarsRenew();
        if (SoundSongVoices() != 0) {
            return flow_wait();
        }
        SoundRequest(SOUND_SONG, SONG_AFTER, 0, 0);
        SoundForgetPlayingSong();
        k->left = SILENCE_FRAMES;
        k->held = BUTTONS_ALL;
        return go_on(step, SILENCE);
    case SILENCE:
        EndingStarsRenew();
        if (leaves(&k->held)) {
            k->left = 0;
            return go_on(step, GOES_OUT);
        }
        if (--k->left != 0) {
            return flow_wait();
        }
        SoundRequest(SOUND_SONG, SONG_AFTER, SOUND_FULL, 0);
        return go_on(step, STARS_COME);
    case STARS_COME:
        EndingStarsRenew();
        fade_show(STAR_COLOURS, ++k->left, STAR_FADE);
        if (k->left != STAR_FADE) {
            return flow_wait();
        }
        k->left = STARS_FRAMES;
        return go_on(step, STARS);
    case STARS:
        EndingStarsRenew();
        if (!leaves(&k->held) && --k->left != 0) {
            return flow_wait();
        }
        k->left = 0;
        return go_on(step, GOES_OUT);
    default:                            /* GOES_OUT */
        EndingStarsRenew();
        if (++k->left % FRAMES_A_STEP != 0) {
            return flow_wait();
        }
        if (--picture.brightness != 0) {
            return flow_wait();
        }
        picture.off = true;
        system_frame_work(callers_work);
        return flow_done();
    }
}
