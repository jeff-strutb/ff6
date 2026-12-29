/* target_cursors.c: the hands that point at targets, the menus' pointers, the arrow over whose menu is open. */
#include "battle/battle_rules.h"
#include "battle/kefka_judgment.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_targets.h"

#include <string.h>

enum {
    HAND_TILE = SPRITE_TILES_ALWAYS,
    ARROW_TILE = SPRITE_TILES_MOVING + 14,
    HANDS_PALETTE = 4,
    SPRITE_ARROW = SPRITES_HANDS + MONSTERS,    /* behind a hand for each figure of a side */
    PICTURE_SIZE = 256                  /* a figure's place beyond that, or below 0, is off the screen */
};

/* The hand that picks a target by chance. */
static struct {
    bool on;                            /* $62B5 */
    bool slow;                          /* $62B6 */
    bool stopped;                       /* $62B9: it rests on its target */
    u8 steps_left;                      /* $62B7: slow moves still to come, then frames of rest */
    u8 quick_passes;                    /* $62BA: frames of quick running still to come */
    u8 place;                           /* $62B8: eight places for the enemies, then eight for the members */
    u8 figure;                          /* $62BB, $62BC: whom it is at; NOBODY before its first move */
} roulette;

void target_hands_start(void)
{
    memset(&roulette, 0, sizeof roulette);
    roulette.figure = NOBODY;
}

/* A hand that points at a figure; turned round where it stands on the other side. */
static Sprite hand_at_figure(u8 figure)
{
    bool enemy = figure_is_enemy(figure);
    s16 x = enemy ? enemy_figures[enemy_of(figure)].hand_x : member_figures[figure].hand_x;
    s16 y = enemy ? enemy_figures[enemy_of(figure)].hand_y : member_figures[figure].hand_y;
    s16 offset = enemy ? enemy_figures[enemy_of(figure)].hand_offset : member_figures[figure].hand_offset;

    return (Sprite){
        .x = x, .y = y, .tile = HAND_TILE, .palette = HANDS_PALETTE, .priority = PRIORITY_OVER, .hflip = offset != 0,
        .shown = x >= 0 && x < PICTURE_SIZE && y >= 0 && y < PICTURE_SIZE
    };
}

/*
 * @routine C1:B3AD BattleGfxStartRoulette
 * WHAT IT DOES: Starts the hand that jumps from target to target and stops at one by chance. It runs quickly for 128 to
 * 255 frames; the same number says where it starts from.
 */
void BattleGfxStartRoulette(void)
{
    u8 passes = BattleGfxRandom() | 0x80;

    target_hands_start();
    roulette.place = passes;
    roulette.quick_passes = passes;
    roulette.on = true;
}

/* Moves the hand to the next target there is. There must be one. */
static void roulette_next(u8 members, u8 enemies)
{
    enum { PLACES = 8 };

    for (;;) {
        u8 number;

        roulette.place++;
        number = roulette.place % PLACES;
        if (roulette.place / PLACES % 2 != 0) {
            if ((members & 1u << number) != 0) {
                roulette.figure = number;
                return;
            }
        } else if ((enemies & 1u << number) != 0) {
            roulette.figure = figure_of_enemy(number);
            return;
        }
    }
}

/* The members it may stop at: not those who have fallen. */
static u8 members_for_roulette(void)
{
    u8 members = members_targetable();

    for (u8 member = 0; member < MEMBERS; member++) {
        if ((member_figures[member].states & STATE_WOUND) != 0) {
            members &= (u8)~(1u << member);
        }
    }
    return members;
}

static void roulette_slow_down(void)
{
    enum { LEAST_SLOW_STEPS = 8, MORE_SLOW_STEPS = 8 };

    roulette.steps_left = (u8)(BattleGfxRandom() % MORE_SLOW_STEPS + LEAST_SLOW_STEPS);
    roulette.slow = true;
}

/* Whether the figure the hand is at is still one it could stop at. */
static bool roulette_target_there(u8 members, u8 enemies)
{
    if (figure_is_enemy(roulette.figure)) {
        return (enemies & 1u << enemy_of(roulette.figure)) != 0;
    }
    return (members & 1u << roulette.figure) != 0;
}

/* The battler the hand is at. A member who stands on the enemies' side has the place of one of them. */
static u8 roulette_battler(void)
{
    if (figure_is_enemy(roulette.figure) && member_as_enemy[enemy_of(roulette.figure)] != NOBODY) {
        return member_as_enemy[enemy_of(roulette.figure)];
    }
    return roulette.figure;
}

/*
 * @routine C1:B3CB BattleGfxRunRoulette
 * WHAT IT DOES: One frame of the hand that picks a target by chance: quick at first, then slow, then at rest; at the
 * end the battle's rules get the target. While there is nobody it could stop at, it is not seen and waits.
 * HOW: Quick, it moves every fourth frame. Then a chance number of 8 to 15 slow moves follows, one in eight frames;
 * then 32 frames of rest that count only on odd frames, and it blinks, since the even ones draw nothing. The battle goes
 * on meanwhile: if the one it rests on falls or goes, it moves on, slowly as before.
 */
