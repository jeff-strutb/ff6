/* convert_bonus.c: the bonus content of the game's Game Boy Advance version: the Dragon's Den and the Soul Shrine, four
 * espers, three spells, fifteen weapons and other gear, and the monsters, scripts, animations and music that belong to
 * them (the game's src/data/bonus_tables.h).
 *
 * It is read from the US cartridge with the patch that brings it there (bonus_patch.c) and goes behind what the other
 * parts have made: nothing of the original's is replaced but for the few places it leads to the new things from.
 * Without the patch every section gets the same length with empty entries, and bonus_places says that there is nothing.
 *
 * The game is one in both languages: what was the same in both before stays so. What is there for each gets the new
 * things for each: pictures behind its own, and words in Japanese (bonus_words.c), for the patch has them in English
 * alone. */
#include <string.h>

#include "bonus_parts.h"

#define BLANK 0xFF
#define DOTS 64                 /* bytes of a decoded tile */

/* How many there are of everything with the new ones. */
enum {
    MAPS = 431, LAYOUTS = 389, TITLES = 75, GRAPHICS = 83, OVERLAYS = 46, PALETTES = 58, NEW_MESSAGES = 176,
    ITEMS = 271, ATTACKS = 267, SPELLS = 57, ESPERS = 31,
    MONSTERS = 455, BATTLES = 645, COLOURS = 846,
    FRAMES = 3025, ANIMATIONS = 676, RECORDS = 417, WEAPONS = 106, SCRIPT_BYTES = 0x10000,
    SONGS = 86, SAMPLES = 73, OLD_SONGS = 85, BATTLE_SONGS = 9,
    RARE_ITEMS = 22, RARE_LETTERS = 14, RIVALS = 262, SUMMON_TILES = 19, SUMMON_COLOURS = 12,
    OLD_ITEMS = 256
};

/* Something for each of a run of numbers: `count` records of `size` bytes, as they are or by `put_one`. */
static void add_rows(const char *name, uint32_t place, uint32_t count, size_t size,
                     void (*put_one)(Bytes *out, const uint8_t *record))
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < count; n++) {
        const uint8_t *record = rom_at(place + n * (uint32_t)size, size);
        if (put_one) {
            put_one(&out, record);
        } else {
            put(&out, record, size);
        }
    }
    section_add(name, &out);
}

static void put_rows(const char *name, size_t number, uint32_t place, size_t size)
{
    Bytes out = { 0 };
    put_rom(&out, place, size);
    section_put(name, number, &out);
}

/* ---- the field ---- */

enum {
    OLD_MAPS = 415, OLD_LAYOUTS = 350, OLD_TITLES = 73, OLD_PALETTES = 48, OLD_GRAPHICS = 82, OLD_OVERLAYS = 44,
    CHANGED_GRAPHICS = 81,              /* a set that the new maps have other tiles in: with us a set of its own */
    PROPERTY_BYTES = 33, IN_RECORD_GRAPHICS = 25, IN_RECORD_PALETTE = 34,       /* places in a MapProperties */
    FIRST_CHANGED_MAP = 227, CHANGED_MAPS = 4,
    OVERLAY_PICTURE = 0xCB, COLOUR_SET = 27,                                    /* unused before */
    NEW_ITEM = 4                        /* the kind of a chest with one of the new items: contents 0 to 14 */
};
#define OLD_PROPERTIES 0xED8F00
#define PROPERTIES 0xF22996
#define LAYOUT_PLACES 0xF0076A
#define LAYOUT_DATA 0xD9D1B0
#define PALETTE_DATA 0xF2C480
#define ENTRANCE_SCRIPTS 0xD1FA00
#define EVENT_SCRIPTS 0xCA0000
#define SCRIPT_END 0xFE
#define LONG_EXITS 0xF22000
#define CHEST_STARTS 0xF26125
#define CHESTS 0xF26485
#define OBJECTS 0xFA0000
#define OBJECT_IS_VEHICLES 18           /* place in a MapObject: one that is a vehicle's part has no script there */
#define TRIGGERS 0xF20000

/* Scripts that the game starts by itself: the one that asks whether to save the game when it is over, the two landings
 * of the airship and the desert after the cactus. */
static const struct { uint32_t place; ScriptKind kind; } BEGINNINGS[] = {
    { 0x273625, FIELD }, { 0x270714, RIDE }, { 0x27071B, RIDE }, { 0x270403, WALK }
};
/* Commands of the original's scripts that lead to new ones, with how many answers they have. */
static const struct { uint32_t place; int answers; } CHANGED[] = {
    { 0x077E4, 2 }, { 0x08CE7, 2 }, { 0x14E56, 2 }, { 0x14ECC, 0 }, { 0x178CE, 2 }, { 0x178E3, 0 }, { 0x1796D, 0 },
    { 0x219E8, 0 }, { 0x22042, 0 }
};

/* The new messages, from two tables. */
static void add_messages(void)
{
    enum { SECOND_TABLE = 0xF4C };
    Blocks messages = section_blocks("dialog_messages");
    for (uint32_t number = FIRST_OWN_MESSAGE; number < FIRST_OWN_MESSAGE + NEW_MESSAGES; number++) {
        put_message(&messages.data, number < SECOND_TABLE
                    ? 0xF00000u + rom16(0xF00000 + 2 * (number - FIRST_OWN_MESSAGE))
                    : 0xF20000u + rom16(0xF26A9D + 2 * (number - SECOND_TABLE)));
        block_ends(&messages);
    }
    section_change_blocks("dialog_messages", &messages);
}

/* A place in the scripts as it is with us, with the script there if it is a new one. */
static uint32_t script_of(uint32_t place)
{
    if (place >= OWN_SCRIPTS) {
        script_follow(place, FIELD);
    }
    return script_moved(place);
}

static void write32_at(Bytes *bytes, size_t at, uint32_t value)
{
    for (int i = 0; i < 4; i++) {
        bytes->data[at + (size_t)i] = (uint8_t)(value >> 8 * i);
    }
}

/* Lists by map with more in them: what was there stays there, in the same order, and what we have changed ourselves is
 * as it is with us. */
