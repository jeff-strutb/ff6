/*
 * btlgfx_anim_player.h: the battle's animations: the slots they run in, the
 * scripts they follow, the player that runs them, and the pictures, maps and
 * colours they are made ready with.
 *
 * An animation is a script and the pictures it shows. It runs in a slot: each
 * figure has eight, five more are loose. A script byte below 0x80 is a picture;
 * one from 0x80 on is a command, which is carried out at once; 0xFF is the end.
 */
#ifndef FF6_BTLGFX_ANIM_PLAYER_H
#define FF6_BTLGFX_ANIM_PLAYER_H

#include "btlgfx/btlgfx.h"
#include "data/btlgfx_anim_player_tables.h"
#include "data/btlgfx_party_tables.h"

void BattleGfxAnimPlayerStart(void);    /* all of this part's state as at a battle's start (animation_open.c) */

/* ==== the slots ==== */

/* Figure f has the slots f * 8 to f * 8 + 7; the loose ones belong to the whole screen. */
enum {
    SLOTS_EACH = 8,
    LOOSE_SLOTS = 80,
    SLOT_LAYER_1 = 80,                  /* the script that draws on layer 1 */
    SLOT_LAYER_3 = 81,                  /* the one that draws on layer 3 */
    SLOT_EXTRA = 82,                    /* the extra animation when it is for the whole screen */
    ANIM_SLOTS = 85
};

typedef enum {
    SLOT_FREE,
    SLOT_ORDINARY,
    SLOT_CUT_DOWN,                      /* an extra one cut down (acts) */
    SLOT_EXTRA_ONE                      /* an attack's extra animation */
} SlotKind;

/* AnimSlot.facing. Most commands ask only whether it is 0: anything else faces the other way. */
enum {
    FACING_TURNED = 0x01,               /* the ways across are turned about, the pictures are not mirrored */
    FACING_MIRRORED = 0x40              /* the pictures are mirrored */
};

enum {
    PICTURE_NONE = 0x1F,                /* the picture that shows nothing */
    PALETTE_ANIMATION = 3               /* the sprite palette of an animation */
};

typedef struct AnimSlot {
    SlotKind kind;                      /* $6A2E */
    u8 width, height;                   /* $6A2F, $6A30: of its pictures, in tiles of 16 dots */
    const u8 *script;                   /* $6A31: where it goes on */
    u8 speed;                           /* $6A34: frames each picture stays */
    u8 countdown;                       /* $6A35: frames until the next one */
    u8 copy_number;                     /* $6A36: which copy of its animation it is, 0 for the first */
    u8 first_tile;                      /* $6A37: of its pictures, among the sprites' tiles */
    u8 owner, target;                   /* $6A38, $6A39: figures, 0 to 9; NOBODY for none */
    s16 x, y;                           /* $6A3A, $6A3C: the place its picture is tied to */
    s16 offset_x, offset_y;             /* $74CE, $74D0: added to it */

    s16 start_x, start_y;               /* $6F7E, $6F80: where its flight starts, at the owner */
    s16 end_x, end_y;                   /* $6F82, $6F84: and ends, at the target */
    bool on_layer_1, on_layer_3;        /* $6F86 bits 0 and 1: its pictures are maps on that layer; else sprites */
    u8 priority;                        /* $6F86 bits 4 and 5: the sprites', 0 to 3 */
    u8 facing;                          /* $6F87: FACING_ bits */
    u8 hand;                            /* $6F88 bit 0: the hand the blow is struck with, 0 or 1 */
    bool missed;                        /* $6F88 bit 7: the target is not struck */
    u8 palette;                         /* $74D5: of its sprites, 0 to 7 */

    const u8 *loop_script;              /* $6F89: the last parameter of the command that began the loop */
    u8 loop_rounds;                     /* $6F8B: how many times it still goes back */
    u8 picture_added;                   /* $6F8C: added to the script's picture numbers */
    u8 rain_turn;                       /* how often a picture of falling rain has been changed, 0 to 5 */
    u8 picture_frames;                  /* $6F8D: frames until that goes on by one */

    u8 target_width, target_height;     /* $74D2, $74D3: of who is aimed at, in tiles of 8 dots; 2 and 3 for a member */

    u8 distance_across;                 /* $74D7: how far apart start and goal of the flight are, across */
    u16 distance;                       /* $74DC: the whole distance */
    u16 distance_gone;                  /* $74D9 */
    u8 direction;                       /* $74DB: 256 to the circle */
    u8 orbit_angle;                     /* $74D8: of its circle, 256 to the circle */
    u8 radius;                          /* $74D9: its circle's, or its second angle */
    s16 slant;                          /* $74D9: of the lines it bends, in 256ths of a dot a line */

    /* the line a leap goes along ($74D6 to $74DD) */
    struct {
        s8 way_x, way_y;                /* $74DA, $74DB: which way: below 0 left, up */
        u8 length_x, length_y;          /* $74DC, $74DD */
        u8 remainder;                   /* $74D6: what the steps leave over for the shorter way */
        u8 steps;                       /* $74D9: all of them */
        s16 steps_left;                 /* $74D7 */
    } line;

    u8 circle_angle, circle_radius, circle_widest;      /* $6A3A to $6A3C: of a circle round a member */

    /* What belongs to it alone. All copies of a slot are made before it first runs, when all of this is still 0. */
    struct {
        bool on;                        /* $64DE: there is a picture for the sprites */
        s16 x, y;                       /* $64DF, $64E1 */
        u8 picture;                     /* $64E3: of anim_frames */
        u8 tile;                        /* $64E4: its first tile */
        bool mirrored;                  /* $64E5 */
        u8 priority, palette;           /* $64E6 */
        bool behind;                    /* $64E7: behind the figure; stays as it was set */
        u8 wave_angle, wave_angle_2;    /* $64E8, $64E9: of the waves it moves along */
        s16 leap_start_x, leap_start_y; /* $64E8, $64EA: an enemy's upper left corner before his leap */
        const u8 *return_script;        /* $64EC: the first parameter of the call that brought it here */
    } shown;
} AnimSlot;
extern AnimSlot anim_slots[ANIM_SLOTS];
extern AnimSlot *anim_slot;             /* $7AF6: the one at work */
static inline AnimSlot *anim_slots_of(u8 figure) { return &anim_slots[figure * SLOTS_EACH]; }
/* A slot is copied by a plain assignment: anim_slots[83] = anim_slots[82]. */

