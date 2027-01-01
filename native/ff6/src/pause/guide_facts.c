/* guide_facts.c: which entries the guide has now, and what is told of chests and monsters (guide_facts.h). */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "battle/battle_rules.h"
#include "data/battle_script_tables.h"
#include "data/bonus_tables.h"
#include "data/btlgfx_menus_tables.h"
#include "data/btlgfx_targets_tables.h"
#include "data/field_frame_tables.h"
#include "data/field_map_tables.h"
#include "data/world_rides_tables.h"
#include "field/field_map.h"
#include "pause/guide_facts.h"
#include "pause/guide_texts.h"
#include "pause/pause_art.h"
#include "system/game.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

enum { FLAG_RUIN = 0x0A4, FLAG_ESPERS_KNOWN = 0x053, FLAG_ROSTER_HAS = 0x2F0 };
enum { DRAGONS_LEFT = 6 };              /* game.event_numbers */

/* ---- texts that are put together ---- */

enum { ROOM = 32768, NAME_BYTES = 40 };
static char room[ROOM];
static size_t room_used;

/* More at the end of the text that is being written. What finds no room is left out. */
__attribute__((format(printf, 1, 2))) static void add(const char *format, ...)
{
    va_list values;
    int bytes;

    va_start(values, format);
    bytes = vsnprintf(&room[room_used], ROOM - room_used, format, values);
    va_end(values);
    if (bytes > 0 && room_used + (size_t)bytes + 1 < ROOM) {
        room_used += (size_t)bytes;
    }
    room[room_used] = '\0';
}

/* Where a new text begins, and its end, which keeps it. */
static const char *begin_text(void)
{
    room[room_used] = '\0';
    return &room[room_used];
}

static void end_text(void)
{
    if (room_used + 1 < ROOM) {
        room_used++;
    }
}

static void add_item(unsigned item)
{
    char name[NAME_BYTES];

    art_name(name, sizeof name, &item_names[item][1], ITEM_NAME_LETTERS - 1);
    add("%s", name);
}

static const char *monster_name(unsigned monster)
{
    enum { ENGLISH = 10, JAPANESE = 8 };
    char name[NAME_BYTES];
    const char *text = begin_text();

    art_name(name, sizeof name, monster_names[monster], VER(ENGLISH, JAPANESE));
    add("%s", name);
    end_text();
    return text;
}

/* ---- the list being filled ---- */

typedef struct List { GuideEntry *entries; unsigned count; } List;

static void put(List *list, u16 id, const char *title, const char *hint, const char *answer, bool done)
{
    if (list->count < GUIDE_ENTRIES) {
        list->entries[list->count++] = (GuideEntry){
            .title = title, .hint = hint, .answer = answer, .id = id, .done = done
        };
    }
}

static void put_text(List *list, u16 id, const GuideText *text, bool done)
{
    put(list, id, in_words(&text->title), in_words(&text->hint), in_words(&text->answer), done);
}

static bool flag_set(u16 flag)
{
    return flag == FLAG_ALWAYS || (flag != FLAG_NEVER && event_flag(flag));
}

static bool in_ruin(void)
{
    return event_flag(FLAG_RUIN);
}

/* ---- the next step ---- */

/* The last step that has come. */
static unsigned step_now(const GuideStep *steps, unsigned count)
{
    unsigned now = 0;

    for (unsigned n = 0; n < count; n++) {
        if (flag_set(steps[n].flag) || flag_set(steps[n].or_flag)) {
            now = n;
        }
    }
    return now;
}

/* From the end of the river until Terra has left Narshe the party's three ways are told of, and when all have come
   together, what they came for. */