static void lengthened(const char *starts_name, const char *name, const Bytes *starts, const Bytes *rows)
{
    Bytes old_starts = section(starts_name), old = section(name), kept = { 0 }, out = { 0 };
    size_t size = section_element(name);
    put16(&kept, 0);
    for (size_t n = 0; n + 1 < starts->size / 2; n++) {
        size_t first = word_at(starts->data, n * 2), end = word_at(starts->data, n * 2 + 2), there = 0;
        if (n + 1 < old_starts.size / 2) {
            size_t old_first = word_at(old_starts.data, n * 2);
            there = word_at(old_starts.data, n * 2 + 2) - old_first;
            put(&out, old.data + old_first * size, there * size);
        }
        if (end - first > there) {
            put(&out, rows->data + (first + there) * size, (end - first - there) * size);
        }
        put16(&kept, (int)(out.size / size));
    }
    section_change(starts_name, &kept);
    section_change(name, &out);
}

/* The offsets of each map's entries, and of the end, as numbers of entries. Gives the end's. */
static uint32_t put_starts(Bytes *starts, uint32_t offsets, uint32_t first, uint32_t size)
{
    uint32_t start = 0;
    for (uint32_t n = 0; n <= MAPS; n++) {
        uint32_t offset = rom16(offsets + n * 2);
        if (offset < first || (offset - first) % size) {
            fail("an offset lies inside an entry: %06X", (unsigned)(offsets + n * 2));
        }
        start = (offset - first) / size;
        put16(starts, (int)start);
    }
    return start;
}

static void add_layouts_and_titles(void)
{
    Blocks layouts = section_blocks("map_layouts"), titles = section_blocks("map_titles");
    for (uint32_t n = 0; n < LAYOUTS; n++) {
        uint32_t place = rom24(LAYOUT_PLACES + n * 3);
        if (n < OLD_LAYOUTS && place != rom24(0xD9CD90 + n * 3)) {
            fail("the maps are not where they were");
        } else if (n >= OLD_LAYOUTS) {
            Bytes layout = unpack(LAYOUT_DATA + place);
            put(&layouts.data, layout.data, layout.size);
            block_ends(&layouts);
        }
    }
    section_change_blocks("map_layouts", &layouts);
    for (uint32_t n = OLD_TITLES; n < TITLES; n++) {
        put_title(&titles, n);
    }
    section_change_blocks("map_titles", &titles);
}

/* A palette's number with us: those of the new maps that are not the original's come behind those. */
static int palette_of(int numbers[0x100], Bytes *palettes, int number)
{
    if (numbers[number] < 0) {
        const uint8_t *data = rom_at(PALETTE_DATA + (uint32_t)number * 256, 256);
        if (number < OLD_PALETTES && memcmp(data, palettes->data + number * 256, 256) == 0) {
            numbers[number] = number;
        } else {
            numbers[number] = (int)(palettes->size / 256);
            put(palettes, data, 256);
        }
    }
    return numbers[number];
}

static void add_properties(void)
{
    static const uint8_t MASKS[] = { 15, 31, 63, 127 };
    Bytes palettes = section("map_palettes"), records = section("map_property_records");
    size_t size = section_element("map_property_records");
    int numbers[0x100];
    if (memcmp(rom_at(0xC0177A, 4), MASKS, 4) != 0) {
        fail("the masks of the maps' sizes are others");
    }
    memset(numbers, -1, sizeof numbers);
    for (uint32_t n = 0; n < MAPS; n++) {
        const uint8_t *now = rom_at(PROPERTIES + n * PROPERTY_BYTES, PROPERTY_BYTES);
        if (n < OLD_MAPS) {
            bool other = memcmp(now, rom_at(OLD_PROPERTIES + n * PROPERTY_BYTES, PROPERTY_BYTES), PROPERTY_BYTES) != 0;
            if (other != (n >= FIRST_CHANGED_MAP && n < FIRST_CHANGED_MAP + CHANGED_MAPS)) {
                fail("the patch changes other maps");
            }
            if (!other) {
                continue;
            }
        }
        Bytes record = { 0 };
        put_properties(&record, now);
        for (int at = IN_RECORD_GRAPHICS; at < IN_RECORD_GRAPHICS + 4; at++) {
            if (record.data[at] == CHANGED_GRAPHICS) {
                record.data[at] = OLD_GRAPHICS;
            }
        }
        record.data[IN_RECORD_PALETTE] = (uint8_t)palette_of(numbers, &palettes, record.data[IN_RECORD_PALETTE]);
        if (n < OLD_MAPS) {
            memcpy(records.data + n * size, record.data, size);
        } else {
            put(&records, record.data, size);
        }
    }
    section_change("map_palettes", &palettes);
    section_change("map_property_records", &records);
}

static void add_map_graphics(void)
{
    Bytes out = { 0 };
    put_rom_tiles(&out, 0xDFDB00 + rom24(0xDFDA00 + 3 * CHANGED_GRAPHICS), 0x2000, 4);
    section_add("map_graphics", &out);
}

static void put_chest_now(Bytes *out, const uint8_t *chest)
{
    /* The patch has a chest's own number for two of them; every other is the rod. */
    enum { ARMLET_CHEST = 0x0D, ARMLET = 14, MASK_CHEST = 0x0B, MASK = 13, ROD = 12 };
    if (!(chest[3] & 0x04)) {
        put_chest(out, chest);
        return;
    }
    put(out, chest, 2);
    put16(out, word_at(chest, 2) & 0x1FF);
    put8(out, NEW_ITEM);
    put8(out, chest[4] == ARMLET_CHEST ? ARMLET : chest[4] == MASK_CHEST ? MASK : ROD);
}

