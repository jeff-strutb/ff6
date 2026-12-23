/* convert_bonus.c: the bonus content of the game's Game Boy Advance version: the Dragon's Den and the Soul Shrine, four
 * espers, three spells, fifteen weapons and other gear, and the monsters, scripts, animations and music that belong to
 * them.
 *
 * It is read from that version's own two cartridges, the American and the Japanese one, and goes behind what the other
 * parts have made: nothing of the original's is replaced but for the few places it leads to the new things from.
 * Without those cartridges every section gets the same length with empty entries, and bonus_places says that there is
 * nothing. The numbers of what is new are in src/data/bonus_tables.h of the game; they are that version's.
 *
 * The game is one in both languages: what was the same in both before stays so. What is there for each gets the new
 * things for each: pictures behind its own, and each version's own words. */
#include <string.h>

#include "bonus_parts.h"

#define DOTS 64                 /* bytes of a decoded tile */
#define BLANK 0xFF
#define NOTHING_THERE ((Bytes){ 0 })

/* how many there are of everything with the new ones */
enum {
    MAPS = 432, LAYOUTS = 389, TITLES = 75, MESSAGES = 3084, NEW_MESSAGES = 178, ITEMS = 271, ATTACKS = 267,
    SPELLS = 57, ESPERS = 31, MONSTERS = 423, BATTLES = 645, COLOURS = 845, RIVALS = 262,
    RARE_ITEMS = 22, OLD_RARE_ITEMS = 20, RARE_LETTERS = 14,
    SCRIPT_ROOM = 0x4000                /* behind the original's */
};

/* Entries from the cartridge in the form they have there. */
static void add_rom(const char *name, uint32_t place, size_t size)
{
    Bytes bytes = { 0 };
    put_rom(&bytes, place, size);
    section_add(name, &bytes);
}

static void put_rom_at(const char *name, size_t number, uint32_t place, size_t size)
{
    Bytes bytes = { 0 };
    put_rom(&bytes, place, size);
    section_put(name, number, &bytes);
}

static void write32_at(Bytes *bytes, size_t number, uint32_t value)
{
    Bytes written = { 0 };
    put32(&written, value);
    memcpy(bytes->data + number * 4, written.data, 4);
}

/* Entries from a number on, whatever empty ones there were. */
static void put_behind(const char *name, size_t first, const Bytes *bytes)
{
    Bytes all = section(name);
    all.size = first * section_element(name);
    put(&all, bytes->data, bytes->size);
    section_change(name, &all);
}

static void add_block(Blocks *blocks, const Bytes *block)
{
    put(&blocks->data, block->data, block->size);
    block_ends(blocks);
}

/* ---- the field ---- */

enum { OLD_MAPS = 415, OLD_LAYOUTS = 350, OLD_TITLES = 73, PROPERTY_BYTES = 33 };
#define LAYOUT_PLACES 0x7FF3FC
#define LAYOUT_DATA 0x548446
#define PROPERTIES 0x6E1880
#define LONG_EXITS 0x5FD5D2
#define CHEST_STARTS 0x62B2BC
#define CHESTS 0x62B61C
static const uint32_t CHANGED_MAPS[] = { 222, 227, 228, 229, 230 };     /* rooms the original has without a use, or
                                                                         * with less in them */
static const uint32_t EXIT_MAPS[] = { 229, 230 };

/* Lists of what is there besides the original's: entries with the number of their map. */
#define ENTRANCES 0x3123A
#define OBJECTS 0x30DEE
#define TRIGGERS 0x303AC
enum { ENTRANCE_COUNT = 73, OBJECT_THERE = 11, OBJECT_COUNT = 100, TRIGGER_COUNT = 328 };

/* The original's maps that something of it is for: whom one meets there, scripts on entering, squares with scripts. */
static const uint32_t OBJECT_MAPS[] = { 74, 169, 198, 199, 228, 229, 230, 284, 413 };
static const uint32_t ENTRANCE_MAPS[] = { 11, 74, 169, 198, 199, 222, 228, 229, 230, 284, 413 };
static const struct { uint32_t map; int x, y; } TRIGGER_SQUARES[] = {
    { 169, 4, 35 }, { 169, 4, 36 }, { 169, 4, 37 }, { 169, 4, 38 }, { 222, 8, 8 }, { 227, 15, 8 }, { 228, 14, 15 },
    { 229, 12, 6 }, { 229, 7, 7 }, { 229, 8, 7 }, { 230, 10, 14 }
};
/* In this script the first command sets a figure in the way of a smaller screen; here that is left out. */
enum { SCRIPT_SKIPS = 0x468F7, SCRIPT_SKIPS_TO = 0x468FC };

/* Whom one meets on the way. */
#define ENCOUNTER_GROUPS 0x711190
#define MAP_GROUPS 0x712870
#define MAP_RATES 0x5F581A
#define EVENT_BATTLES 0x7FF88E
enum { NEW_GROUPS = 0xF0, GROUPS_COUNT = 11, NEW_EVENT_BATTLES = 0xA0, EVENT_BATTLES_COUNT = 57 };
enum { NEW_ITEM_IN_CHEST = 4 };         /* the kind of a chest with one of the new items: contents 0 to 14 */

