/* The ending's credits: which card comes when, and the lines each card is made of. */
#include "ff6.h"

/*
 * When a scene opens, its headings and names are made into sprite pictures in work RAM, from lists in bank C2
 * of a text and a place for its picture. The scene's task then watches the scene's frame count at $CF and
 * brings each card in at its moment. A card is a list of lines, four bytes each: the picture and the line's
 * place, across and down.
 */
enum { CREDITS_BANK = 0xC2, LINE_BYTES = 4 };

/*
 * @routine C3:D7B9 EndingCreditsProducer
 * WHAT IT DOES: The task that brings in the one card of the producer's scene.
 * HOW: The card comes at frame $3C of the scene.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingCreditsProducer(void)
{
    if (rd16(ending_scene_frame) == 0x003C) {
        EndingCardProducer();
    }
    return true;
}

/*
 * @routine C3:D7CB EndingCreditsDirector
 * WHAT IT DOES: The task that brings in the cards of the director's scene.
 * HOW: The frame count is read once and compared with each card's moment, one every $1A4 frames from $A on.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingCreditsDirector(void)
{
    switch (rd16(ending_scene_frame)) {
    case 0x000A:
        EndingCardDirector();
        break;
    case 0x01AE:
        EndingCardMainProgrammer();
        break;
    case 0x0352:
        EndingCardGraphicDirectorFirst();
        break;
    case 0x04F6:
        EndingCardGraphicDirectorSecond();
        break;
    case 0x069A:
        EndingCardMusic();
        break;
    case 0x083E:
        EndingCardImageDesign();
        break;
    case 0x09E2:
        EndingCardBattlePlanner();
        break;
    default:
        break;
    }
    return true;
}

/*
 * @routine C3:D819 EndingCreditsPlanners
 * WHAT IT DOES: The task that brings in the cards of the field planners' scene.
 * HOW: The frame count is read once and compared with each card's moment, one every $1A4 frames from $A on.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingCreditsPlanners(void)
{
    switch (rd16(ending_scene_frame)) {
    case 0x000A:
        EndingCardFieldPlanner();
        break;
    case 0x01AE:
        EndingCardEventPlanner();
        break;
    case 0x0352:
        EndingCardEffectProgrammer();
        break;
    case 0x04F6:
        EndingCardBattleProgrammer();
        break;
    default:
        break;
    }
    return true;
}

/*
 * @routine C3:D849 EndingCreditsDesigners
 * WHAT IT DOES: The task that brings in the cards of the designers' scene.
 * HOW: The frame count is read once and compared with each card's moment, one every $1A4 frames from $A on.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingCreditsDesigners(void)
{
    switch (rd16(ending_scene_frame)) {
    case 0x000A:
        EndingCardSoundProgrammer();
        break;
    case 0x01AE:
        EndingCardEffectDesigner();
        break;
    case 0x0352:
        EndingCardFieldDesignerFirst();
        break;
    case 0x04F6:
        EndingCardFieldDesignerSecond();
        break;
    case 0x069A:
        EndingCardFieldDesignerThird();
        break;
    case 0x083E:
        EndingCardMonsterDesigner();
        break;
    case 0x09E2:
        EndingCardObjectDesigner();
        break;
    default:
        break;
    }
    return true;
}

/*
 * @routine C3:D897 EndingCreditsEngineers
 * WHAT IT DOES: The task that brings in the cards of the engineers' scene.
 * HOW: The frame count is read once and compared with each card's moment, one every $1A4 frames from $A on.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingCreditsEngineers(void)
{
    switch (rd16(ending_scene_frame)) {
    case 0x000A:
        EndingCardSoundEngineer();
        break;
    case 0x01AE:
        EndingCardSoundEffectFirst();
        break;
    case 0x0352:
        EndingCardSoundEffectSecond();
        break;
    case 0x04F6:
        EndingCardRemakePlanner();
        break;
    case 0x069A:
        EndingCardSystemEngineerFirst();
        break;
    case 0x083E:
        EndingCardSystemEngineerSecond();
        break;
    case 0x09E2:
        EndingCardExecutiveProducer();
        break;
    default:
        break;
    }
    return true;
}

/*
 * @routine C3:D8E5 EndingCreditsThanks
 * WHAT IT DOES: The task that brings in the cards of the scene of the test coordinators and special thanks.
 * HOW: The frame count is read once and compared with each card's moment, one every $1E0 frames from $F0
 * on.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingCreditsThanks(void)
{
    switch (rd16(ending_scene_frame)) {
    case 0x00F0:
        EndingCardTestCoordinator();
        break;
    case 0x02D0:
        EndingCardThanksFirst();
        break;
    case 0x04B0:
        EndingCardThanksSecond();
        break;
    case 0x0690:
        EndingCardThanksThird();
        break;
    case 0x0870:
        EndingCardThanksFourth();
        break;
    case 0x0A50:
        EndingCardThanksFifth();
        break;
    case 0x0C30:
        EndingCardThanksSixth();
        break;
    default:
        break;
    }
    return true;
}

/*
 * @routine C3:D933 EndingCreditsLastNames
 * WHAT IT DOES: The task that brings in the cards of the last names' scene.
 * HOW: The frame count is read once and compared with each card's moment: five cards $1A4 frames apart in
 * the US version, four $1E0 apart in the Japanese one, which has no third card.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingCreditsLastNames(void)
{
    switch (rd16(ending_scene_frame)) {
    case VER(0x003C, 0x00F0):
        EndingCardLastFirst();
        break;
    case VER(0x01E0, 0x02D0):
        EndingCardLastSecond();
        break;
#if !JP
    case 0x0384:
        EndingCardLastThird();
        break;
#endif
    case VER(0x0528, 0x04B0):
        EndingCardLastFourth();
        break;
    case VER(0x06CC, 0x0690):
        EndingWordsLastGroup();
        break;
    default:
        break;
    }
    return true;
}

/* Each scene makes the pictures of its headings, in large letters, and of its names, in small ones. */

