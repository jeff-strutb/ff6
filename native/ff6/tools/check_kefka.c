/* Offline checks driven by check_kefka.py. No field loop, renderer, or save files. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/kefka_judgment.h"
#include "battle/kefkas_side.h"
#include "data/btlgfx_party_tables.h"
#include "menu/menu.h"
#include "battle/damage_results.c"  /* test the internal HP calculation without queuing an attack */

Game game;
BattleRequest battle_request;
Colosseum colosseum;
Battler battlers[BATTLERS];
MemberLook member_looks[MEMBERS];
Fighter fighters[BATTLERS];
u8 battler_requests[BATTLERS], script_variables[SCRIPT_VARIABLES];
u8 last_battle_order[LAST_BATTLE_FIGHTERS], act_operands[2], monsters_fallen, monsters_left;
BattleRecord battle_record;
FormationMonsters formation_record;
const PartyBattle *party_battles;
bool colosseum_match, last_battle, enemy_names_stale;
u16 battle_time, first_battle, fighter_marks[BATTLERS];
BattlerSet party_as_enemies, safe_from_damage, battlers_in_play;
MimicMemory mimic;
u8 blow_spell, golem_shields = NOBODY, dog_shields = NOBODY;
u16 damage_waiting[BATTLERS], healing_waiting[BATTLERS];
static int requested;

/* Of his last chapter nothing is fought here. */
bool BattleIsJudgment(void)
{
    return false;
}

u8 BattleJudgmentFighter(int place)
{
    (void)place;
    return NOBODY;
}

void BattleStatusGive(States states, u8 target)
{
    fighters[target].states |= states;
}

void BattleFindMonsterScripts(u16 monster, u8 battler)
{
    (void)monster;
    (void)battler;
    assert(0 && "Kefka must have player commands");
}

void BattleActNow(u8 command, u16 what)
{
    assert(command == COMMAND_NEW_FORMATION && what == 0);
    requested = act_operands[0] | ((act_operands[1] & 127) << 8);
}

static void damage(u16 formation, u8 target, u16 amount, u8 attack, States states, int expected)
{
    Fighter *f = &fighters[target];

    battle_request.formation = formation;
    *f = (Fighter){ .hp = 50, .hp_most = 100, .states = states };
    f->suffered.attack = attack;
    damage_waiting[target] = amount;
    assert(BattleChangeHitPoints(target));
    assert(f->hp == expected);
    assert(!!(f->states & STATE_WOUND) == (!expected && !(states & STATE_ZOMBIE)));
}

int main(void)
{
    enum { FIRST = 651, LAST = 656, FENRIR = 427 };
    PartyBattle table[PARTY_BATTLES];

    assert(fread(table, sizeof table, 1, stdin) == 1);
    party_battles = table;
    game.party = 1;
    game.characters[15].number = CHARACTER_KEFKA;
    game.characters[15].hp_most = 1044;
    game.characters[15].mp_most = 999;
    for (int n = FIRST; n <= LAST; ++n) {
        assert(fread(&battle_record, sizeof battle_record, 1, stdin) == 1);
        assert(battle_record.own_people && battle_record.people < PARTY_BATTLES);
        assert(fread(&formation_record, sizeof formation_record, 1, stdin) == 1);
        assert(formation_record.monsters[0] == FENRIR + n - FIRST && formation_record.present == 1);
        battle_request.formation = first_battle = n;
        memset(battlers, 0xff, sizeof battlers);
        memset(fighter_marks, 0, sizeof fighter_marks);
        game.characters[15].states = STATE_WOUND;
        game.characters[15].hp = game.characters[15].mp = 0;
        BattleLineUpParty();
        assert(members_of_battle == 1 && party_as_enemies == 0 && (fighter_marks[0] & MARK_HERE));
        assert(battlers[0].record == 15 && battlers[0].character == CHARACTER_KEFKA);
        for (int j = 1; j < MEMBERS; j++) {
            assert(battlers[j].character == NOBODY);
        }
        battlers[0].lasting_states = 0;
        BattleLoadMemberRecord(0);
        assert(fighters[0].hp == 1044 && fighters[0].mp == 999 && !(fighters[0].states_to_set & STATE_WOUND));
        assert(BattleKefkaMayFall() == (n == LAST));
        requested = 0;
        assert(BattleEspersGoOn() == (n < LAST));
        assert(requested == (n == LAST ? 0 : n + 1));
    }
    assert(getchar() == EOF);
    for (int n = 0; n < BATTLES; ++n) {
        if (n < FIRST || n > LAST) {
            battle_request.formation = n;
            assert(!BattleKefkaMayFall() && !BattleEspersGoOn());
        }
    }
    /* Equal damage and overkill must take the same path. */
    battlers[0].character = 15;  /* Leo */
    for (int hit = 50; hit <= 51; hit++) {
        damage(1, 4, hit, 0, 0, 0);
        damage(1, 0, hit, 0, STATE_ZOMBIE, 0);
        damage(563, 4, hit, 0, 0, 1);
        damage(563, 4, hit, 2, 0, 0);
        damage(564, 4, hit, 0, 0, 1);
        damage(564, 4, hit, 0, STATE_POISON, 0);
        damage(564, 4, hit, 3, 0, 0);
        damage(565, 4, hit, 3, 0, 1);
        damage(565, 4, hit, 8, 0, 0);
        damage(565, 0, hit, 0, 0, 0);
        damage(656, 4, hit, 0, 0, 25);
        damage(658, 0, hit, 0, 0, 25);
        damage(659, 1, hit, 0, 0, 12);
    }
    return 0;
}