/* The places that the original's own scripts lead to the new ones from: the esper is given in the first. */
enum { CRUSADER_TOLD = 0x2EA66, AUCTION = 0x31C07, CRUSADER_FOUND = 0x22042, AUCTION_JUMP = 0x14ECC };
enum { CALL = 0xB2, RETURN = 0xFE };
static const uint8_t CRUSADER_COMMANDS[] = { 0xF4, 0x8D, 0x86, 0x45 };
static const uint8_t AUCTION_BEFORE[] = { 0xC0, 0xA4, 0x80, 0xB0, 0x55, 0x01 };

/* What starts a script. */
typedef struct Beginning {
    uint32_t map, script;
    int x, y;                           /* a trigger's */
    const uint8_t *object;              /* an object's record, or NULL; without a script of its own `script` is 0 */
} Beginning;

typedef struct Beginnings {
    Beginning all[TRIGGER_COUNT];
    size_t count;
} Beginnings;

static bool is_among(uint32_t number, const uint32_t *numbers, size_t count)
{
    for (size_t n = 0; n < count; n++) {
        if (numbers[n] == number) {
            return true;
        }
    }
    return false;
}

static void begin(Beginnings *beginnings, Beginning one)
{
    beginnings->all[beginnings->count++] = one;
    if (one.script) {
        script_follow(one.script);
    }
}

static void read_entrances(uint32_t entrances[MAPS])
{
    for (uint32_t n = 0; n < ENTRANCE_COUNT; n++) {
        uint32_t map = rom16(ENTRANCES + 6 * n), place = rom32(ENTRANCES + 6 * n + 2);
        if (map < MAPS && (map >= OLD_MAPS || is_among(map, ENTRANCE_MAPS, COUNT(ENTRANCE_MAPS)))) {
            entrances[map] = place == SCRIPT_SKIPS ? SCRIPT_SKIPS_TO : place;
        }
    }
    for (uint32_t n = 0; n < ENTRANCE_COUNT; n++) {
        uint32_t map = rom16(ENTRANCES + 6 * n);
        if (map < MAPS && entrances[map]) {
            script_follow(entrances[map]);
        }
    }
}

static void read_objects(Beginnings *objects)
{
    for (uint32_t n = 0; n < OBJECT_COUNT; n++) {
        const uint8_t *record = rom_at(OBJECTS + n * OBJECT_THERE, OBJECT_THERE);
        uint32_t map = word_at(record, 9);
        if (map >= OLD_MAPS || is_among(map, OBJECT_MAPS, COUNT(OBJECT_MAPS))) {
            bool special = record[4] >> 7 && !(record[7] >> 6);         /* it has something else in the place's place */
            begin(objects, (Beginning){ .map = map, .object = record,
                                        .script = special ? 0 : bits_at(record, 0, 18) });
        }
    }
}

static void read_triggers(Beginnings *triggers)
{
    for (uint32_t n = 0; n < TRIGGER_COUNT; n++) {
        uint32_t at = TRIGGERS + 8 * n, map = rom16(at);
        int x = rom8(at + 2), y = rom8(at + 3);
        bool wanted = map >= OLD_MAPS;
        for (size_t square = 0; square < COUNT(TRIGGER_SQUARES); square++) {
            wanted |= TRIGGER_SQUARES[square].map == map && TRIGGER_SQUARES[square].x == x
                && TRIGGER_SQUARES[square].y == y;
        }
        if (wanted) {
            begin(triggers, (Beginning){ .map = map, .script = rom32(at + 4), .x = x, .y = y });
        }
    }
}

/* Lists by map with more behind what each has. */
static void lengthen(const char *starts_name, const char *name, const Bytes more[MAPS])
{
    Bytes before = section(name), starts_before = section(starts_name), starts = { 0 }, all = { 0 };
    size_t element = section_element(name), maps = starts_before.size / 2 - 1;
    put16(&starts, 0);
    for (size_t map = 0; map < MAPS; map++) {
        if (map < maps) {
            size_t start = word_at(starts_before.data, map * 2), end = word_at(starts_before.data, map * 2 + 2);
            put(&all, before.data + start * element, (end - start) * element);
        }
        put(&all, more[map].data, more[map].size);
        put16(&starts, (int)(all.size / element));
    }
    section_change(starts_name, &starts);
    section_change(name, &all);
}

static Bytes *rows_by_map(void)
{
    return memory(MAPS * sizeof(Bytes));
}

static Bytes *rows_of(Bytes *rows, const Beginning *one)
{
    if (one->map >= MAPS) {
        fail("there is no map %u", (unsigned)one->map);
    }
    return &rows[one->map];
}

static void put_place(Bytes *out, uint32_t place)
{
    put16(out, (int)(place & 0xFFFF));
    put8(out, (int)(place >> 16));
}

static void put_call(Bytes *out, uint32_t place)
{
    put8(out, CALL);
    put_place(out, place);
}

/* A short script of our own; its place. */
static uint32_t own_script(Bytes *commands)
{
    uint32_t place = (uint32_t)section_count("event_script");
    put8(commands, RETURN);
    section_add("event_script", commands);
    return place;
}

