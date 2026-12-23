/* data.c: game.dat read and its sections handed out (data.h). The file's form is written by tools/convert/pack.py. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "nshvc/nshvc.h"
#include "system/print.h"

enum { NAME_BYTES = 40, FORMAT = 2 };

/* Which language a section is for. */
enum { FOR_BOTH, FOR_ENGLISH, FOR_JAPANESE };

/* The sections begin at multiples of 16 bytes, and so does malloc's memory on every 64-bit system. */
_Static_assert(sizeof(void *) == 8, "a 64-bit system");

typedef struct FileHeader { char magic[8]; u32 format, none, sections, bytes; } FileHeader;
typedef struct SectionHeader { char name[NAME_BYTES]; u32 language, element, count, at, bytes; } SectionHeader;

static u8 *file;
static u32 file_bytes;
static const FileHeader *header;
static const SectionHeader *sections;
static u32 looked_at;                  /* the section found last: the next one that is asked for is mostly the next */
static u32 language;                   /* FOR_ENGLISH or FOR_JAPANESE: whose sections are found */

static _Noreturn void give_up(const char *what, const char *name)
{
    fprintf(stderr, "game.dat: %s%s%s\nMake it from your own cartridges with tools/convert.py.\n", what,
            name[0] ? ": " : "", name);
    exit(1);
}

static void read_file(void)
{
    nshvc_asset asset = nshvc_asset_open("game.dat");
    FileHeader first;

    if (nshvc_asset_read(asset, &first, sizeof first) != sizeof first || memcmp(first.magic, "FF6DATA", 8) != 0) {
        give_up("missing, or not this game's", "");
    }
    if (first.format != FORMAT) {
        give_up("made for another version of the game", "");
    }
    file = malloc(first.bytes);
    if (file == NULL) {
        give_up("no memory", "");
    }
    file_bytes = first.bytes;
    memcpy(file, &first, sizeof first);
    if (nshvc_asset_read(asset, file + sizeof first, file_bytes - (u32)sizeof first) != file_bytes - sizeof first) {
        give_up("cut short", "");
    }
    nshvc_asset_close(asset);
    header = (const FileHeader *)file;
    sections = (const SectionHeader *)(file + sizeof *header);
}

static const SectionHeader *find(const char *name)
{
    for (u32 i = 0; i < header->sections; i++) {
        u32 n = (looked_at + i) % header->sections;

        if ((sections[n].language == FOR_BOTH || sections[n].language == language)
            && strncmp(sections[n].name, name, NAME_BYTES) == 0) {
            looked_at = n;
            return &sections[n];
        }
    }
    give_up("a section is missing", name);
}

const void *data_section(const char *name, size_t size, u32 count, u32 *found)
{
    const SectionHeader *section = find(name);

    if (section->element != size || (count != 0 && section->count != count)
        || (uint64_t)section->element * section->count != section->bytes) {
        give_up("a section is not of the form the game expects", name);
    }
    if (found != NULL) {
        *found = section->count;
    }
    return file + section->at;
}

const void *data_section_of(bool japanese, const char *name, size_t size, u32 count)
{
    u32 present = language;
    const void *section;

    language = japanese ? FOR_JAPANESE : FOR_ENGLISH;
    section = data_section(name, size, count, NULL);
    language = present;
    return section;
}

BlockSet data_blocks(const char *name, u32 count)
{
    char starts_name[NAME_BYTES + 8];
    BlockSet set;
    u32 starts;

    snprintf(starts_name, sizeof starts_name, "%s.starts", name);
    set.starts = data_section(starts_name, sizeof(u32), count == 0 ? 0 : count + 1, &starts);
    set.bytes = data_section(name, 1, 0, NULL);
    set.count = starts - 1;
    return set;
}

/* Every table that is not the same in both languages has its pointer set here; the others get the one they have. */
static void bind(void)
{
    data_bind_field_map();
    data_bind_field_objects();
    data_bind_field_events();
    data_bind_field_frame();
    data_bind_world_flight();
    data_bind_world_rides();
    data_bind_world_ground();
    data_bind_battle_rules();
    data_bind_battle_commands();
    data_bind_battle_script();
    data_bind_battle_flow();
    data_bind_btlgfx_anim_player();
    data_bind_btlgfx_anim_slots();
    data_bind_btlgfx_anim_screen();
    data_bind_btlgfx_acts();
    data_bind_btlgfx_effects();
    data_bind_btlgfx_enemies();
    data_bind_btlgfx_party();
    data_bind_btlgfx_menus();
    data_bind_btlgfx_targets();
    data_bind_btlgfx_windows();
    data_bind_ending_figures();
    data_bind_ending_scenes();
    data_bind_menu_core();
    data_bind_menu_items();
    data_bind_menu_gear();
    data_bind_menu_shops();
    data_bind_menu_party();
    data_bind_cutscene();
}

void data_language(bool in_japanese)
{
    language = in_japanese ? FOR_JAPANESE : FOR_ENGLISH;
    bind();
}

/* The sound's tables are bound once, as they are read on the audio thread. */
void data_load(bool in_japanese)
{
    read_file();
    data_language(in_japanese);
    data_bind_sound();
    data_bind_bonus();
}

u32 data_size(void)
{
    return file_bytes;
}

const u8 *data_at(u32 place)
{
    return file + place;
}

bool data_holds(const u8 *at, u32 *place)
{
    uintptr_t from_start = (uintptr_t)at - (uintptr_t)file;

    *place = (u32)from_start;
    return from_start <= file_bytes;
}

u32 data_print(void)
{
    return print_of(file, file_bytes);
}
