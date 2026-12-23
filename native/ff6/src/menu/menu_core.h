/*
 * menu_core.h: what opens a menu, runs its frames and loads its pictures; the
 * members' portraits and figures; the small letters; the windows' look; what
 * changes from line to line; the hand on some screens; the saved games.
 * What every part of the area uses is in menu/menu.h.
 */
#ifndef FF6_MENU_CORE_H
#define FF6_MENU_CORE_H

#include "input/touch_game.h"
#include "menu/menu.h"

/* ==== opening and running (menu_run.c, menu_vblank.c, menu_variables.c, button_layout.c) ==== */

Flow MenuOpen(void);            /* menu_request's; behind the main menu the one it asks for, and then the main menu */
void MenuVblankInterrupt(void); /* the menus' and the ending's frame work: menu_wait_frames, menu_blank_count, the event
                                   timers, the clock, ending_scene_frame (ending_figures) */
void MenuPadsSetup(void);       /* MenuDoorButtonsSetup */
void MenuPadsRead(void);        /* `buttons` from the first pad, with repeats */
void MenuPadsReadPlain(void);           /* the same without repeats */
void MenuPadsReadMember(u8 member);     /* from the pad of who steers a party member, with repeats */
void MenuPadsOwnLayout(void);           /* the buttons do what the player has set, */
void MenuPadsUsualLayout(void);         /* or what they usually do */
void MenuVariablesClear(void);  /* menu.h's variables to their first values; MenuClearVariables (menu_party) calls it */
void MenuPartyListClear(void);  /* nobody in menu_party */

void MenuFollowLanguage(void);          /* menu_language.c: the screen opens anew if the language is to be the other */

/* ==== a finger on a menu (menu_touch.c) ==== */

TouchGame MenuTouchGame(void);          /* what the touch controls are to show */
void MenuTouchOpen(bool open);          /* a menu, not the ending */
void MenuTouchRead(void);               /* once a frame, behind the buttons */
void MenuTouchHandMoves(void);          /* the hand may be led to another of the places MenuTouchLead is given next */
void MenuTouchLead(const HandPlace *places);            /* menu_hand's column and row to where the finger is */
bool MenuTouchHandMoved(void);          /* so it was, in this frame */
bool MenuTouchLine(s16 *line);          /* the line on which the hand is wanted now, if it is */

MenuTouched MenuTouchValue(void);      /* beside the hand */

/* A list that scrolls says that it is there, and is told how many rows to go: 1, -1 or 0. */
void MenuTouchInList(void);
int MenuTouchListRows(void);
void MenuTouchListEnds(void);           /* it cannot go so far */
/* The mark beside it: its column, the line it begins at, and its way to the list's end. */
void MenuTouchMark(s16 column, s16 begins, s16 way);

/* The steps that open a screen (menu_screens_open.c) and the one that goes through the bag (list_pages.c). */
void MenuStepMainOpen(void);
void MenuStepItemOpen(void);
void MenuStepItemReopen(void);
void MenuStepItem(void);
void MenuStepSkillsOpen(void);
void MenuStepEquipOpen(void);
void MenuStepEquipSlotsOpen(void);
void MenuStepRemoveSlotsOpen(void);
void MenuStepEquipBestOpen(void);
void MenuStepEquipEmptyOpen(void);
void MenuStepPartyGearOpen(void);
void MenuStepStatusOpen(void);
void MenuStepConfigOpen(void);
void MenuStepSaveOpen(void);
void MenuStepSaveAskOpen(void);
void MenuStepLoadOpen(void);
void MenuStepLoadAskOpen(void);

/* Pieces of these that other screens use. */
void MenuDescriptionReady(void);        /* the line that tells what something does: empty, and its task started */
void MenuPartyReady(void);              /* lists the party, loads its portraits and their colours, and shows the hand */
void MenuItemListReady(void);           /* screen off, scrolls at 0, menu_list and the hand set up for the bag */
void MenuItemListTasks(void);           /* the bag's lines, hand and mark; menu_step becomes STEP_FADE_IN */
void MenuItemChoicesBegin(void);        /* the hand to Use, Arrange, Rare: STEP_BAG_OPTIONS */
void MenuStatusCommandCursor(void);     /* the status screen: a hand on the commands if they are Gogo's */

