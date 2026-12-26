/*
 * movie_draw.c: the movie in the window, as large as it fits there, dot for dot as it is on the disc.
 *
 * The movies are twice as wide as high. The disc's frames are 4:3, so they have black rows above and below the picture.
 * Those are not drawn: a wide window has the picture at its full width.
 */
#include "movie/movie.h"
#include "nshvc/nshvc.h"

enum { PICTURE_TOP = 40, PICTURE_HEIGHT = 160 };        /* the frame's rows with the picture */
/* The ending's last page is a line of text alone, below the picture. It begins when all is black, and has as many
   rows, further down. */
enum { TEXT_PAGE = 3061, TEXT_PAGE_TOP = MOVIE_HEIGHT - PICTURE_HEIGHT };

void movie_follow(void)
{
    if (!movie_shows()) {
        movie_sound_off();
        return;
    }
    movie_stream_to(movie_shown.movie, movie_shown.at);
    movie_sound_at(movie_shown.at, movie_shown.faded != 0);
}

/* The picture of the frame that is due, as an image. Before the first, and where the file has none, it is what was
   there before. */
static nshvc_image image_now(void)
{
    static nshvc_image image;
    static u32 texels[MOVIE_WIDTH * MOVIE_HEIGHT];
    static u8 sent_movie;               /* what the image has */
    static u32 sent_number;
    u32 number = movie_frame_due(), size;
    const u8 *data;
    bool is_new = image.id == 0 || movie_shown.movie != sent_movie || number < sent_number;

    if (is_new) {
        if (image.id == 0) {
            image = nshvc_image_create(MOVIE_WIDTH, PICTURE_HEIGHT, NSHVC_IMAGE_RGBA);
        }
        for (u32 n = 0; n < COUNT(texels); n++) {
            texels[n] = 0xFF000000u;
        }
        sent_movie = movie_shown.movie;
        sent_number = 0;
    }
    movie_stream_to(movie_shown.movie, movie_shown.at);
    data = number != sent_number ? movie_stream_frame(number, &size) : NULL;
    if (data != NULL) {
        movie_frame_unpack(data, size, texels);
        sent_number = number;
    }
    if (is_new || data != NULL) {
        u32 top = movie_shown.movie == MOVIE_ENDING && number >= TEXT_PAGE ? TEXT_PAGE_TOP : PICTURE_TOP;

        nshvc_image_write(image, texels + top * MOVIE_WIDTH);
    }
    return image;
}

/* Without a window the picture is the movie's own dots. */
void movie_draw(void)
{
    static nshvc_draw_list list;
    nshvc_display window = nshvc_display_info();
    nshvc_screen screen = { .width = MOVIE_WIDTH, .height = PICTURE_HEIGHT };
    s32 width = MOVIE_WIDTH, height = PICTURE_HEIGHT, wide, high;
    nshvc_rect place;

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
    nshvc_screen_set(&screen);
    nshvc_draw_list_clear(list, (u32)width, (u32)height);
    nshvc_draw_image(list, image_now(), &place, NULL);
    nshvc_picture_lists(&list, 1, (u32)movie_shown.faded * 255 / FADE_UPDATES << 24);      /* black over it */
}
