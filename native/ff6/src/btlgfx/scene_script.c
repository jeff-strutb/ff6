/* scene_script.c: battle scenes: figures act and speak in the middle of a battle, one step of the scene after the
   other. */
#include <string.h>
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_targets.h"
#include "btlgfx/btlgfx_windows.h"
#include "sound/sound.h"

/* Each figure, and each group of a scene's animations, has eight slots of animation threads. */
enum { GROUP_SLOTS = 8 };

/*
 * @routine C1:FE34 BattleGfxClearSceneAction
 * WHAT IT DOES: Writes down who acts on whom, where the display looks for it when an animation is started.
 */
void scene_act_set(u8 actor, BattlerSet targets)
{
    ActAtTargets *act = &act_records[0].at;

    memset(&act_records[0], 0, sizeof act_records[0]);
    act->by_monster = figure_is_enemy(actor);
    act->not_at_party = members_of(targets) == 0;
    act->actor = actor;
    act->aimed = targets;
    act->hit = targets;
    targets_aimed = targets;
}

/* The member who is this character; NOBODY if he is not in the party. */
static u8 member_who_is(u8 character)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        if (member_looks[member].character == character) {
            return member;
        }
    }
    return NOBODY;
}

/*
 * @routine C1:FFBC BattleGfxSceneStartScript
 * @routine C1:FF2E BattleGfxStartMemberScript
 * WHAT IT DOES: Starts an animation script of the scene on a figure, who both acts and is acted on, in the first slot
 * of a group.
 */
static void start_script(u8 figure, u8 group, u16 script)
{
    ActAtTargets *act = &act_records[0].at;

    act->actor = figure;
    act->by_monster = figure_is_enemy(figure);
    act->not_at_party = figure_is_enemy(figure);
    BattleGfxStartScriptThread((u8)(group * GROUP_SLOTS), script, figure, figure);
}

/* Which of the scripts for the whole party goes with a member as he looks now. The armour is not counted after a win.
   */
static u8 party_script_of(u8 member)
{
    const MemberFigure *figure = &member_figures[member];

    if (member_in_armour(member) && !after_win_begun) {
        return SCENE_LOOK_ARMOUR;
    }
    if (figure->has_own_place || (figure->states & (STATE_WOUND | STATE_PETRIFY)) != 0) {
        return SCENE_LOOK_DOWN;
    }
    return member_looks[member].picture;
}

/*
 * @routine C1:FECC BattleGfxScenePartyPose
 * WHAT IT DOES: Starts an animation on every member who can be seen, by his picture.
 */
static void start_party_scripts(const u16 scripts[SCENE_LOOKS])
{
    for (u8 member = 0; member < MEMBERS; member++) {
        if ((members_seen >> member & 1) != 0 && member_looks[member].picture != NOBODY) {
            start_script(member, member, scripts[party_script_of(member)]);
        }
    }
}

/*
 * @routine C1:FE40 BattleGfxSceneAttack
 * @routine C1:FEAC BattleGfxSceneFindCharacter
 * WHAT IT DOES: Starts the animation of an attack: a character at enemies or at himself, or the first enemy at him. The
 * first member acts for a character who is not in the party.
 */