/* ==== the hand on some screens (hand_layouts.c) ==== */

/* Layout sets the hand to its first place, Move moves and places it, Place places it. */
void MenuGogoHandLayout(void);          /* Gogo's four commands on the status screen */
void MenuGogoHandMove(void);
void MenuGogoHandPlace(void);
void MenuConfigHandLayout(void);        /* the settings, first page */
void MenuConfigHandMove(void);
void MenuConfigHandPlace(void);
void MenuConfigTwoHandLayout(void);     /* second page */
void MenuConfigTwoHandMove(void);
void MenuConfigTwoHandPlace(void);
void MenuArrangeHandLayout(void);       /* the members, and as the fifth the heading, where commands are arranged */
void MenuArrangeHandMove(void);
void MenuArrangeHandPlace(void);
void MenuArrangeCommandHandLayout(void);        /* the four commands, in a cross, of member menu_number_kept */
void MenuArrangeCommandHandMove(void);  /* up is command 0, left 1, right 2, down 3 */
void MenuArrangeCommandHandPlace(void);
void MenuPadHandLayout(void);           /* who has which pad */
void MenuPadHandMove(void);
void MenuPadHandPlace(void);
void MenuButtonsHandLayout(void);       /* what the buttons do */
void MenuButtonsHandMove(void);
void MenuButtonsHandPlace(void);

/* ==== portraits and figures (menu_portraits.c, portrait_tiles.c, character_graphics.c) ==== */

/* A member's portrait stands in the tiles and the palette of its place in menu_party: SPRITES_PORTRAITS and
   COLOURS_PORTRAITS, a step for each. An imp has the imp's; character 1 always has his own. */
u8 menu_portrait_of(const Character *character);        /* its number in `portraits` */
void MenuSendPortraits(void);           /* all four members' tiles */
void MenuPartyPortraitColours(void);    /* and colours */
void MenuAskMemberPortrait(u8 member);  /* one member's tiles anew */
void MenuGroupAskPortrait(u8 character);        /* a character's tiles in the first place; empty ones for NOTHING */
void MenuGroupPortraitColours(u8 character);    /* his colours there; character 0's for NOTHING */
void MenuNamePortraitTiles(void);       /* menu_member's in the first place, by his looks alone */
void MenuNamePortraitColours(void);

/* The portraits' tasks: MenuPortraitTask's states. */
enum { PORTRAIT_BEGINS, PORTRAIT_STANDS, PORTRAIT_GOES_BACK, PORTRAIT_GOES_FRONT, PORTRAIT_SLIDES };
extern MenuTask *menu_portrait_tasks[MENU_MEMBERS];     /* $60 */
MenuTask *MenuPortraitStart(u8 member);         /* MenuPortraitFirst, Second, Third, Fourth */
void MenuPortraitPicture(MenuTask *task, u8 member);    /* the picture of his slot's tiles */
void MenuPortraitRowPlace(MenuTask *task, u8 member);   /* across, by his row or menu_shows.one_column */

extern MenuPictures menu_core_pictures;         /* its lists: */
enum {
    PICTURES_HAND, PICTURES_HAND_BLINKING,
    PICTURES_ARROWS,                    /* 4: beside a list, by which ways it can go: 1 up, 2 down */
    PICTURES_PORTRAITS = PICTURES_ARROWS + 4,           /* 4, by slot */
    PICTURES_PAGE_MARK = PICTURES_PORTRAITS + 4,        /* 2 */
    PICTURE_LISTS = PICTURES_PAGE_MARK + 2
};

/* The mark at the left of the pages about an item (page_mark.c). menu_items' item_details.c sets it. */
typedef enum MenuPageMark { PAGE_MARK_FIRST, PAGE_MARK_SECOND, PAGE_MARK_GOES } MenuPageMark;
extern MenuPageMark menu_page_mark;     /* $9B on those pages: 0, 1, 0xFF */
MenuTaskRoutine MenuPageMarkTask;

