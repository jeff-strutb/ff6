/* kefka_judgment.c: the battles of Kefka's last chapter (tools/convert/kefka_judgment.py): Inferno, Guardian and Atma in
 * the tower, and the four stages of the last battle, all from his side.
 *
 * The heroes are the player's own, as he saved them. They come up in three parties, and in the last battle one after the
 * other as places are free. Nobody gives them commands: whoever has fallen is raised, whoever is low is healed, and else
 * they strike as they can. When all have fallen they get up again, and from then on they strike harder; so every one of
 * these battles ends as the story has it. In the first three stages of the last battle the picture rises with them.
 */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_judgment.h"
#include "battle/kefkas_pupil.h"
#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_targets.h"
#include "data/battle_flow_tables.h"
#include "data/btlgfx_targets_tables.h"
#include "data/btlgfx_windows_tables.h"
#include "menu/menu.h"
#include "sound/sound.h"

#include <string.h>

/* The battles, and what is said in them, by their numbers in kefka_judgment.py. */
enum { INFERNO = 707, GUARDIAN, ATMA, STAGE_1, STAGE_2, STAGE_3, LAST_STAGE, AFTER_ALL };
enum { FIRST_TEXT = 416, NO_TEXT = 0xFFFF };
enum { WAY_RISES = 0x90, WAY_RISES_TO_LAST = 0x8F };    /* stage_change_way, as the original's stages have it */
enum { SCENE_LIFE_DREAMS_HOPE = 0x20 };

enum {
    SPELL_CURE_2 = 0x2E, SPELL_CURE_3 = 0x2F, SPELL_LIFE = 0x30, SPELL_LIFE_2 = 0x31,
    ITEM_X_POTION = 0xEA, ITEM_FENIX_DOWN = 0xF0
};

enum { PARTIES = 3 };
static u8 parties[PARTIES][MEMBERS];    /* records in game.characters; NOTHING for an empty place */

static struct {
    u8 rises;                           /* how often they have got up, in this battle or since the last one began */
    bool goes_up;                       /* they have, and the next stage comes */
    bool asked_life;                    /* the last form has said its first words */
    bool song_off;                      /* and its last */
    u8 draughts;                        /* what they may still drink in this battle */
    u8 turns_until_worst;               /* before he can use one of his two worst attacks again */
    BattlerSet helps[MEMBERS];          /* whom each hero is about to raise or heal */
} course;

/* ---- the party, between the battles ---- */

enum { HEROES = 14 };                   /* the characters who can go up the tower */
enum { DOG = STATE_DOG_BLOCK >> 24 };   /* in states_more: no ailment, but Shadow's Interceptor, who stays with him */
static u8 who_came[HEROES];             /* their records, count_came of them */
static u8 count_came;

/* Whether somebody can come: he is in a party there, or is one of those a party can be chosen from. After the world fell
   that is nobody who has not been found again. */
static bool stands_in(const Game *of, u8 record, u8 party)
{
    const CharacterPlace *place = &of->places[record];
    bool there = (place->present && place->party != 0) || bit_get(of->event_flags, FLAG_ROSTER_LEVEL + record);

    return there && of->characters[record].number < HEROES && (party == 0 || place->party == party);
}

/* Everybody who can come, the party that was led first, in their places there; how many. */
static unsigned list_heroes(const Game *of, u8 list[HEROES])
{
    unsigned count = 0;

    for (u8 slot = 0; slot < MEMBERS; slot++) {
        for (u8 record = 0; record < HEROES; record++) {
            if (stands_in(of, record, of->party) && of->places[record].slot == slot && count < HEROES) {
                list[count++] = record;
            }
        }
    }
    for (u8 record = 0; record < HEROES; record++) {
        if (memchr(list, record, count) == NULL && stands_in(of, record, 0)) {
            list[count++] = record;
        }
    }
    return count;
}

