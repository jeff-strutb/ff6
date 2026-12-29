/* command_magic.c: the start of the commands that cast a spell or use an item: Magic, Lore, Summon, Slot, Dance, Item,
   Throw, Tools and others. */
#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_worldfall.h"

u8 dance_chosen[BATTLERS];
u16 attack_used;

/*
 * @routine C2:19C1 BattleLoadWithCommand
 * WHAT IT DOES: Loads what goes with the command being carried out: an attack, an item or a tool.
 */
bool BattleLoadWithCommand(u16 number)
{
    return BattleLoadCommand(act_shown_kind, number);
}

/*
 * @routine C2:1765 BattleCastSpell
 * WHAT IT DOES: Sets a spell out with its caster's figures and carries it out. What the reels bring costs nothing.
 * sure: it cannot miss, whatever the spell itself says.
 */
static void BattleCastSpell(AnnounceKind announced, u8 battler, bool sure)
{
    announce_kind = announced;
    BattleLoadWithCommand(act_shown_number);
    BattleTakeAttackerStrength(battler);
    if (act_shown_kind == COMMAND_SLOT) {
        attack.mp_cost = 0;
    }
    if (sure) {
        attack.flags_3 |= ATTACK_NEVER_MISSES;
    }
    BattleCarryOutAttack(battler);
}

/*
 * @routine C2:1720 BattleCommandFixedSpell
 * WHAT IT DOES: Starts a command that is always the same spell. The command's own name is announced.
 */
static void BattleCommandFixedSpell(u8 spell, u8 battler)
{
    act_shown_number = spell;
    BattleCastSpell(ANNOUNCE_COMMAND, battler, false);
}

/*
 * @routine C2:171A BattleCommandShock
 * WHAT IT DOES: Starts Shock.
 */
void BattleCommandShock(u8 battler)
{
    enum { ATTACK_SHOCK = 0x82 };

    if (BattleWithGoddess()) {
        BattleCommandDraw(battler);
        return;
    }
    BattleCommandFixedSpell(ATTACK_SHOCK, battler);
}

/*
 * @routine C2:171E BattleCommandHealth
 * WHAT IT DOES: Starts Health.
 */
void BattleCommandHealth(u8 battler)
{
    enum { ATTACK_HEALTH = 0x2E };

    if (BattleHisWord() != NOTHING) {
        BattleCommandHisWord(battler);
        return;
    }
    BattleCommandFixedSpell(ATTACK_HEALTH, battler);
}

/*
 * @routine C2:1726 BattleCommandSlot
 * WHAT IT DOES: Starts what the reels brought up: an esper, a spell, or the worst, which a message tells of. He does
 * not step forward.
 */
void BattleCommandSlot(u8 battler)
{
    enum { AFTER_ESPERS = 0x51, ATTACK_JOKERS = 0x94, ATTACK_WORST = 0xFE, MESSAGE_WORST = 0x07 };

    actor_steps_out = false;
    if (act_shown_number == ATTACK_JOKERS) {
        BattleCastSpell(ANNOUNCE_DESPERATION, battler, false);
        return;
    }
    if (act_shown_number < AFTER_ESPERS || esper_of_attack(act_shown_number) != NOTHING) {
        BattleCommandSummon(battler);
        return;
    }
    if (act_shown_number == ATTACK_WORST) {
        act_message = MESSAGE_WORST;
    }
    BattleCommandMagic(battler);
}

/*
 * @routine C2:1741 BattleCommandMagic
 * WHAT IT DOES: Starts Magic. The first spell that Terra casts once a script waits for it cannot miss, and has a scene
 * come before the next turn.
 */
void BattleCommandMagic(u8 battler)
{
    enum { SCENE_TERRA_CAST = 6 };

    if (battler < MEMBERS && battlers[battler].character == CHARACTER_TERRA
        && (script_variables[VARIABLE_EVENTS] & EVENT_TERRA_CASTS)) {
        script_variables[VARIABLE_EVENTS] &= (u8)~EVENT_TERRA_CASTS;
        BattleActNow(COMMAND_SCENE, SCENE_TERRA_CAST);
        BattleCastSpell(ANNOUNCE_SPELL, battler, true);
        return;
    }
    BattleCommandSpell(battler);
}

/*
 * @routine C2:175F BattleCommandSpell
 * WHAT IT DOES: Starts Lore, MagiTek and every act that is a spell announced by its own name.
 */
void BattleCommandSpell(u8 battler)
{
    BattleCastSpell(ANNOUNCE_SPELL, battler, false);
}

/* Gilgamesh draws one of his four swords, the poor one least often; Cactuar throws the many needles one time in
   three. All others do what they always do. */
u16 BattleActOfEsper(u16 attack_number)
{
    enum { EXCALIBUR = 0x49, ENKIDU = 0x92, MASAMUNE = 0xDB, FEW_NEEDLES = 0xAB };      /* below these, of 256 */
    u8 roll;

    if (attack_number == ATTACK_NEEDLES) {
        return BattleRandomByte() < FEW_NEEDLES ? ATTACK_NEEDLES : ATTACK_MORE_NEEDLES;
    }
    if (attack_number != ATTACK_EXCALIBUR) {
        return attack_number;
    }
    roll = BattleRandomByte();
    return roll < EXCALIBUR ? ATTACK_EXCALIBUR : roll < ENKIDU ? ATTACK_ENKIDU
        : roll < MASAMUNE ? ATTACK_MASAMUNE : ATTACK_EXCALIPOOR;
}