/* The lists by map, whose scripts are followed in the order in which they come. */
static void add_map_lists(void)
{
    Bytes out = { 0 }, starts = { 0 };
    for (uint32_t n = 0; n < MAPS; n++) {
        uint32_t place = rom24(ENTRANCE_SCRIPTS + n * 3);
        put32(&out, rom8(EVENT_SCRIPTS + place) == SCRIPT_END ? 0 : script_of(place));
    }
    section_change("map_entrance_scripts", &out);

    out = (Bytes){ 0 };
    uint32_t first = rom16(LONG_EXITS), count = put_starts(&starts, LONG_EXITS, first, 7);
    for (uint32_t n = 0; n < count; n++) {
        put_long_exit(&out, rom_at(LONG_EXITS + first + n * 7, 7));
    }
    lengthened("long_exit_starts", "long_exits", &starts, &out);

    out = starts = (Bytes){ 0 };
    count = put_starts(&starts, CHEST_STARTS, 0, 5);
    for (uint32_t n = 0; n < count; n++) {
        put_chest_now(&out, rom_at(CHESTS + n * 5, 5));
    }
    lengthened("chest_starts", "chests", &starts, &out);

    out = starts = (Bytes){ 0 };
    first = rom16(OBJECTS);
    count = put_starts(&starts, OBJECTS, first, 9);
    for (uint32_t n = 0; n < count; n++) {
        size_t at = out.size;
        put_map_object(&out, rom_at(OBJECTS + first + n * 9, 9));
        if (!out.data[at + OBJECT_IS_VEHICLES]) {
            write32_at(&out, at, script_of(bits_at(out.data + at, 0, 32)));
        }
    }
    lengthened("map_object_starts", "map_objects", &starts, &out);

    out = starts = (Bytes){ 0 };
    first = 2 * (MAPS + 1);
    count = put_starts(&starts, TRIGGERS, first, 5);
    for (uint32_t n = 0; n < count; n++) {
        uint32_t entry = TRIGGERS + first + n * 5;
        put32(&out, script_of(rom24(entry + 2)));
        put_rom(&out, entry, 2);
        put_zeros(&out, 2);
    }
    lengthened("map_trigger_starts", "map_triggers", &starts, &out);
}

static void add_overlays(void)
{
    Bytes out = { 0 };
    for (uint32_t n = OLD_OVERLAYS; n < OVERLAYS; n++) {
        put_overlay(&out, n);
    }
    section_add("map_overlays", &out);
    out = (Bytes){ 0 };
    put_overlay_picture(&out, OVERLAY_PICTURE);
    section_put("overlay_pictures", OVERLAY_PICTURE, &out);
    put_rows("object_colour_sets", COLOUR_SET, 0xE68000 + 32 * COLOUR_SET, 32);
}

/* Whom one meets. */
static void add_encounters(void)
{
    put_rows("encounter_groups", 0xF0, 0xCF4800 + 8 * 0xF0, 8 * 11);
    Bytes out = { 0 };
    for (uint32_t n = OLD_MAPS; n < MAPS; n++) {
        put8(&out, rom8(0xCF5600 + n));
        put8(&out, rom8(0xCF5880 + n / 4) >> 2 * (n & 3) & 3);
    }
    section_put("map_encounters", OLD_MAPS, &out);
    put_rows("event_battle_groups", 0xEA, 0xCF5000 + 4 * 0xEA, 4 * (0x100 - 0xEA));
}

static void add_field(Bytes *places)
{
    add_messages();
    Blocks messages = section_blocks("dialog_messages");
    scripts_begin((uint32_t)section_count("event_script"), &messages);
    add_layouts_and_titles();
    add_properties();
    add_map_graphics();
    add_map_lists();
    add_overlays();
    for (size_t n = 0; n < COUNT(CHANGED); n++) {
        Bytes command = script_changed(CHANGED[n].place, CHANGED[n].answers);
        section_put("event_script", CHANGED[n].place, &command);
    }
    put32(places, 1);
    for (size_t n = 0; n < COUNT(BEGINNINGS); n++) {
        script_follow(BEGINNINGS[n].place, BEGINNINGS[n].kind);
        put32(places, script_moved(BEGINNINGS[n].place));
    }
    section_add("event_script", scripts_done());
    add_encounters();
}

/* ---- the monsters ---- */

enum {
    OLD_MONSTERS = 384, FIRST_MONSTER = 0x1A0, OLD_BATTLES = 576, OLD_COLOURS = 768, SHARED_COLOURS = 840,
    RENUMBERED_COLOURS = 657,           /* the six rows of colours the renumbered have, 840 to 845 here */
    BATTLE_GILGAMESH = 0x242, OLD_BATTLE_SONGS = 8,
    SCRIPT_STEP = 4, NO_SCRIPT_STEP = 0xFFFF, LAST_STEP = 0xFF,
    ENEMY_TEXTS = 256, LAST_SAID = 254, MONSTER_LETTERS = 10
};
#define NOBODY 0xFFFFu
#define COLOUR_DATA 0xF87B98
#define MONSTER_NAME_PLACES 0xF84BEC
#define SAID_PLACES 0xFB0000

/* Three monsters have numbers in the patch whose scripts the original gives to members who fight on the other side.
 * Here they come last. */
static const struct { uint32_t theirs, ours; } RENUMBERED[] = { { 0x16F, 452 }, { 0x174, 453 }, { 0x17C, 454 } };

/* The patch's number of a monster of ours; NOBODY for those that the original has no record of either. */
static uint32_t their_monster(uint32_t ours)
{
    for (size_t n = 0; n < COUNT(RENUMBERED); n++) {
        if (RENUMBERED[n].ours == ours) {
            return RENUMBERED[n].theirs;
        }
    }
    return ours < FIRST_MONSTER ? NOBODY : ours;
}

static uint32_t our_monster(uint32_t theirs)
{
    for (size_t n = 0; n < COUNT(RENUMBERED); n++) {
        if (RENUMBERED[n].theirs == theirs) {
            return RENUMBERED[n].ours;
        }
    }
    return theirs;
}

static void add_monster_rows(const char *name, uint32_t place, size_t size,
                             void (*put_one)(Bytes *out, const uint8_t *record))
{
    Bytes out = { 0 };
    for (uint32_t ours = OLD_MONSTERS; ours < MONSTERS; ours++) {
        uint32_t n = their_monster(ours);
        if (n == NOBODY) {
            put_zeros(&out, put_one ? section_element(name) : size);
        } else if (put_one) {
            put_one(&out, rom_at(place + n * (uint32_t)size, size));
        } else {
            put_rom(&out, place + n * (uint32_t)size, size);
        }
    }
    section_add(name, &out);
}

/* Each new monster's two scripts, behind the others; those without one share a step that ends at once. */
static void add_monster_scripts(void)
{
    int first = (int)section_count("script_steps");
    Bytes steps = { 0 }, starts = { 0 };
    put32(&steps, 0xFFFFFFFFu);
    for (uint32_t ours = OLD_MONSTERS; ours < MONSTERS; ours++) {
        uint32_t n = their_monster(ours);
        if (n == NOBODY) {
            put16(&starts, first);
            put16(&starts, NO_SCRIPT_STEP);
            continue;
        }
        put16(&starts, first + (int)(steps.size / SCRIPT_STEP));
        uint32_t behind = put_monster_script(&steps, 0xF90000 + rom16(0xF87810 + 2 * n));
        if (rom8(behind) == LAST_STEP) {
            put16(&starts, NO_SCRIPT_STEP);
        } else {
            put16(&starts, first + (int)(steps.size / SCRIPT_STEP));
            put_monster_script(&steps, behind);
        }
    }
    section_add("script_steps", &steps);
    section_add("monster_scripts", &starts);
}

