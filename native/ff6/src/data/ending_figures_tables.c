/* ending_figures_tables.c: the sections of ending_figures_tables.h. */
#include "data/ending_figures_tables.h"

MenuPictures ending_figures_pictures;
const EndingCreditLine *ending_credit_lines;
const EndingCreditCard *ending_credit_cards;
const u8 (*ending_full_name_across)[FULL_NAME_WORDS];
const EndingSwayer (*ending_swayers)[SWAYERS];
const u8 *ending_swayer_angles;
const EndingFlyerLeg *ending_flyer_legs;
const s8 *ending_hop_steps;
const u16 (*ending_figures_colours)[16];

void data_bind_ending_figures(void)
{
    menu_pictures_bind(&ending_figures_pictures, "ending_figures_pictures", ENDING_FIGURES_LISTS);
    DATA_BIND(ending_credit_lines, "ending_credit_lines", 0);
    DATA_BIND(ending_credit_cards, "ending_credit_cards", CREDIT_CARDS);
    DATA_BIND(ending_full_name_across, "ending_full_name_across", CAST_MEMBERS);
    DATA_BIND(ending_swayers, "ending_swayers", SWAYER_SETS);
    DATA_BIND(ending_swayer_angles, "ending_swayer_angles", SWAYERS);
    DATA_BIND(ending_flyer_legs, "ending_flyer_legs", FLYER_LEGS);
    DATA_BIND(ending_hop_steps, "ending_hop_steps", HOP_STEPS);
    DATA_BIND(ending_figures_colours, "ending_figures_colours", ENDING_FIGURES_COLOURS);
}
