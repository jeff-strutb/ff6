/* member_commands.c: the four commands of a member's menu: which they are, and which cannot be chosen now. */
#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/kefka_statues.h"
#include "battle/kefka_worldfall.h"

MemberCommand member_commands[MEMBERS][MENU_COMMANDS];
MemberCommand controlled_attacks[MEMBERS][MENU_COMMANDS];

/* Whether either of a member's hands holds a weapon for a command. */
static bool has_weapon_for(u8 member, u8 ability)
{
    return ((weapon_abilities[member][0] | weapon_abilities[member][1]) & ability) != 0;
}

/*
 * @routine C2:5301 BattleMenuTestFight
 * WHAT IT DOES: One who strikes four times with each hand cannot choose whom: he is aimed at a side by chance.
 */
static void BattleMenuTestFight(u8 member, MemberCommand *entry)
{
    if (fighters[member].fight_relics & RELIC_FOUR_STRIKES) {
        entry->aim = AIM_OTHER_SIDE | AIM_SIDE | AIM_ALL | AIM_SELF;
    }
}

/*
 * @routine C2:5314 BattleMenuTestVoice
 * WHAT IT DOES: Magic, X-Magic and Lore are barred to somebody mute.
 */
static bool BattleMenuTestVoice(u8 member)
{
    return (fighters[member].states & STATE_MUTE) != 0;
}

/*
 * @routine C2:531D BattleMenuTestSwdTech
 * WHAT IT DOES: SwdTech is barred without a weapon for it.
 */
static bool BattleMenuTestSwdTech(u8 member)
{
    return !has_weapon_for(member, WEAPON_SWORDTECH);
}

/*
 * @routine C2:5322 BattleMenuTestRunic
 * WHAT IT DOES: Runic is barred without a weapon for it.
 */
static bool BattleMenuTestRunic(u8 member)
{
    return !has_weapon_for(member, WEAPON_RUNIC);
}

/*
 * @routine C2:5326 BattleMenuTestMorph
 * WHAT IT DOES: Morph is barred while there is too little of its time saved up.
 */
static bool BattleMenuTestMorph(void)
{
    enum { LEAST_MORPH_TIME = 16 };

    return game.morph_time < LEAST_MORPH_TIME;
}

/* Whether one command cannot be chosen now. An imp has only a few. */
static bool is_barred(u8 member, MemberCommand *entry)
{
    if (entry->command == NO_COMMAND) {
        return true;
    }
    if ((fighters[member].states & STATE_IMP) && !command_data[entry->command].imps_can) {
        return true;
    }
    switch (entry->command) {
    case COMMAND_FIGHT:
    case COMMAND_CAPTURE:
        BattleMenuTestFight(member, entry);
        return false;
    case COMMAND_MAGIC:
    case COMMAND_X_MAGIC:
    case COMMAND_LORE:
        return BattleMenuTestVoice(member);
    case COMMAND_SWORDTECH:
        return BattleMenuTestSwdTech(member);
    case COMMAND_RUNIC:
        return BattleMenuTestRunic(member);
    case COMMAND_MORPH:
        return BattleMenuTestMorph();
    case COMMAND_HEALTH:
        return BattleWordTooDear(member);
    default:
        return false;
    }
}

/*
 * @routine C2:527D BattleMenuCommandsJudge
 * WHAT IT DOES: Marks which of a member's four commands cannot be chosen at this moment, and has his menu drawn again.
 */
void BattleMenuCommandsJudge(u8 member)
{
    menus_to_refresh |= (u8)(1 << member);
    for (int place = 0; place < MENU_COMMANDS; place++) {
        MemberCommand *entry = &member_commands[member][place];

        entry->barred = is_barred(member, entry);
    }
}

/* Fight, and what stands for it with Gau, his Rage. */
static bool is_fight(u8 command, u8 who)
{
    return command == COMMAND_FIGHT || (command == COMMAND_RAGE && who == CHARACTER_GAU);
}

static bool has_fight(const Character *character, u8 who)
{
    for (int place = 0; place < MENU_COMMANDS; place++) {
        if (is_fight(character->commands[place], who)) {
            return true;
        }
    }
    return false;
}

/* What becomes of a command in Magitek armour, or in the tower where only magic counts. Fight, and Gau's Rage, become
   MagiTek; Magic, Item and Mimic stay, and the rest goes. In the tower Fight becomes Magic instead, and the Magic he
   had goes, unless he has no Fight and it is all the Magic there is. */