/* ==== the script at work ====
 *
 * Commands are called with anim_slot and anim_script set. There are three families:
 *   the main one: anim_script is on the first parameter, anim_script[0]
 *   those behind 0x80 and those behind 0xC7: it is on the byte that picked the command, the first parameter is
 *   anim_script[1]
 * A command leaves it on the last byte it has used; the player goes on by one. So a main command without a parameter
 * does anim_script--, and one of the others without a parameter leaves it alone. A command takes nothing: void
 * BattleGfxAnimX(void); one that waits is Flow BattleGfxAnimX(void).
 */
extern const u8 *anim_script;           /* $5B */
extern u8 script_picture_forced;        /* $9B: shown in place of the byte the script has reached; 0 for none */

/* Goes on where the two bytes at `place` say: a script's jumps are offsets into anim_scripts. For a command: it allows
   for the player's own step. */
void anim_script_jump(const u8 *place);
static inline void BattleGfxAnimSkipOne(void) { anim_script++; }        /* over a parameter that has been used */

u8 BattleGfxFindCharacter(u8 character);        /* the member who is that character; 0 as well when he is not there */

/* ==== playing ==== */

Flow BattleGfxPlayAnimation(void);      /* all that has been started, until the last script is over */
extern u8 figure_palettes_kept[BATTLERS];       /* $616E: each figure's palette from before the animation */
extern u8 targets_loop_rounds;          /* $6084: 1, and 8 more for each target's animation started: rounds of the loop
                                           that waits for them. Who starts them sets it to 1 before the first */

/* ==== starting ==== */

/* Wipes a slot and starts an animation in it. `wait` is how many frames pass before its first picture; each start makes
   it longer for the next, so who starts several begins with 1 and gives the same variable each time. `size` is that of
   the pictures (sprite_frame_size and the others below). The target is noted in animation_target. */
void BattleGfxStartAnimation(u8 slot, u16 number, FrameSize size, u8 target, u8 *wait);
                                        /* animation_actor (acts) is the owner. Screen effects 2 and 5 have it three
                                           times: slot, slot + 4, slot + 5; what lies past the last slot is left out */
void BattleGfxStartExtraThread(u8 slot, u16 number, FrameSize size, u8 owner, u8 target, u8 *wait);
                                        /* in the slot after the one given; screen effect 0x18 has it six after */
/* A script by its offset in anim_scripts, with pictures of one tile: for the scenes. Every target counts as struck. */
void BattleGfxStartScriptThread(u8 slot, u16 script, u8 owner, u8 target);