/*
 * @routine C2:1763 BattleCommandSummon
 * WHAT IT DOES: Starts Summon. Which act a new esper does may be left to chance.
 */
void BattleCommandSummon(u8 battler)
{
    act_shown_number = BattleActOfEsper(act_shown_number);
    BattleCastSpell(ANNOUNCE_SUMMON, battler, false);
}

/*
 * @routine C2:177D BattleCommandDance
 * WHAT IT DOES: Starts Dance. On the dance's own ground a step of it is cast. On any other he has an even chance: he
 * brings the ground with him, or he stumbles, which ends the dance.
 * HOW: One who has chosen no dance mimics one, and it is the last there was.
 */
void BattleCommandDance(u8 battler)
{
    enum { NO_NEW_GROUND = 0xFF, MESSAGE_STUMBLE = 0x06 };
    u8 dance;

    fighters[battler].states |= STATE_DANCE;
    act_shown_detail = NO_NEW_GROUND;
    if (dance_chosen[battler] == NOTHING) {
        dance_chosen[battler] = dance_picked;
    }
    dance = dance_chosen[battler];
    dance_picked = dance;
    if (dance == ground_dance[battle_request.background]) {
        BattleCommandMagic(battler);
        return;
    }
    if (BattleTossCoin()) {
        act_shown_detail = dance_grounds[dance];
        battle_request.background = dance_grounds[dance];
        BattleCommandMagic(battler);
        return;
    }
    fighters[battler].states &= ~STATE_DANCE;
    act_message = MESSAGE_STUMBLE;
    act_shown_kind = SHOWN_STUMBLE;
    BattleLoadBareAttack(SHOWN_STUMBLE, 0);
    BattleStrikeSelf(battler);
}

/* An item that casts a spell: at no cost, and it neither misses nor is thrown back. */
static void item_casts_spell(u8 battler)
{
    if (act_shown_kind == COMMAND_ITEM) {
        act_shown_kind = COMMAND_MAGIC;
        act_shown_number = attack_used;
    }
    strength_steps_of_act = 0;
    BattleTakeAttackerStrength(battler);
    attack.flags_2 |= ATTACK_NOT_REFLECTED;
    attack.flags_3 |= ATTACK_NEVER_MISSES;
    act_aim_rules &= (u8)~AIM_RULE_FALLEN;
    attack.mp_cost = 0;
}

/*
 * @routine C2:189E BattleUseItem
 * WHAT IT DOES: Uses an item: thrown, worked as a tool or simply taken. It casts its spell, or works by itself.
 * HOW: Unless it is kept, whoever used it does not give it back. Another item that he still has in hand, as when he is
 * muddled and takes a tool, does go back. One that works by itself, and is not for the fallen, passes over those who no
 * longer stand.
 */
static void BattleUseItem(u8 battler)
{
    bool works_by_itself;

    announce_kind = ANNOUNCE_ITEM;
    battle_marks.item_kept = false;     /* loading sets it anew; somebody's act being put in line may have set it too */
    works_by_itself = BattleLoadWithCommand(command_given.what);
    if (!battle_marks.item_kept && battler_item_held[battler] == command_given.what) {
        battler_item_held[battler] = NOTHING;
    }
    battle_marks.item_kept = false;
    items_to_hand_back |= members_of(battler_bit(battler));
    if (!works_by_itself) {
        item_casts_spell(battler);
    } else {
        BattleItemAsAttack(item_used, battler, act_shown_kind != COMMAND_ITEM);
        if (!(attack.states & (STATE_ZOMBIE | STATE_PETRIFY | STATE_WOUND))) {
            act_targets &= battlers_able | party_enemies_standing;
            act_switches.may_have_no_target = true;
        }
    }
    BattleCarryOutAttack(battler);
}

/*
 * @routine C2:1885 BattleCommandTools
 * WHAT IT DOES: Starts Tools. The display counts the tools from the first.
 */
void BattleCommandTools(u8 battler)
{
    enum { FIRST_TOOL = 0xA3 };

    act_shown_number -= FIRST_TOOL;
    BattleUseItem(battler);
}

/*
 * @routine C2:188D BattleCommandThrow
 * WHAT IT DOES: Starts Throw, which hits twice as hard.
 */
void BattleCommandThrow(u8 battler)
{
    strength_steps_of_act = 2;
    act_switches.raised_past_defence = true;
    BattleUseItem(battler);
}

/*
 * @routine C2:1897 BattleCommandItem
 * WHAT IT DOES: Starts Item. What it gives does not vary, and one who has vanished can be given it.
 */
void BattleCommandItem(u8 battler)
{
    damage_varies = false;
    act_switches.finds_the_vanished = true;
    BattleUseItem(battler);
}

/*
 * @routine C2:19B2 BattleCommandLoreWithRequest
 * WHAT IT DOES: Starts the lore Roulette. If it was cast, the hand that picks who falls is asked for after it.
 */
void BattleCommandLoreWithRequest(u8 battler)
{
    enum { SHOWN_ROULETTE_ENDS = 0x21 };

    act_shown_kind = COMMAND_LORE;
    BattleCommandSpell(battler);
    if (!act_switches.not_cast) {
        BattleOrderAdd((DisplayOrder){ .kind = SHOW_ACT, .what = SHOWN_ROULETTE_ENDS });
    }
}
