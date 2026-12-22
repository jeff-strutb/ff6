/* Battle scenes: the script that lets figures act and speak in the middle of a battle. */
#include "ff6.h"

/*
 * A scene is a list of commands in bank D0, ended by $FF; the pointer at $8F stands on
 * the command at work. The commands are:
 *   0 a message, 1 dialogue, 2 nothing, 3 to 6 a member's animation, 7 to 12 an enemy's,
 *   13 an attack's animation, 14 get ready for animations, 15 play those that were
 *   started, 16 close and 17 open the dialogue window, 18 a pose for the whole party,
 *   19 and 20 a member's bits and his place in the list of names.
 * A command leaves the pointer on its own last byte.
 */
enum { SCENE_BANK = 0xD0, SCENE_END = 0xFF, NOBODY = 0xFF, MEMBER_RECORD = 0x20, PARTY_END = 0x80 };

static u8 scene_byte(u16 i)
{
    return rd8(rd24(scene_script_pointer) + i);
}

static void scene_on(u16 bytes)
{
    wr16(scene_script_pointer, (u16)(rd16(scene_script_pointer) + bytes));
}

static u8 command_byte(u16 i)
{
    return rd8(AT(0x7E, rd16(display_command_pointer)) + i);
}

/*
 * @routine C1:FD7A BattleGfxPlayScene
 * WHAT IT DOES: Display script command: plays a battle scene.
 * HOW: The command's second byte is the scene. While $E9EF is not 0 the display holds the
 * battle. Unless the battle is only just opening ($628C) the party's state is taken over
 * first, in full for scenes $1B and $1F and in part for the others, since $E9EF is raised
 * early for them, and four frames pass. Then the commands are carried out until the end mark.
 * WAITS: for four frames, then as the scene's commands do.
 * Entry: acc: high byte 0. Exit: nothing.
 */
void BattleGfxPlayScene(u16 acc)
{
    enum { SCENE_1B = 0x1B, SCENE_1F = 0x1F };
    u8 scene = command_byte(1);
    u16 entry;
    u8 command;

    if (scene != SCENE_1B && scene != SCENE_1F) {
        (void)inc8(battle_held);
    }
    if (rd8(battle_opening) == 0) {
        (void)BattleGfxTakePartyState();
        for (u8 frame = 0; frame != 4; frame++) {
            acc = BattleGfxFrameStepFull();
        }
    }
    (void)inc8(battle_held);

    scene = command_byte(1);
    entry = (u16)(W(HI(acc), scene) << 1);
    wr16(scene_script_pointer, rd16(battle_scene_places + entry));
    wr8(scene_script_pointer + 2, SCENE_BANK);
    acc = 0;
    while ((command = scene_byte(0)) != SCENE_END) {
        u16 index = W(HI(acc), command << 1);

        acc = BattleGfxSceneCommandTable(index, index);
        scene_on(1);
    }
    wr8(battle_held, 0);
}

/*
 * @routine C1:FDFB BattleGfxSceneMemberBits
 * WHAT IT DOES: Scene command 19: sets a party member's bit in $2F4E, or in $2F4C.
 * HOW: Far call to the routine in the next bank. The parameter is the character, with bit
 * 7 for the second of the two.
 * WAITS: no.
 * Entry: nothing. Exit: A as that routine leaves it.
 */
u16 BattleGfxSceneMemberBits(void)
{
    return BattleGfxSceneShowCharacter();
}

/*
 * @routine C1:FE00 BattleGfxSceneMemberInList
 * WHAT IT DOES: Scene command 20: puts a character into the list of the party's names or
 * takes him out, and draws the windows anew.
 * HOW: The list is changed by a routine in the next bank; then the names and the enemy
 * window are drawn.
 * WAITS: as the drawing of the windows does.
 * Entry: nothing. Exit: A as the last of the three routines leaves it.
 */
u16 BattleGfxSceneMemberInList(void)
{
    (void)BattleGfxDrawPartyNames(BattleGfxSceneListCharacter());
    return BattleGfxRedrawEnemyWindow();
}

/*
 * @routine C1:FE34 BattleGfxClearSceneAction
 * WHAT IT DOES: Wipes the record that says who acts and on whom.
 * HOW: 16 bytes at $2C6E.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxClearSceneAction(void)
{
    enum { RECORD_SIZE = 0x10 };

    for (u16 i = 0; i != RECORD_SIZE; i++) {
        wr8(display_actions + i, 0);
    }
    return 0;
}

/*
 * @routine C1:FE40 BattleGfxSceneAttack
 * WHAT IT DOES: Scene command 13: starts the animation of an attack.
 * HOW: Three parameters: the attack, by the list of data offsets at C1:FE0C; the character
 * who acts; and on whom. From 0 to $7F the last is a mask of enemies. With bit 7 set the
 * character acts on himself, and $FF makes the first enemy act on him.
 * WAITS: as the starting of the animation does.
 * Entry: nothing. Exit: A as the starting leaves it.
 */
