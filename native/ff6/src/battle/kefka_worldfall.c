/* kefka_worldfall.c: Kefka in the wreckage, and with the three goddesses (tools/convert/kefka_worldfall.py).
 *
 * He does not beat them. A tube runs from each to his chair, and with Draw he takes a part of what she has, until it is
 * full. How many parts are in it is kept as the variable of her own, by which her script speaks and ends the battle.
 * With Poltrgeist whoever draws is open to the next blow, until it gathers itself. The Goddess charms him: he cures her,
 * and some of it runs back. Doom has him condemned from the first, and his count is all the time there is.
 * What he has learned from one of them he has against the next: it takes the place of his Stab, costs a third of all his
 * magic points, and she loses a turn. On his way up again it is enough for everything that is loose in the wreckage.
 */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_worldfall.h"
#include "data/btlgfx_targets_tables.h"

/* The battles, and event flags, as in kefka_worldfall.py. */
enum { AT_ONE_WORD = 694, WITH_POLTERGEIST, WITH_GODDESS, WITH_DOOM };
enum { LEARNED_LAST = 0x440 };          /* one for each of the three words */
enum { WORDS = 3, METEO = 0xDF, FALLEN_ONE = 0xC0, GONER = 0xDE };
static const u8 words[WORDS] = { METEO, FALLEN_ONE, GONER };

enum { PARTS_PROVOKED = 3, PARTS_CHARMED = 1 };         /* how many run back */
/* Her script's variable, and its bits: he has drawn from Poltrgeist and is not on his guard again; the Goddess has just
   charmed him. */
enum { SAID_AND_DONE = 0, OPEN_TO_BLOW = 0x08, HAS_CAST = 0x10 };
enum { TEXT_RUNS_BACK = 376, TEXT_CHARMED, TEXT_PROVOKED };

static bool charmed;

static u16 battle_now(void)
{
    return battle_request.formation;
}

bool BattleWithGoddess(void)
{
    return battle_now() >= WITH_POLTERGEIST && battle_now() <= WITH_DOOM;
}

static bool is_here(void)
{
    return BattleWithGoddess() || battle_now() == AT_ONE_WORD;
}

static Fighter *goddess(void)
{
    return &fighters[MEMBERS];
}

static u8 kefka(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        if (battlers[member].character == CHARACTER_KEFKA) {
            return member;
        }
    }
    return NOBODY;
}

/* ---- his commands ---- */

u8 BattleHisWord(void)
{
    for (unsigned n = 0; n < WORDS && is_here(); n++) {
        if (event_flag(LEARNED_LAST + n)) {
            return words[n];
        }
    }
    return NOTHING;
}

static u16 cost_of_word(u8 member)
{
    enum { TIMES = 3 };

    return BattleWithGoddess() ? battlers[member].mp_most / TIMES : 0;
}

bool BattleWordTooDear(u8 member)
{
    return is_here() && fighters[member].mp < cost_of_word(member);
}

void BattleWreckageMenu(u8 member)
{
    if (!is_here() || member != kefka()) {
        return;
    }
    for (int place = 0; place < MENU_COMMANDS; place++) {
        MemberCommand *entry = &member_commands[member][place];

        if (entry->command == COMMAND_FIGHT && BattleHisWord() != NOTHING) {
            *entry = (MemberCommand){ .command = COMMAND_HEALTH, .aim = command_data[COMMAND_SHOCK].aim };
        } else if (entry->command == NO_COMMAND && BattleWithGoddess()) {
            *entry = (MemberCommand){ .command = COMMAND_SHOCK, .aim = command_data[COMMAND_SHOCK].aim };
        }
    }
}

static void load_attack(AnnounceKind announced, u8 number, u8 battler)
{
    announce_kind = announced;
    act_shown_number = number;
    BattleLoadWithCommand(number);
    BattleTakeAttackerStrength(battler);
    attack.mp_cost = 0;
    attack.flags_1 &= (u8)~(ATTACK_KILLS | ATTACK_TURNED_BY_UNDEAD);
    attack.flags_2 |= ATTACK_NOT_REFLECTED;
    attack.flags_2 &= (u8)~ATTACK_CAN_BE_CAUGHT;
    attack.flags_3 |= ATTACK_NEVER_MISSES;
}