/* What the battles need of a saved game: people, magic, skills and the bag. */
static void take_from(const Game *of)
{
    /* Everybody's own colours, as the original's scripts give them. Those in the file may be of another picture. */
    static const u8 palettes[HEROES] = { 2, 1, 4, 4, 0, 0, 0, 3, 3, 4, 5, 3, 3, 5 };

    for (unsigned record = 0; record < HEROES; record++) {
        game.characters[record] = of->characters[record];
        if (of->characters[record].number < HEROES) {
            game.character_palettes[record] = palettes[of->characters[record].number];
        }
        game.places[record] = (CharacterPlace){ .back_row = of->places[record].back_row };
    }
    memcpy(game.bag_items, of->bag_items, sizeof game.bag_items);
    memcpy(game.bag_counts, of->bag_counts, sizeof game.bag_counts);
    memcpy(game.espers, of->espers, sizeof game.espers);
    memcpy(game.spells, of->spells, sizeof game.spells);
    memcpy(game.lores, of->lores, sizeof game.lores);
    memcpy(game.rages, of->rages, sizeof game.rages);
    game.morph_time = of->morph_time;
    game.swordtechs = of->swordtechs;
    game.blitzes = of->blitzes;
    game.dances = of->dances;
}

/* The game last saved or loaded; without one the first that there is. */
static const Game *game_that_was_won(void)
{
    enum { PLACES = 3 };
    const Game *saved = last_saved_place == 0 ? NULL : saved_game(last_saved_place);

    for (u8 place = 1; place <= PLACES && saved == NULL; place++) {
        saved = saved_game(place);
    }
    return saved;
}

/* The four whom the script has made (kefka_judgment.py) get arms, relics and magic. */
static void arm_the_four(const u8 four[MEMBERS])
{
    static const u8 gear[MEMBERS][GEAR_PLACES] = {
        { 0x1A, 0x67, 0x7F, 0x9C, 0xCA, 0xC3 },     /* Illumina, Paladin Shld, Oath Veil, Minerva, Ribbon, Earrings */
        { 0x1B, 0x64, 0x7F, 0x9C, 0xCA, 0xC3 },     /* Ragnarok, Genji Shld, Oath Veil, Minerva */
        { 0x09, 0x4C, 0x81, 0x96, 0xCA, 0xD1 },     /* ValiantKnife, Wing Edge, Genji Helmet, Dark Gear, Genji Glove */
        { 0x23, 0x5E, 0x81, 0x9A, 0xCA, 0xBF }      /* Aura Lance, Aegis Shld, Genji Helmet and Armor, DragoonBoots */
    };
    static const u8 magic[] = {
        0x08, 0x09, 0x0A, 0x0B, 0x0E, 0x0F, SPELL_CURE_2, SPELL_CURE_3, SPELL_LIFE, SPELL_LIFE_2
    };

    for (unsigned n = 0; n < MEMBERS; n++) {
        for (unsigned place = 0; place < GEAR_PLACES; place++) {
            game.characters[four[n]].gear[place] = gear[n][place];
        }
        for (unsigned spell = 0; spell < sizeof magic; spell++) {
            game.spells[four[n]][magic[spell]] = SPELL_LEARNT;
        }
    }
}

void judgment_party_take(void)
{
    enum { LOCKE = 1, EDGAR = 4, FEWEST = 3 };
    static const u8 four[MEMBERS] = { CHARACTER_TERRA, CHARACTER_CELES, LOCKE, EDGAR };
    const Game *saved = game_that_was_won();
    unsigned count = saved == NULL ? 0 : list_heroes(saved, who_came);

    memset(parties, NOTHING, sizeof parties);
    if (count >= FEWEST) {
        take_from(saved);
    } else {
        memcpy(who_came, four, sizeof four);
        count = sizeof four;
        arm_the_four(four);
    }
    count_came = (u8)(count > PARTIES * MEMBERS ? PARTIES * MEMBERS : count);
    for (unsigned n = 0; n < HEROES; n++) {     /* everybody rested before he set out */
        game.characters[n].states = 0;
        game.characters[n].states_more &= DOG;
    }
    /* With fewer than twelve the first ones fight more than once, but nobody stands beside himself. */
    for (unsigned n = 0; n < PARTIES * MEMBERS; n++) {
        if (n % MEMBERS < count_came) {
            parties[n / MEMBERS][n % MEMBERS] = who_came[n % count_came];
        }
    }
}

