/* The battle's small sounds: who may use the sound ports in this frame. */
#include "ff6.h"

/* What sound port 0 is told. */
enum {
    PLAY_EFFECT = 0x18,    /* effect number in port 1, place between the speakers in port 2 */
    SOUND_CHOOSE = 0x20,
    SOUND_MOVE = 0x21,
    SOUND_REFUSE = 0x22,
    SOUND_MENU_FIRST = 0x28,
    COMMAND_2C = 0x2C,
    COMMAND_89 = 0x89
};

/*
 * @routine C1:17BD BattleGfxSoundRefuse
 * WHAT IT DOES: Plays the sound of a choice that is not allowed.
 * HOW: Sound command $22; the wish at $0095 is done with.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSoundRefuse(void)
{
    wr8(APUIO0, SOUND_REFUSE);
    wr8(sound_refused_asked, 0);
}

/*
 * @routine C1:17C6 BattleGfxSoundMove
 * WHAT IT DOES: Plays the sound of the menu hand moving.
 * HOW: Sound command $21; the wish at $0094 is done with.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSoundMove(void)
{
    wr8(APUIO0, SOUND_MOVE);
    wr8(sound_hand_moves_asked, 0);
}

/*
 * @routine C1:17CF BattleGfxSoundChoose
 * WHAT IT DOES: Plays the sound of a choice made in a menu.
 * HOW: Sound command $20; the wish at $0096 is done with.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSoundChoose(void)
{
    wr8(APUIO0, SOUND_CHOOSE);
    wr8(sound_chosen_asked, 0);
}

/*
 * @routine C1:17D8 BattleGfxSoundMenuOpens
 * WHAT IT DOES: Plays the sound of a command menu opening, a different one for each party
 * member.
 * HOW: Sound command $28 and up, by the number $6198 keeps for the member whose menu it is.
 * The wish at $0093 is done with.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: the carry of the sum,
 * clear for every number in use.
 */
bool BattleGfxSoundMenuOpens(u16 a)
{
    u16 member = W(HI(a), rd8(menu_member) & 3);
    bool c = false;

    wr8(APUIO0, add8(rd8(member_menu_sound + member), SOUND_MENU_FIRST, &c));
    wr8(sound_menu_opens_asked, 0);
    return c;
}

/*
 * @routine C1:17EB BattleGfxAskSoundFar
 * WHAT IT DOES: Asks for a sound effect, for callers in other banks.
 * HOW: Calls C1:17EF.
 * WAITS: no.
 * Entry: the effect's number, and its place at $0010. Exit: nothing.
 */
void BattleGfxAskSoundFar(u8 effect)
{
    BattleGfxAskSound(effect);
}

/*
 * @routine C1:17EF BattleGfxAskSound
 * WHAT IT DOES: Asks for a sound effect, which the next frame interrupt sends.
 * HOW: Leaves the three port values at $E9E8 and raises $E9EC. A second wish in the same
 * frame takes the first one's place.
 * WAITS: no.
 * Entry: the effect's number, and at $0010 its place between the speakers. Exit: nothing.
 */
void BattleGfxAskSound(u8 effect)
{
    wr8(sound_ports_waiting + 1, effect);
    wr8(sound_ports_waiting + 2, rd8(display_scratch_1));
    wr8(sound_ports_waiting, PLAY_EFFECT);
    inc8(sound_ports_asked);
}

/*
 * @routine C1:1800 BattleGfxSendSound
 * WHAT IT DOES: Sends one waiting sound to the sound program. Called once a frame.
 * HOW: One a frame, the most important first: a sound effect, command $2C, then the
 * menus' sounds (menu opens, hand moves, refused, chosen) and command $89. Nothing goes
 * out while $E9ED says that a sound command is under way. Port 0 is written last, because
 * it is what the sound program looks at.
 * WAITS: no.
 * Entry: the high byte of A, always 0, and the carry. Exit: the carry, changed only by the
 * menu opening sound.
 */
bool BattleGfxSendSound(u16 a, bool c)
{
    u8 wish;

    if (rd8(sound_command_busy) != 0) {
        return c;
    }
    if (rd8(sound_ports_asked) != 0) {
        wr8(APUIO2, rd8(sound_ports_waiting + 2));
        wr8(APUIO1, rd8(sound_ports_waiting + 1));
        wr8(APUIO0, rd8(sound_ports_waiting));
        wr8(sound_ports_asked, 0);
        return c;
    }
    if (rd8(sound_command_2c_asked) != 0) {
        wr8(APUIO0, COMMAND_2C);
        wr8(sound_command_2c_asked, 0);
        return c;
    }
    wish = rd8(sound_menu_opens_asked);
    if (wish != 0) {
        return BattleGfxSoundMenuOpens(W(HI(a), wish));
    }
    if (rd8(sound_hand_moves_asked) != 0) {
        BattleGfxSoundMove();
    } else if (rd8(sound_refused_asked) != 0) {
        BattleGfxSoundRefuse();
    } else if (rd8(sound_chosen_asked) != 0) {
        BattleGfxSoundChoose();
    } else if (rd8(sound_command_89_asked) != 0) {
        wr8(APUIO0, COMMAND_89);
        wr8(sound_command_89_asked, 0);
    }
    return c;
}