u16 BattleGfxSceneAttack(void)
{
    enum { BY_ENEMY = 0x80, ON_ENEMIES = 0x40, ENEMY_ON_MEMBER = 0xFF, FIRST_ENEMY = 4 };
    u16 attack;
    u16 who;
    u8 on_whom;

    attack = BattleGfxClearSceneAction();
    attack = W(HI(attack), scene_byte(1));
    wr16(display_scratch_8, rd16(scene_attacks + (u16)(attack << 1)));
    who = BattleGfxSceneFindCharacter(scene_byte(2));
    wr8(display_actions + 1, LO(who));
    on_whom = scene_byte(3);
    if ((on_whom & 0x80) != 0) {
        u8 member = BattleGfxBitOfNumber(W(HI(who), rd8(display_actions + 1))).a;

        wr8(display_actions + 2, member);
        wr8(display_actions + 4, member);
        wr8(aimed_members, member);
        wr8(aimed_enemies, 0);
        wr8(display_actions, 0);
        if (scene_byte(3) == ENEMY_ON_MEMBER) {
            wr8(display_actions, BY_ENEMY);
            wr8(display_actions + 1, FIRST_ENEMY);
        }
    } else {
        wr8(display_actions + 3, on_whom);
        wr8(display_actions + 5, on_whom);
        wr8(aimed_enemies, on_whom);
        wr8(aimed_members, 0);
        wr8(display_actions, ON_ENEMIES);
    }
    scene_on(1);
    scene_on(1);
    scene_on(1);
    return BattleGfxStartAttackData();
}

/*
 * @routine C1:FEAC BattleGfxSceneFindCharacter
 * WHAT IT DOES: Finds which party member a character is.
 * HOW: Looks for his number at $2EC6 of the four display records.
 * WAITS: no.
 * Entry: the character's number. Exit: the member, 0 to 3; 0 also if he is not there.
 */
u16 BattleGfxSceneFindCharacter(u8 character)
{
    wr8(display_scratch_1, character);
    wr8(display_scratch_2, 0);
    for (u16 record = 0; record != PARTY_END; record += MEMBER_RECORD) {
        u8 wanted = rd8(display_scratch_1);

        if (wanted == rd8(member_character + record)) {
            return rd8(display_scratch_2) & 3;
        }
        (void)inc8(display_scratch_2);
    }
    return 0;
}

/* Which of the 24 scripts of the party's pose goes with a member's figure. */
static u8 pose_number(u16 record)
{
    enum { IN_ARMOUR = 0x16, DOWN = 0x17, WOUND_OR_STONE = 0xC0 };

    if (rd8(after_win_begun) == 0 && rd8(party_in_armour) != 0) {
        return IN_ARMOUR;
    }
    if (rd8(member_has_own_place + record) != 0 || (rd8(member_roulette_barred + record) & WOUND_OR_STONE) != 0) {
        return DOWN;
    }
    return rd8(party_display_records + record) & 0x1F;
}

/*
 * @routine C1:FECC BattleGfxScenePartyPose
 * WHAT IT DOES: Scene command 18: starts an animation on every party member that is shown.
 * HOW: 24 script addresses follow the command: one for each kind of figure, the one after
 * them for the party in magitek armour, which does not count when $628D is set, and the
 * last for members who are down or whose byte at $2EC7 is set.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScenePartyPose(void)
{
    enum { SCRIPTS_BYTES = 0x30 };
    u8 high = 0;
    u16 member = 0;
    u16 record = 0;

    do {
        u8 shown = rd8(members_seen);

        if ((shown & rd8(number_bits + member)) != 0 && rd8(party_display_records + record) != NOBODY) {
            u8 script = (u8)((pose_number(record) << 1) + 1);

            wr16(display_scratch_11, rd16(rd24(scene_script_pointer) + W(high, script)));
            high = HI(BattleGfxStartMemberScript(0, LO(member)));
        }
        member++;
        record = W(high, record + MEMBER_RECORD);
    } while (record != PARTY_END);
    scene_on(SCRIPTS_BYTES);
    return 0;
}

/*
 * @routine C1:FF2E BattleGfxStartMemberScript
 * WHAT IT DOES: Starts an animation script of the scene on a party member.
 * HOW: In the first of his eight slots; he both acts and is acted on. The picture is one
 * tile by one.
 * WAITS: no.
 * Entry: acc: high byte 0; member: 0 to 3; the script's address at $24. Exit: A as the
 * starting leaves it.
 */
u16 BattleGfxStartMemberScript(u16 acc, u8 member)
{
    u16 slot = (u16)(W(HI(acc), member) << 7);

    wr8(display_scratch_1, member);
    wr8(animation_target, member);
    wr16(display_scratch_10, 0x0101);
    wr8(display_actions + 1, rd8(display_scratch_1));
    wr8(display_actions, 0);
    wr8(display_scratch_12, SCENE_BANK);
    return BattleGfxStartScriptThread(slot);
}