static void add_monster_names(void)
{
    Bytes out = { 0 }, kinds = { 0 };
    for (uint32_t ours = FIRST_MONSTER; ours < MONSTERS; ours++) {
        put_rom(&out, MONSTER_NAME_PLACES + their_monster(ours) * MONSTER_LETTERS, MONSTER_LETTERS);
    }
    section_add("monster_names", &out);
    Bytes names = section("monster_names");
    Found first = { 0 };
    for (size_t n = 0; n < MONSTERS; n++) {
        put16(&kinds, *found(&first, names.data + n * MONSTER_LETTERS, MONSTER_LETTERS, (int)n));
    }
    section_change("monster_name_kinds", &kinds);
}

static void add_monster_pictures(void)
{
    static const struct { uint32_t number, place; } APART[] = {         /* the tiles of some lie elsewhere */
        { 0x7F00, 0xF04893 }, { 0x7F20, 0xF48F5C }, { 0x7F40, 0xF49FDC }, { 0x7F60, 0xF4AD9C }, { 0x7F80, 0xF4B13C },
        { 0x7FA0, 0xF4CB7C }
    };
    EnemyPictures pictures = { .first_tile = (int)section_count("enemy_picture_tiles") };
    for (uint32_t ours = FIRST_MONSTER; ours < MONSTERS; ours++) {
        uint32_t theirs = their_monster(ours), apart = 0;
        const uint8_t *entry = rom_at(0xF86F3C + theirs * 5, 5);
        for (size_t n = 0; n < COUNT(APART); n++) {
            apart = APART[n].number == (word_at(entry, 0) & 0x7FFFu) ? APART[n].place : apart;
        }
        put_enemy_picture(&pictures, entry, apart, theirs == ours ? 0 : SHARED_COLOURS - RENUMBERED_COLOURS);
    }
    section_add("enemy_pictures", &pictures.records);
    section_add("enemy_picture_tiles", &pictures.art);
}

static void add_battles(void)
{
    Bytes records = { 0 }, who = { 0 }, places = { 0 };
    for (uint32_t n = OLD_BATTLES; n < BATTLES; n++) {
        const uint8_t *formation = rom_at(0xF022C8 + n * 15, 15);
        put_battle(&records, rom_at(0xF018B4 + n * 4, 4));
        if (n == BATTLE_GILGAMESH) {
            records.data[records.size - 1] = OLD_BATTLE_SONGS;
        }
        size_t at = who.size;
        put_formation_monsters(&who, formation);
        for (size_t place = at; place < at + 12; place += 2) {
            uint32_t ours = our_monster(word_at(who.data, place));
            who.data[place] = (uint8_t)ours;
            who.data[place + 1] = (uint8_t)(ours >> 8);
        }
        put_battle_formation(&places, formation);
    }
    section_add("battle_records", &records);
    section_add("formation_records", &who);
    section_add("battle_formations", &places);
    Bytes song = { 0 };
    put8(&song, OLD_SONGS);             /* he has a song of his own */
    section_add("battle_songs", &song);
}

/* A section's blocks with others in place of some; `put_other` puts one, or nothing to leave it as it is. */
static void change_texts(const char *name, size_t first, size_t count, void (*put_other)(Bytes *out, size_t number))
{
    Blocks old = section_blocks(name), out = { 0 };
    for (size_t n = 0; n < blocks_count(&old); n++) {
        if (n >= first && n < first + count) {
            put_other(&out.data, n - first);
        } else {
            Bytes text = block_of(&old, n);
            put(&out.data, text.data, text.size);
        }
        block_ends(&out);
    }
    section_change_blocks(name, &out);
}

static void put_said_in_english(Bytes *out, size_t number)
{
    put_battle_text(out, SAID_PLACES, SAID_PLACES, FIRST_SAID + (uint32_t)number);
}

static void add_monsters(void)
{
    add_monster_rows("monster_records", 0xF80000, 32, put_monster);
    add_monster_rows("monster_loot", 0xF844DC, 4, NULL);
    add_monster_rows("control_attacks", 0xF83A44, 4, NULL);
    add_monster_rows("sketch_attacks", 0xF84154, 2, NULL);
    add_monster_rows("monster_attack_looks", 0xF83880, 1, NULL);
    add_monster_rows("monster_foot_offsets", 0xF6B861, 1, NULL);
    add_monster_rows("enemy_attack_names", 0xF85D94, 10, NULL);
    add_monster_scripts();
    add_monster_names();
    add_monster_pictures();
    Bytes colours = { 0 };
    put_rom(&colours, COLOUR_DATA + 16 * OLD_COLOURS, 16 * (SHARED_COLOURS - OLD_COLOURS));
    put_rom(&colours, COLOUR_DATA + 16 * RENUMBERED_COLOURS, 16 * (COLOURS - SHARED_COLOURS));
    section_add("enemy_palette_colours", &colours);
    add_battles();
    change_texts("enemy_texts", FIRST_SAID, LAST_SAID + 1 - FIRST_SAID, put_said_in_english);
}

/* ---- things, spells, espers ---- */

enum { NEW_ITEMS = ITEMS - OLD_ITEMS, NEW_SPELLS = 3, OLD_ESPERS = 27, NEW_ATTACKS = 11, ACT_LETTERS = 10,
       ATTACK = 14 };
#define ITEM_NAME_PLACES 0xF60080
#define ITEM_NAME_BYTES 13
#define SPELL_NAME_PLACES (0xF05A81 + 54 * 7)
#define SPELL_NAME_BYTES 7
#define ACT_NAMES (0xF05D08 + 27 * 10)          /* of the summoned ones' acts */
#define CROWN 0xF4E24D

static void add_explanations(const char *name, uint32_t place, uint32_t count)
{
    Blocks texts = section_blocks(name);
    for (uint32_t n = 0; n < count; n++) {
        place = put_explanation(&texts.data, place);
        block_ends(&texts);
    }
    section_change_blocks(name, &texts);
}