/*
 * @routine C3:D96D EndingTextsProducer
 * WHAT IT DOES: Makes the pictures of the headings and names of the producer's scene.
 * HOW: Two lists from ROM: the large letters, then the small ones.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingTextsProducer(void)
{
    EndingLargeTexts(CREDITS_BANK, VER(0x9DC0, 0x9DA4), 1 * LINE_BYTES);
    EndingSmallTexts(CREDITS_BANK, VER(0x9C44, 0x9C30), 2 * LINE_BYTES);
}

/*
 * @routine C3:D983 EndingTextsDirector
 * WHAT IT DOES: Makes the pictures of the headings and names of the director's scene.
 * HOW: Two lists from ROM: the large letters, then the small ones.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingTextsDirector(void)
{
    EndingLargeTexts(CREDITS_BANK, VER(0x9DC4, 0x9DA8), 10 * LINE_BYTES);
    EndingSmallTexts(CREDITS_BANK, VER(0x9C4C, 0x9C38), 24 * LINE_BYTES);
}

/*
 * @routine C3:D999 EndingTextsPlanners
 * WHAT IT DOES: Makes the pictures of the headings and names of the field planners' scene.
 * HOW: Two lists from ROM: the large letters, then the small ones.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingTextsPlanners(void)
{
    EndingLargeTexts(CREDITS_BANK, VER(0x9DEC, 0x9DD0), 6 * LINE_BYTES);
    EndingSmallTexts(CREDITS_BANK, VER(0x9CAC, 0x9C98), 16 * LINE_BYTES);
}

/*
 * @routine C3:D9AF EndingTextsDesigners
 * WHAT IT DOES: Makes the pictures of the headings and names of the designers' scene.
 * HOW: Two lists from ROM: the large letters, then the small ones.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingTextsDesigners(void)
{
    EndingLargeTexts(CREDITS_BANK, VER(0x9E04, 0x9DE8), 8 * LINE_BYTES);
    EndingSmallTexts(CREDITS_BANK, VER(0x9CEC, 0x9CD8), 25 * LINE_BYTES);
}

/*
 * @routine C3:D9C5 EndingTextsEngineers
 * WHAT IT DOES: Makes the pictures of the headings and names of the engineers' scene.
 * HOW: Two lists from ROM: the large letters, then the small ones.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingTextsEngineers(void)
{
    EndingLargeTexts(CREDITS_BANK, VER(0x9E24, 0x9E08), VER(9, 8) * LINE_BYTES);
    EndingSmallTexts(CREDITS_BANK, VER(0x9D50, 0x9D3C), VER(28, 26) * LINE_BYTES);
}

/*
 * @routine C3:D9DB EndingTextsThanks
 * WHAT IT DOES: Makes the pictures of the names of the scene of the test coordinators and special thanks.
 * HOW: One list from ROM, all in large letters.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingTextsThanks(void)
{
    EndingLargeTexts(CREDITS_BANK, VER(0x9E48, 0x9E28), VER(57, 58) * LINE_BYTES);
}

/*
 * @routine C3:D9E6 EndingTextsLastNames
 * WHAT IT DOES: Makes the pictures of the names of the last names' scene.
 * HOW: One list from ROM, all in large letters.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingTextsLastNames(void)
{
    EndingLargeTexts(CREDITS_BANK, VER(0x9F2C, 0x9F10), VER(27, 26) * LINE_BYTES);
}

static void set_text_list(u8 bank, u16 list, u16 length)
{
    wr16(menu_list_first_row, list);
    wr8(menu_step_after_status, bank);
    wr16(menu_hand_column, length);
}

/*
 * @routine C3:D9F1 EndingLargeTexts
 * WHAT IT DOES: Makes the sprite pictures of a list of texts in large letters.
 * HOW: Keeps the list's address at $4A and its length at $4D and goes on to the maker.
 * WAITS: no.
 * Entry: A is the bank, X the address of the list, Y its length in bytes. Exit: nothing.
 */