/*
 * @routine C1:FF56 BattleGfxSceneReadyFar
 * WHAT IT DOES: Gets ready for animations in a scene, for callers in another bank.
 * HOW: Calls the routine that does it.
 * WAITS: as that routine does.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxSceneReadyFar(void)
{
    return BattleGfxSceneReady();
}

/*
 * @routine C1:FF5A BattleGfxSceneReady
 * WHAT IT DOES: Scene command 14: gets ready for animations.
 * HOW: Resets the settings and keeps colours and looks, fills the two lists of sprite
 * frames with $FFFF and wipes all slots.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxSceneReady(void)
{
    BattleGfxSceneAnimationStart();
    BattleGfxClearFrameLists();
    return BattleGfxClearAnimationThreads();
}

/*
 * @routine C1:FF64 BattleGfxScenePlayFar
 * WHAT IT DOES: Plays the animations a scene has started, for callers in another bank.
 * HOW: Calls the routine that does it.
 * WAITS: until all of them have ended.
 * Entry: nothing. Exit: A as that routine leaves it.
 */
u16 BattleGfxScenePlayFar(void)
{
    return BattleGfxScenePlay();
}

/*
 * @routine C1:FF68 BattleGfxScenePlay
 * WHAT IT DOES: Scene command 15: plays the animations that have been started, to their end.
 * HOW: Runs the slots until none is left, forgets the attack's screen effect and cleans up.
 * WAITS: until all of them have ended.
 * Entry: nothing. Exit: A as the cleaning up leaves it.
 */
u16 BattleGfxScenePlay(void)
{
    (void)BattleGfxPlayAnimation();
    wr8(animation_screen_effect, 0);
    return BattleGfxSceneAnimationEnd();
}

/*
 * @routine C1:FF73 BattleGfxSceneEnemyScript
 * WHAT IT DOES: Scene commands 7 to 12: start an animation script for an enemy.
 * HOW: The command also says which group of slots, 4 to 9, is used. Parameters: the
 * enemy, 0 to 5, and the script's address.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: A as the starting leaves it.
 */
u16 BattleGfxSceneEnemyScript(u16 acc)
{
    enum { ENEMY = 0x80, FIRST_ENEMY = 4 };
    u8 group = (u8)(scene_byte(0) - 3);
    u8 enemy = (u8)(scene_byte(1) + FIRST_ENEMY);

    wr8(display_scratch_1, enemy);
    enemy |= ENEMY;
    wr8(animation_target, enemy);
    return BattleGfxSceneStartScript(W(HI(acc), enemy), group);
}

/*
 * @routine C1:FF8B BattleGfxSceneMemberScript
 * WHAT IT DOES: Scene commands 3 to 6: start an animation script for a character, if he
 * is in the party.
 * HOW: The command also says which group of slots, 0 to 3, is used. Parameters: the
 * character's number, looked for at $2EC6 of the display records, and the script's
 * address. If he is not there the command is stepped over.
 * WAITS: no.
 * Entry: nothing. Exit: A as the starting leaves it, or the group.
 */
u16 BattleGfxSceneMemberScript(void)
{
    enum { MEMBERS = 4 };
    u8 group = (u8)(scene_byte(0) - 3);
    u16 record = 0;

    wr8(display_scratch_1, scene_byte(1));
    for (u16 member = 0; member != MEMBERS; member++) {
        u8 character = rd8(member_character + record);

        if (character == rd8(display_scratch_1)) {
            wr8(display_scratch_1, LO(member));
            wr8(animation_target, LO(member));
            return BattleGfxSceneStartScript(member, group);
        }
        record += MEMBER_RECORD;
    }
    scene_on(3);
    return group;
}

/*
 * @routine C1:FFBC BattleGfxSceneStartScript
 * WHAT IT DOES: Starts an animation script of the scene in the first slot of a group.
 * HOW: The group's number times $80 is the slot. The one who acts is noted in the record
 * at $2C6E, with its two top bits set for an enemy. The picture is one tile by one.
 * WAITS: no.
 * Entry: acc: high byte 0; group: the group of slots; who acts at $10, the target at
 * $613F. Exit: A as the starting leaves it.
 */
u16 BattleGfxSceneStartScript(u16 acc, u8 group)
{
    enum { FIRST_ENEMY = 4, ENEMY = 0x80, ENEMY_ON_ENEMIES = 0xC0 };
    u16 slot = (u16)(W(HI(acc), group) << 7);
    u8 who;
    u8 kind = 0;

    wr16(display_scratch_10, 0x0101);
    scene_on(1);
    scene_on(1);
    wr16(display_scratch_11, rd16(rd24(scene_script_pointer)));
    scene_on(1);
    who = rd8(display_scratch_1);
    wr8(display_actions + 1, who);
    if (who >= FIRST_ENEMY) {
        wr8(display_scratch_1, who | ENEMY);
        kind = ENEMY_ON_ENEMIES;
    }
    wr8(display_actions, kind);
    wr8(display_scratch_12, SCENE_BANK);
    return BattleGfxStartScriptThread(slot);
}

/*
 * @routine C1:FFF6 BattleGfxSceneNothing
 * WHAT IT DOES: Scene command 2: nothing.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSceneNothing(void)
{
}