void BattleGfxRunRoulette(void)
{
    enum { FRAMES_OF_REST = 32 };
    u8 members = members_for_roulette();

    if (!roulette.on || (members == 0 && enemies_seen == 0)) {
        return;
    }

    if (roulette.stopped && !roulette_target_there(members, enemies_seen)) {
        roulette.stopped = false;
        roulette_slow_down();
        roulette_next(members, enemies_seen);
    }
    if (roulette.stopped) {
        if (battle_frames % 2 == 0) {
            return;
        }
        roulette.steps_left--;
        if (roulette.steps_left == 0) {
            roulette_target = roulette_battler();
            roulette.on = false;
            return;
        }
    } else if (roulette.slow) {
        if (battle_frames % 8 == 0) {
            roulette.steps_left--;
            if (roulette.steps_left != 0) {
                roulette_next(members, enemies_seen);
            } else {
                roulette.stopped = true;
                roulette.steps_left = FRAMES_OF_REST;
            }
        }
    } else {
        if (roulette.quick_passes == 0) {
            roulette_slow_down();
        }
        roulette.quick_passes--;
        if (battle_frames % 4 == 0) {
            roulette_next(members, enemies_seen);
        }
    }

    if (roulette.figure != NOBODY) {
        *battle_sprites_take(1) = hand_at_figure(roulette.figure);
    }
}

/* The arrow over a monster that the player has. */
static Sprite arrow_at_enemy(u8 battler)
{
    enum { LEFT_OF_MIDDLE = 8, HEIGHT = 16 };
    const EnemyFigure *enemy;
    int y;

    if (battler == NOBODY) {
        return (Sprite){ .shown = false };
    }
    enemy = &enemy_figures[battler - MEMBERS];
    y = enemy->top_y - HEIGHT;
    return (Sprite){
        .x = (s16)(enemy->middle_x - LEFT_OF_MIDDLE), .y = (s16)(y < 0 ? 0 : y),
        .tile = ARROW_TILE, .palette = HANDS_PALETTE, .priority = PRIORITY_OVER, .shown = menu_arrow_on
    };
}

/* The arrow over the member whose command menu is open. */
static Sprite menu_arrow(void)
{
    enum { LEFT_OF_MIDDLE = 8, ABOVE_MIDDLE = 24 };
    const MemberFigure *member = &member_figures[open_menu_member];
    u8 battler = BattleOfMenu(open_menu_member);

    if (battler >= MEMBERS) {
        return arrow_at_enemy(battler);
    }
    return (Sprite){
        .x = (s16)(member->middle_x - LEFT_OF_MIDDLE),
        .y = (s16)(member->middle_y - ABOVE_MIDDLE + BattleGfxFloatOffset(open_menu_member)),
        .tile = ARROW_TILE, .palette = HANDS_PALETTE, .priority = PRIORITY_UNDER,
        .shown = !member_arrow_hidden && !party_tiles_held && menu_arrow_on
            && member->middle_x >= 0 && member->middle_x < PICTURE_SIZE
            && member->middle_y >= 0 && member->middle_y < PICTURE_SIZE
    };
}

static Sprite menu_pointer(const MenuPointer *pointer, bool shown)
{
    return (Sprite){
        .x = pointer->x, .y = pointer->y, .tile = HAND_TILE, .palette = HANDS_PALETTE, .priority = PRIORITY_OVER,
        .shown = shown
    };
}

/* The mark beside a list: two looks take turns, 16 frames each. */
static Sprite list_bar_mark(void)
{
    const MarkLook *look = &list_mark_looks[list_bar.kind][battle_frames / 16 % 2];

    return (Sprite){
        .x = list_bar.x, .y = list_bar.y, .tile = look->tile, .palette = HANDS_PALETTE, .priority = PRIORITY_OVER,
        .hflip = look->hflip, .vflip = look->vflip, .shown = list_bar.shown
    };
}

/*
 * @routine C1:B681 BattleGfxPlaceTargetHands
 * WHAT IT DOES: Places a hand at every target chosen in the menu: at the members if any of them is chosen, else at the
 * enemies. When several are chosen the two sides take turns frame by frame. A target that has gone, or stands off the
 * screen or too low, gets none.
 */
static void BattleGfxPlaceTargetHands(void)
{
    enum { LOWEST_ROW = 0xA0 };
    bool members = several_targets_chosen ? battle_frames % 2 == 0 : target_members != 0;
    u8 chosen = members ? target_members & members_targetable() : target_enemies & enemies_seen;

    for (u8 number = 0; number < MONSTERS; number++) {
        Sprite *sprite = &battle_sprites[SPRITES_HANDS + number];

        sprite->shown = false;
        if ((chosen & 1u << number) != 0) {
            *sprite = hand_at_figure(members ? number : figure_of_enemy(number));
            sprite->shown = sprite->shown && sprite->y < LOWEST_ROW;
        }
    }
}

/*
 * @routine C1:B53D BattleGfxDrawHands
 * @routine C1:B514 BattleGfxResetHands
 * WHAT IT DOES: Each frame, draws the arrow over the member whose command menu is open, the menus' pointers and marks,
 * and the hands at the targets.
 * HOW: The hand on a held item follows its list and shows only in the list's lines.
 */
void BattleGfxDrawHands(void)
{
    Sprite *menus = &battle_sprites[SPRITES_MENU_HANDS];
    bool held_in_sight = held_mark.y >= list_top_line && held_mark.y <= MARK_LAST_LINE;

    battle_sprites[SPRITE_ARROW] = menu_arrow();
    menus[0] = menu_pointer(&battle_menu_hand, battle_menu_hand.shown);
    menus[1] = menu_pointer(&held_mark, held_mark.shown && held_in_sight);
    menus[2] = menu_pointer(&hand_mark, hand_mark.shown);
    menus[3] = list_bar_mark();
    BattleGfxPlaceTargetHands();
}