static void put_crown_text(Bytes *out, size_t number)
{
    (void)number;
    put_explanation(out, 0xCEFCB0 + rom16(0xCEFB60 + 2 * (RARE_ITEMS - 1)));
}

static void add_items(void)
{
    enum { LOOKS = 13 };                /* from the last weapon to the first; what is worn has none */
    add_rows("item_records", 0xF60269 + 256 * 30, NEW_ITEMS, 30, put_item);
    add_rows("item_names", ITEM_NAME_PLACES, NEW_ITEMS, ITEM_NAME_BYTES, NULL);
    add_explanations("item_texts", 0xC3F7F9, NEW_ITEMS);
    Bytes looks = { 0 };
    for (uint32_t n = 0; n < NEW_ITEMS; n++) {
        put_item_look(&looks, n < LOOKS ? rom8(0xF6B848 + LOOKS - 1 - n) : 0);
    }
    section_add("item_looks", &looks);
    put_rows("rare_item_names", RARE_ITEMS - 1, CROWN, RARE_LETTERS);
    change_texts("rare_item_texts", RARE_ITEMS - 1, 1, put_crown_text);
}

static void add_attacks(void)
{
    static const uint32_t PLACES[NEW_ATTACKS] = {
        0xF018A6, 0xF01898, 0xF0188A, 0xF01828, 0xF0186E, 0xF0186E, 0xF0187C, 0xF01836, 0xF01844, 0xF01852, 0xF01860
    };
    static const uint32_t NAMES[NEW_ATTACKS] = { 7, 8, 10, 0, 1, 2, 9, 3, 4, 5, 6 };
    static const uint32_t ESPER_NAME_PLACES[ESPERS - OLD_ESPERS] = { 0, 1, 9, 3 };
    enum { VALOR = 1, EFFECT = 9, EFFECT_VALOR = 88 };  /* AttackEffect; the patch knows it by its number */
    Bytes records = { 0 }, names = { 0 }, acts = { 0 };
    for (size_t n = 0; n < NEW_ATTACKS; n++) {
        put_attack(&records, rom_at(PLACES[n], ATTACK));
        if (n == VALOR) {
            records.data[records.size - 16 + EFFECT] = EFFECT_VALOR;
        }
        put_rom(&names, ACT_NAMES + NAMES[n] * ACT_LETTERS, ACT_LETTERS);
    }
    for (size_t n = 0; n < COUNT(ESPER_NAME_PLACES); n++) {
        put_rom(&acts, ACT_NAMES + ESPER_NAME_PLACES[n] * ACT_LETTERS, ACT_LETTERS);
    }
    section_add("attack_records", &records);
    section_add("attack_names", &names);
    section_add("summon_act_names", &acts);

    /* the texts of the last two of the three spells lie the other way round */
    add_rows("spell_names", SPELL_NAME_PLACES, NEW_SPELLS, SPELL_NAME_BYTES, NULL);
    Bytes flood = { 0 }, gravija = { 0 }, valor = { 0 };
    put_explanation(&valor, put_explanation(&gravija, put_explanation(&flood, 0xD8CE51)));
    Blocks texts = section_blocks("spell_texts");
    const Bytes *ordered[NEW_SPELLS] = { &flood, &valor, &gravija };
    for (size_t n = 0; n < NEW_SPELLS; n++) {
        put(&texts.data, ordered[n]->data, ordered[n]->size);
        block_ends(&texts);
    }
    section_change_blocks("spell_texts", &texts);
}

static void add_espers(void)
{
    enum { ESPER = 11, THEIR_FIRST_SPELL = 0x52, OUR_FIRST_SPELL = 54 };
    Bytes records = { 0 }, order = { 0 };
    Blocks texts = section_blocks("esper_texts");
    for (uint32_t n = OLD_ESPERS; n < ESPERS; n++) {
        const uint8_t *record = rom_at(0xD86E00 + n * ESPER, ESPER);
        for (int at = 0; at < ESPER; at++) {            /* five times how fast, and which spell; then the bonus */
            bool is_new = at % 2 == 1 && at < 10 && record[at] >= THEIR_FIRST_SPELL
                && record[at] < THEIR_FIRST_SPELL + NEW_SPELLS;
            put8(&records, is_new ? record[at] - THEIR_FIRST_SPELL + OUR_FIRST_SPELL : record[at]);
        }
        put_explanation(&texts.data, 0xCF3940 + rom16(0xCFFE40 + 2 * n));
        block_ends(&texts);
    }
    section_add("esper_records", &records);
    add_rows("esper_names", 0xF05C10 + OLD_ESPERS * 8, ESPERS - OLD_ESPERS, 8, NULL);
    for (uint32_t n = 0; n < ESPERS; n++) {
        put8(&order, rom8(0xD1F9B5 + n) - 1);
    }
    section_change("esper_list_order", &order);
    section_change_blocks("esper_texts", &texts);
}

/* The colosseum: whom a new thing brings and what is won, by the patch's numbers for new things, 0xFE first. Gives who
 * are rivals in them. */
static void add_matches(uint32_t rivals[NEW_ITEMS])
{
    enum { FAR_RIVAL = 3, POOR_RIVAL = 0x9E, POOR_PRIZE = 0xDA, FIRST_NEW_PRIZE = 0xF0 };
    Bytes out = { 0 }, places = { 0 };
    for (uint32_t n = 0; n < NEW_ITEMS; n++) {
        int rival = rom8(0xFFA000 + n), prize = rom8(0xFFA010 + n);
        if (n == 0) {                   /* the Excalipoor, which Gilgamesh wants: another is named, and no prize */
            rival = POOR_RIVAL;
            prize = POOR_PRIZE;
        } else if (prize >= FIRST_NEW_PRIZE) {
            prize = OLD_ITEMS + 0xFE - prize;
        }
        rival += n == FAR_RIVAL ? 256 : 0;      /* the one whose monster is numbered from 256 on */
        rivals[n] = (uint32_t)rival;
        put_match(&out, rival, prize, n == 0);
    }
    section_add("colosseum_matches", &out);
    put_zeros(&places, 2 * (RIVALS - 256));
    section_add("arena_places", &places);
}