/* Points a slot at a script: its speed, and the place behind the script's two bytes of head. */
void anim_slot_take_script(AnimSlot *slot, const u8 *script);
/* Where animation `number`'s script begins. */
static inline const u8 *anim_script_of(u16 number) { return anim_scripts + anim_pictures[number].script; }

/* An act's animation when each battler has a target of his own, from beginning to end; then the next action. */
Flow BattleGfxPlaySpell(void);
/* What else the loaded animation has (layers, extra, screen effect) is started, all is played, the display put back;
   then the next action. */
Flow BattleGfxRunAnimation(BattlerSet struck);

void BattleGfxClearAnimationThreads(void);      /* wipes all slots */

extern u8 animation_target;             /* $613F: the figure the last animation was started on */

/* ==== where at a figure ==== */

bool figure_looks_right(u8 figure);     /* as he is drawn now; NOBODY does not */

typedef struct FigurePlace { s16 x, y; } FigurePlace;
/* `script` is the script's beginning, whose head says where at a figure the picture belongs, `height` the slot's. The
   way the striker looks says on which side. NOBODY gives 0, 0. */
FigurePlace BattleGfxPlaceAtStruck(u8 struck, u8 striker, const u8 *script, u8 height);
FigurePlace BattleGfxPlaceAtStriker(u8 striker, const u8 *script, u8 height);

/* ==== the loaded animation ==== */

extern AnimationRecord animation;       /* $6273: a copy that may be changed */
extern WeaponAnimation weapon_animation;        /* $626B: the same. What stops a blow puts its own number into .hit
                                           ($626E) */
extern FrameSize sprite_frame_size;     /* $7B35: of the pictures on the targets */
extern FrameSize layer_1_frame_size;    /* $7B31 */
extern FrameSize layer_3_frame_size;    /* $7B33 */
extern FrameSize actor_frame_size;      /* $7B37: of the extra animation */
extern FrameSize weapon_frame_size;     /* $7B2D: of the swing */
extern FrameSize burst_frame_size;      /* $7B2F: of the hit */
extern u8 animation_tiles_kept;         /* $60AE: not 0: the tiles are there already and are not sent. A script that
                                           goes another way with each blow of the attack counts it up */

/* Gets the animation of animation_records[record] ready: tiles, maps, sprites, colours. A spell's number is its record;
   the original gives the others as places in the table, 14 to a record. */
Flow BattleGfxOpenAnimation(u16 record);
/* The same for a weapon by its row: `second` takes weapon_animations_second. `actor` is the figure that strikes. */
Flow BattleGfxOpenWeaponAnimation(u8 row, bool second, u8 actor);

/* ==== its pictures as sprites ==== */

/* [1 mirrored][picture]. Places count from the slot's place, tiles from its first tile; palette and priority are the
   slot's (.palette here is 0). */
enum { ANIM_FRAMES = 32, ANIM_FRAME_PARTS = 32 };
typedef struct AnimFrame {
    u8 count;
    SpritePart parts[ANIM_FRAME_PARTS];
} AnimFrame;
extern AnimFrame anim_frames[2][ANIM_FRAMES];   /* $CE3F, $D8BF */
void BattleGfxClearFrameLists(void);

/* ==== its pictures on layers 1 and 3 ==== */

/* A map of 16 by 16 cells of 16 dots: [row][column]. */
typedef struct FrameMap { Cell cells[16][16]; } FrameMap;
enum { LAYER_1_FRAMES = 16, LAYER_3_FRAMES = 10 };
enum { LAYER_1_MAP_NONE = 15, LAYER_3_MAP_NONE = 9 };   /* maps that no animation fills which has an empty picture */
extern FrameMap layer_1_frame_maps[LAYER_1_FRAMES];     /* $7F:C400 */
extern FrameMap layer_3_frame_maps[LAYER_3_FRAMES];     /* $7F:E400 */
void BattleGfxClearLayer1Maps(void);    /* all empty; also BattleGfxClearLayer1MapsFar */
void BattleGfxClearLayer3Maps(void);

/* ==== its colours ====
 *
 * `number` is a set of 8 of animation_colours (anim_screen's tables). While battle_one_tint they are greyed at once,
 * and their copy in battle_colours_kept too.
 */
void BattleGfxLoadSpriteAnimationColours(u8 number);
void BattleGfxLoadUpperSpriteColours(u8 number);        /* the sprites' upper 8, from short_colours */
void BattleGfxLoadLayer1AnimationColours(u8 number);
void BattleGfxLoadLayer3AnimationColours(u8 number);    /* 4 of the 8, for the palette the message line has too */
void BattleGfxGreyLayer3Colours(void);
extern u8 layer_1_animation_colours;    /* $6167: the set BattleGfxStartScreenEffect loads */