void judgment_party_rests(void)
{
    enum { LEFT_SHARE = 8, FALLEN = STATE_WOUND | STATE_PETRIFY | STATE_ZOMBIE };

    for (unsigned n = 0; n < HEROES; n++) {
        Character *who = &game.characters[n];

        if ((who->states & FALLEN) || who->hp == 0) {
            who->hp = who->hp_most / LEFT_SHARE;
        }
        who->states = 0;
        who->states_more &= DOG;
    }
}

u8 judgment_party_of(u8 record, unsigned which, u8 *slot)
{
    if (which != 0) {
        for (u8 place = 0; place < MEMBERS; place++) {
            if (parties[which - 1][place] == record) {
                *slot = place;
                return 1;
            }
        }
        return 0;
    }
    /* All of them, each once, in three parties as even as can be. */
    for (unsigned n = 0, before = 0, party = 0; n < count_came; n++) {
        unsigned now = n * PARTIES / count_came;

        if (now != party) {
            party = now;
            before = n;
        }
        if (who_came[n] == record) {
            *slot = (u8)(n - before);
            return (u8)(now + 1);
        }
    }
    return 0;
}

/* ---- who fights ---- */

static u16 battle_now(void)
{
    return battle_request.formation;
}

bool BattleIsJudgment(void)
{
    return battle_now() >= INFERNO && battle_now() < AFTER_ALL;
}

bool BattleIsLastStage(u8 stage)
{
    return battle_now() == STAGE_1 + stage - 1;
}

/* Every hero once, in the order of the parties, for the places that are free. */
static void order_for_last_battle(void)
{
    unsigned count = 0;

    memset(last_battle_order, NOTHING, sizeof last_battle_order);
    for (unsigned n = 0; n < PARTIES * MEMBERS; n++) {
        u8 record = parties[n / MEMBERS][n % MEMBERS];

        if (record != NOTHING && memchr(last_battle_order, record, count) == NULL) {
            last_battle_order[count++] = record;
        }
    }
}

bool BattleJudgmentBegins(void)
{
    enum { DRAUGHTS = 4 };

    if (!BattleIsJudgment()) {
        return false;
    }
    course.draughts = DRAUGHTS;
    course.goes_up = false;
    course.turns_until_worst = 0;
    memset(course.helps, 0, sizeof course.helps);
    if (battle_now() <= STAGE_1) {
        course.rises = 0;
        course.asked_life = false;
        course.song_off = false;
    }
    if (battle_now() < STAGE_1 || first_battle != NO_BATTLE) {
        return false;
    }
    order_for_last_battle();
    return true;
}

u8 BattleJudgmentFighter(int place)
{
    u8 record = parties[battle_now() - INFERNO][place];

    return record == NOTHING ? NOBODY : game.characters[record].number;
}

/* The figures of the monsters are for a party of this level. */
u16 BattleJudgmentPoints(u16 most)
{
    enum { LEVEL_MEANT = 42, LEAST_LEVEL = 25, MOST_POINTS = 65000, MOST_BESIDE_NAME = 9999 };
    unsigned levels = 0, count = 0, limit;

    if (!BattleIsJudgment()) {
        return most;
    }
    for (unsigned n = 0; n < PARTIES * MEMBERS; n++) {
        u8 record = parties[n / MEMBERS][n % MEMBERS];

        if (record != NOTHING) {
            levels += game.characters[record].level;
            count++;
        }
    }
    if (count == 0) {
        return most;
    }
    levels = levels / count < LEAST_LEVEL ? LEAST_LEVEL : levels / count;
    levels = most * levels / LEVEL_MEANT;
    limit = battle_now() == STAGE_1 || battle_now() == STAGE_2 ? MOST_BESIDE_NAME : MOST_POINTS;
    return levels > limit ? limit : (u16)levels;
}

/* ---- the player's side ---- */

enum { ATTACK_BLOW = 0xEE, ATTACK_SPECIAL = 0xEF, ATTACK_GONER = 0xDE, ATTACK_FALLEN_ONE = 0xC0 };
enum { LINE_STAB, LINE_MAGIC, LINE_GONER, LINE_FALLEN_ONE };    /* of his own menu */