/* The pictures of the rivals, from the version's own cartridge; some monsters are rivals only now. */
static void add_rival_pictures(const uint32_t rivals[NEW_ITEMS])
{
    Bytes pictures = section("rival_pictures"), tiles = section("rival_tiles");
    size_t size = section_element("rival_pictures");
    uint8_t *none = memory(size);
    put_zeros(&pictures, size * (RIVALS - 256));
    for (size_t n = 0; n < NEW_ITEMS; n++) {
        if (memcmp(pictures.data + rivals[n] * size, none, size) == 0) {
            Bytes picture = { 0 };
            put_rival(&picture, rivals[n], &tiles);
            memcpy(pictures.data + rivals[n] * size, picture.data, size);
        }
    }
    section_change("rival_pictures", &pictures);
    section_change("rival_tiles", &tiles);
}

/* ---- the animations ---- */

enum { NEW_ANIMATIONS = 650, OWN_ANIMATIONS = 24, NEW_FRAMES = 2948, FIRST_WEAPON = 0x70, LAST_WEAPON = 0x7C };
#define ANIMATION_SCRIPTS 0xD00000
#define LOST_SCRIPTS 0xD000             /* what lies there is no script */
#define LOST_SCRIPT_BYTES 0x200

/* Two of the original's animations have another script for some of the new weapons. */
static const struct { int pictures, script, weapons[2]; } SWINGS[] = {
    { 0x1E, 0xDB38, { 0x78, 0x7C } }, { 0x5E, 0xDB5E, { 0x7A, 0x7A } }
};

/* The new pictures: lists of tiles behind the others. The AnimPictures go into `out`. */
static void add_animation_pictures(Bytes *out)
{
    static const uint32_t FOUR_COLOURED[] = { 0x28C, 0x28F, 0x29D, 0x2A1 };
    TileLists lists = { 0 };
    int first_tile = (int)section_count("anim_tiles");
    uint32_t first_use = (uint32_t)section_count("anim_tile_list");
    for (uint32_t n = NEW_ANIMATIONS; n < NEW_ANIMATIONS + OWN_ANIMATIONS; n++) {
        const uint8_t *header = rom_at(0xD4D000 + n * 6, 6);
        uint32_t number = header[1] | (uint32_t)(header[0] >> 6 & 1) << 8;
        bool four = false;
        for (size_t i = 0; i < COUNT(FOUR_COLOURED); i++) {
            four |= FOUR_COLOURED[i] == n;
        }
        put32(out, first_use + (uint32_t)list_start(&lists, number, header[0] >> 7));
        put32(out, four ? first_use + (uint32_t)list_start(&lists, number, true) : 0);
        put16(out, rom16(0xF40000 + n * 2));
        put(out, header + 2, 2);
        put8(out, header[0] & 0x3F);
        put(out, header + 4, 2);
        put8(out, 0);
    }
    for (size_t at = 0; at < lists.uses.size; at += 4) {
        int tile = word_at(lists.uses.data, at) + first_tile;
        lists.uses.data[at] = (uint8_t)tile;
        lists.uses.data[at + 1] = (uint8_t)(tile >> 8);
    }
    section_add("anim_tile_list", &lists.uses);
    section_add("anim_tiles", &lists.art);
}

static void add_animation_scripts(void)
{
    Bytes old = section("anim_scripts"), scripts = { 0 };
    put_rom(&scripts, ANIMATION_SCRIPTS, SCRIPT_BYTES);
    memset(scripts.data + LOST_SCRIPTS, 0, LOST_SCRIPT_BYTES);
    for (size_t at = 0; at < old.size; at++) {
        if (old.data[at] != scripts.data[at] && old.data[at] != 0 && old.data[at] != BLANK) {
            fail("the patch changes a script of the original at %04X", (unsigned)at);
        }
    }
    section_change("anim_scripts", &scripts);
}

static void add_frames(void)
{
    Bytes starts = { 0 }, parts = { 0 };
    uint32_t before = (uint32_t)section_count("anim_frame_parts");
    for (uint32_t n = NEW_FRAMES; n < FRAMES; n++) {
        put_frame_parts(&parts, 0xF30000, rom16(0xF0B2F4 + 2 * n), rom16(0xF0B2F4 + 2 * n + 2));
        put32(&starts, before + (uint32_t)(parts.size / 5));
    }
    section_add("anim_frame_starts", &starts);
    section_add("anim_frame_parts", &parts);
}

/* The weapons, from the last to the first. */
static void add_weapon_animations(void)
{
    Bytes out = { 0 };
    for (int weapon = LAST_WEAPON; weapon >= FIRST_WEAPON; weapon--) {
        size_t at = out.size;
        put_weapon(&out, rom_at(0xF6B796 + (uint32_t)(weapon - FIRST_WEAPON) * 8, 8), false);
        for (int n = 0; n < (int)COUNT(SWINGS); n++) {
            bool its = SWINGS[n].weapons[0] == weapon || SWINGS[n].weapons[1] == weapon;
            for (size_t swing = at + 2; swing < at + 6; swing += 2) {
                if (its && word_at(out.data, swing) == SWINGS[n].pictures) {
                    int own = NEW_ANIMATIONS + OWN_ANIMATIONS + n;
                    out.data[swing] = (uint8_t)own;
                    out.data[swing + 1] = (uint8_t)(own >> 8);
                }
            }
        }
    }
    section_add("weapon_animations", &out);
}

/* Pictures that a summoned one brings whole, in the order of the game's SummonTiles, and its SummonColours, of which
 * the last three are four colours each. */
