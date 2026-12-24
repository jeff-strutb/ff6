/* convert.c: the conversion's frame: reading the cartridge, memory, and the one file made of both versions' data
 * (src/data/data.c of the game reads it). */
#include "convert.h"
#include "parts.h"

#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_BYTES 40
#define ALIGNMENT 16
#define FORMAT 2
#define MOST_SECTIONS 1024
#define HEADER_BYTES 24
#define ENTRY_BYTES (NAME_BYTES + 20)
#define NO_LETTER 0xFF                          /* behind the names of the language that has the shorter ones */

typedef enum Language { BOTH, ENGLISH, JAPANESE } Language;     /* which one a section is for */

typedef struct Section {
    const char *name;
    const uint8_t *data;
    size_t size, element;
    Language language;
} Section;

typedef struct Sections {
    Section all[MOST_SECTIONS];
    size_t count;
} Sections;

typedef struct Memory {
    struct Memory *next;
    max_align_t data[];
} Memory;

static void (*const PARTS[])(void) = {
    convert_field_map,
    convert_field_objects,
    convert_field_events,
    convert_field_frame,
    convert_world_flight,
    convert_world_rides,
    convert_world_ground,
    convert_battle_rules,
    convert_battle_commands,
    convert_battle_script,
    convert_battle_flow,
    convert_btlgfx_anim_player,
    convert_btlgfx_anim_slots,
    convert_btlgfx_anim_screen,
    convert_btlgfx_acts,
    convert_btlgfx_effects,
    convert_btlgfx_enemies,
    convert_btlgfx_party,
    convert_btlgfx_menus,
    convert_btlgfx_targets,
    convert_btlgfx_windows,
    convert_ending_figures,
    convert_ending_scenes,
    convert_menu_core,
    convert_menu_items,
    convert_menu_gear,
    convert_menu_shops,
    convert_menu_party,
    convert_cutscene,
    convert_sound,
};

/* What the game goes by, whichever language is shown: from the US version, though the Japanese one's is not the same. */
static const char *const SHARED[] = {
    "map_entrance_scripts", "layer_movements", "map_objects", "overlay_pictures", "level_mp_gains", "event_script",
    "map_screens", "map_triggers", "attack_records", "monster_name_kinds", "script_steps", "animation_records",
    "anim_pictures", "anim_scripts", "anim_frame_starts", "anim_frame_parts", "short_colours", "animation_colours",
    "item_records",
};
/* From the Japanese version, in both languages: the only names there are, what the title has, and the art that was
 * censored for America (enemies and espers, the last battle's figures, the signs of the pubs). A map's tile sets go with
 * its art: the tiles do not have the same numbers in both. */
static const char *const SHARED_JAPANESE[] = {
    "starting_technique_names", "cutscene_palettes", "scene_pictures", "scene_picture_pieces",
    "enemy_pictures", "enemy_picture_tiles", "rival_pictures", "rival_tiles", "background_tiles", "map_graphics",
    "map_tile_sets",
};

bool g_japanese;

static Cartridges s_roms;
static bool s_into_japanese;
static Memory *s_memory;
static Sections s_versions[2];                  /* the US version's, the Japanese one's */
static Sections s_merged;
static const char *s_same[MOST_SECTIONS];       /* the names of the sections that are the same in both */
static size_t s_same_count;
static jmp_buf s_failed;
static char *s_error;
static size_t s_error_size;

void fail(const char *format, ...)
{
    va_list values;
    va_start(values, format);
    vsnprintf(s_error, s_error_size, format, values);
    va_end(values);
    longjmp(s_failed, 1);
}

/* ---- the cartridge ---- */

void read_from(bool japanese)
{
    g_japanese = japanese;
}

bool has_advance(void)
{
    return s_roms.english_advance && s_roms.japanese_advance;
}

const uint8_t *rom_at(uint32_t place, size_t size)
{
    bool advance = place < 0xC00000;
    size_t at = advance ? place : place - 0xC00000, bytes = advance ? ADVANCE_BYTES : CARTRIDGE_BYTES;
    const uint8_t *rom = advance ? g_japanese ? s_roms.japanese_advance : s_roms.english_advance
                                 : g_japanese ? s_roms.japanese : s_roms.english;
    if (!rom || at > bytes || size > bytes - at) {
        fail("not a place in the cartridge: %06X", (unsigned)place);
    }
    return rom + at;
}

uint8_t rom8(uint32_t place)
{
    return *rom_at(place, 1);
}

uint16_t rom16(uint32_t place)
{
    return word_at(rom_at(place, 2), 0);
}