/* It looks like Osmose, but what she loses is not his yet: it runs into the tube. */
void BattleCommandDraw(u8 battler)
{
    enum { SPELL_OSMOSE = 41 };

    load_attack(ANNOUNCE_COMMAND, SPELL_OSMOSE, battler);
    attack.flags_3 &= (u8)~ATTACK_DRAINS;
    BattleCarryOutAttack(battler);
    goddess()->script_variable++;
    if (battle_now() == WITH_POLTERGEIST) {
        script_variables[SAID_AND_DONE] |= OPEN_TO_BLOW;
    }
}

/* Whichever it is, it strikes them all and does not ask what they are proof against. */
void BattleCommandHisWord(u8 battler)
{
    enum { POWER = 200, POWER_OF_ALL = 255 };

    fighters[battler].mp -= cost_of_word(battler);
    BattlePutRightLater(REQUEST_COMMANDS | REQUEST_SPELL_LIST, battler);
    load_attack(ANNOUNCE_SPELL, BattleHisWord(), battler);
    attack.element = 0;
    attack.effect = 0;
    attack.states = 0;
    attack.flags_1 |= ATTACK_IGNORES_DEFENCE | ATTACK_NOT_SHARED;
    attack.flags_4 = 0;
    attack.power = BattleWithGoddess() ? POWER : POWER_OF_ALL;
    BattleTakeAttackerStrength(battler);
    BattleCarryOutAttack(battler);
}

/* ---- what they do to him ---- */

/* The stronger he has grown the harder they strike, though not by as much. */
void BattleGoddessBlow(u8 attacker, u8 target)
{
    enum { POINTS_AT_FIRST = 1000, MOST = 9999 };
    u32 damage = damage_waiting[target];

    if (!BattleWithGoddess() || attacker < MEMBERS || target >= MEMBERS || damage_waiting[target] == NO_NUMBER
        || (attack.flags_2 & ATTACK_ON_MP)) {
        return;
    }
    damage = damage * (POINTS_AT_FIRST + fighters[target].hp_most) / (2 * POINTS_AT_FIRST);
    if (script_variables[SAID_AND_DONE] & OPEN_TO_BLOW) {
        damage *= 2;
        script_variables[SAID_AND_DONE] &= (u8)~OPEN_TO_BLOW;
    }
    damage_waiting[target] = (u16)(damage < MOST ? damage : MOST);
}

bool BattleGoddessCharms(void)
{
    if (battle_now() != WITH_GODDESS) {
        return false;
    }
    charmed = true;
    return true;
}

/* He gives her back the more if he had not waited until she had cast it. */
void BattleCharmedKefkaActs(void)
{
    enum { SPELL_CURE_2 = 0x2E };
    u8 member = kefka(), parts = goddess()->script_variable;
    bool in_turn = (script_variables[SAID_AND_DONE] & HAS_CAST) != 0;
    u8 back = in_turn ? PARTS_CHARMED : PARTS_PROVOKED;

    if (!charmed) {
        return;
    }
    charmed = false;
    if (battle_now() != WITH_GODDESS || member == NOBODY || !(battlers_able & battler_bit(member))) {
        return;
    }
    act_targets = battler_bit(member);
    action_to_queue = (CommandChoice){ COMMAND_SHOW_MESSAGE, in_turn ? TEXT_CHARMED : TEXT_PROVOKED };
    BattleActAnswer(member);
    act_targets = battler_bit(MEMBERS);
    action_to_queue = (CommandChoice){ COMMAND_MAGIC, SPELL_CURE_2 };
    battle_marks.next_act_free = true;
    BattleActAnswer(member);
    if (parts > 0) {
        goddess()->script_variable = parts > back ? parts - back : 0;
        act_targets = battler_bit(member);
        action_to_queue = (CommandChoice){ COMMAND_SHOW_MESSAGE, TEXT_RUNS_BACK };
        BattleActAnswer(member);
    }
}

u8 BattleDoomsCount(void)
{
    enum { COUNT = 60 };

    return battle_now() == WITH_DOOM ? COUNT : 0;
}

u16 BattleLeastInWreckage(u8 target)
{
    enum { SHARE_HELD = 4 };
    bool holds_out = battle_now() == AT_ONE_WORD ? target < MEMBERS : BattleWithGoddess() && target >= MEMBERS;

    return holds_out ? fighters[target].hp_most / SHARE_HELD : 0;
}