static void change_script(uint32_t at, const uint8_t *before, size_t size, const Bytes *after)
{
    Bytes script = section("event_script");
    if (memcmp(script.data + at, before, size) != 0) {
        fail("the script at %05X is not what it was", (unsigned)at);
    }
    section_put("event_script", at, after);
}

/* What the original has at entering a map goes on being done; the new script comes before it. */
static void change_entrances(const uint32_t entrances[MAPS])
{
    Bytes entered = section("map_entrance_scripts");
    entered.size = OLD_MAPS * 4;
    put_zeros(&entered, (MAPS - OLD_MAPS) * 4);
    for (uint32_t map = 0; map < MAPS; map++) {
        if (entrances[map]) {
            uint32_t place = script_moved(entrances[map]), before = bits_at(entered.data + map * 4, 0, 32);
            if (before) {
                Bytes both = { 0 };
                put_call(&both, place);
                put_call(&both, before);
                place = own_script(&both);
            }
            write32_at(&entered, map, place);
        }
    }
    section_change("map_entrance_scripts", &entered);
}

/* The new scripts, and what starts them. */
static void add_scripts(void)
{
    uint32_t entrances[MAPS] = { 0 };
    Beginnings *objects = memory(sizeof *objects), *triggers = memory(sizeof *triggers);
    Blocks messages = section_blocks("dialog_messages");
    scripts_begin((uint32_t)section_count("event_script"), &messages);
    read_entrances(entrances);
    read_objects(objects);
    read_triggers(triggers);
    script_follow(CRUSADER_TOLD);
    script_follow(AUCTION);
    Bytes scripts = scripts_finish();
    section_add("event_script", &scripts);
    change_entrances(entrances);

    Bytes *object_rows = rows_by_map(), *trigger_rows = rows_by_map();
    for (size_t n = 0; n < objects->count; n++) {
        const Beginning *one = &objects->all[n];
        Bytes *rows = rows_of(object_rows, one);
        size_t at = rows->size;
        put_map_object(rows, one->object);
        if (one->script) {
            write32_at(&(Bytes){ .data = rows->data + at }, 0, script_moved(one->script));
        }
    }
    lengthen("map_object_starts", "map_objects", object_rows);
    for (size_t n = 0; n < triggers->count; n++) {
        const Beginning *one = &triggers->all[n];
        Bytes *rows = rows_of(trigger_rows, one);
        put32(rows, script_moved(one->script));
        put8(rows, one->x);
        put8(rows, one->y);
        put_zeros(rows, 2);
    }
    lengthen("map_trigger_starts", "map_triggers", trigger_rows);

    Bytes told = { 0 }, call = { 0 }, auction = { 0 };
    put(&told, CRUSADER_COMMANDS, sizeof CRUSADER_COMMANDS);
    put_call(&told, script_moved(CRUSADER_TOLD));
    put_call(&call, own_script(&told));
    change_script(CRUSADER_FOUND, CRUSADER_COMMANDS, sizeof CRUSADER_COMMANDS, &call);
    put(&auction, AUCTION_BEFORE, 3);
    put_place(&auction, script_moved(AUCTION));
    change_script(AUCTION_JUMP, AUCTION_BEFORE, sizeof AUCTION_BEFORE, &auction);
}

static void add_layouts(void)
{
    Blocks layouts = section_blocks("map_layouts");
    for (uint32_t n = OLD_LAYOUTS; n < LAYOUTS; n++) {
        Bytes layout = unpack(LAYOUT_DATA + rom24(LAYOUT_PLACES + n * 3));
        add_block(&layouts, &layout);
    }
    section_change_blocks("map_layouts", &layouts);
}

static void add_properties(void)
{
    const uint8_t *masks = rom_at(SIZE_MASKS, 4);
    Bytes added = { 0 };
    for (size_t n = 0; n < COUNT(CHANGED_MAPS); n++) {
        Bytes record = { 0 };
        put_properties(&record, rom_at(PROPERTIES + CHANGED_MAPS[n] * PROPERTY_BYTES, PROPERTY_BYTES), masks);
        section_put("map_property_records", CHANGED_MAPS[n], &record);
    }
    for (uint32_t n = OLD_MAPS; n < MAPS; n++) {
        put_properties(&added, rom_at(PROPERTIES + n * PROPERTY_BYTES, PROPERTY_BYTES), masks);
    }
    section_add("map_property_records", &added);
}

static void put_new_chest(Bytes *out, const uint8_t *chest)
{
    if (chest[3] & 0x04) {
        put(out, chest, 2);
        put16(out, word_at(chest, 2) & 0x1FF);
        put8(out, NEW_ITEM_IN_CHEST);
        put8(out, chest[4]);
    } else {
        put_chest(out, chest);
    }
}