uint32_t rom24(uint32_t place)
{
    const uint8_t *data = rom_at(place, 3);
    return data[0] | (uint32_t)data[1] << 8 | (uint32_t)data[2] << 16;
}

uint32_t rom32(uint32_t place)
{
    return bits_at(rom_at(place, 4), 0, 32);
}

int8_t rom8s(uint32_t place)
{
    return (int8_t)rom8(place);
}

int16_t rom16s(uint32_t place)
{
    return (int16_t)rom16(place);
}

uint32_t bits_at(const uint8_t *data, int first, int width)
{
    uint32_t value = 0;
    for (int bit = 0; bit < width; bit++) {
        int at = first + bit;
        value |= (uint32_t)(data[at / 8] >> at % 8 & 1) << bit;
    }
    return value;
}

/* ---- memory and bytes ---- */

void *memory(size_t size)
{
    Memory *block = calloc(1, sizeof *block + size);
    if (!block) {
        fail("there is not enough memory");
    }
    block->next = s_memory;
    s_memory = block;
    return block->data;
}

static void memory_free(void)
{
    while (s_memory) {
        Memory *next = s_memory->next;
        free(s_memory);
        s_memory = next;
    }
}

/* Room for so many more bytes, and where they go. */
static uint8_t *more(Bytes *bytes, size_t size)
{
    if (bytes->size + size > bytes->room) {
        size_t room = bytes->room * 2 > bytes->size + size ? bytes->room * 2 : bytes->size + size + 64;
        uint8_t *data = memory(room);
        if (bytes->size) {
            memcpy(data, bytes->data, bytes->size);
        }
        bytes->data = data;
        bytes->room = room;
    }
    bytes->size += size;
    return bytes->data + bytes->size - size;
}

void put8(Bytes *bytes, int value)
{
    *more(bytes, 1) = (uint8_t)value;
}

void put16(Bytes *bytes, int value)
{
    uint8_t *to = more(bytes, 2);
    to[0] = (uint8_t)value;
    to[1] = (uint8_t)(value >> 8);
}

void put32(Bytes *bytes, uint32_t value)
{
    uint8_t *to = more(bytes, 4);
    for (int i = 0; i < 4; i++) {
        to[i] = (uint8_t)(value >> 8 * i);
    }
}

void put(Bytes *bytes, const void *data, size_t size)
{
    if (size) {
        memcpy(more(bytes, size), data, size);
    }
}

void put_rom(Bytes *bytes, uint32_t place, size_t size)
{
    put(bytes, rom_at(place, size), size);
}

void put_zeros(Bytes *bytes, size_t size)
{
    memset(more(bytes, size), 0, size);
}

/* A packed block begins with its own packed length, which counts itself. Each byte of flags stands for eight items,
 * lowest bit first: 1 a byte as it is, 0 two bytes, a place in the last 2 KB unpacked (eleven bits) and a length of 3
 * to 34 (the top five). The window starts as zeros and is first written 34 bytes before its end. */
Bytes unpack(uint32_t place)
{
    uint8_t window[0x800] = { 0 };
    size_t length = rom16(place), at = 2, to = 0x7DE;
    const uint8_t *packed = rom_at(place, length);
    Bytes out = { 0 };

    while (at < length) {
        int flags = packed[at++];
        for (int bit = 0; bit < 8 && at < length; bit++) {
            if (flags >> bit & 1) {
                window[to] = packed[at++];
                put8(&out, window[to]);
                to = (to + 1) & 0x7FF;
                continue;
            }
            if (at + 1 >= length) {
                fail("a packed block at %06X breaks off", (unsigned)place);
            }
            int word = word_at(packed, at);
            at += 2;
            for (int i = 0; i < (word >> 11) + 3; i++) {
                window[to] = window[(word + i) & 0x7FF];
                put8(&out, window[to]);
                to = (to + 1) & 0x7FF;
            }
        }
    }
    return out;
}

Bytes unpack_from(uint32_t pointer)
{
    return unpack(rom24(pointer));
}

Bytes unpack_sized(uint32_t place, size_t size)
{
    Bytes out = unpack(place);
    if (out.size != size) {
        fail("the packed block at %06X is not of %u bytes", (unsigned)place, (unsigned)size);
    }
    return out;
}

/* ---- pictures ---- */