static void add_summon_pictures(void)
{
    static const struct { uint32_t place, count; int planes; } WHOLE[SUMMON_TILES] = {
        { 0xF510F1, 128, 4 }, { 0xF520F1, 128, 4 }, { 0xF530F1, 128, 4 }, { 0xF540F1, 128, 4 }, { 0xF50046, 128, 4 },
        { 0xF466CD, 128, 4 }, { 0xF570F1, 128, 4 }, { 0xF550F1, 128, 4 }, { 0xF560F1, 128, 4 },
        { 0xF582B2, 160, 4 }, { 0xF596B2, 160, 4 },
        { 0xF0A05C, 192, 4 }, { 0xF40544, 192, 4 }, { 0xF41D44, 192, 4 }, { 0xF43603, 192, 4 }, { 0xF44E03, 192, 4 },
        { 0xF476ED, 192, 4 },
        { 0xF0B85C, 128, 2 }, { 0xF0C08C, 128, 2 }
    };
    static const uint32_t COLOUR_PLACES[SUMMON_COLOURS] = {
        0xF0C05C, 0xF43544, 0xF43564, 0xF46603, 0xF46623, 0xF48EED, 0xF476CD, 0xF51046, 0xF580F1,
        0xF0C07C, 0xF0C084, 0xF0C88C
    };
    enum { FOUR_COLOURS = 9 };
    Blocks tiles = { 0 };
    Bytes colours = { 0 };
    for (size_t n = 0; n < SUMMON_TILES; n++) {
        put_rom_tiles(&tiles.data, WHOLE[n].place, WHOLE[n].count * (size_t)WHOLE[n].planes * 8, WHOLE[n].planes);
        block_ends(&tiles);
    }
    for (size_t n = 0; n < SUMMON_COLOURS; n++) {
        size_t size = n < FOUR_COLOURS ? 32 : 8;
        put_rom(&colours, COLOUR_PLACES[n], size);
        put_zeros(&colours, 32 - size);
    }
    section_change_blocks("summon_tiles", &tiles);
    section_change("summon_colours", &colours);
}

static void add_animations(void)
{
    static const uint32_t NEW_RECORDS[] = {
        0x1634, 0x5BE9, 0x5BDB, 0x1642, 0x1650, 0x165E, 0x5BCD, 0x5BF7, 0x5C05, 0x5C13, 0x5C21
    };
    Bytes pictures = { 0 }, records = { 0 };
    add_animation_scripts();
    add_animation_pictures(&pictures);
    section_add("anim_pictures", &pictures);
    Bytes all = section("anim_pictures");
    for (size_t n = 0; n < COUNT(SWINGS); n++) {
        size_t at = all.size;
        Bytes swing = { 0 };
        put(&swing, all.data + SWINGS[n].pictures * 16, 16);
        put(&all, swing.data, swing.size);
        all.data[at + 8] = (uint8_t)SWINGS[n].script;
        all.data[at + 9] = (uint8_t)(SWINGS[n].script >> 8);
    }
    section_change("anim_pictures", &all);
    add_frames();
    for (size_t n = 0; n < COUNT(NEW_RECORDS); n++) {
        put_animation(&records, rom_at(0xD07FB2 + NEW_RECORDS[n], 14));
    }
    section_add("animation_records", &records);
    add_weapon_animations();
    add_summon_pictures();
}

/* ---- the music ---- */

static void add_music(void)
{
    enum { OLD_SAMPLES = 63 };
    Bytes events = section("sound_events"), songs = section("sound_songs");
    Bytes instruments = section("sound_instruments"), values = section("sound_sample_values");
    put_bonus_song(&events, &songs, OLD_SONGS);
    put_bonus_samples(&instruments, &values, OLD_SAMPLES, SAMPLES);
    section_change("sound_events", &events);
    section_change("sound_songs", &songs);
    section_change("sound_instruments", &instruments);
    section_change("sound_sample_values", &values);
}

/* ---- in Japanese ---- */

/* Names behind those there are, with a little picture in front of each when `kinds` is not NULL. */
static void add_words(const char *name, const Words *words, size_t letters, const Bytes *kinds)
{
    Bytes out = { 0 };
    size_t element = section_element(name);
    for (size_t n = 0; n < words->count; n++) {
        if (kinds) {
            put8(&out, kinds->data[n]);
        }
        put_name(&out, words->texts[n], letters);
        while (out.size % element) {
            put8(&out, BLANK);
        }
    }
    section_add(name, &out);
}

static void add_word_texts(const char *name, const Words *words)
{
    Blocks texts = section_blocks(name);
    for (size_t n = 0; n < words->count; n++) {
        put_text(&texts.data, words->texts[n]);
        block_ends(&texts);
    }
    section_change_blocks(name, &texts);
}

static void put_crown_in_japanese(Bytes *out, size_t number)
{
    (void)number;
    put_text(out, CROWN_TEXT);
}

static void put_said_in_japanese(Bytes *out, size_t number)
{
    put_said(out, said_text(number));
}

/* What the Japanese sections have of their own: the pictures behind theirs, and the words. */
static void add_in_japanese(const uint32_t rivals[NEW_ITEMS])
{
    Bytes pictures = { 0 }, spell_kinds = { 0 }, item_kinds = { 0 }, none = { 0 }, crown = { 0 };
    add_map_graphics();
    add_monster_pictures();
    add_animation_pictures(&pictures);      /* the records are the English ones': their lists begin where these do */
    for (uint32_t n = 0; n < NEW_SPELLS; n++) {
        int kind = rom8(SPELL_NAME_PLACES + n * SPELL_NAME_BYTES);
        put8(&spell_kinds, kind == 0xE8 ? 0xF7 : kind == 0xE9 ? 0xF5 : 0xF6);
    }
    for (uint32_t n = 0; n < NEW_ITEMS; n++) {
        put8(&item_kinds, rom8(ITEM_NAME_PLACES + n * ITEM_NAME_BYTES) + ITEM_KIND_FURTHER);
    }
    read_from(JAPANESE_CARTRIDGE);
    add_rival_pictures(rivals);

    add_words("esper_names", &ESPER_NAMES, 8, NULL);
    add_words("summon_act_names", &ESPER_ACTS, 9, NULL);
    add_words("spell_names", &SPELL_NAMES, 4, &spell_kinds);
    add_words("attack_names", &ATTACK_NAMES, 8, NULL);
    add_words("item_names", &ITEM_NAMES, 8, &item_kinds);
    add_words("monster_names", &MONSTER_NAMES, 8, NULL);
    put_zeros(&none, section_element("enemy_attack_names")
              * (MONSTERS - MONSTER_ATTACKS.count - section_count("enemy_attack_names")));
    section_add("enemy_attack_names", &none);
    add_words("enemy_attack_names", &MONSTER_ATTACKS, 8, NULL);
    put_name(&crown, CROWN_NAME, 8);
    section_put("rare_item_names", RARE_ITEMS - 1, &crown);

    add_word_texts("map_titles", &MAP_TITLES);
    add_word_texts("dialog_messages", &MESSAGES);
    add_word_texts("item_texts", &ITEM_TEXTS);
    add_word_texts("spell_texts", &SPELL_TEXTS);
    add_word_texts("esper_texts", &ESPER_TEXTS);
    change_texts("rare_item_texts", RARE_ITEMS - 1, 1, put_crown_in_japanese);
    change_texts("enemy_texts", FIRST_SAID, LAST_SAID + 1 - FIRST_SAID, put_said_in_japanese);
}

