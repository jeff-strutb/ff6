/*
 * movie_draw.c: the movie in the window, as large as it fits there.
 *
 * The movies are twice as wide as high. The disc's frames are 4:3, so they have black rows above and below the picture.
 * Those are not drawn: a wide window has the picture at its full width.
 *
 * They are pictures of few dots, shown at six times their size and more. Restored (movie_quality.c), what the packing left
 * in a frame is taken out (movie_smooth.c), and it is drawn anew at four times its size (movie_net.c), each while the one
 * before it shows. From there the GPU makes it as large as the window, along its edges, and lays the grain of film over
 * it (shaders/movie.shade, movie_grain.c). Otherwise it is the disc's own picture, with nothing done to it.
 */
#include "movie/movie.h"
#include "nshvc/nshvc.h"

/* What shaders/movie.shade is told: how much sharper than it was, how strong the grain is (in parts of white, on the
   average, where it is strongest), how many texels of it a pixel has, and from where in it the two parts of the grain
   are taken. Last how many texels of the picture a pixel covers each way: above one it is made from all of them, not
   along the edges. The sizes of the sheet below are in the shader too. */
enum { SHARPER, GRAIN, GRAIN_STEP, GRAIN_PLACES, COVERS = GRAIN_PLACES + 4 };
static const float sharper = 0.32f, grain = 0.0058f;
/* So many texels of the grain lie across the picture, however large it is: it belongs to the film. But they are never
   smaller than a pixel. */
static const float grain_across = 2600.0f;
/* Film has another grain in every picture, and 24 of them a second, whatever is on it. */
enum { FILM_PICTURES = 24, UPDATES_A_SECOND = 60 };
/* The shader reads one image, so that has the picture, and the film's grain below it. */
enum { SHEET_WIDTH = MOVIE_NET_WIDTH, SHEET_HEIGHT = MOVIE_NET_HEIGHT + GRAIN_TILE };

typedef struct Frame {
    u32 number;                         /* 0: none */
    u8 movie;
    MovieParts parts;
} Frame;

void movie_follow(void)
{
    if (!movie_shows()) {
        movie_sound_off();
        return;
    }
    movie_stream_to(movie_shown.movie, movie_shown.at);
    movie_sound_at(movie_shown.at, movie_shown.faded != 0);
}

/* Gives a frame to the net. Without data the frame before it stays. */
static bool frame_begin(Frame *frame, u32 number)
{
    const MovieParts *parts;

    movie_net_end();                    /* it may still have the frame that was here */
    parts = movie_window_frame(movie_shown.movie, number);
    if (parts == NULL) {
        return false;
    }
    frame->parts = *parts;
    movie_net_begin(movie_shown.movie, number);
    frame->number = number;
    frame->movie = movie_shown.movie;
    return true;
}

/* Puts the frame into the image of its size, and says whether that is the large one. One that the GPU failed to draw is
   shown at the disc's size. */
static bool frame_send(const Frame *frame, nshvc_image small, nshvc_image large)
{
    static u32 texels[MOVIE_WIDTH * PICTURE_HEIGHT];
    const u32 *made = movie_net_end();

    if (made != NULL) {
        nshvc_image_write(large, made);
    } else {
        movie_join(&frame->parts, texels);
        nshvc_image_write(small, texels);
    }
    return made != NULL;
}

/* The frame's picture just as the disc has it. */
static bool frame_send_plain(u32 number, nshvc_image small)
{
    static u32 texels[MOVIE_WIDTH * MOVIE_HEIGHT];
    u32 size;
    const u8 *data = movie_stream_frame(number, &size);

    if (data == NULL) {
        return false;
    }
    movie_frame_unpack(data, size, texels);
    nshvc_image_write(small, texels + movie_picture_top(movie_shown.movie, number) * MOVIE_WIDTH);
    return true;
}

/* The picture of the frame that is due, as an image, at its own size or as the net has it. Before the first, and where
   the file has none, it is what was there before. */
static nshvc_image image_now(bool restored, bool *is_large)
{
    static nshvc_image small, large;
    static Frame next;                  /* the one in work */
    static u8 sent_movie;               /* what the image has */
    static u32 sent_number;
    static bool sent_large, was_restored;
    u32 number = movie_frame_due();

    if (was_restored != restored) {     /* chosen anew in the pause screen: the picture that stands changes too */
        was_restored = restored;
        next.number = sent_number = 0;
        sent_large = false;
    }
    if (small.id == 0) {
        small = nshvc_image_create(MOVIE_WIDTH, PICTURE_HEIGHT, NSHVC_IMAGE_RGBA);
        large = nshvc_image_create(MOVIE_NET_WIDTH, MOVIE_NET_HEIGHT, NSHVC_IMAGE_RGBA);
    }
    movie_stream_to(movie_shown.movie, movie_shown.at);
    if (movie_shown.movie != sent_movie || number < sent_number) {
        static const u32 black[MOVIE_WIDTH * PICTURE_HEIGHT];

        nshvc_image_write(small, black);
        sent_movie = movie_shown.movie;
        sent_number = 0;
        sent_large = false;
    }
    if (!restored) {
        if (number != sent_number && frame_send_plain(number, small)) {
            sent_number = number;
        }
    } else {
        if (number != sent_number
                && ((next.number == number && next.movie == movie_shown.movie) || frame_begin(&next, number))) {
            sent_large = frame_send(&next, small, large);
            sent_number = number;
        }
        if (next.number != number + 1 || next.movie != movie_shown.movie) {
            frame_begin(&next, number + 1);
        }
    }
    *is_large = sent_large;
    return sent_large ? large : small;
}