/* The planes come in pairs, row by row, an odd last plane on its own. */
void put_tiles(Bytes *bytes, const uint8_t *data, size_t size, int planes)
{
    if (size % (size_t)(planes * 8)) {
        fail("%u bytes are not whole tiles of %d planes", (unsigned)size, planes);
    }
    for (size_t tile = 0; tile < size; tile += (size_t)planes * 8) {
        uint8_t *to = more(bytes, 64);
        for (int row = 0; row < 8; row++) {
            int line[4] = { 0 };
            for (int plane = 0; plane < planes; plane++) {
                int pair = plane & ~1;
                bool alone = pair + 1 == planes;
                line[plane] = data[tile + (size_t)(pair * 8 + (alone ? row : row * 2 + (plane & 1)))];
            }
            for (int dot = 7; dot >= 0; dot--) {
                *to++ = (uint8_t)((line[0] >> dot & 1) | (line[1] >> dot & 1) << 1 | (line[2] >> dot & 1) << 2
                                  | (line[3] >> dot & 1) << 3);
            }
        }
    }
}

void put_rom_tiles(Bytes *bytes, uint32_t place, size_t size, int planes)
{
    put_tiles(bytes, rom_at(place, size), size, planes);
}

/* Tile, palette, priority, flipped across, flipped down. */
void put_cell(Bytes *bytes, int word)
{
    put16(bytes, word & 0x3FF);
    put8(bytes, word >> 10 & 7);
    put8(bytes, word >> 13 & 1);
    put8(bytes, word >> 14 & 1);
    put8(bytes, word >> 15 & 1);
}

void put_rom_cells(Bytes *bytes, uint32_t place, size_t count)
{
    const uint8_t *words = rom_at(place, count * 2);
    for (size_t i = 0; i < count; i++) {
        put_cell(bytes, word_at(words, i * 2));
    }
}

/* ---- numbers found again ---- */

struct FoundEntry {
    const uint8_t *key;                         /* NULL in a free place */
    size_t key_size;
    int number;
};

static size_t found_place(const Found *found, const uint8_t *key, size_t key_size)
{
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < key_size; i++) {
        hash = (hash ^ key[i]) * 16777619u;
    }
    size_t at = hash & (found->room - 1);
    while (found->entries[at].key
           && (found->entries[at].key_size != key_size || memcmp(found->entries[at].key, key, key_size) != 0)) {
        at = (at + 1) & (found->room - 1);
    }
    return at;
}

int *found(Found *found, const void *key, size_t key_size, int number_if_new)
{
    if (found->count * 2 >= found->room) {
        Found wider = { .room = found->room ? found->room * 2 : 64, .count = found->count };
        wider.entries = memory(wider.room * sizeof *wider.entries);
        for (size_t i = 0; i < found->room; i++) {
            if (found->entries[i].key) {
                wider.entries[found_place(&wider, found->entries[i].key, found->entries[i].key_size)]
                    = found->entries[i];
            }
        }
        *found = wider;
    }
    struct FoundEntry *entry = &found->entries[found_place(found, key, key_size)];
    if (!entry->key) {
        uint8_t *kept = memory(key_size + 1);
        memcpy(kept, key, key_size);
        *entry = (struct FoundEntry){ kept, key_size, number_if_new };
        found->count++;
    }
    return &entry->number;
}

int *found_number(Found *numbers, uint32_t key, int number_if_new)
{
    return found(numbers, &key, sizeof key, number_if_new);
}

/* ---- the sections ---- */

void pack(const char *name, const void *data, size_t size, size_t element)
{
    Sections *sections = &s_versions[s_into_japanese];
    if (sections->count == MOST_SECTIONS || strlen(name) >= NAME_BYTES || size % element) {
        fail("the section %s cannot be packed: %u bytes, elements of %u", name, (unsigned)size, (unsigned)element);
    }
    sections->all[sections->count++] = (Section){ name, data, size, element, BOTH };
}

void pack_bytes(const char *name, const Bytes *bytes, size_t element)
{
    pack(name, bytes->data, bytes->size, element);
}

void pack_rom(const char *name, uint32_t place, size_t count, size_t element)
{
    pack(name, rom_at(place, count * element), count * element, element);
}

void block_ends(Blocks *blocks)
{
    if (!blocks->starts.size) {
        put32(&blocks->starts, 0);
    }
    put32(&blocks->starts, (uint32_t)blocks->data.size);
}

static const char *starts_name(const char *name)
{
    char *starts = memory(NAME_BYTES * 2);
    snprintf(starts, NAME_BYTES * 2, "%s.starts", name);
    return starts;
}

void pack_blocks(const char *name, Blocks *blocks)
{
    pack_bytes(starts_name(name), &blocks->starts, 4);
    pack_bytes(name, &blocks->data, 1);
}