/* ==== tiles and colours (menu_tiles_load.c) ==== */

void MenuLoadColosseumMatch(void);      /* all of the screen that shows who fights */
void MenuLoadSecondSpriteColours(void);
void MenuLoadHandColours(void);
void MenuLoadFigureColours(void);
void MenuWindowColoursFromRom(void);    /* the eight designs' colours in the settings to their first ones */

/* ==== the windows' look (window_design.c) ==== */

void MenuWindowDesignSet(void);         /* tiles, colours and frame of the player's design */
void MenuWindowDesignSave(u8 place);   /* tiles and frame of saved game 1 to 3's: MenuWindowDesignSaveOne, Two, Three */
void MenuWindowColoursSave(u8 place);   /* and its colours: MenuWindowColoursSaveOne, Two, Three */

/* ==== from line to line (line_effects.c, line_table_channels.c, screen_registers.c) ==== */

typedef enum { SHADING_WHOLE, SHADING_SAVED_GAMES, SHADING_COLOSSEUM } WindowShading;
void MenuWindowShading(WindowShading arrangement);      /* layer 2 light at a window's top and dark at its bottom */
void MenuWindowMaskStart(void);         /* cuts off what runs over a list's edges */
void MenuWindowMaskStop(void);
void menu_ground_at_sides(void);        /* the player's window pattern beside the menu, in a wide picture */
void MenuStatusLineEffect(void);        /* the status screen's lines of text, closer together than tiles are */

void MenuScreenRegisters(void);         /* `picture` for the menus: mode, layers, sets, maps, windows */

/* `picture` for the ending's flat scenes: `pictures` for layers 1 and 2, `letters` for layer 3, with menu_maps and
   menu_sprites. Layer 2's and 3's maps are 32 rows high there: what is scrolled down in them goes round at 32. */
void EndingPlainSceneRegisters(TileSet *pictures, TileSet *letters);
/* And for those over the turned ground. */
typedef struct GroundScene { TileSet *ground, *backdrop, *sprites; TileMap *ground_map, *backdrop_map; } GroundScene;
void EndingGroundSceneRegisters(const GroundScene *scene);

/* The turned ground's matrix: cosine, sine, minus sine, cosine. An entry is for about one line, from the picture's top
   down, the first ones above the screen; EndingGroundTables (ending_scenes) works two of them out at a time, and these
   routines see to which line shows which. The scene gives it again whenever its numbers change: the original's tables
   are read anew in every frame. */
enum { GROUND_ENTRY_FIRST = LINES_FIRST - 1, GROUND_ENTRY_LAST = LINES_LAST + 1 };
typedef struct GroundEntry { s16 cosine, sine; } GroundEntry;
typedef struct GroundLines { GroundEntry entries[GROUND_ENTRY_LAST - GROUND_ENTRY_FIRST + 1]; } GroundLines;
static inline GroundEntry ground_entry(const GroundLines *lines, int n)
{
    return lines->entries[n - GROUND_ENTRY_FIRST];
}
void EndingGroundWholeChannels(const GroundLines *lines);
/* Above, a part of the map that is not slanted, with one cosine and sine for all of it; from line GROUND_HORIZON_LINE
   on the ground. Each has scrolls and a centre of its own. The haze that thins out over the ground comes with it. */
typedef struct GroundBand { s16 scroll_x, scroll_y, centre_x, centre_y; } GroundBand;
enum { GROUND_HORIZON_LINE = 124 };
void EndingGroundHorizonChannels(const GroundBand *above, s16 cosine, s16 sine, const GroundBand *below,
                                 const GroundLines *lines);
void EndingGroundAndSpritesOnly(void);  /* layer 1 and the sprites are all that is shown */

/* ==== a character's figures (menu_vitals.c) ==== */