static void add_exits_and_chests(void)
{
    Bytes *exits = rows_by_map(), *chests = rows_by_map();
    for (uint32_t map = 0; map < MAPS; map++) {
        if (map < OLD_MAPS && !is_among(map, EXIT_MAPS, COUNT(EXIT_MAPS))) {
            continue;
        }
        for (uint32_t at = rom16(LONG_EXITS + map * 2); at < rom16(LONG_EXITS + map * 2 + 2); at += 7) {
            put_long_exit(&exits[map], rom_at(LONG_EXITS + at, 7));
        }
        if (map >= OLD_MAPS && map < MAPS - 1) {                        /* none in the last */
            for (uint32_t at = rom16(CHEST_STARTS + map * 2); at < rom16(CHEST_STARTS + map * 2 + 2); at += 5) {
                put_new_chest(&chests[map], rom_at(CHESTS + at, 5));
            }
        }
    }
    lengthen("long_exit_starts", "long_exits", exits);
    lengthen("chest_starts", "chests", chests);
}

static void add_encounters(void)
{
    Bytes encounters = { 0 };
    put_rom_at("encounter_groups", NEW_GROUPS, ENCOUNTER_GROUPS, 8 * GROUPS_COUNT);
    for (uint32_t map = OLD_MAPS; map < MAPS; map++) {
        put8(&encounters, rom8(MAP_GROUPS + map));
        put8(&encounters, rom8(MAP_RATES + map / 4) >> 2 * (map & 3) & 3);
    }
    section_put("map_encounters", OLD_MAPS, &encounters);
    put_rom_at("event_battle_groups", NEW_EVENT_BATTLES, EVENT_BATTLES, 4 * EVENT_BATTLES_COUNT);
}

/* ---- the monsters ---- */

enum { OLD_MONSTERS = 384, OLD_BATTLES = 576, OLD_COLOURS = 768, NEW_MONSTERS = MONSTERS - OLD_MONSTERS };
#define MONSTER_RECORDS 0x73798A
#define MONSTER_LOOT 0x71BB9C
#define CONTROL_ATTACKS 0x726B86
#define SKETCH_ATTACKS 0x5F78EE
#define ATTACK_LOOKS 0x71C238
#define FOOT_OFFSETS 0x5FC120
#define MONSTER_SCRIPTS 0x727FD8
#define MONSTER_SCRIPT_DATA 0x728326
#define BATTLE_RECORDS 0x61B928
#define FORMATIONS 0x61C33C
enum { FORMATION_BYTES = 15, BATTLE_GILGAMESH = 0x27E, OLD_BATTLE_SONGS = 8, OLD_SONGS = 85 };
enum { STEP_BYTES = 4, SCRIPT_END = 0xFF, NO_SCRIPT_STEP = 0xFFFF };

/* Pictures: records of three numbers, then the colours, eight to a row. The new monsters' are so many behind their
 * numbers; between them and the others are those that the espers show themselves with. */
#define PICTURES 0x6E7004
#define PICTURE_ART 0x58FF64
#define SHAPES 0x6EAA90
enum { PICTURE_BYTES = 6, PICTURES_FURTHER = 36, NEW_COLOURS = 687, SIDE = 16, OLD_PICTURES = 416 };

Picture picture_of(uint32_t number)
{
    const uint8_t *record = rom_at(PICTURES + number * PICTURE_BYTES, PICTURE_BYTES);
    int marks = word_at(record, 2), side = marks & 1 ? 16 : 8, used = 0;
    size_t count = 0;
    Picture picture = { .colours = marks >> 4 };
    for (int row = 0; row < side; row++) {
        uint32_t place = SHAPES + word_at(record, 4) + (uint32_t)(row * side / 8);
        int drawn = side == 16 ? rom16(place) : rom8(place);
        for (int column = 0; column < side; column++) {
            int there = drawn >> (side - 1 - column) & 1;
            picture.rows[row] |= there << column;
            count += (size_t)there;
        }
        used |= picture.rows[row];
    }
    while (picture.height < SIDE && picture.rows[picture.height]) {
        picture.height++;
    }
    while (used >> picture.width) {
        picture.width++;
    }
    put_dots(&picture.art, PICTURE_ART + word_at(record, 0) * 16u, count * 32);
    return picture;
}

/* Behind the espers' ones, for each language behind its own. */
static void add_monster_pictures(void)
{
    Bytes records = { 0 }, art = { 0 };
    Found places = { 0 };
    int before = (int)section_count("enemy_picture_tiles");
    for (uint32_t n = OLD_MONSTERS; n < MONSTERS; n++) {
        Picture picture = picture_of(n + PICTURES_FURTHER);
        int fresh = before + (int)(art.size / DOTS), place = *found(&places, picture.art.data, picture.art.size, fresh);
        if (place == fresh) {
            put(&art, picture.art.data, picture.art.size);
        }
        put32(&records, (uint32_t)place);
        put16(&records, picture.colours - NEW_COLOURS + OLD_COLOURS);
        put8(&records, picture.width);
        put8(&records, picture.height);
        for (int row = 0; row < SIDE; row++) {
            put16(&records, picture.rows[row]);
        }
    }
    section_add("enemy_pictures", &records);
    section_add("enemy_picture_tiles", &art);
}