static size_t starts32(const uint8_t *starts, size_t number)
{
    return bits_at(starts + number * 4, 0, 32);
}

Bytes block_of(const Blocks *blocks, size_t number)
{
    const uint8_t *starts = blocks->starts.data;
    size_t start = starts32(starts, number), end = starts32(starts, number + 1);
    return (Bytes){ .data = blocks->data.data + start, .size = end - start };
}

size_t blocks_count(const Blocks *blocks)
{
    return blocks->starts.size ? blocks->starts.size / 4 - 1 : 0;
}

/* ---- the sections changed ---- */

static const Section *section_named(const Sections *sections, const char *name)
{
    for (size_t i = 0; i < sections->count; i++) {
        if (strcmp(sections->all[i].name, name) == 0) {
            return &sections->all[i];
        }
    }
    return NULL;
}

void pack_into(bool japanese)
{
    s_into_japanese = japanese;
}

static Section *section_of(const char *name)
{
    Sections *sections = &s_versions[s_into_japanese];
    for (size_t i = 0; i < sections->count; i++) {
        if (strcmp(sections->all[i].name, name) == 0) {
            return &sections->all[i];
        }
    }
    fail("there is no section of the name %s", name);
}

Bytes section(const char *name)
{
    const Section *found = section_of(name);
    Bytes out = { 0 };
    put(&out, found->data, found->size);
    return out;
}

size_t section_element(const char *name)
{
    return section_of(name)->element;
}

size_t section_count(const char *name)
{
    const Section *found = section_of(name);
    return found->size / found->element;
}

void section_change(const char *name, const Bytes *bytes)
{
    Section *found = section_of(name);
    if (bytes->size % found->element) {
        fail("%s: %u bytes are not whole elements of %u", name, (unsigned)bytes->size, (unsigned)found->element);
    }
    found->data = bytes->data;
    found->size = bytes->size;
}

void section_add(const char *name, const Bytes *bytes)
{
    Bytes all = section(name);
    put(&all, bytes->data, bytes->size);
    section_change(name, &all);
}

void section_put(const char *name, size_t number, const Bytes *bytes)
{
    Bytes all = section(name);
    size_t at = number * section_element(name);
    if (at + bytes->size > all.size) {
        fail("%s has no element %u", name, (unsigned)number);
    }
    memcpy(all.data + at, bytes->data, bytes->size);
    section_change(name, &all);
}

/* Again in elements of another size, as the last one. */
void section_widen(const char *name, const Bytes *bytes, size_t element)
{
    Sections *sections = &s_versions[s_into_japanese];
    size_t at = (size_t)(section_of(name) - sections->all);
    name = sections->all[at].name;
    memmove(&sections->all[at], &sections->all[at + 1], (sections->count - at - 1) * sizeof(Section));
    sections->count--;
    pack_bytes(name, bytes, element);
}

Blocks section_blocks(const char *name)
{
    return (Blocks){ .starts = section(starts_name(name)), .data = section(name) };
}

void section_change_blocks(const char *name, Blocks *blocks)
{
    section_change(starts_name(name), &blocks->starts);
    section_change(name, &blocks->data);
}

static bool same(const Section *one, const Section *other)
{
    return one->element == other->element && one->size == other->size
        && (one->size == 0 || memcmp(one->data, other->data, one->size) == 0);
}

void sections_same_begin(void)
{
    s_same_count = 0;
    for (size_t i = 0; i < s_versions[0].count; i++) {
        const Section *section = &s_versions[0].all[i], *other = section_named(&s_versions[1], section->name);
        if (other && same(section, other)) {
            s_same[s_same_count++] = section->name;
        }
    }
}

void sections_same_end(void)
{
    for (size_t i = 0; i < s_same_count; i++) {
        const Section *section = section_named(&s_versions[0], s_same[i]);
        pack_into(true);
        section_change(s_same[i], &(Bytes){ .data = (uint8_t *)section->data, .size = section->size });
    }
    pack_into(false);
}

/* ---- the file ---- */

static size_t aligned(size_t size)
{
    return (size + ALIGNMENT - 1) / ALIGNMENT * ALIGNMENT;
}

static void write32(uint8_t *to, size_t value)
{
    for (int i = 0; i < 4; i++) {
        to[i] = (uint8_t)(value >> 8 * i);
    }
}

static bool is_among(const char *const *names, size_t count, const char *name)
{
    for (size_t i = 0; i < count; i++) {
        if (strcmp(names[i], name) == 0) {
            return true;
        }
    }
    return false;
}