/* ==== the layers before and after ==== */

Flow BattleGfxStartScreenEffect(void);  /* the layers made ready for the loaded animation, then its screen effect */
Flow BattleGfxEndAttackScreen(void);    /* the screen as it is between attacks */
Flow BattleGfxClearAnimationMaps(void); /* the frame maps, and the picture's rows of layers 1 and 3 */
Flow BattleGfxSendLayer3Map(void);      /* layer 3's rows 0 to 15 empty, with a frame step */
Flow BattleGfxSendEmptyMap(void);       /* layer 1's rows 0 to 31 empty, with two frame steps */

/* An enemy that an animation has moved off the screen (anim_slots writes them), to be put back. */
extern u8 moved_enemy;                  /* $ECB6: 0 to 5 */
extern s16 moved_enemy_y;               /* $ECB4: his upper edge before */

/* ==== shared by the files of this part ==== */

/* animation_open.c */
void BattleGfxListBlockers(void);

/* What each of these files has at a battle's start, for BattleGfxAnimPlayerStart. */
void animation_threads_start(void);
void animation_player_start(void);

/* animation_layer_maps.c. `mirrored`: the pictures look to the right. */
bool BattleGfxFaceMapsByTarget(void);
bool BattleGfxFaceMapsByActor(void);
void BattleGfxMakeLayer1Maps(const AnimPictures *pictures, bool mirrored, bool sprite_tiles);
void BattleGfxMakeLayer3Maps(const AnimPictures *pictures, bool mirrored);

/* animation_sprite_frames.c */
void BattleGfxListOwnFrames(const AnimPictures *pictures);
void BattleGfxListWeaponFrames(void);
void BattleGfxListSpellFrames(void);

/* animation_tiles.c */
Flow BattleGfxSendSpriteTiles(const AnimPictures *pictures);
Flow BattleGfxSendWeaponTiles(const AnimPictures *pictures);
Flow BattleGfxSendLayer1Tiles(const AnimPictures *pictures);
Flow BattleGfxSendLayer3Tiles(const AnimPictures *pictures);

/* anim_script_flow.c */
Flow BattleGfxAnimRunCommand(u8 command);

/* Commands: anim_script_flow.c */
void BattleGfxAnimWaitForColumn(void);
void BattleGfxAnimJumpByFacing(void);
void BattleGfxAnimJumpByFormation(void);
void BattleGfxAnimJump(void);
void BattleGfxAnimJumpBySide(void);
void BattleGfxAnimJumpByOwner(void);
void BattleGfxAnimJumpByTarget(void);

/* anim_script_jumps.c */
void BattleGfxAnimJumpBySlotCount(void);
void BattleGfxAnimSkipUnlessInPlace(void);
void BattleGfxAnimJumpByBlow(void);
void BattleGfxAnimReturn(void);
void BattleGfxAnimCall(void);

/* anim_script_loops.c */
void BattleGfxAnimLoopStart(void);
void BattleGfxAnimLoopStartByTargets(void);
void BattleGfxAnimPictureLoopStart(void);
void BattleGfxAnimLoopWhileOthersRun(void);
void BattleGfxAnimLoopEnd(void);
void BattleGfxAnimPictureLoopEnd(void);
void BattleGfxAnimCyclePictures(void);

/* animation_commands.c */
void BattleGfxAnimationSwingDown(void);
void BattleGfxAnimationTurnMemberOver(void);
void BattleGfxAnimationHideEnemies(void);
void BattleGfxAnimationDarken(void);
void BattleGfxAnimationDarkenStart(void);
void BattleGfxAnimationMoveEnemies(void);
void BattleGfxAnimationEnemyBack(void);
void BattleGfxAnimationLoadColours(void);
void BattleGfxAnimationSound(void);
void BattleGfxAnimationSoundIfAsked(void);
void BattleGfxAnimationToMember(void);
void BattleGfxAnimationShake(void);
void BattleGfxAnimationEnemyLowest(void);
void BattleGfxAnimationSound2C(void);
void BattleGfxAnimationSoundMiddle(void);

/* anim_battle_commands.c */
void BattleGfxScriptHoldStatusPictures(void);
void BattleGfxScriptShowCharacter(void);
void BattleGfxScriptShakeScreen(void);
void BattleGfxScriptChangeLook(void);
void BattleGfxScriptSoundOrder(void);
Flow BattleGfxScriptChangeBackground(void);

#endif