/* Where a screen shows them. */
typedef struct VitalsPlaces { MenuPlace level, hp, hp_most, mp, mp_most; } VitalsPlaces;
_Static_assert(sizeof(VitalsPlaces) == 15, "VitalsPlaces");
void MenuVitals(const VitalsPlaces *places, u8 colour);         /* menu_member's; blanks for magic he has no use for */
bool menu_has_magic(const Game *in, const Character *who);      /* the same of anybody in any game */
bool MenuHasMagic(void);                /* any esper is owned, or menu_member is Gogo or knows a spell */
u16 MenuAddBoost(u16 most, MostBonus bonus);    /* the most points with what the gear gives */
u16 MenuLimitHitPoints(u16 points);     /* at most 9999 */
u16 MenuLimitMagicPoints(u16 points);   /* at most 999 */

/* ==== letters of their own width (big_letters.c, small_letters.c) ==== */

/* The cells that show their two lines; on the skills' screen of the Japanese version one. */
void MenuItemDescriptionTiles(void);
void MenuRelicDescriptionTiles(void);
void MenuShopDescriptionTiles(void);
void MenuSkillDescriptionTiles(void);
void MenuOwnedLettersSend(void);       /* the signs of the elements: four tiles each from LETTERS_3_SMALL on */
void MenuSmallName(TileSet *tiles, const u8 letters[NAME_LETTERS]);   /* the ending's cast: a name, from tile 0x10 on */
void MenuSmallNameTiles(void);          /* and its cells in layer 3's map */
void MenuSmallSwordTechNames(void);     /* the known techniques' names, from LETTERS_3_SMALL on, 18 tiles each */
void MenuSmallSwordTechTiles(void);     /* and their cells */

/* ==== saved games (saved_games.c, save_memory.c) ==== */

enum { SAVED_GAMES = 3 };
extern u8 save_cursor_place;            /* $0224: which place the hand is on when the screen opens */
extern u8 saved_last_place;             /* $307FF0: the place saved to last, kept beside the games */

const Game *saved_game(u8 place);       /* 1 to 3, to look at; NULL when there is no good one */
/* All of it over `game`, but for the clock and the event timers, which go on as they are. False, and nothing changed,
   when there is no good one. The record's sums at $91 are this answer. */
bool MenuReadGame(u8 place);
void MenuTimersFromSave(u8 place);      /* the event timers as they were saved */
void menu_clock_from_save(u8 place);    /* the clock as it was saved */
void MenuSaveGame(u8 place);            /* with clock and timers; it is the last place then. MenuSaveGameMasked too */
void MenuSetGameAside(void);            /* while saved ones are looked at */
void MenuTakeGameBack(void);            /* clock and timers go on as they are */

bool saved_games_any(void);             /* a game was saved at some time */
bool MenuCheckSaveMemory(void);         /* there are saves of this game at all */
void MenuForgetCursors(void);           /* hands_kept to its first values */
void MenuReloadLastSave(void);          /* MenuDoorReload */
void MenuStartingValues(void);          /* settings, money, steps, clock and count of saves of a new game */

/* ==== between these files ==== */

Flow MenuLoop(void);                    /* menu_run.c: from menu_step on until STEP_LEAVE */
void MenuPlayTimeFrame(void);           /* MenuDoorPlayTime */
void MenuFrameEnd(void);                /* menu_vblank.c: after a frame: lists slide, and the buttons are read */
void menu_sound_forget(void);           /* menu_sounds.c: a frame has gone by, the hand may sound again */
/* The frame's sprites (sprite_drawing.c). */
void menu_sprites_begin(void);          /* none yet */
void MenuSpriteStepFrames(MenuTask *task);      /* how long the frame its list is at stays */
void MenuSpriteDraw(const MenuTask *task);
void MenuSpritesHideRest(void);
/* What a menu loads (menu_tiles_load.c, portrait_tiles.c, character_graphics.c). */
void MenuLoadForMode(void);             /* by menu_request.which */
void MenuSendSpriteTiles(void);
void MenuSendPortrait(u8 place, u8 portrait);   /* one of `portraits` into a member's place */
void MenuLoadFigures(void);             /* the characters as they stand on the map */
void MenuLoadShopFigures(void);

#endif