static u8 command_in_armour(u8 command, u8 who, bool only_magic, bool fights)
{
    if (command == COMMAND_ITEM || command == COMMAND_MIMIC) {
        return command;
    }
    if (is_fight(command, who)) {
        return only_magic ? COMMAND_MAGIC : COMMAND_MAGITEK;
    }
    return command == COMMAND_MAGIC && !(only_magic && fights) ? COMMAND_MAGIC : NO_COMMAND;
}

/*
 * @routine C2:540B BattleMenuKeepMorph
 * WHAT IT DOES: Whether Morph is in the menu: not before it is learnt, and not where it is to last: there the member is
 * morphed from the start, and his time is filled up.
 */
static bool BattleMenuKeepMorph(u8 member)
{
    if (!(script_variables[VARIABLE_EVENTS] & EVENT_MORPH_LEARNT)) {
        return false;
    }
    if (script_variables[VARIABLE_RULES] & RULE_MORPH_LASTS) {
        fighters[member].states_to_set |= STATE_MORPH;
        game.morph_time = 0xFF;
        return false;
    }
    return true;
}

/*
 * @routine C2:5429 BattleMenuKeepMagic
 * WHAT IT DOES: Magic and X-Magic are in the menu if the member knows a spell or wears an esper.
 */
static bool BattleMenuKeepMagic(u8 member)
{
    return member_spells_known[member] != 0 || member_character(member)->esper != NOTHING;
}

/*
 * @routine C2:5439 BattleMenuKeepDance
 * WHAT IT DOES: Dance is in the menu once a dance is known.
 */
static bool BattleMenuKeepDance(void)
{
    return game.dances != 0;
}

/*
 * @routine C2:543E BattleMenuKeepLeap
 * WHAT IT DOES: Leap is in the menu only on the Veldt.
 */
static bool BattleMenuKeepLeap(void)
{
    return (battle_request.flags & BATTLE_ON_VELDT) != 0;
}

/* Whether a command has a place in the menu at all. */
static bool stays_in_menu(u8 command, u8 member)
{
    switch (command) {
    case COMMAND_MORPH:
        return BattleMenuKeepMorph(member);
    case COMMAND_MAGIC:
    case COMMAND_X_MAGIC:
        return BattleMenuKeepMagic(member);
    case COMMAND_DANCE:
        return BattleMenuKeepDance();
    case COMMAND_LEAP:
        return BattleMenuKeepLeap();
    default:
        return true;
    }
}

/* His relics turn some commands into better ones. */
static u8 command_by_relics(u8 command)
{
    for (int i = 0; i < RELIC_COMMANDS; i++) {
        if (relic_commands[i].command == command && (worn.effects_commands & relic_commands[i].relic)) {
            command = relic_commands[i].becomes;
        }
    }
    return command;
}

/*
 * @routine C2:532C BattleMenuCommandsSetUp
 * WHAT IT DOES: Makes a member's battle menu from his four commands in the saved game. One who is left without Magic
 * and Lore has no magic points.
 * HOW: What he wears must have been worked out just before, and his spell list made.
 */
void BattleMenuCommandsSetUp(u8 member)
{
    const Character *character = member_character(member);
    bool only_magic = (script_variables[VARIABLE_RULES] & RULE_ONLY_MAGIC) != 0;
    bool fights = has_fight(character, battlers[member].character);
    bool uses_points = false;

    for (int place = 0; place < MENU_COMMANDS; place++) {
        u8 command = character->commands[place];

        if ((character->states & STATE_MAGITEK) || only_magic) {
            command = command_in_armour(command, battlers[member].character, only_magic, fights);
        }
        command = command_by_relics(command);
        if (!stays_in_menu(command, member)) {
            command = NO_COMMAND;
        }
        if (command == COMMAND_MAGIC || command == COMMAND_X_MAGIC || command == COMMAND_LORE) {
            uses_points = true;
        }
        member_commands[member][place] = (MemberCommand){
            .command = command,
            .barred = command == NO_COMMAND,
            .aim = command == NO_COMMAND ? 0 : command_data[command].aim
        };
    }
    if (!uses_points) {
        fighters[member].mp = 0;
        battlers[member].mp_most = 0;
    }
    BattleEmperorsMenu(member);
    BattleWreckageMenu(member);
}