/* His magic in his last form: whatever burns, freezes, breaks or heals. Meteo, which he drew from a Statue, is none of
   the spells but an attack, and stands in the list by its number as one. */
static const u8 last_spells[] = {
    0x13, 0xDF, 0x14, 0x0F, 0x0E, 0x09, 0x0A, 0x0B, 0x08, 0x15, 0x17, 0x16, 0x0D, 0x1B, 0x28, 0x2C, 0x1C, 0x25, 0x27, 0x24
};
static SpellListEntry spells_of_kefka[SPELL_LIST_ENTRIES];

u8 BattleMenuOf(u8 battler)
{
    u8 member = 0;

    if (!BattleIsJudgment()) {
        return battler < MEMBERS ? battler : NOBODY;
    }
    if (battler < MEMBERS || !(formation_record.present >> (battler - MEMBERS) & 1)) {
        return NOBODY;
    }
    for (u8 before = MEMBERS; before < battler; before++) {
        member += formation_record.present >> (before - MEMBERS) & 1;
    }
    return member < MEMBERS ? member : NOBODY;
}

u8 BattleOfMenu(u8 member)
{
    if (!BattleIsJudgment()) {
        return member;
    }
    for (u8 battler = MEMBERS; battler < BATTLERS; battler++) {
        if (BattleMenuOf(battler) == member) {
            return battler;
        }
    }
    return NOBODY;
}

static void put_line(MemberCommand *line, u8 attack)
{
    *line = (MemberCommand){ .command = attack, .aim = attack_records[attack].aim };
}

static void list_his_spells(void)
{
    for (unsigned n = 0; n < SPELL_LIST_ENTRIES; n++) {
        spells_of_kefka[n] = (SpellListEntry){ .spell = NOTHING, .barred = true };
    }
    for (unsigned n = 0; n < sizeof last_spells; n++) {
        SpellCost cost = BattleSpellAimAndCost(last_spells[n]);

        spells_of_kefka[SPELL_LIST_SPELLS + n] = (SpellListEntry){
            .spell = last_spells[n], .aim = cost.aim, .cost = cost.mp_cost, .barred = cost.mp_cost > fighters[MEMBERS].mp
        };
    }
}

void BattleMenuMakeReady(u8 battler)
{
    u8 member = BattleMenuOf(battler);

    BattleMenuForControlled(member, battler);
    if (battle_now() == LAST_STAGE) {
        put_line(&controlled_attacks[member][LINE_STAB], ATTACK_BLOW);
        put_line(&controlled_attacks[member][LINE_MAGIC], last_spells[0]);
        put_line(&controlled_attacks[member][LINE_GONER], ATTACK_GONER);
        put_line(&controlled_attacks[member][LINE_FALLEN_ONE], ATTACK_FALLEN_ONE);
        for (u8 line = LINE_GONER; line <= LINE_FALLEN_ONE; line++) {
            controlled_attacks[member][line].barred = course.turns_until_worst != 0;
        }
        list_his_spells();
    }
}

/* A command's name, filled up to the length of an attack's. */
static const u8 *command_as_attack(u8 command)
{
    static u8 name[sizeof enemy_attack_names[0]];

    memset(name, NOTHING, sizeof name);
    memcpy(name, command_names[command], sizeof command_names[0]);
    return name;
}

const u8 *BattleNameOfAttack(u8 attack)
{
    u8 battler = BattleOfMenu(open_menu_member);

    if (battler < MEMBERS || battler == NOBODY) {
        return NULL;
    }
    if (battle_now() == LAST_STAGE) {
        if (attack == ATTACK_BLOW) {
            return command_as_attack(NAME_KEFKAS_FIGHT);
        }
        return attack == last_spells[0] ? command_as_attack(COMMAND_MAGIC) : NULL;
    }
    return attack == ATTACK_SPECIAL ? enemy_attack_names[battlers[battler].monster_number] : NULL;
}

bool BattleMenuHasMagic(u8 line)
{
    return battle_now() == LAST_STAGE && line == LINE_MAGIC;
}

