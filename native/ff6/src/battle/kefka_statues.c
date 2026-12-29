/* kefka_statues.c: Kefka and the Emperor before the three Statues (tools/convert/kefka_statues.py).
 *
 * It is the original's scene, taken apart where Kefka has to do something himself. His menu has one command: Laugh, and
 * then Statues. What the Emperor casts comes to nothing, and nobody can fall. The first three bolts miss wherever the
 * player points. After that they fall where he has them fall, which is always one spot to the left of it: he has to
 * point to the right of the Emperor. The spots are monsters that nobody sees.
 */
#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_statues.h"
#include "data/btlgfx_targets_tables.h"

enum { WITH_EMPEROR = 680, HIS_SCENE = 44 };    /* the battle, and the scene that is in parts */
/* Two of the players' commands that are aimed as his are: at himself, and at one enemy. */
enum { COMMAND_LAUGH = COMMAND_REVERT, COMMAND_STATUES = COMMAND_STEAL };
enum { SPOT_LEFT = 1, SPOT_MIDDLE, SPOT_RIGHT };        /* among the monsters; the first has the opening's script */

/* The parts of the scene. */
enum {
    PART_OPENING, PART_LAUGH, PART_FIRST_BOLT, PART_WAY_OFF, PART_MORE_TO_THE_RIGHT, PART_RUN, PART_HIT,
    PART_FALLS_FAR_LEFT, PART_FALLS_LEFT, PART_FALLS_RIGHT
};

/* How far they are: the part that his next command begins, up to the one that ends it. */
static u8 next_part;

bool BattleWithEmperor(void)
{
    return battle_request.formation == WITH_EMPEROR;
}

static bool is_kefka(u8 battler)
{
    return BattleWithEmperor() && battler < MEMBERS && battlers[battler].character == CHARACTER_KEFKA;
}

static void make_menu(u8 member)
{
    for (int place = 0; place < MENU_COMMANDS; place++) {
        member_commands[member][place] = (MemberCommand){ .command = NO_COMMAND, .barred = true };
    }
    member_commands[member][0].command = next_part <= PART_LAUGH ? COMMAND_LAUGH : COMMAND_STATUES;
    member_commands[member][0].barred = false;
    member_commands[member][0].aim = command_data[member_commands[member][0].command].aim;
}

void BattleEmperorsMenu(u8 member)
{
    if (is_kefka(member)) {
        next_part = PART_LAUGH;
        make_menu(member);
    }
}

bool BattleEmperorSpeaks(u8 battler)
{
    enum { VARIABLE_OF_SCRIPT = 0, OPENING_OVER = 0x01 };

    return is_kefka(battler) && !(script_variables[VARIABLE_OF_SCRIPT] & OPENING_OVER);
}

bool BattleGaugeAtOnce(u8 battler)
{
    return is_kefka(battler);
}

static u8 spot_pointed_at(void)
{
    for (u8 spot = SPOT_LEFT; spot <= SPOT_RIGHT; spot++) {
        if (monsters_of(act_targets) >> spot & 1) {
            return spot;
        }
    }
    return SPOT_LEFT;
}

/* Where the bolt comes down, once he steers them. */
static u8 part_steered(void)
{
    u8 spot = spot_pointed_at();

    if (next_part == PART_RUN) {        /* the Emperor is on the left */
        return spot == SPOT_LEFT ? PART_FALLS_FAR_LEFT : spot == SPOT_MIDDLE ? PART_RUN : PART_FALLS_RIGHT;
    }
    return spot == SPOT_LEFT ? PART_FALLS_FAR_LEFT : spot == SPOT_MIDDLE ? PART_FALLS_LEFT : PART_HIT;
}

bool BattleEmperorsAct(u8 command, u8 battler)
{
    u8 part;

    if (!is_kefka(battler)) {
        return false;
    }
    if (command != COMMAND_LAUGH && command != COMMAND_STATUES) {
        return true;                    /* neither the row nor the guard he could change into matters */
    }
    part = next_part < PART_RUN ? next_part : part_steered();
    actor_steps_out = false;
    BattleOrderAdd((DisplayOrder){ .kind = SHOW_SCENE, .what = HIS_SCENE, .number = part });
    if (part == PART_HIT) {
        battle_end_way = END_PLAIN;
    } else if (part == next_part) {
        next_part++;
        make_menu(battler);
        BattleMenuCommandsJudge(battler);
    }
    return true;
}

u8 BattleCommandNameOf(u8 command)
{
    if (BattleWithEmperor() && command == COMMAND_LAUGH) {
        return NAME_LAUGH;
    }
    if (BattleWithEmperor() && command == COMMAND_STATUES) {
        return NAME_STATUES;
    }
    return command;
}
