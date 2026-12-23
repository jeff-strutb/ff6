/* quick_save.c: the quick save: its file, and bringing it back (quick_save.h). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "field/field_quick.h"
#include "menu/menu.h"
#include "nshvc/nshvc.h"
#include "sound/sound_state.h"
#include "system/language.h"
#include "system/older_game.h"
#include "system/print.h"
#include "system/quick_save.h"
#include "system/state.h"
#include "system/system.h"
#include "video/picture.h"
#include "world/world_quick.h"

/* What any build can read. FILE_VERSION goes up when anything in it changes. The first one had a place in every file, and
   no state. In a file of an earlier build the game may be of an older form, and the record as much shorter. */
enum { FIRST_VERSION = 1, FILE_VERSION = 2 };
typedef struct QuickSave {
    u32 version, size;                  /* FILE_VERSION, and that of this record */
    u32 check;                          /* of all the bytes behind it */
    QuickPlace place;
    u8 last_saved_place;                /* the saved game that a defeat goes back to */
    Game game;
    FieldQuickPlace field;              /* on a map */
    WorldQuickPlace world;              /* on the world */
} QuickSave;
enum { WITHOUT_GAME = sizeof(QuickSave) - sizeof(Game) };
_Static_assert(_Alignof(QuickSave) == _Alignof(Game), "nothing but that has moved");

/* And behind it the state, which only the build that made it can: first its own bytes, then the sound's. */
typedef struct StateHead {
    u32 program, data;                  /* the prints of the build and of its data */
    u32 state_bytes, sound_bytes;       /* no bytes of sound: it was not known */
    u32 print;                          /* of all the bytes behind it */
} StateHead;
typedef struct FileHead { QuickSave quick; StateHead state; } FileHead;
enum { STATE_AT = (sizeof(FileHead) + 15) / 16 * 16 };

static const char quick_file[] = "quick.sav";

QuickPlace quick_place;
static FileHead head;                   /* of the file that is there */
static bool there;                      /* and it is good */
static bool same_build;                 /* it has a state, which this build can load */
static bool wanted;                     /* its place is to be loaded as the game starts */
static u32 program, game_data;          /* this run's prints */

static u32 sum_of(const QuickSave *save)
{
    enum { PRIME = 16777619 };
    const u8 *bytes = (const u8 *)save;
    u32 sum = 2166136261u;

    for (size_t i = offsetof(QuickSave, check) + sizeof save->check; i < save->size; i++) {
        sum = (sum ^ bytes[i]) * PRIME;
    }
    return sum;
}

/* A shorter record as it is now, with what is behind `game` further back; false when its game is of no known form. */
static bool make_room(QuickSave *quick)
{
    u8 *after = (u8 *)(&quick->game + 1), behind[WITHOUT_GAME];
    size_t behind_size = sizeof *quick - offsetof(QuickSave, game) - sizeof quick->game;
    size_t game_bytes = quick->size - WITHOUT_GAME;

    memcpy(behind, (u8 *)&quick->game + game_bytes, behind_size);
    if (!older_game(&quick->game, game_bytes)) {
        return false;
    }
    memcpy(after, behind, behind_size);
    quick->size = sizeof *quick;
    return true;
}

/* The file of an earlier build may end with the record. */
static void read_head(void)
{
    QuickSave *quick = &head.quick;
    int bytes;

    memset(&head, 0, sizeof head);
    same_build = false;
    bytes = nshvc_save_read(quick_file, &head, sizeof head);
    there = bytes >= (int)(WITHOUT_GAME + FIRST_GAME_BYTES) && quick->version >= FIRST_VERSION
        && quick->version <= FILE_VERSION && quick->size >= WITHOUT_GAME + FIRST_GAME_BYTES
        && quick->size <= sizeof *quick && bytes >= (int)quick->size && quick->check == sum_of(quick);
    if (there && quick->size < sizeof *quick) {
        there = make_room(quick);
        return;
    }
    same_build = there && bytes == (int)sizeof head && head.state.state_bytes != 0 && head.state.program == program
        && head.state.data == game_data;
}

void quick_save_start(void)
{
    program = program_print();
    game_data = data_print();
    read_head();
}

const Game *quick_save_game(void)
{
    return there ? &head.quick.game : NULL;
}

/* ---- making it ---- */