/* Each new monster's two scripts, behind the others. */
static void add_monster_scripts(void)
{
    Bytes steps = section("script_steps"), starts = { 0 };
    for (uint32_t n = OLD_MONSTERS; n < MONSTERS; n++) {
        put16(&starts, (int)(steps.size / STEP_BYTES));
        uint32_t behind = put_monster_script(&steps, MONSTER_SCRIPT_DATA + rom16(MONSTER_SCRIPTS + n * 2));
        if (rom8(behind) == SCRIPT_END) {
            put16(&starts, NO_SCRIPT_STEP);
        } else {
            put16(&starts, (int)(steps.size / STEP_BYTES));
            put_monster_script(&steps, behind);
        }
    }
    section_change("script_steps", &steps);
    section_add("monster_scripts", &starts);
}

static void add_battles(void)
{
    Bytes battles = { 0 }, monsters = { 0 }, places = { 0 }, song = { 0 };
    for (uint32_t n = OLD_BATTLES; n < BATTLES; n++) {
        put_battle(&battles, rom_at(BATTLE_RECORDS + n * 4, 4));
        if (n == BATTLE_GILGAMESH) {
            battles.data[battles.size - 1] = OLD_BATTLE_SONGS;
        }
        const uint8_t *formation = rom_at(FORMATIONS + n * FORMATION_BYTES, FORMATION_BYTES);
        put_formation_monsters(&monsters, formation);
        put_battle_formation(&places, formation);
    }
    section_add("battle_records", &battles);
    section_add("formation_records", &monsters);
    section_add("battle_formations", &places);
    put8(&song, OLD_SONGS);                     /* he has a song of his own */
    section_add("battle_songs", &song);
}

static void add_monsters(void)
{
    Bytes records = { 0 }, feet = { 0 };
    for (uint32_t n = OLD_MONSTERS; n < MONSTERS; n++) {
        put_monster(&records, rom_at(MONSTER_RECORDS + n * 32, 32));
    }
    section_add("monster_records", &records);
    add_rom("monster_loot", MONSTER_LOOT + OLD_MONSTERS * 4, NEW_MONSTERS * 4);
    add_rom("control_attacks", CONTROL_ATTACKS + OLD_MONSTERS * 4, NEW_MONSTERS * 4);
    add_rom("sketch_attacks", SKETCH_ATTACKS + OLD_MONSTERS * 2, NEW_MONSTERS * 2);
    add_rom("monster_attack_looks", ATTACK_LOOKS + OLD_MONSTERS, NEW_MONSTERS);
    put_rom(&feet, FOOT_OFFSETS + OLD_MONSTERS, NEW_MONSTERS);
    put_behind("monster_foot_offsets", OLD_MONSTERS, &feet);
    add_monster_scripts();
    add_monster_pictures();
    add_rom("enemy_palette_colours", PICTURE_COLOURS + 16 * NEW_COLOURS, 16 * (COLOURS - OLD_COLOURS));
    add_battles();
}

/* The first monster of each name. */
static void change_name_kinds(void)
{
    Bytes names = section("monster_names"), out = { 0 };
    size_t letters = section_element("monster_names");
    Found first = { 0 };
    for (int n = 0; n < (int)(names.size / letters); n++) {
        put16(&out, *found(&first, names.data + (size_t)n * letters, letters, n));
    }
    section_change("monster_name_kinds", &out);
}

/* ---- things, spells, espers ---- */

enum { OLD_ITEMS = 256, OLD_SPELLS = 54, OLD_ESPERS = 27, SUMMONS = 8, NEW_ITEMS = ITEMS - OLD_ITEMS };
enum { ITEM = 30, ATTACK = 14, ATTACK_EFFECT = 9, ESPER = 11 };         /* bytes, and where in an attack's */
#define ITEM_RECORDS 0x62CC64
#define ITEM_LOOKS 0x629CAA
#define ATTACK_RECORDS 0x62BC34
#define SUMMON_RECORDS 0x62CBAE
#define ESPER_RECORDS 0x62A480
#define ESPER_ORDER 0x62CC40
#define MATCHES 0x62A618

/* An attack's own effect, of AttackEffect in src/battle/battle_rules.h of the game. */
static int effect_of(int there)
{
    enum { NO_EFFECT = 0, EFFECT_NEEDLES = 0x1A, EFFECT_VALOR = 88 };
    switch (there) {
    case 0xFF:
        return NO_EFFECT;
    case 0x1A:
    case 0x59:
    case 0x5A:
        return EFFECT_NEEDLES;
    case 0x5B:
        return EFFECT_VALOR;
    }
    fail("a new attack has the effect %02X, which there is not", (unsigned)there);
}

static void add_attacks(void)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < SPELLS - OLD_SPELLS + SUMMONS; n++) {
        uint8_t record[ATTACK];
        uint32_t spell = OLD_SPELLS + n;
        memcpy(record, rom_at(spell < SPELLS ? ATTACK_RECORDS + spell * ATTACK
                                             : SUMMON_RECORDS + (spell - SPELLS) * ATTACK, ATTACK), ATTACK);
        record[ATTACK_EFFECT] = (uint8_t)effect_of(record[ATTACK_EFFECT]);
        put_attack(&out, record);
    }
    section_add("attack_records", &out);
}