const SpellListEntry *BattleSpellsShown(u8 member)
{
    return battle_now() == LAST_STAGE ? spells_of_kefka : member_spell_lists[member];
}

/* After one of them he needs two other turns. */
static void note_worst(u16 attack_number)
{
    enum { TURNS = 2 };

    if (attack_number == ATTACK_GONER || attack_number == ATTACK_FALLEN_ONE) {
        course.turns_until_worst = TURNS;
    } else if (course.turns_until_worst != 0) {
        course.turns_until_worst--;
    }
}

bool BattleMenuTaken(const MenuChoice *choice, u8 battler)
{
    u16 attack_number = choice->first.what;

    if (battler < MEMBERS) {
        return false;
    }
    if (battler == NOBODY) {                    /* it has fallen meanwhile */
        return true;
    }
    if (battle_now() == LAST_STAGE) {
        note_worst(attack_number);
    }
    BattleQueueGetReady(battler);
    fighter_marks[battler] &= (u16)~(MARK_MENU_ASKED | MARK_GAUGE_FULL);
    action_to_queue = (CommandChoice){ BattleCommandOfAttack(attack_number), attack_number };
    act_targets = choice->first.targets;
    BattleActTurn(battler);
    return true;
}

static u16 points_shown[MONSTERS];

/* The monster with a number among those that are there; NOBODY past the last. */
static u8 monster_by_order(u8 number)
{
    for (u8 battler = MEMBERS; battler < BATTLERS; battler++) {
        if ((fighter_marks[battler] & MARK_HERE) && !(fighters[battler].states & STATE_WOUND) && number-- == 0) {
            return battler;
        }
    }
    return NOBODY;
}

bool BattlePointsOfLine(u8 line, PointsLine *own)
{
    enum { TWO_LINES_EACH = 2 };        /* for as many monsters */
    bool room = monster_by_order(TWO_LINES_EACH) == NOBODY;
    bool two = room || battle_now() == INFERNO;
    u8 battler;

    if (!BattleIsJudgment()) {
        return false;
    }
    battler = monster_by_order(room ? line / 2 : two ? line - (line != 0) : line);
    if (battler == NOBODY) {
        return false;
    }
    *own = (PointsLine){
        .monster = battlers[battler].name_monster, .points = fighters[battler].hp,
        .name = room ? line % 2 == 0 : !two || line != 1, .numbers = room ? line % 2 == 1 : !two || line == 1
    };
    return true;
}

bool BattlePointsStale(void)
{
    for (int monster = 0; monster < MONSTERS && BattleIsJudgment(); monster++) {
        if (points_shown[monster] != fighters[MEMBERS + monster].hp) {
            return true;
        }
    }
    return false;
}

void BattlePointsShown(void)
{
    for (int monster = 0; monster < MONSTERS; monster++) {
        points_shown[monster] = fighters[MEMBERS + monster].hp;
    }
}

/* ---- the party's side ---- */

static bool can_cast(u8 member, u8 spell)
{
    if (fighters[member].states & STATE_MUTE) {
        return false;
    }
    for (int n = SPELL_LIST_SPELLS; n < SPELL_LIST_LORES; n++) {
        const SpellListEntry *entry = &member_spell_lists[member][n];

        if (entry->spell == spell) {
            return !entry->barred && entry->cost <= fighters[member].mp;
        }
    }
    return false;
}

/* Those whom somebody still standing is about to raise or heal. */
static BattlerSet looked_after(void)
{
    BattlerSet whom = 0;

    for (u8 member = 0; member < MEMBERS; member++) {
        if (battlers_able & battler_bit(member)) {
            whom |= course.helps[member];
        }
    }
    return whom;
}

static void does(u8 member, u8 command, u16 what, BattlerSet targets)
{
    act_targets = targets;
    BattleActionWaitAndTargets((CommandChoice){ command, what }, member);
    BattleActTurn(member);
}

static bool casts(u8 member, u8 spell, BattlerSet targets)
{
    if (!can_cast(member, spell)) {
        return false;
    }
    does(member, COMMAND_MAGIC, attack_of_spell(spell), targets);
    return true;
}