/* The record. What is noted of the place goes into `game` as well, as before the main menu. The game itself goes on
   without it. */
static void note_game(QuickSave *quick)
{
    Game now = game;

    quick->version = FILE_VERSION;
    quick->size = sizeof *quick;
    quick->last_saved_place = last_saved_place;
    if (quick_place == QUICK_ON_MAP && FieldQuickAllowed()) {
        quick->place = QUICK_ON_MAP;
        FieldQuickNote(&quick->field);
    } else if (quick_place == QUICK_ON_WORLD && WorldQuickAllowed()) {
        quick->place = QUICK_ON_WORLD;
        WorldQuickNote(&quick->world);
    }
    quick->game = game;
    game = now;
    quick->check = sum_of(quick);
}

/* All of a new file; gives back how many bytes it has, 0 if it cannot be made. */
static size_t make_file(u8 *file)
{
    FileHead made;
    size_t state = state_copy_size(), sound = sound_state_size();
    u8 *at = file + STATE_AT;

    memset(&made, 0, sizeof made);
    if (!state_copy(at)) {
        return 0;
    }
    if (!sound_state_copy(at + state)) {
        fprintf(stderr, "quick save: made without the sound\n");
        sound = 0;
    }
    note_game(&made.quick);
    made.state = (StateHead){
        .program = program, .data = game_data, .state_bytes = (u32)state, .sound_bytes = (u32)sound,
        .print = print_of(at, state + sound)
    };
    memcpy(file, &made, sizeof made);
    return STATE_AT + state + sound;
}

/* What stands in the file afterwards is looked at, as that is what will be loaded. One that could not be written leaves
   the older one as it was. */
bool quick_save_make(void)
{
    u8 *file = calloc(1, STATE_AT + state_copy_size() + sound_state_size());
    size_t bytes = file != NULL ? make_file(file) : 0;
    bool written = bytes != 0 && nshvc_save_write(quick_file, file, (u32)bytes) == 0;

    if (written) {
        read_head();
        written = there && memcmp(&head, file, sizeof head) == 0;
    }
    if (!written) {
        fprintf(stderr, "quick save: %s could not be written\n", quick_file);
    }
    free(file);
    return written;
}

/* ---- loading it ---- */

bool quick_save_can_load(void)
{
    return there && (same_build || head.quick.place != QUICK_NOWHERE);
}

/* The state in the place of the one there is. The saved games are not of it: they stay as they are now. The game is in
   the language it was in when the state was made, until it changes (language.h). */
static bool take_state(u8 *state, u8 *sound)
{
    if (sound != NULL && !sound_state_unpack(sound)) {
        return false;
    }
    if (!state_take(state, head.state.state_bytes)) {
        return false;
    }
    data_language(language_japanese);
    picture_came_back();
    saved_games_read_again();
    sound_state_take(sound);
    return true;
}

static bool load_state(void)
{
    size_t state = head.state.state_bytes, sound = head.state.sound_bytes, bytes = STATE_AT + state + sound;
    u8 *file;
    bool taken;

    if (sound != 0 && sound != sound_state_size()) {
        return false;
    }
    file = malloc(bytes);
    taken = file != NULL && nshvc_save_read(quick_file, file, (u32)bytes) == (int)bytes
        && memcmp(file, &head, sizeof head) == 0 && print_of(file + STATE_AT, state + sound) == head.state.print
        && take_state(file + STATE_AT, sound != 0 ? file + STATE_AT + state : NULL);
    free(file);
    return taken;
}

/* When the state is not good after all, the place still is. */
bool quick_save_load(void)
{
    if (same_build && load_state()) {
        return true;
    }
    if (!there || head.quick.place == QUICK_NOWHERE) {
        return false;
    }
    wanted = true;
    system_restart();
    return true;
}

bool quick_save_return(void)
{
    const QuickSave *quick = &head.quick;

    if (!wanted) {
        return false;
    }
    wanted = false;
    game = quick->game;
    game_without_shoes(&game);
    language_names_fit(&game);
    last_saved_place = quick->last_saved_place;
    menu_game_came_back();
    if (quick->place == QUICK_ON_MAP) {
        FieldQuickReturn(&quick->field);
    } else {
        FieldQuickReturnToWorld();
        WorldQuickReturn(&quick->world);
    }
    return true;
}