/* Whom each new thing brings at the colosseum and what is won, with bits that make either a number from 256 on. */
static void add_matches(int rivals[NEW_ITEMS])
{
    Bytes out = { 0 }, places = { 0 };
    for (uint32_t n = 0; n < NEW_ITEMS; n++) {
        const uint8_t *match = rom_at(MATCHES + (OLD_ITEMS + n) * 4, 4);
        rivals[n] = match[0] | (match[1] >> 4 & 1) << 8;
        put_match(&out, rivals[n], match[2] | (match[1] & 1) << 8, match[3] != 0);
    }
    section_add("colosseum_matches", &out);
    put_zeros(&places, 2 * (RIVALS - 256));
    section_add("arena_places", &places);
}

static void add_things(int rivals[NEW_ITEMS])
{
    Bytes items = { 0 }, looks = { 0 }, order = { 0 };
    for (uint32_t n = OLD_ITEMS; n < ITEMS; n++) {
        put_item(&items, rom_at(ITEM_RECORDS + n * ITEM, ITEM));
        put_item_look(&looks, rom8(ITEM_LOOKS + 1 + n));
    }
    section_add("item_records", &items);
    section_add("item_looks", &looks);
    add_attacks();
    add_rom("esper_records", ESPER_RECORDS + OLD_ESPERS * ESPER, (ESPERS - OLD_ESPERS) * ESPER);
    for (uint32_t n = 0; n < ESPERS; n++) {
        put8(&order, rom8(ESPER_ORDER + n) - 1);
    }
    section_change("esper_list_order", &order);
    add_matches(rivals);
}

/* The pictures of all rivals but the far one's lie by number already; some are rivals only now. */
static void add_rival_pictures(const int rivals[NEW_ITEMS])
{
    Bytes pictures = section("rival_pictures"), tiles = section("rival_tiles");
    size_t element = section_element("rival_pictures");
    put_zeros(&pictures, element * (RIVALS - 256));
    for (size_t n = 0; n < NEW_ITEMS; n++) {
        uint8_t *there = pictures.data + (size_t)rivals[n] * element;
        bool empty = true;
        for (size_t at = 0; at < element; at++) {
            empty = empty && there[at] == 0;
        }
        if (empty) {
            Bytes picture = { 0 };
            put_rival(&picture, (uint32_t)rivals[n], &tiles);
            memcpy(there, picture.data, element);
        }
    }
    section_change("rival_pictures", &pictures);
    section_change("rival_tiles", &tiles);
}

/* ---- the words ---- */

/* In the dialogue's store: where each kind begins, counted from its first. */
enum {
    TITLE_TEXTS = 5547, SPELL_NAMES = 5101, ACT_NAMES = 5392, MONSTER_NAMES = 5670, MONSTER_ATTACKS = 3262,
    ENEMY_TEXTS = 3685,
    ONLY_LETTERS = 3251                 /* a message that shows letters, which nobody says */
};
/* And in the menus'. */
enum {
    ITEM_NAMES = 378, ITEM_TEXTS = 1529, CROWN_NAME = 1480, CROWN_TEXT = 1891, NEW_SPELL_NAMES = 2648,
    NEW_ESPER_NAMES = 2651, NEW_SPELL_TEXTS = 2655, NEW_ESPER_TEXTS = 2658
};
enum { ESPER_ACTS = 4 };                /* of the acts, the first ones are what each esper's is called */
enum { FIRST_SAID = 141, BEHIND_SAID = 160 };           /* what the new monsters say */
enum { JAPANESE_ACT_LETTERS = 9 };      /* the longest new names; the others have eight */

static void add_messages(void)
{
    Bytes widths = g_japanese ? NOTHING_THERE : section("letter_widths");
    Blocks messages = section_blocks("dialog_messages"), titles = section_blocks("map_titles");
    for (uint32_t n = MESSAGES; n < MESSAGES + NEW_MESSAGES; n++) {
        if (n == ONLY_LETTERS) {
            put8(&messages.data, 0);
        } else {
            put_dialogue(&messages.data, advance_text(DIALOGUE, n), widths.data);
        }
        block_ends(&messages);
    }
    for (uint32_t n = 0; n < TITLES - OLD_TITLES; n++) {
        put_dialogue(&titles.data, advance_text(DIALOGUE, TITLE_TEXTS + n), widths.data);
        block_ends(&titles);
    }
    section_change_blocks("dialog_messages", &messages);
    section_change_blocks("map_titles", &titles);
}

static void put_names(Bytes *out, const char *section_name, Store store, uint32_t first, uint32_t count)
{
    for (uint32_t n = 0; n < count; n++) {
        put_name(out, advance_text(store, first + n), section_element(section_name));
    }
}

static void widen_names(const char *name, size_t element)
{
    Bytes names = section(name), out = { 0 };
    size_t narrow = section_element(name);
    for (size_t at = 0; at < names.size; at += narrow) {
        put(&out, names.data + at, narrow);
        for (size_t more = narrow; more < element; more++) {
            put8(&out, BLANK);
        }
    }
    section_widen(name, &out, element);
}

