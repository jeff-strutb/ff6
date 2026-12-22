/*
 * ending_credits.c: which card of the ending's credits comes when.
 *
 * A scene's task watches ending_scene_frame and brings each card in at its moment. A card is a list of lines, each with
 * its words' picture and its place.
 */
#include "menu/ending_figures.h"

#include "data/ending_figures_tables.h"

enum { CARD_FRAMES = 420, LONG_CARD_FRAMES = 480 };     /* from one card to the next */

/*
 * @routine C3:DA03 EndingCardProducer
 * @routine C3:DA0E EndingCardDirector
 * @routine C3:DA19 EndingCardMainProgrammer
 * @routine C3:DA24 EndingCardGraphicDirectorFirst
 * @routine C3:DA2F EndingCardGraphicDirectorSecond
 * @routine C3:DA3A EndingCardMusic
 * @routine C3:DA45 EndingCardImageDesign
 * @routine C3:DA50 EndingCardBattlePlanner
 * @routine C3:DA5B EndingCardFieldPlanner
 * @routine C3:DA66 EndingCardEventPlanner
 * @routine C3:DA71 EndingCardEffectProgrammer
 * @routine C3:DA7C EndingCardBattleProgrammer
 * @routine C3:DA87 EndingCardSoundProgrammer
 * @routine C3:DA92 EndingCardEffectDesigner
 * @routine C3:DA9D EndingCardFieldDesignerFirst
 * @routine C3:DAA8 EndingCardFieldDesignerSecond
 * @routine C3:DAB3 EndingCardFieldDesignerThird
 * @routine C3:DABE EndingCardMonsterDesigner
 * @routine C3:DAC9 EndingCardObjectDesigner
 * @routine C3:DAD4 EndingCardSoundEngineer
 * @routine C3:DADF EndingCardSoundEffectFirst
 * @routine C3:DAEA EndingCardSoundEffectSecond
 * @routine C3:DAF5 EndingCardRemakePlanner
 * @routine C3:DB00 EndingCardSystemEngineerFirst
 * @routine C3:DB0B EndingCardSystemEngineerSecond
 * @routine C3:DB16 EndingCardExecutiveProducer
 * @routine C3:DB21 EndingCardTestCoordinator
 * @routine C3:DB2C EndingCardThanksFirst
 * @routine C3:DB37 EndingCardThanksSecond
 * @routine C3:DB42 EndingCardThanksThird
 * @routine C3:DB4D EndingCardThanksFourth
 * @routine C3:DB58 EndingCardThanksFifth
 * @routine C3:DB63 EndingCardThanksSixth
 * @routine C3:DB6E EndingCardLastFirst
 * @routine C3:DB79 EndingCardLastSecond
 * @routine C3:DB84 EndingCardLastThird
 * @routine C3:DB8F EndingCardLastFourth
 * @routine C3:DB9A EndingWordsLastGroup
 * WHAT IT DOES: Brings in the card of a scene whose moment this is, if there is one: the first at frame `begins`, the
 * others `every` frames apart.
 */
static bool show_cards(unsigned first, unsigned count, unsigned begins, unsigned every)
{
    for (unsigned i = 0; i < count; i++) {
        if (ending_scene_frame == begins + i * every) {
            const EndingCreditCard *card = &ending_credit_cards[first + i];

            EndingWordsShowGroup(&ending_credit_lines[card->first], card->count);
        }
    }
    return true;
}

/*
 * @routine C3:D7B9 EndingCreditsProducer
 * WHAT IT DOES: The task that brings in the one card of the producer's scene.
 */
bool EndingCreditsProducer(MenuTask *task)
{
    (void)task;
    return show_cards(CARDS_PRODUCER, CARDS_DIRECTOR - CARDS_PRODUCER, 60, 0);
}

/*
 * @routine C3:D7CB EndingCreditsDirector
 * WHAT IT DOES: The task that brings in the cards of the director's scene.
 */
bool EndingCreditsDirector(MenuTask *task)
{
    (void)task;
    return show_cards(CARDS_DIRECTOR, CARDS_PLANNERS - CARDS_DIRECTOR, 10, CARD_FRAMES);
}

/*
 * @routine C3:D819 EndingCreditsPlanners
 * WHAT IT DOES: The task that brings in the cards of the planners' scene.
 */
bool EndingCreditsPlanners(MenuTask *task)
{
    (void)task;
    return show_cards(CARDS_PLANNERS, CARDS_DESIGNERS - CARDS_PLANNERS, 10, CARD_FRAMES);
}

/*
 * @routine C3:D849 EndingCreditsDesigners
 * WHAT IT DOES: The task that brings in the cards of the designers' scene.
 */
bool EndingCreditsDesigners(MenuTask *task)
{
    (void)task;
    return show_cards(CARDS_DESIGNERS, CARDS_ENGINEERS - CARDS_DESIGNERS, 10, CARD_FRAMES);
}

/*
 * @routine C3:D897 EndingCreditsEngineers
 * WHAT IT DOES: The task that brings in the cards of the engineers' scene.
 */
bool EndingCreditsEngineers(MenuTask *task)
{
    (void)task;
    return show_cards(CARDS_ENGINEERS, CARDS_THANKS - CARDS_ENGINEERS, 10, CARD_FRAMES);
}

/*
 * @routine C3:D8E5 EndingCreditsThanks
 * WHAT IT DOES: The task that brings in the cards of the scene with the thanks.
 */
bool EndingCreditsThanks(MenuTask *task)
{
    (void)task;
    return show_cards(CARDS_THANKS, CARDS_LAST_NAMES - CARDS_THANKS, 240, LONG_CARD_FRAMES);
}

/*
 * @routine C3:D933 EndingCreditsLastNames
 * WHAT IT DOES: The task that brings in the cards of the scene with the last names. The US version has one card more,
 * and less time for each.
 */
bool EndingCreditsLastNames(MenuTask *task)
{
    (void)task;
    return show_cards(CARDS_LAST_NAMES, CREDIT_CARDS - CARDS_LAST_NAMES, VER(60, 240),
                      VER(CARD_FRAMES, LONG_CARD_FRAMES));
}