static bool put_scenarios(List *list)
{
    enum { FLAG_PARTED = 0x01A, FLAG_TERRA_GONE = 0x046, FIRST_ID = 128 };
    static const GuideText cliffs = {
        { "The frozen esper", "こおりの げんじゅう" },
        { "All have come to Narshe, and so has Kefka.", "みんなが ナルシェに そろいました ケフカも きます" },
        { "Speak with Banon and make three parties on the cliff. Place them across the ways up and send the strongest "
          "against Kefka. Nobody may reach Banon.",
          "バナンと はなし 3つの パーティを つくります\nみちを ふさぎ つよい パーティで ケフカを たおします\n"
          "バナンの ところへ いかせては いけません" }
    };
    unsigned done = 0;

    if (!event_flag(FLAG_PARTED) || event_flag(FLAG_TERRA_GONE)) {
        return false;
    }
    for (unsigned n = 0; n < GUIDE_SCENARIOS; n++) {
        done += event_flag(guide_scenarios[n].flag);
    }
    if (done == GUIDE_SCENARIOS) {
        put_text(list, FIRST_ID + GUIDE_SCENARIOS, &cliffs, false);
        return true;
    }
    for (unsigned n = 0; n < GUIDE_SCENARIOS; n++) {
        put_text(list, (u16)(FIRST_ID + n), &guide_scenarios[n].text, event_flag(guide_scenarios[n].flag));
    }
    return true;
}

static void gather_next(List *list)
{
    enum { RUIN_IDS = 64 };
    unsigned now;

    if (in_ruin()) {
        now = step_now(guide_steps_ruin, guide_steps_ruin_count);
        put_text(list, (u16)(RUIN_IDS + now), &guide_steps_ruin[now].text, false);
    } else if (!put_scenarios(list)) {
        now = step_now(guide_steps_balance, guide_steps_balance_count);
        put_text(list, (u16)now, &guide_steps_balance[now].text, false);
    }
}

/* ---- this place ---- */

static void add_contents(const Chest *chest)
{
    switch ((ChestKind)chest->kind) {
    case CHEST_MONEY:
        add(VER("%u GP", "%uギル"), chest->contents * 100u);
        break;
    case CHEST_ITEM:
        add_item(chest->contents);
        break;
    case CHEST_NEW_ITEM:
        add_item(FIRST_NEW_ITEM + (unsigned)chest->contents);
        break;
    case CHEST_MONSTERS:
        add("%s", VER("Monsters!", "モンスター!"));
        break;
    case CHEST_EMPTY:
        add("%s", VER("Nothing", "からっぽ"));
        break;
    }
}

static void put_chests(List *list)
{
    enum { FIRST_ID = 512 };
    unsigned first = chest_starts[map_number], end = chest_starts[map_number + 1], shut = 0;
    const char *title, *hint, *answer;

    if (first >= end) {
        return;
    }
    answer = begin_text();
    for (unsigned n = first; n < end; n++) {
        if (!bit_get(game.chests, chests[n].flag)) {
            add("%s", shut == 0 ? "" : "\n");
            add_contents(&chests[n]);
            shut++;
        }
    }
    if (shut == 0) {
        add("%s", VER("Nothing is left in them.", "もう なにも ありません"));
    }
    end_text();
    title = begin_text();
    add(VER("Chests %u/%u", "たからばこ %u/%u"), end - first - shut, end - first);
    end_text();
    hint = begin_text();
    if (shut == 0) {
        add("%s", VER("All of them are open.", "すべて あけました"));
    } else {
        add(VER("Still shut here: %u.", "まだ あけていない はこ: %u"), shut);
    }
    end_text();
    put(list, (u16)(FIRST_ID + map_number), title, hint, answer, shut == 0);
}

static void add_elements(const char *name, u8 elements)
{
    static const Words names[] = {
        { "Fire", "ほのお" }, { "Ice", "れいき" }, { "Lightning", "いかずち" }, { "Poison", "どく" }, { "Wind", "かぜ" },
        { "Pearl", "せい" }, { "Earth", "だいち" }, { "Water", "みず" }
    };
    const char *before = ": ";

    if (elements == 0) {
        return;
    }
    add("%s", name);
    for (unsigned n = 0; n < COUNT(names); n++) {
        if (elements >> n & 1) {
            add("%s%s", before, in_words(&names[n]));
            before = VER(", ", " ");
        }
    }
    add("\n");
}

/* What it mostly has, and what now and then. */
static void add_loot(const char *name, u8 common, u8 rare)
{
    if (common == NOTHING && rare == NOTHING) {
        return;
    }
    add("%s: ", name);
    if (common != NOTHING) {
        add_item(common);
    }
    if (rare != NOTHING && rare != common) {
        add("%s%s", common != NOTHING ? VER(", ", " ") : "", VER("rarely ", "まれに "));
        add_item(rare);
    }
    add("\n");
}