static void add_names(void)
{
    Bytes attacks = { 0 }, acts = { 0 }, espers = { 0 }, monsters = { 0 }, blows = { 0 }, items = { 0 }, spells = { 0 };
    Bytes crown = { 0 };
    if (g_japanese) {
        widen_names("attack_names", JAPANESE_ACT_LETTERS);
        widen_names("enemy_attack_names", JAPANESE_ACT_LETTERS);
    }
    put_names(&attacks, "attack_names", DIALOGUE, SPELL_NAMES + OLD_SPELLS, SPELLS - OLD_SPELLS);
    put_names(&attacks, "attack_names", DIALOGUE, ACT_NAMES, SUMMONS);
    section_add("attack_names", &attacks);
    put_names(&acts, "summon_act_names", DIALOGUE, ACT_NAMES, ESPER_ACTS);
    section_add("summon_act_names", &acts);
    put_names(&espers, "esper_names", MENUS, NEW_ESPER_NAMES, ESPERS - OLD_ESPERS);
    section_add("esper_names", &espers);
    put_names(&monsters, "monster_names", DIALOGUE, MONSTER_NAMES + OLD_MONSTERS, NEW_MONSTERS);
    put_behind("monster_names", OLD_MONSTERS, &monsters);
    put_names(&blows, "enemy_attack_names", DIALOGUE, MONSTER_ATTACKS + OLD_MONSTERS, NEW_MONSTERS);
    put_behind("enemy_attack_names", OLD_MONSTERS, &blows);
    for (uint32_t n = OLD_ITEMS; n < ITEMS; n++) {
        put_item_name(&items, ITEM_NAMES + n, section_element("item_names") - 1);
    }
    section_add("item_names", &items);
    for (uint32_t n = 0; n < SPELLS - OLD_SPELLS; n++) {
        put_spell_name(&spells, NEW_SPELL_NAMES + n, section_element("spell_names") - 1);
    }
    section_add("spell_names", &spells);
    put_name(&crown, advance_text(MENUS, CROWN_NAME), section_element("rare_item_names"));
    section_put("rare_item_names", RARE_ITEMS - 1, &crown);
}

static void put_explained(Blocks *blocks, uint32_t first, uint32_t count)
{
    for (uint32_t n = 0; n < count; n++) {
        Text text = advance_text(MENUS, first + n);
        put_menu_text(&blocks->data, &text);
        block_ends(blocks);
    }
}

static void add_explained(const char *name, uint32_t first, uint32_t count)
{
    Blocks blocks = section_blocks(name);
    put_explained(&blocks, first, count);
    section_change_blocks(name, &blocks);
}

/* What is new to read, in the language that is read. */
static void add_words(void)
{
    Blocks rare = section_blocks("rare_item_texts"), said = section_blocks("enemy_texts"), all_rare = { 0 };
    Blocks all_said = { 0 };
    advance_letters();
    add_messages();
    add_names();
    add_explained("item_texts", ITEM_TEXTS + OLD_ITEMS, NEW_ITEMS);
    add_explained("spell_texts", NEW_SPELL_TEXTS, SPELLS - OLD_SPELLS);
    add_explained("esper_texts", NEW_ESPER_TEXTS, ESPERS - OLD_ESPERS);
    for (size_t n = 0; n < blocks_count(&rare); n++) {
        Bytes text = block_of(&rare, n);
        if (n == RARE_ITEMS - 1) {
            put_explained(&all_rare, CROWN_TEXT, 1);
        } else {
            add_block(&all_rare, &text);
        }
    }
    section_change_blocks("rare_item_texts", &all_rare);
    for (uint32_t n = 0; n < blocks_count(&said); n++) {
        Bytes text = block_of(&said, n);
        if (n >= FIRST_SAID && n < BEHIND_SAID) {
            put_said(&all_said.data, advance_text(DIALOGUE, ENEMY_TEXTS + n));
            block_ends(&all_said);
        } else {
            add_block(&all_said, &text);
        }
    }
    section_change_blocks("enemy_texts", &all_said);
}

/* ---- all of it ---- */

/* A section with room for what is new, and how many entries it has then: where nothing is new, empty ones are added.
 * The Japanese version's rare items were more from the start. */
typedef struct Room {
    const char *name;
    size_t count;
} Room;