static void merge(const Section *section, Language language)
{
    if (s_merged.count == MOST_SECTIONS) {
        fail("there are too many sections");
    }
    s_merged.all[s_merged.count] = *section;
    s_merged.all[s_merged.count++].language = language;
}

/* A list of names with room in each for `element` letters. */
static Section widened(const Section *section, size_t element)
{
    size_t narrow = section->element, count = section->size / narrow, length = strlen(section->name);
    Section wide = *section;
    if (narrow == element) {
        return wide;
    }
    if (length < 6 || strcmp(section->name + length - 6, "_names") != 0) {
        fail("%s: %u and %u bytes for each", section->name, (unsigned)narrow, (unsigned)element);
    }
    uint8_t *data = memory(count * element);
    memset(data, NO_LETTER, count * element);
    for (size_t i = 0; i < count; i++) {
        memcpy(data + i * element, section->data + i * narrow, narrow);
    }
    wide.data = data;
    wide.size = count * element;
    wide.element = element;
    return wide;
}

/* One file's sections of both versions'. The game itself is one, the US version's: a section that is the same in both,
 * or that is in SHARED, is there once. Every other is there twice, for English and for Japanese. Those that only one
 * version has come with BOTH as well: nothing of the other name is there to be found instead. */
static void merge_versions(void)
{
    const Sections *english = &s_versions[0], *japanese = &s_versions[1];
    s_merged.count = 0;
    for (size_t i = 0; i < english->count; i++) {
        const Section *section = &english->all[i], *other = section_named(japanese, section->name);
        if (!other) {
            other = section;
        }
        if (is_among(SHARED_JAPANESE, COUNT(SHARED_JAPANESE), section->name)) {
            merge(other, BOTH);
        } else if (is_among(SHARED, COUNT(SHARED), section->name)
                   || same(section, other)) {
            merge(section, BOTH);
        } else {
            size_t element = section->element > other->element ? section->element : other->element;
            Section wide = widened(section, element), wide_other = widened(other, element);
            merge(&wide, ENGLISH);
            merge(&wide_other, JAPANESE);
        }
    }
    for (size_t i = 0; i < japanese->count; i++) {
        if (!section_named(english, japanese->all[i].name)) {
            merge(&japanese->all[i], BOTH);
        }
    }
}

static uint8_t *file_of_sections(size_t *size)
{
    size_t at = aligned(HEADER_BYTES + ENTRY_BYTES * s_merged.count);
    size_t whole = at;
    for (size_t i = 0; i < s_merged.count; i++) {
        whole += aligned(s_merged.all[i].size);
    }
    uint8_t *file = calloc(1, whole);
    if (!file) {
        fail("there is not enough memory");
    }
    memcpy(file, "FF6DATA", 8);
    write32(file + 8, FORMAT);
    write32(file + 16, s_merged.count);
    write32(file + 20, whole);
    for (size_t i = 0; i < s_merged.count; i++) {
        const Section *section = &s_merged.all[i];
        uint8_t *entry = file + HEADER_BYTES + ENTRY_BYTES * i;
        memcpy(entry, section->name, strlen(section->name));
        write32(entry + NAME_BYTES, section->language);
        write32(entry + NAME_BYTES + 4, section->element);
        write32(entry + NAME_BYTES + 8, section->size / section->element);
        write32(entry + NAME_BYTES + 12, at);
        write32(entry + NAME_BYTES + 16, section->size);
        if (section->size) {
            memcpy(file + at, section->data, section->size);
        }
        at += aligned(section->size);
    }
    *size = whole;
    return file;
}

uint8_t *convert_cartridges(const Cartridges *cartridges, size_t *size, ConvertProgress *progress, void *context,
                            char *error, size_t error_size)
{
    enum { VERSIONS = 2 };
    s_roms = *cartridges;
    s_error = error;
    s_error_size = error_size;
    if (setjmp(s_failed)) {
        memory_free();
        return NULL;
    }
    for (size_t version = 0; version < VERSIONS; version++) {
        read_from(version == 1);
        pack_into(version == 1);
        s_versions[version].count = 0;
        for (size_t i = 0; i < COUNT(PARTS); i++) {
            PARTS[i]();
            if (progress) {
                progress(context, (double)(version * COUNT(PARTS) + i + 1) / (VERSIONS * COUNT(PARTS)));
            }
        }
    }
    convert_bonus();
    merge_versions();
    uint8_t *file = file_of_sections(size);
    memory_free();
    return file;
}
