/* saved_games.c: saved games: writing, reading and checking the three places, and setting the present game aside. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "menu/menu_core.h"
#include "system/language.h"
#include "system/older_game.h"

/* A saved game is a file of its own: `game` as it stands, and in front of it what tells a good one. FILE_VERSION goes
   up when Game changes. */
enum { FIRST_FILE_VERSION = 1, FILE_VERSION = 3, COMMON_VERSION = 1 };
typedef struct SavedGame {
    u32 version, size;                  /* FILE_VERSION, and that of Game */
    u32 check;                          /* of the bytes of `game` */
    Game game;
} SavedGame;

/* What is kept beside them. */
typedef struct SavedCommon {
    u32 version;
    u8 written;                         /* 1 once a game has been saved */
    u8 random_start, last_place;
    u8 check;                           /* the three before it, xored, and turned over */
} SavedCommon;

static const char *const game_files[SAVED_GAMES] = { "game1.sav", "game2.sav", "game3.sav" };
static const char common_file[] = "common.sav";

u8 saved_last_place;
static bool any_written;
static bool files_read;                 /* the files are read once in a run; from then on these are what they hold */
static SavedGame saved[SAVED_GAMES];
static bool good[SAVED_GAMES];
static Game aside;

/*
 * @routine C3:19D1 MenuSumGame
 * WHAT IT DOES: Makes one number of a game's bytes, that tells a good saved game from a bad one.
 */
static u32 MenuSumGame(const void *of, size_t size)
{
    enum { PRIME = 16777619 };
    const u8 *bytes = of;
    u32 sum = 2166136261u;

    for (size_t i = 0; i < size; i++) {
        sum = (sum ^ bytes[i]) * PRIME;
    }
    return sum;
}

/*
 * @routine C3:19EB MenuCheckGameSum
 * WHAT IT DOES: Tells whether a file just read is a good saved game. An older one's game is then as they are now.
 */
static bool MenuCheckGameSum(SavedGame *file, int bytes_read)
{
    return bytes_read >= (int)offsetof(SavedGame, game) && file->size <= sizeof file->game
        && bytes_read == (int)(offsetof(SavedGame, game) + file->size)
        && file->check == MenuSumGame(&file->game, file->size)
        && (file->version == FILE_VERSION ? file->size == sizeof file->game
            : file->version >= FIRST_FILE_VERSION && file->version < FILE_VERSION
                && older_game(&file->game, file->size));
}

static u8 common_check(const SavedCommon *common)
{
    return (u8)~(common->written ^ common->random_start ^ common->last_place);
}

/* The original's Sprint Shoes are not in this game (tools/convert/left_out.py). A game saved while they still were may
   have them in the bag or on somebody. */
void game_without_shoes(Game *of)
{
    enum { ITEM_SPRINT_SHOES = 0xE6 };

    for (unsigned place = 0; place < BAG_PLACES; place++) {
        if (of->bag_items[place] == ITEM_SPRINT_SHOES) {
            of->bag_items[place] = NOTHING;
            of->bag_counts[place] = 0;
        }
    }
    for (unsigned n = 0; n < CHARACTERS; n++) {
        for (unsigned place = 0; place < GEAR_PLACES; place++) {
            if (of->characters[n].gear[place] == ITEM_SPRINT_SHOES) {
                of->characters[n].gear[place] = NOTHING;
            }
        }
    }
}

static void read_files(void)
{
    SavedCommon common;

    if (files_read) {
        return;
    }
    files_read = true;
    memset(saved, 0, sizeof saved);
    for (unsigned i = 0; i < SAVED_GAMES; i++) {
        int bytes_read = nshvc_save_read(game_files[i], &saved[i], sizeof saved[i]);

        good[i] = MenuCheckGameSum(&saved[i], bytes_read);
        any_written = any_written || good[i];
        game_without_shoes(&saved[i].game);
    }
    if (nshvc_save_read(common_file, &common, sizeof common) == (int)sizeof common && common.version == COMMON_VERSION
        && common.last_place <= SAVED_GAMES && common.check == common_check(&common)) {
        any_written = any_written || common.written != 0;
        saved_random_start = common.random_start;
        saved_last_place = common.last_place;
    }
}