static bool drinks(u8 member, u8 item, u8 target)
{
    if (course.draughts == 0) {
        return false;
    }
    course.draughts--;
    does(member, COMMAND_ITEM, item, battler_bit(target));
    return true;
}

/* The first who has fallen and whom nobody looks after, NOBODY for none. */
static u8 somebody_down(void)
{
    BattlerSet others = (BattlerSet)~looked_after();

    for (u8 member = 0; member < MEMBERS; member++) {
        if ((others & battler_bit(member)) && (fighter_marks[member] & MARK_HERE) && (fighters[member].states & STATE_WOUND)) {
            return member;
        }
    }
    return NOBODY;
}

/* Those with no more than a share of their points left. */
static BattlerSet low_members(int share)
{
    BattlerSet low = 0;

    for (u8 member = 0; member < MEMBERS; member++) {
        if ((battlers_able & battler_bit(member)) && fighters[member].hp <= fighters[member].hp_most / share) {
            low |= battler_bit(member);
        }
    }
    return low;
}

/* Raising goes before all, but not everybody thinks of it at once. */
static bool raises(u8 member)
{
    enum { CHANCE = 0xC0 };             /* of 256 */
    u8 down = somebody_down();

    if (down == NOBODY || BattleRandomByte() >= CHANCE) {
        return false;
    }
    course.helps[member] = battler_bit(down);
    if (casts(member, SPELL_LIFE_2, battler_bit(down)) || casts(member, SPELL_LIFE, battler_bit(down))
        || drinks(member, ITEM_FENIX_DOWN, down)) {
        return true;
    }
    course.helps[member] = 0;
    return false;
}

static bool heals(u8 member)
{
    enum { LOW_SHARE = 3, CHANCE = 0xA0 };
    BattlerSet low = low_members(LOW_SHARE) & (BattlerSet)~looked_after();
    BattlerSet whom = BattleCountBits(members_of(low)) > 1 ? battlers_able & ALL_MEMBERS : low;

    if (low == 0 || BattleRandomByte() >= CHANCE) {
        return false;
    }
    if (casts(member, SPELL_CURE_3, whom) || casts(member, SPELL_CURE_2, whom)) {
        course.helps[member] = whom;
        return true;
    }
    if (drinks(member, ITEM_X_POTION, BattleSlotOfBit(low))) {
        course.helps[member] = battler_bit(BattleSlotOfBit(low));
        return true;
    }
    return false;
}

/* One of the three strongest he knows and can pay for; what strikes his own side too is not among them. */
static bool casts_attack(u8 member)
{
    static const u8 by_strength[] = { 0x14, 0x0F, 0x0E, 0x13, 0x09, 0x0A, 0x0B, 0x08, 0x05, 0x06, 0x07, 0x00, 0x01, 0x02 };
    u8 known[3];
    u8 count = 0;

    for (unsigned n = 0; n < sizeof by_strength && count < sizeof known; n++) {
        if (can_cast(member, by_strength[n])) {
            known[count++] = by_strength[n];
        }
    }
    return count != 0 && casts(member, known[BattleRandomBelow(count)], 0);
}

void BattleHeroActs(u8 member)
{
    static const u8 worth_it[] = {
        COMMAND_FIGHT, COMMAND_SWORDTECH, COMMAND_BLITZ, COMMAND_TOOLS, COMMAND_LORE, COMMAND_JUMP, COMMAND_CAPTURE,
        COMMAND_DANCE, COMMAND_RAGE, COMMAND_MORPH
    };
    CommandChoice choice;

    course.helps[member] = 0;
    if (raises(member) || heals(member)) {
        return;
    }
    choice = BattleCommandAtRandom(member);
    if ((choice.command == COMMAND_MAGIC || choice.command == COMMAND_X_MAGIC) && casts_attack(member)) {
        return;
    }
    if (memchr(worth_it, choice.command, sizeof worth_it) == NULL) {
        choice = (CommandChoice){ COMMAND_FIGHT, 0 };
    }
    choice = BattleRouletteOwnCommand(choice);
    does(member, choice.command, choice.what, 0);
}