static const char *monster_answer(unsigned monster)
{
    const MonsterRecord *record = &monster_records[monster];
    const MonsterLoot *loot = &monster_loot[monster];
    const char *text = begin_text();

    add_elements(VER("Weak to", "じゃくてん"), record->weak);
    add_elements(VER("Absorbs", "きゅうしゅう"), record->absorbs);
    add_elements(VER("Immune to", "むこう"), record->immune & (u8)~record->absorbs);
    add_loot(VER("Steal", "ぬすむ"), loot->common_steal, loot->rare_steal);
    add_loot(VER("Drops", "おとす"), loot->common_spoil, loot->rare_spoil);
    if (*text == '\0') {
        add("%s", VER("Nothing is special about it.", "とくに ありません"));
    }
    end_text();
    return text;
}

static void put_monster(List *list, u16 monster)
{
    const char *title, *hint;

    for (unsigned n = 0; n < list->count; n++) {
        if (list->entries[n].id == monster) {
            return;
        }
    }
    title = monster_name(monster);
    if (*title == '\0') {
        return;                         /* one without a name is a part of another, or for a scene */
    }
    hint = begin_text();
    add(VER("Level %u, %u HP", "レベル %u  HP %u"), monster_records[monster].level, monster_records[monster].hp);
    end_text();
    put(list, monster, title, hint, monster_answer(monster), false);
}

static void put_group(List *list, u8 group)
{
    for (unsigned n = 0; n < FORMATIONS_A_GROUP; n++) {
        const FormationMonsters *formation = &formation_records[encounter_groups[group][n]];

        for (unsigned place = 0; place < MONSTER_PLACES; place++) {
            if (formation->monsters[place] < MONSTER_NAMES) {
                put_monster(list, formation->monsters[place]);
            }
        }
    }
}

/* The part of the world map, 32 squares wide, that the party is in or flies over. */
static const EncounterSquare *world_part(void)
{
    enum { PART = 32, WORLDS = 2 };
    unsigned x = world_place_x / WORLD_SQUARE, y = world_place_y / WORLD_SQUARE;

    if (game.map >= WORLDS) {
        return NULL;
    }
    if (world_view_mode == VIEW_ON_FOOT) {
        x = world_party_place_x >> 8;
        y = world_party_place_y >> 8;
    }
    return &world_encounter_squares[game.map][y / PART % WORLD_SQUARES][x / PART % WORLD_SQUARES];
}

static void put_world_monsters(List *list)
{
    enum { ID_VELDT = 511 };
    static const GuideText veldt = {
        { "The Veldt", "けものがはら" },
        { "Those you have met elsewhere come here.", "ほかの ばしょで あった モンスターが でます" },
        { "Any battle fought before can come again on the Veldt. Gau learns to Rage as the monsters he Leaps at.",
          "いちど たたかった モンスターが また でます\nガウは とびこむと あばれるを おぼえます" }
    };
    const EncounterSquare *part = world_part();
    bool put_already = false;

    if (part == NULL) {
        return;
    }
    for (unsigned kind = 0; kind < WORLD_GROUND_KINDS; kind++) {
        const WorldGround *ground = &world_grounds[kind];
        u8 group = part->groups[ground->group_class];

        if (part->rates[ground->rate_class] == RATE_SAFE) {
            continue;
        }
        if (group != ANY_FORMATION_MET) {
            put_group(list, group);
        } else if (!put_already) {
            put_text(list, ID_VELDT, &veldt, false);
            put_already = true;
        }
    }
}

static void gather_here(List *list)
{
    enum { ID_NOTHING = 510 };
    static const GuideText nothing = {
        { "All is quiet here", "ここは しずかです" },
        { "No chests, and no monsters by chance.", "たからばこも モンスターも いません" },
        { "Look into pots, clocks and dark corners too: not everything lies in a chest.",
          "つぼや とけいや すみも しらべましょう はこの なかだけでは ありません" }
    };

    if (game.map < FIRST_FIELD_MAP) {
        put_world_monsters(list);
    } else if (map_number < MAPS) {
        put_chests(list);
        if (map_property_records[map_number].battles) {
            put_group(list, map_encounters[map_number].group);
        }
    }
    if (list->count == 0) {
        put_text(list, ID_NOTHING, &nothing, false);
    }
}