/* The sheet: the picture at four times its size, made so by the net or, where that failed, along its edges, and the grain. */
static nshvc_image sheet_of(nshvc_image image, const nshvc_material *along_edges)
{
    static const nshvc_rect picture = { 0.0f, 0.0f, MOVIE_NET_WIDTH, MOVIE_NET_HEIGHT };
    static const nshvc_rect below = { 0.0f, MOVIE_NET_HEIGHT, GRAIN_TILE, SHEET_HEIGHT };
    static nshvc_draw_list list;
    static nshvc_image sheet, film;

    if (list.id == 0) {
        static u32 texels[GRAIN_TILE * GRAIN_TILE];

        list = nshvc_draw_list_create();
        nshvc_draw_samples(list, 1);
        sheet = nshvc_image_create(SHEET_WIDTH, SHEET_HEIGHT, NSHVC_IMAGE_RGBA);
        film = nshvc_image_create(GRAIN_TILE, GRAIN_TILE, NSHVC_IMAGE_RGBA);
        movie_grain(texels);
        nshvc_image_write(film, texels);
    }
    nshvc_draw_list_clear(list, SHEET_WIDTH, SHEET_HEIGHT);
    nshvc_draw_image(list, image, &picture, along_edges);
    nshvc_draw_image(list, film, &below, NULL);
    nshvc_draw_list_to_image(list, sheet);
    return sheet;
}

/* Where the grain is taken from, by chance for each picture of the film. It stands while the movie does. */
static void grain_places(float places[4])
{
    u32 number = movie_shown.at * FILM_PICTURES / UPDATES_A_SECOND;

    for (u32 n = 0; n < 4; n++) {
        u32 v = (number * 4 + n + 1) * 2654435761u;

        v = (v ^ v >> 15) * 2246822519u;
        places[n] = (float)((v ^ v >> 13) >> 8) / 16777216.0f * GRAIN_TILE;
    }
}

/* Without a window the picture has the movie's own size. */
void movie_draw(void)
{
    static nshvc_draw_list list;
    static nshvc_material along_edges, shown;
    nshvc_display window = nshvc_display_info();
    nshvc_screen screen = { .width = MOVIE_WIDTH, .height = PICTURE_HEIGHT };
    s32 width = MOVIE_WIDTH, height = PICTURE_HEIGHT, wide, high;
    nshvc_image image;
    nshvc_rect place;
    bool restored, is_large;

    movie_quality_find();
    restored = movie_quality() == MOVIE_RESTORED;
    if (window.width > 0 && window.height > 0) {
        width = window.width;
        height = window.height;
        screen.aspect = NSHVC_ASPECT_FILL;
    }
    wide = width;
    high = width * PICTURE_HEIGHT / MOVIE_WIDTH;
    if (high > height) {
        wide = height * MOVIE_WIDTH / PICTURE_HEIGHT;
        high = height;
    }
    place.x0 = (float)((width - wide) / 2);
    place.y0 = (float)((height - high) / 2);
    place.x1 = place.x0 + (float)wide;
    place.y1 = place.y0 + (float)high;
    if (list.id == 0) {
        list = nshvc_draw_list_create();
    }
    if (restored && along_edges.shader.id == 0) {
        along_edges.shader = nshvc_shader_load("movie");
        shown = along_edges;
        shown.inputs[SHARPER] = sharper;
        shown.inputs[GRAIN] = grain;
    }
    image = image_now(restored, &is_large);
    if (restored) {
        image = sheet_of(image, is_large ? NULL : &along_edges);
        shown.inputs[GRAIN_STEP] = (float)wide > grain_across ? grain_across / (float)wide : 1.0f;
        grain_places(&shown.inputs[GRAIN_PLACES]);
        shown.inputs[COVERS] = (float)MOVIE_NET_WIDTH / (float)wide;
    }
    nshvc_screen_set(&screen);
    nshvc_draw_list_clear(list, (u32)width, (u32)height);
    nshvc_draw_image(list, image, &place, restored ? &shown : NULL);
    nshvc_picture_lists(&list, 1, (u32)movie_shown.faded * 255 / FADE_UPDATES << 24);      /* black over it */
    if (restored) {
        movie_quality_shown();
    }
}
