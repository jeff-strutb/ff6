/*
 * ending_figures_tables.h: the ending's words, cards of credits, figures and
 * names, and how its sprites sway and fly; made by
 * tools/convert/ending_figures.py.
 */
#ifndef FF6_ENDING_FIGURES_TABLES_H
#define FF6_ENDING_FIGURES_TABLES_H

#include "data/data.h"
#include "menu/menu.h"

/* ---- pictures ---- */

enum { CAST_MEMBERS = 14, FULL_NAME_WORDS = 2 };        /* by Character.number: Terra first, Umaro last */
enum { SWAYERS = 6, SWAYER_SETS = 3 };
enum { SMALL_FIGURES = 4 };
#define CREDIT_WORDS VER(213, 210)

extern MenuPictures ending_figures_pictures;            /* its lists: */
enum {
    LIST_UMARO, LIST_SETZER_FIGURES, LIST_GAU, LIST_SHADOW, LIST_GOGO,
    LIST_TERRA,                         /* Relm's three figures too */
    LIST_MOG,
    LIST_SMALL_STANDS, LIST_SMALL_HOPS, LIST_SMALL_WALKS,
    LIST_SMALL_RESTS,                   /* for each of the small figures of Umaro's scene, when it has arrived */
    LIST_CYAN_FIGURE = LIST_SMALL_RESTS + SMALL_FIGURES,
    LIST_EDGAR_FIGURE,
    LIST_TITLE, LIST_WORD_AS,
    LIST_PUFF, LIST_ARC, LIST_FLYER, LIST_PAIR_LEFT, LIST_PAIR_RIGHT,
    LIST_SWAYERS,                       /* set by set */
    LIST_FULL_NAMES = LIST_SWAYERS + SWAYER_SETS * SWAYERS,     /* two words for each cast member */
    LIST_WORDS = LIST_FULL_NAMES + CAST_MEMBERS * FULL_NAME_WORDS,      /* CREDIT_WORDS: the credits' */
};
#define ENDING_FIGURES_LISTS (LIST_WORDS + CREDIT_WORDS)

/* ---- the credits ---- */

/* A line of a card: its words and their place. */
typedef struct EndingCreditLine { u16 list; u8 x, y; } EndingCreditLine;
_Static_assert(sizeof(EndingCreditLine) == 4, "EndingCreditLine");
extern const EndingCreditLine *ending_credit_lines;

/* The cards, scene by scene. */
enum {
    CARDS_PRODUCER = 0,
    CARDS_DIRECTOR = CARDS_PRODUCER + 1,
    CARDS_PLANNERS = CARDS_DIRECTOR + 7,
    CARDS_DESIGNERS = CARDS_PLANNERS + 4,
    CARDS_ENGINEERS = CARDS_DESIGNERS + 7,
    CARDS_THANKS = CARDS_ENGINEERS + 7,
    CARDS_LAST_NAMES = CARDS_THANKS + 7
};
#define CREDIT_CARDS (CARDS_LAST_NAMES + VER(5, 4))
typedef struct EndingCreditCard { u16 first, count; } EndingCreditCard;         /* lines */
_Static_assert(sizeof(EndingCreditCard) == 4, "EndingCreditCard");
extern const EndingCreditCard *ending_credit_cards;

/* ---- names ---- */

extern const u8 (*ending_full_name_across)[FULL_NAME_WORDS];    /* by cast member */

/* ---- how sprites move ---- */

typedef struct EndingSwayer { u8 middle, y; } EndingSwayer;     /* across, the middle of the sway */
_Static_assert(sizeof(EndingSwayer) == 2, "EndingSwayer");
extern const EndingSwayer (*ending_swayers)[SWAYERS];           /* by set */
extern const u8 *ending_swayer_angles;  /* SWAYERS: where in its turn each begins */

enum { FLYER_LEGS = 7 };
typedef struct EndingFlyerLeg { s16 across, down; u16 frames; } EndingFlyerLeg; /* 1/256 dots a frame */
_Static_assert(sizeof(EndingFlyerLeg) == 6, "EndingFlyerLeg");
extern const EndingFlyerLeg *ending_flyer_legs;

enum { HOP_STEPS = 16 };
extern const s8 *ending_hop_steps;      /* dots down in each frame of a small figure's hop */

/* ---- colours: sixteen each ---- */

/* The credits' letters come up in the first two, in other scenes in the next two. */
enum {
    COLOURS_CREDIT_NAMES, COLOURS_CREDIT_HEADINGS,
    COLOURS_CREDIT_NAMES_OTHER, COLOURS_CREDIT_HEADINGS_OTHER,
    COLOURS_FLIGHT_128, COLOURS_FLIGHT_144, COLOURS_FLIGHT_160, COLOURS_FLIGHT_176, /* by their place in the picture */
    COLOURS_FLIGHT_224, COLOURS_FLIGHT_240,
    COLOURS_GOGO, COLOURS_SETZER,
    ENDING_FIGURES_COLOURS
};
extern const u16 (*ending_figures_colours)[16];

#endif