/* ---- the rest ---- */

static void gather_friends(List *list)
{
    enum { WHO_CAN_BE_HIRED = 0x046 };
    static const GuideText later = {
        { "Friends to come", "これからの なかま" },
        { "The story brings them by itself for now.", "いまは はなしが すすむと あえます" },
        { "Nobody can be missed yet.", "まだ あえなくなる ひとは いません" }
    };

    for (unsigned n = 0; n < guide_friends_count; n++) {
        const GuideFriend *of = &guide_friends[n];

        if (of->in_ruin == in_ruin() && (of->in_ruin || event_flag(WHO_CAN_BE_HIRED))) {
            put_text(list, (u16)n, &of->text, event_flag(FLAG_ROSTER_HAS + of->character));
        }
    }
    if (list->count == 0) {
        put_text(list, (u16)guide_friends_count, &later, false);
    }
}

static const char *esper_name(unsigned esper)
{
    char name[NAME_BYTES];
    const char *text = begin_text();

    art_name(name, sizeof name, esper_names[esper], ESPER_NAME_LETTERS);
    add("%s", name);
    end_text();
    return text;
}

static void gather_espers(List *list)
{
    static const GuideText none = {
        { "Nothing is known yet", "まだ わかりません" },
        { "Espers are a tale of a thousand years ago.", "げんじゅうは 1000ねん まえの はなしです" },
        { "The story tells of them soon enough.", "はなしが すすむと わかります" }
    };
    unsigned count = bonus_there() ? GUIDE_ESPERS : GUIDE_FIRST_BONUS_ESPER;

    if (!event_flag(FLAG_ESPERS_KNOWN)) {
        put_text(list, GUIDE_ESPERS, &none, false);
        return;
    }
    for (unsigned n = 0; n < count; n++) {
        const GuideEsper *of = &guide_espers[n];
        bool has = bit_get(game.espers, n);

        if (has || !of->in_ruin || in_ruin()) {
            put(list, (u16)n, esper_name(n), in_words(&of->hint), in_words(&of->answer), has);
        }
    }
}

static void gather_dragons(List *list)
{
    enum { ID_LEFT = GUIDE_DRAGONS };
    unsigned left = game.event_numbers[DRAGONS_LEFT];
    const char *title = begin_text();

    add(VER("Dragons left: %u", "のこりの りゅう: %u"), left);
    end_text();
    put(list, ID_LEFT, title,
        VER("Eight old dragons are loose in the world.", "8ひきの りゅうが よみがえりました"),
        VER("When the last one falls you are given the esper Crusader.", "すべて たおすと ジハードが てに はいります"),
        left == 0);
    for (unsigned n = 0; n < GUIDE_DRAGONS; n++) {
        const GuideDragon *of = &guide_dragons[n];
        const FormationMonsters *formation =
            &formation_records[event_battle_groups[of->battle_group].formation[0]];
        bool beaten = left == 0 || flag_set(of->beaten) || (flag_set(of->known) && !flag_set(of->stands));

        for (unsigned place = 0; place < MONSTER_PLACES; place++) {
            if (formation->monsters[place] < MONSTER_NAMES) {
                put(list, (u16)n, monster_name(formation->monsters[place]), in_words(&of->hint),
                    in_words(&of->answer), beaten);
                break;
            }
        }
    }
}

static void gather_tips(List *list)
{
    for (unsigned n = 0; n < guide_tips_count; n++) {
        if (flag_set(guide_tips[n].from) && !flag_set(guide_tips[n].until)) {
            put_text(list, (u16)n, &guide_tips[n].text, false);
        }
    }
}

bool guide_has(GuideSection section)
{
    return section != GUIDE_EIGHT_DRAGONS || in_ruin();
}

unsigned guide_gather(GuideSection section, GuideEntry entries[GUIDE_ENTRIES])
{
    static void (*const gather[GUIDE_SECTIONS])(List *) = {
        gather_next, gather_here, gather_friends, gather_espers, gather_dragons, gather_tips
    };
    List list = { entries, 0 };

    room_used = 0;
    gather[section](&list);
    return list.count;
}