/* What he says when they lie there and when they get up again, by how often they have; the last one again after that. */
enum { TIMES = 3 };
typedef struct Remarks { u16 down[TIMES], up[TIMES]; } Remarks;
#define SAID(n) (FIRST_TEXT + (n))
static const Remarks remarks_of[] = {
    { { SAID(0), SAID(2), NO_TEXT }, { SAID(1), SAID(3), NO_TEXT } },
    { { SAID(4), NO_TEXT, NO_TEXT }, { SAID(5), SAID(3), NO_TEXT } },
    { { SAID(6), NO_TEXT, NO_TEXT }, { SAID(7), SAID(3), NO_TEXT } },
};
static const u16 remarks_at_last[] = { SAID(8), SAID(9), SAID(10), SAID(11), SAID(12), SAID(13) };

static void says(u16 text)
{
    if (text != NO_TEXT) {
        BattleActNow(COMMAND_SHOW_MESSAGE, text);
    }
}

bool BattleHeroesRise(void)
{
    enum { FULL = 0xFFFF };
    unsigned time = course.rises < TIMES ? course.rises : TIMES - 1;
    bool last = battle_now() >= STAGE_1;

    if (!BattleIsJudgment() || foes_able_count == 0) {
        return false;
    }
    if (!last) {
        says(remarks_of[battle_now() - INFERNO].down[time]);
    }
    for (u8 member = 0; member < MEMBERS; member++) {   /* Life passes by those who are zombies or stone */
        if ((fighter_marks[member] & MARK_HERE) && (fighters[member].states & (STATE_ZOMBIE | STATE_PETRIFY))) {
            fighters[member].states &= ~(States)(STATE_ZOMBIE | STATE_PETRIFY);
            fighters[member].states |= STATE_WOUND;
            fighters[member].hp = 0;
        }
    }
    act_operands[0] = course.rises == 0 ? SPELL_LIFE : SPELL_LIFE_2;
    BattleActNow(COMMAND_AIMED_SPELL, AIMED_AT_PARTY);
    for (u8 member = 0; member < MEMBERS; member++) {
        battlers[member].gauge = FULL;
    }
    if (last) {
        unsigned n = course.rises < COUNT(remarks_at_last) ? course.rises : COUNT(remarks_at_last) - 1u;

        says(remarks_at_last[n]);
    } else {
        says(remarks_of[battle_now() - INFERNO].up[time]);
    }
    course.rises++;
    course.goes_up = last && battle_now() != LAST_STAGE;
    return true;
}

bool BattleJudgmentGoesUp(void)
{
    return course.goes_up && BattleIsJudgment() && members_of(battlers_able) != 0;
}

bool BattleJudgmentNextStage(void)
{
    if (!BattleIsJudgment() || battle_now() < STAGE_1 || battle_now() == LAST_STAGE) {
        return false;
    }
    course.goes_up = false;
    battle_request.formation++;
    stage_change_way = battle_now() == LAST_STAGE ? WAY_RISES_TO_LAST : WAY_RISES;
    return true;
}

/* Each time they strike half as hard again, and what strikes them does so much less. Otherwise he could have them down
   again before they did anything, for ever. */
u16 BattleResolve(u8 target, u16 damage)
{
    enum { MOST_DAMAGE = 9999 };
    unsigned more = damage + damage * course.rises / 2u;

    if (!BattleIsJudgment()) {
        return damage;
    }
    if (target < MEMBERS) {
        return (u16)(damage * 2u / (2u + course.rises));
    }
    return more > MOST_DAMAGE ? MOST_DAMAGE : (u16)more;
}

void BattleJudgmentRound(void)
{
    enum { SILENCE = 0 };               /* a song too, and the only one that ends another at once */

    if (BattlePointsStale()) {
        enemy_names_stale = true;
    }
    if (battle_now() != LAST_STAGE) {
        return;
    }
    if (!course.asked_life) {
        course.asked_life = true;
        BattleActNow(COMMAND_SCENE, SCENE_LIFE_DREAMS_HOPE);
    }
    if (fighters[MEMBERS].hp == 0 && !course.song_off) {        /* he falls apart in silence */
        course.song_off = true;
        game.song = SILENCE;
        SoundRequest(SOUND_SONG, SILENCE, 0, 0);
    }
}