void EndingLargeTexts(u8 a, u16 x, u16 y)
{
    set_text_list(a, x, y);
    EndingWordsBuildSmall();
}

/*
 * @routine C3:D9FA EndingSmallTexts
 * WHAT IT DOES: Makes the sprite pictures of a list of texts in small letters.
 * HOW: Keeps the list's address at $4A and its length at $4D and goes on to the maker.
 * WAITS: no.
 * Entry: A is the bank, X the address of the list, Y its length in bytes. Exit: nothing.
 */
void EndingSmallTexts(u8 a, u16 x, u16 y)
{
    set_text_list(a, x, y);
    EndingWordsBuildLarge();
}

/* One routine for each card, all alike: they hand the card's list of lines and its length on. */

/*
 * @routine C3:DA03 EndingCardProducer
 * WHAT IT DOES: Brings in the card of the producer.
 * HOW: A list of 3 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardProducer(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9894, 0x988C), 3 * LINE_BYTES);
}

/*
 * @routine C3:DA0E EndingCardDirector
 * WHAT IT DOES: Brings in the card of the director.
 * HOW: A list of 5 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardDirector(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x98A0, 0x9898), 5 * LINE_BYTES);
}

/*
 * @routine C3:DA19 EndingCardMainProgrammer
 * WHAT IT DOES: Brings in the card of the main programmers.
 * HOW: A list of 6 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardMainProgrammer(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x98B4, 0x98AC), 6 * LINE_BYTES);
}

/*
 * @routine C3:DA24 EndingCardGraphicDirectorFirst
 * WHAT IT DOES: Brings in the card of the graphic directors, first part.
 * HOW: A list of 6 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardGraphicDirectorFirst(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x98CC, 0x98C4), 6 * LINE_BYTES);
}

/*
 * @routine C3:DA2F EndingCardGraphicDirectorSecond
 * WHAT IT DOES: Brings in the card of the graphic directors, second part.
 * HOW: A list of 6 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardGraphicDirectorSecond(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x98E4, 0x98DC), 6 * LINE_BYTES);
}

/*
 * @routine C3:DA3A EndingCardMusic
 * WHAT IT DOES: Brings in the card of the music.
 * HOW: A list of 3 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardMusic(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x98FC, 0x98F4), 3 * LINE_BYTES);
}

/*
 * @routine C3:DA45 EndingCardImageDesign
 * WHAT IT DOES: Brings in the card of the image design.
 * HOW: A list of 4 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardImageDesign(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9908, 0x9900), 4 * LINE_BYTES);
}

/*
 * @routine C3:DA50 EndingCardBattlePlanner
 * WHAT IT DOES: Brings in the card of the battle planners.
 * HOW: A list of 6 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardBattlePlanner(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9918, 0x9910), 6 * LINE_BYTES);
}

/*
 * @routine C3:DA5B EndingCardFieldPlanner
 * WHAT IT DOES: Brings in the card of the field planners.
 * HOW: A list of 8 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardFieldPlanner(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9930, 0x9928), 8 * LINE_BYTES);
}

/*
 * @routine C3:DA66 EndingCardEventPlanner
 * WHAT IT DOES: Brings in the card of the event planners.
 * HOW: A list of 6 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardEventPlanner(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9950, 0x9948), 6 * LINE_BYTES);
}

/*
 * @routine C3:DA71 EndingCardEffectProgrammer
 * WHAT IT DOES: Brings in the card of the effect programmers.
 * HOW: A list of 6 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardEffectProgrammer(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9968, 0x9960), 6 * LINE_BYTES);
}

/*
 * @routine C3:DA7C EndingCardBattleProgrammer
 * WHAT IT DOES: Brings in the card of the battle programmers.
 * HOW: A list of 4 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardBattleProgrammer(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9980, 0x9978), 4 * LINE_BYTES);
}

/*
 * @routine C3:DA87 EndingCardSoundProgrammer
 * WHAT IT DOES: Brings in the card of the sound programmer.
 * HOW: A list of 4 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardSoundProgrammer(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9990, 0x9988), 4 * LINE_BYTES);
}

/*
 * @routine C3:DA92 EndingCardEffectDesigner
 * WHAT IT DOES: Brings in the card of the effect graphic designers.
 * HOW: A list of 5 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardEffectDesigner(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x99A0, 0x9998), 5 * LINE_BYTES);
}

/*
 * @routine C3:DA9D EndingCardFieldDesignerFirst
 * WHAT IT DOES: Brings in the card of the field graphic designers, first part.
 * HOW: A list of 9 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardFieldDesignerFirst(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x99B4, 0x99AC), 9 * LINE_BYTES);
}

/*
 * @routine C3:DAA8 EndingCardFieldDesignerSecond
 * WHAT IT DOES: Brings in the card of the field graphic designers, second part.
 * HOW: A list of 9 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardFieldDesignerSecond(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x99D8, 0x99D0), 9 * LINE_BYTES);
}

/*
 * @routine C3:DAB3 EndingCardFieldDesignerThird
 * WHAT IT DOES: Brings in the card of the field graphic designers, third part.
 * HOW: A list of 9 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardFieldDesignerThird(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x99FC, 0x99F4), 9 * LINE_BYTES);
}

/*
 * @routine C3:DABE EndingCardMonsterDesigner
 * WHAT IT DOES: Brings in the card of the monster graphic designers.
 * HOW: A list of 5 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardMonsterDesigner(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9A20, 0x9A18), 5 * LINE_BYTES);
}

/*
 * @routine C3:DAC9 EndingCardObjectDesigner
 * WHAT IT DOES: Brings in the card of the object graphic designers.
 * HOW: A list of 5 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardObjectDesigner(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9A34, 0x9A2C), 5 * LINE_BYTES);
}

/*
 * @routine C3:DAD4 EndingCardSoundEngineer
 * WHAT IT DOES: Brings in the card of the sound engineer.
 * HOW: A list of 4 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardSoundEngineer(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9A48, 0x9A40), 4 * LINE_BYTES);
}

/*
 * @routine C3:DADF EndingCardSoundEffectFirst
 * WHAT IT DOES: Brings in the card of the sound effects, first part.
 * HOW: A list of 6 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardSoundEffectFirst(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9A58, 0x9A50), 6 * LINE_BYTES);
}

/*
 * @routine C3:DAEA EndingCardSoundEffectSecond
 * WHAT IT DOES: Brings in the card of the sound effects, second part.
 * HOW: A list of 6 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardSoundEffectSecond(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9A70, 0x9A68), 6 * LINE_BYTES);
}

/*
 * @routine C3:DAF5 EndingCardRemakePlanner
 * WHAT IT DOES: Brings in the card of the remake planners and, in the US version, the translator.
 * HOW: A list from ROM, 9 lines in the US version, 6 in the Japanese one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardRemakePlanner(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9A88, 0x9A80), VER(9, 6) * LINE_BYTES);
}

/*
 * @routine C3:DB00 EndingCardSystemEngineerFirst
 * WHAT IT DOES: Brings in the card of the system engineers, first part.
 * HOW: A list of 6 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardSystemEngineerFirst(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9AAC, 0x9A98), 6 * LINE_BYTES);
}

/*
 * @routine C3:DB0B EndingCardSystemEngineerSecond
 * WHAT IT DOES: Brings in the card of the system engineers, second part.
 * HOW: A list of 6 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardSystemEngineerSecond(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9AC4, 0x9AB0), 6 * LINE_BYTES);
}

/*
 * @routine C3:DB16 EndingCardExecutiveProducer
 * WHAT IT DOES: Brings in the card of the executive producers.
 * HOW: A list of 6 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardExecutiveProducer(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9ADC, 0x9AC8), 6 * LINE_BYTES);
}

/*
 * @routine C3:DB21 EndingCardTestCoordinator
 * WHAT IT DOES: Brings in the card of the test coordinators.
 * HOW: A list of 10 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardTestCoordinator(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9AF4, 0x9AE0), 10 * LINE_BYTES);
}

/*
 * @routine C3:DB2C EndingCardThanksFirst
 * WHAT IT DOES: Brings in the card of the special thanks, first part.
 * HOW: A list of 10 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardThanksFirst(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9B1C, 0x9B08), 10 * LINE_BYTES);
}

/*
 * @routine C3:DB37 EndingCardThanksSecond
 * WHAT IT DOES: Brings in the card of the special thanks, second part.
 * HOW: A list of 9 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardThanksSecond(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9B44, 0x9B30), 9 * LINE_BYTES);
}

/*
 * @routine C3:DB42 EndingCardThanksThird
 * WHAT IT DOES: Brings in the card of the special thanks, third part.
 * HOW: A list of 8 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardThanksThird(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9B68, 0x9B54), 8 * LINE_BYTES);
}

/*
 * @routine C3:DB4D EndingCardThanksFourth
 * WHAT IT DOES: Brings in the card of the special thanks, fourth part.
 * HOW: A list of 6 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardThanksFourth(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9B88, 0x9B74), 6 * LINE_BYTES);
}

/*
 * @routine C3:DB58 EndingCardThanksFifth
 * WHAT IT DOES: Brings in the card of the special thanks, fifth part.
 * HOW: A list of 5 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardThanksFifth(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9BA0, 0x9B8C), 5 * LINE_BYTES);
}

/*
 * @routine C3:DB63 EndingCardThanksSixth
 * WHAT IT DOES: Brings in the card of the special thanks, sixth part.
 * HOW: A list from ROM, 9 lines in the US version, 10 in the Japanese one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardThanksSixth(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9BB4, 0x9BA0), VER(9, 10) * LINE_BYTES);
}

/*
 * @routine C3:DB6E EndingCardLastFirst
 * WHAT IT DOES: Brings in the card of the last names, first part.
 * HOW: A list of 6 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardLastFirst(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9BD8, 0x9BC8), 6 * LINE_BYTES);
}

/*
 * @routine C3:DB79 EndingCardLastSecond
 * WHAT IT DOES: Brings in the card of the last names, second part.
 * HOW: A list of 6 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardLastSecond(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9BF0, 0x9BE0), 6 * LINE_BYTES);
}

#if !JP
/*
 * @routine C3:DB84 EndingCardLastThird
 * WHAT IT DOES: Brings in the card of the last names, third part, which only the US version has.
 * HOW: A list of 5 lines from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardLastThird(void)
{
    EndingWordsShowGroup(CREDITS_BANK, 0x9C08, 5 * LINE_BYTES);
}
#endif

/*
 * @routine C3:DB8F EndingCardLastFourth
 * WHAT IT DOES: Brings in the card of the last names, the last part but one.
 * HOW: A list from ROM, 5 lines in the US version, 7 in the Japanese one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCardLastFourth(void)
{
    EndingWordsShowGroup(CREDITS_BANK, VER(0x9C1C, 0x9BF8), VER(5, 7) * LINE_BYTES);
}