/* ---- all of it ---- */

typedef struct Room {
    const char *name;
    size_t count;
} Room;

/* Sections with room for what is new, by how many entries they have then: where nothing is new, empty ones are added.
 * The Japanese version's rare items were more from the start. */
static const Room ROOM[] = {
    { "map_property_records", MAPS }, { "map_entrance_scripts", MAPS }, { "map_palettes", PALETTES },
    { "map_graphics", GRAPHICS }, { "map_overlays", OVERLAYS }, { "event_script", 0x2E604 + BONUS_SCRIPT_BYTES },
    { "monster_records", MONSTERS }, { "monster_loot", MONSTERS }, { "control_attacks", MONSTERS },
    { "sketch_attacks", MONSTERS }, { "monster_attack_looks", MONSTERS }, { "monster_foot_offsets", MONSTERS },
    { "enemy_attack_names", MONSTERS }, { "monster_scripts", MONSTERS }, { "monster_names", MONSTERS },
    { "monster_name_kinds", MONSTERS }, { "enemy_pictures", MONSTERS }, { "enemy_palette_colours", COLOURS },
    { "battle_records", BATTLES }, { "formation_records", BATTLES }, { "battle_formations", BATTLES },
    { "battle_songs", BATTLE_SONGS }, { "item_records", ITEMS }, { "item_names", ITEMS }, { "item_looks", ITEMS },
    { "attack_records", ATTACKS }, { "attack_names", ATTACKS - 81 }, { "summon_act_names", ESPERS },
    { "spell_names", SPELLS }, { "esper_records", ESPERS }, { "esper_names", ESPERS }, { "esper_list_order", ESPERS },
    { "colosseum_matches", ITEMS }, { "arena_places", RIVALS }, { "rival_pictures", RIVALS },
    { "anim_scripts", SCRIPT_BYTES }, { "animation_records", RECORDS }, { "weapon_animations", WEAPONS },
    { "anim_pictures", ANIMATIONS }, { "sound_songs", SONGS }, { "sound_instruments", 8 + SAMPLES }
};
static const Room ROOM_TEXTS[] = {
    { "map_layouts", LAYOUTS }, { "map_titles", TITLES }, { "dialog_messages", FIRST_NEW_MESSAGE + NEW_MESSAGES },
    { "item_texts", ITEMS }, { "spell_texts", SPELLS }, { "esper_texts", ESPERS }
};
/* Where each map's entries begin: a map more has none. */
static const char *const RUNS[] = {
    "tile_exit_starts", "long_exit_starts", "chest_starts", "map_object_starts", "map_trigger_starts"
};

/* The last entry again, up to the full number. */
static void go_on(const char *name, size_t count)
{
    Bytes out = section(name), last = { 0 };
    size_t size = section_element(name);
    put(&last, out.data + out.size - size, size);
    while (out.size / size < count) {
        put(&out, last.data, size);
    }
    section_change(name, &out);
}

static void add_empty_texts(const char *name, size_t count)
{
    Blocks texts = section_blocks(name);
    while (blocks_count(&texts) < count) {
        put8(&texts.data, 0);
        block_ends(&texts);
    }
    section_change_blocks(name, &texts);
}

static void make_room(void)
{
    for (size_t n = 0; n < COUNT(ROOM); n++) {
        size_t there = section_count(ROOM[n].name);
        Bytes empty = { 0 };
        if (there < ROOM[n].count) {
            put_zeros(&empty, (ROOM[n].count - there) * section_element(ROOM[n].name));
            section_add(ROOM[n].name, &empty);
        }
    }
    for (size_t n = 0; n < COUNT(ROOM_TEXTS); n++) {
        add_empty_texts(ROOM_TEXTS[n].name, ROOM_TEXTS[n].count);
    }
    for (size_t n = 0; n < COUNT(RUNS); n++) {
        go_on(RUNS[n], MAPS + 1);
    }
    go_on("anim_frame_starts", FRAMES + 1);
}

/* The English version's rare items get a letter more for the longest name, and two more of them; and the summoned ones'
 * pictures their sections. */
static void begin(void)
{
    enum { OLD_RARE_ITEMS = 20, OLD_RARE_LETTERS = 13 };
    Bytes names = section("rare_item_names"), wide = { 0 }, colours = { 0 };
    Blocks tiles = { 0 };
    for (size_t n = 0; n < RARE_ITEMS; n++) {
        for (size_t letter = 0; letter < RARE_LETTERS; letter++) {
            bool there = n < OLD_RARE_ITEMS && letter < OLD_RARE_LETTERS;
            put8(&wide, there ? names.data[n * OLD_RARE_LETTERS + letter] : BLANK);
        }
    }
    section_widen("rare_item_names", &wide, RARE_LETTERS);
    add_empty_texts("rare_item_texts", RARE_ITEMS);
    for (size_t n = 0; n < SUMMON_TILES; n++) {
        block_ends(&tiles);
    }
    pack_blocks("summon_tiles", &tiles);
    put_zeros(&colours, 32 * SUMMON_COLOURS);
    pack_bytes("summon_colours", &colours, 32);
}

void convert_bonus(void)
{
    uint32_t rivals[NEW_ITEMS], questions = FIRST_NEW_MESSAGE + NEW_MESSAGES - 2;
    Bytes *places = memory(sizeof *places);
    sections_same_begin();
    pack_into(false);
    begin();
    bool there = read_from(PATCHED_CARTRIDGE);
    if (there) {
        add_field(places);
        add_monsters();
        add_items();
        add_attacks();
        add_espers();
        add_matches(rivals);
        read_from(ENGLISH_CARTRIDGE);
        add_rival_pictures(rivals);
        read_from(PATCHED_CARTRIDGE);
        add_animations();
        add_music();
        pack_into(true);
        add_in_japanese(rivals);
        pack_into(false);
    }
    uint32_t scripts = (uint32_t)section_count("event_script");
    make_room();
    if (!there) {
        put32(places, 0);
        put32(places, add_scripts_after_the_end(scripts, questions));
        put_zeros(places, 3 * 4);
        add_questions(false, questions);
    }
    pack_into(true);
    make_room();
    add_questions(true, questions);
    sections_same_end();
    pack_bytes("bonus_places", places, 4);
}