void saved_games_read_again(void)
{
    files_read = false;
    any_written = false;
    read_files();
}

static void write_file(const char *name, const void *data, u32 size)
{
    if (nshvc_save_write(name, data, size) != 0) {
        fprintf(stderr, "saves: %s could not be written\n", name);
    }
}

static void write_common(void)
{
    SavedCommon common = {
        .version = COMMON_VERSION, .written = any_written, .random_start = saved_random_start,
        .last_place = saved_last_place
    };

    common.check = common_check(&common);
    write_file(common_file, &common, sizeof common);
}

bool saved_games_any(void)
{
    read_files();
    return any_written;
}

void saved_random_start_keep(void)
{
    u8 start = saved_random_start;

    read_files();
    saved_random_start = start;
    write_common();
}

/* With the names in the present language. */
const Game *saved_game(u8 place)
{
    read_files();
    if (place < 1 || place > SAVED_GAMES || !good[place - 1]) {
        return NULL;
    }
    language_names_fit(&saved[place - 1].game);
    return &saved[place - 1].game;
}

/* A game over the present one, but for the clock and the event timers, which go on as they are. */
static void take_game(const Game *from)
{
    Game now = game;

    game = *from;
    language_names_fit(&game);
    game.hours = now.hours;
    game.minutes = now.minutes;
    game.seconds = now.seconds;
    game.frames = now.frames;
    memcpy(game.timers, now.timers, sizeof game.timers);
}

/*
 * @routine C3:1566 MenuReadGame
 * WHAT IT DOES: Copies one saved game over the present one, if it is a good one.
 */
bool MenuReadGame(u8 place)
{
    const Game *from = saved_game(place);

    if (from == NULL) {
        return false;
    }
    take_game(from);
    return true;
}

/*
 * @routine C3:1595 MenuTimersFromSave
 * WHAT IT DOES: Sets the event timers as they were when the game was saved.
 */
void MenuTimersFromSave(u8 place)
{
    const Game *from = saved_game(place);

    if (from != NULL) {
        memcpy(game.timers, from->timers, sizeof game.timers);
    }
}

void menu_clock_from_save(u8 place)
{
    const Game *from = saved_game(place);

    if (from != NULL) {
        game.hours = from->hours;
        game.minutes = from->minutes;
        game.seconds = from->seconds;
        game.frames = 0;
    }
}

/*
 * @routine C3:14FE MenuReloadLastSave
 * WHAT IT DOES: Brings back the game that was last saved or loaded, for going on after a defeat. The play time goes on
 * as it is.
 */
void MenuReloadLastSave(void)
{
    enum { FOUND = 0x00, NO_GAME = 0xFF };

    if (MenuReadGame(last_saved_place)) {
        MenuTimersFromSave(last_saved_place);
        menu_request.answer = FOUND;
    } else {
        menu_request.answer = NO_GAME;
    }
}

/*
 * @routine C3:151F MenuSaveGame
 * @routine C3:151D MenuSaveGameMasked
 * @routine C3:1586 MenuTimersToSave
 * @routine C3:7083 MenuMarkSaveMemory
 * WHAT IT DOES: Saves the game in one of the three places, with its clock and its event timers.
 */
void MenuSaveGame(u8 place)
{
    SavedGame *file;

    read_files();
    if (place < 1 || place > SAVED_GAMES) {
        return;
    }
    saved_last_place = place;
    save_cursor_place = place;
    file = &saved[place - 1];
    memset(file, 0, sizeof *file);
    file->version = FILE_VERSION;
    file->size = sizeof file->game;
    memcpy(&file->game, &game, sizeof game);
    file->check = MenuSumGame(&file->game, sizeof file->game);
    good[place - 1] = true;
    any_written = true;
    write_file(game_files[place - 1], file, sizeof *file);
    write_common();
}

/*
 * @routine C3:18AC MenuSetGameAside
 * WHAT IT DOES: Puts the present game aside while the saved ones are looked at.
 */
void MenuSetGameAside(void)
{
    aside = game;
}

/*
 * @routine C3:18C1 MenuTakeGameBack
 * WHAT IT DOES: Puts the game that was set aside back in its place.
 */
void MenuTakeGameBack(void)
{
    take_game(&aside);
}