static Flow start_attack(const SceneStep *scene_step)
{
    enum { START, LOADING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START: {
        u8 member = member_who_is(scene_step->who);

        if (member == NOBODY) {
            member = 0;
        }
        if (scene_step->aim == SCENE_AIM_BY_ENEMY) {
            scene_act_set(figure_of_enemy(0), battler_bit(member));
        } else if ((scene_step->aim & SCENE_AIM_SELF) != 0) {
            scene_act_set(member, battler_bit(member));
        } else {
            scene_act_set(member, battlers_from(0, scene_step->aim));
        }
        step->at = LOADING;
    }
        // fall through
    case LOADING:
        if (BattleGfxStartAttackData(scene_step->number) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:FE00 BattleGfxSceneMemberInList
 * WHAT IT DOES: Puts a character into the list of the party's names or takes him out, and draws the windows anew.
 */
static Flow list_character(u8 character, bool goes)
{
    enum { START, DRAWING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleGfxSceneListCharacter(character, goes);
        BattleGfxDrawPartyNames();
        step->at = DRAWING;
        // fall through
    case DRAWING:
        if (BattleGfxRedrawEnemyWindow() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:FF5A BattleGfxSceneReady
 * @routine C1:FF56 BattleGfxSceneReadyFar
 * WHAT IT DOES: Gets ready for animations: keeps colours and looks, and empties the lists of pictures and all slots.
 */
void BattleGfxSceneReady(void)
{
    BattleGfxSceneAnimationStart();
    BattleGfxClearFrameLists();
    BattleGfxClearAnimationThreads();
}

/*
 * @routine C1:FF68 BattleGfxScenePlay
 * @routine C1:FF64 BattleGfxScenePlayFar
 * WHAT IT DOES: Plays the animations that have been started, to their end, and cleans up.
 */
Flow BattleGfxScenePlay(void)
{
    enum { PLAYING, CLEANING_UP };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case PLAYING:
        if (BattleGfxPlayAnimation() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        animation.screen_effect = 0;
        animation.enemies_on_layers = false;
        step->at = CLEANING_UP;
        // fall through
    case CLEANING_UP:
        if (BattleGfxSceneAnimationEnd() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:FF73 BattleGfxSceneEnemyScript
 * @routine C1:FF8B BattleGfxSceneMemberScript
 * @routine C1:FDFB BattleGfxSceneMemberBits
 * WHAT IT DOES: Carries out one step of a scene. An animation of a character who is not in the party is passed over.
 */
static Flow run_step(const SceneStep *scene_step)
{
    switch ((SceneStepKind)scene_step->kind) {
    case SCENE_MESSAGE:
        return BattleGfxSceneMessage((u8)scene_step->number);
    case SCENE_DIALOGUE:
        return BattleGfxSceneDialogue((u8)scene_step->number);
    case SCENE_OPEN_DIALOGUE:
        return BattleGfxSceneOpenDialogue();
    case SCENE_CLOSE_DIALOGUE:
        return BattleGfxSceneCloseDialogue();
    case SCENE_READY:
        BattleGfxSceneReady();
        break;
    case SCENE_PLAY:
        return BattleGfxScenePlay();
    case SCENE_MEMBER_ANIMATION: {
        u8 member = member_who_is(scene_step->who);

        if (member != NOBODY) {
            start_script(member, scene_step->group, scene_step->number);
        }
        break;
    }
    case SCENE_ENEMY_ANIMATION:
        start_script(figure_of_enemy(scene_step->who), scene_step->group, scene_step->number);
        break;
    case SCENE_PARTY_ANIMATION:
        start_party_scripts(scene_party_scripts[scene_step->number]);
        break;
    case SCENE_ATTACK:
        return start_attack(scene_step);
    case SCENE_SHOW_CHARACTER:
        BattleGfxSceneShowCharacter(scene_step->who, scene_step->goes);
        break;
    case SCENE_LIST_CHARACTER:
        return list_character(scene_step->who, scene_step->goes);
    case SCENE_SONG:
        SoundRequest(SOUND_SONG, (u8)scene_step->number, SOUND_FULL, 0);
        break;
    case SCENE_END:
        break;
    }
    return FLOW_DONE;
}

static u16 first_step_of(u8 scene, u16 part)
{
    u16 at = battle_scenes[scene];

    for (; part > 0; at++) {
        if (scene_steps[at].kind == SCENE_END) {
            part--;
        }
    }
    return at;
}

/*
 * @routine C1:FD7A BattleGfxPlayScene
 * WHAT IT DOES: Plays a battle scene; meanwhile the battle itself stands still.
 * HOW: Unless the battle is only just opening, the party's state is taken over first and four frames pass; the battle's
 * rules go on in those for two of the scenes. Then the scene's steps are carried out one by one.
 */
Flow BattleGfxPlayScene(u8 scene, u16 part)
{
    enum { START, SETTLING, PLAYING, SCENE_27 = 27, SCENE_31 = 31, SETTLING_FRAMES = 4 };
    struct { u16 at; u8 frames; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        if (scene != SCENE_27 && scene != SCENE_31) {
            battle_held = true;
        }
        if (battle_opening) {
            k->frames = SETTLING_FRAMES;
        } else {
            BattleGfxTakePartyState();
        }
        step->at = SETTLING;
        // fall through
    case SETTLING:
        while (k->frames < SETTLING_FRAMES) {
            if (BattleGfxFrameStepFull() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->frames++;
        }
        battle_held = true;
        k->at = first_step_of(scene, part);
        step->at = PLAYING;
        // fall through
    case PLAYING:
        while (scene_steps[k->at].kind != SCENE_END) {
            if (run_step(&scene_steps[k->at]) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->at++;
        }
        battle_held = false;
    }
    return flow_done();
}