static const Room ROOM[] = {
    { "map_property_records", MAPS }, { "map_entrance_scripts", MAPS },
    { "monster_records", MONSTERS }, { "monster_loot", MONSTERS }, { "control_attacks", MONSTERS },
    { "sketch_attacks", MONSTERS }, { "monster_attack_looks", MONSTERS }, { "monster_foot_offsets", MONSTERS },
    { "enemy_attack_names", MONSTERS }, { "monster_scripts", MONSTERS }, { "monster_names", MONSTERS },
    { "monster_name_kinds", MONSTERS }, { "enemy_pictures", OLD_PICTURES + NEW_MONSTERS },
    { "enemy_palette_colours", COLOURS },
    { "battle_records", BATTLES }, { "formation_records", BATTLES }, { "battle_formations", BATTLES },
    { "battle_songs", OLD_BATTLE_SONGS + 1 },
    { "item_records", ITEMS }, { "item_names", ITEMS }, { "item_looks", ITEMS },
    { "attack_records", ATTACKS }, { "attack_names", ATTACKS - 81 }, { "summon_act_names", ESPERS },
    { "spell_names", SPELLS }, { "esper_records", ESPERS }, { "esper_names", ESPERS }, { "esper_list_order", ESPERS },
    { "colosseum_matches", ITEMS }, { "arena_places", RIVALS }, { "rival_pictures", RIVALS },
    { "anim_scripts", 0xCF50 + 0xD59 + 0x66 }, { "animation_records", 417 }, { "weapon_animations", 108 },
    { "anim_pictures", 675 }, { "sound_songs", OLD_SONGS + 1 }, { "sound_instruments", 97 },
};
static const Room BLOCK_ROOM[] = {
    { "map_layouts", LAYOUTS }, { "map_titles", TITLES }, { "dialog_messages", MESSAGES + NEW_MESSAGES },
    { "item_texts", ITEMS }, { "spell_texts", SPELLS }, { "esper_texts", ESPERS },
};
/* Where the entries of each map or frame begin, and where the last one's end: these go on with nothing in them. */
static const Room RUNS[] = {
    { "tile_exit_starts", MAPS + 1 }, { "long_exit_starts", MAPS + 1 }, { "chest_starts", MAPS + 1 },
    { "map_object_starts", MAPS + 1 }, { "map_trigger_starts", MAPS + 1 }, { "anim_frame_starts", FRAMES + 1 },
};

static void make_room(void)
{
    for (size_t n = 0; n < COUNT(ROOM); n++) {
        size_t there = section_count(ROOM[n].name);
        if (there > ROOM[n].count) {
            fail("%s has more entries than there is room for", ROOM[n].name);
        }
        if (there < ROOM[n].count) {
            Bytes empty = { 0 };
            put_zeros(&empty, section_element(ROOM[n].name) * (ROOM[n].count - there));
            section_add(ROOM[n].name, &empty);
        }
    }
    for (size_t n = 0; n < COUNT(BLOCK_ROOM); n++) {
        Blocks blocks = section_blocks(BLOCK_ROOM[n].name);
        while (blocks_count(&blocks) < BLOCK_ROOM[n].count) {
            put8(&blocks.data, 0);
            block_ends(&blocks);
        }
        section_change_blocks(BLOCK_ROOM[n].name, &blocks);
    }
    for (size_t n = 0; n < COUNT(RUNS); n++) {
        Bytes starts = section(RUNS[n].name);
        size_t element = section_element(RUNS[n].name);
        while (starts.size / element < RUNS[n].count) {
            uint8_t last[4];
            memcpy(last, starts.data + starts.size - element, element);
            put(&starts, last, element);
        }
        section_change(RUNS[n].name, &starts);
    }
}

/* Room for two more rare items in English, and for a letter more. */
static void widen_rare_items(void)
{
    Bytes blanks = { 0 };
    widen_names("rare_item_names", RARE_LETTERS);
    for (int n = 0; n < RARE_LETTERS * (RARE_ITEMS - OLD_RARE_ITEMS); n++) {
        put8(&blanks, BLANK);
    }
    section_add("rare_item_names", &blanks);
    Blocks texts = section_blocks("rare_item_texts");
    while (blocks_count(&texts) < RARE_ITEMS) {
        put8(&texts.data, 0);
        block_ends(&texts);
    }
    section_change_blocks("rare_item_texts", &texts);
}

static void work_on(bool japanese)
{
    read_from(japanese);
    pack_into(japanese);
}

static void add_new_things(void)
{
    int rivals[NEW_ITEMS];
    add_scripts();
    add_layouts();
    add_properties();
    add_exits_and_chests();
    add_encounters();
    add_monsters();
    change_name_kinds();
    add_things(rivals);
    add_rival_pictures(rivals);
    add_animations();
    add_song();

    /* the Japanese version's pictures lie elsewhere among its own; the rivals are the original's */
    pack_into(true);
    add_monster_pictures();
    add_animation_pictures();
    read_from(true);
    add_rival_pictures(rivals);
}

void convert_bonus(void)
{
    enum { QUESTIONS = MESSAGES + NEW_MESSAGES - 3 };
    bool there = has_advance();
    sections_same_begin();
    work_on(false);
    widen_rare_items();
    add_empty_summons();
    size_t room = section_count("event_script") + SCRIPT_ROOM;
    for (int japanese = 0; there && japanese < 2; japanese++) {
        work_on(japanese);
        add_words();
    }
    work_on(false);
    uint32_t after_the_end = add_scripts_after_the_end(QUESTIONS, there);
    if (there) {
        add_new_things();
    }
    for (int japanese = 0; japanese < 2; japanese++) {
        work_on(japanese);
        make_room();
        if (!there) {
            add_questions(QUESTIONS);
        }
    }
    work_on(false);
    Bytes script = section("event_script"), places = { 0 };
    if (script.size > room) {
        fail("the scripts are longer than their room");
    }
    while (script.size < room) {
        put8(&script, RETURN);
    }
    section_change("event_script", &script);
    sections_same_end();
    put32(&places, there);
    put32(&places, after_the_end);
    pack_bytes("bonus_places", &places, 4);
}
