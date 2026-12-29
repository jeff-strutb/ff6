/*
 * btlgfx_party.h: the party's figures and what holds the battle's display
 * together: setting it up, the frame and its steps, sending tiles and maps,
 * the members' places, poses, signs and colours, the Blitz's buttons, sounds.
 *
 * What other parts need most (figures, sprites, tiles, maps, frame steps,
 * pause, sounds asked for) is in btlgfx.h.
 */
#ifndef FF6_BTLGFX_PARTY_H
#define FF6_BTLGFX_PARTY_H

#include "btlgfx/btlgfx.h"
#include "data/btlgfx_party_tables.h"

/* ==== setting up ==== */

void BattleGfxStartDisplay(void);       /* battle_display_start.c: the screen dark, this part's state as at first */
Flow BattleGfxSetUpBattle(void);        /* display_setup.c: from a cleared picture to the end of the opening scene */
Flow BattleGfxSetUpNextFormation(void); /* another formation while the battle goes on */
void BattleGfxLoadFormation(void);      /* figure_places.c: the enemies' places of battle_request.formation */
void BattleGfxTakePartyState(void);     /* what the battle's rules say of the members, into member_figures */
void BattleGfxUpdatePlaces(void);       /* middles, feet and hands of all ten, and who can be seen */

extern u8 formation_enemies;            /* $61AA: a set of enemies: there when the formation begins */
extern u8 formation_layout;             /* $2000: BattleFormation.layout */
extern bool battle_begins_empty;        /* $6282: no enemies are drawn until the last background comes */
extern u8 member_as_enemy[MONSTERS];    /* $6195: the member who stands in an enemy's place, from the last one down; NOBODY
                                           for none */

/* ==== who a scene brings in or takes away (party_order.c) ==== */

/* By character. With `goes` he leaves the party window's list, or the picture; else he comes in. */
void BattleGfxSceneListCharacter(u8 character, bool goes);
void BattleGfxSceneShowCharacter(u8 character, bool goes);

/* ==== which figures are over a layer and which under it (figure_layers.c) ==== */

void BattleGfxFiguresOver(void);        /* all over it */
void BattleGfxFiguresAboveUnder(s16 line);      /* whoever has his feet above the line goes under */
void BattleGfxFiguresFromUnder(u8 figure);      /* he and all behind him in figures_by_depth */
void BattleGfxTargetUnder(void);        /* the same from the animation's target on */

/* ==== the members' pictures ==== */

/* The poses each member goes through now: a look's from the cartridge, or as an outline while he has vanished. Written
   by status_pictures.c. */
extern PosePicture member_poses[MEMBERS][LOOK_POSES];   /* $7F:0000, 8 KB each */
extern u16 member_colours_plain[MEMBERS][12];   /* $81AD: each member's own colours, untouched by his states */
extern bool party_tiles_held;           /* $62BD: an animation uses their place: poses and moving signs are not put
                                           among the sprites' tiles */
extern u8 pose_wanted_at_once;          /* $7BAD: a member whose pose is shown in the next frame and not in his turn,
                                           one of four; NOBODY for none */
extern u8 status_picture_turn;          /* $7B78: the member whose states are looked at next for another picture */
void BattleGfxShowStatusPicture(void);  /* does it for him; the next one's turn after that */

/* The number counting down over a doomed member: two tiles, on his picture's upper left. acts draws them, plain and for
   a mirrored figure. */
extern Tile countdown_tiles[MEMBERS][2][2];     /* $7F:C200: [member][1 mirrored][left, right] */

/* How far a member bobs while he floats, or stands higher in the armour. */
s16 BattleGfxFloatOffset(u8 member);

/* The images a member leaves behind him: eight past places, two sprites each, the newest first. */
enum { TRAIL_PLACES = 8 };
extern Sprite trail_sprites[TRAIL_PLACES][2];   /* $62D6 */
extern u8 trail_member;                 /* $62D3 */
extern bool trail_on;                   /* $62D4 */
extern u8 trail_frame_mask;             /* $62D5: the trail moves on in frames that have none of these bits */

/* ==== windows on their way to the screen ==== */

/* Eight rows of 32 cells, one a frame, in the order of display_frame_count. Whoever asks fills it in; `rows_left` is 0
   again when all are there. The cells are read as each row goes. */
typedef struct WindowSend {
    const Cell *cells;                  /* $7BC0 */
    TileMap *map;                       /* $7BBE: with column and row */
    u8 column, row;
    u8 rows_left;                       /* $7BBB, $62AA: 8 asks for it */
} WindowSend;
enum { WINDOW_SEND_ROWS = 8 };
extern WindowSend window_send;          /* the party window, commands and side windows (windows) */
extern WindowSend ready_map_send;       /* $64B8: a frame of the command window that lies ready (windows) */
extern bool window_row_sent;            /* $629B: in this frame a row went; the gauge that is sent next takes turns */

/* ==== the Blitz (blitz_input.c) ==== */

enum { NO_BLITZ = 0xFF, BLITZ_PRESSES_KEPT = 16 };
typedef struct BlitzEntry {
    Buttons presses[BLITZ_PRESSES_KEPT];        /* $E9FE */
    Buttons before;                     /* $E9E2: held in the frame before */
    u8 count;                           /* $E9E1: kept so far */
    u8 frames_left;                     /* $E9E4: until the entry spoils without a new press */
} BlitzEntry;
extern BlitzEntry blitz_entry;
extern u8 blitz_entered;                /* $6168: the Blitz the buttons made, or NO_BLITZ */
void BattleGfxStepEnterBlitz(void);     /* the menu's step while the buttons are entered (menus) */
void blitz_input_start(void);

/* ==== who the members are ==== */

extern bool hands_locked[MEMBERS];      /* $6286: what he holds cannot be changed (menus) */
/* Whose colours a member is drawn in: his own; but where the armour needs a palette and all four places are taken, two who
   look the same share one, and the second one's is the armour's. */
u8 member_colours_of(u8 member);
extern u8 spare_sprite_palette;         /* $64D4: sprite palette 4 to 7: that of the party's empty place, else the first
                                           member's: the armour has it */

/* ==== pads ==== */

extern Buttons battle_pad_pressed;      /* $6268: of the bare buttons those that went down in this frame, and the
                                           directions as they are held */

/* ==== shared by the files of this part ==== */

/* video_memory_send.c */
extern TileSet battle_sprite_tiles;     /* the sprites' 512 tiles, and room for more: 512 for pictures cut off at the
                                           windows, 1024 for what enemy_beside.c has */
void video_memory_start(void);

/* member_veil.c */
void BattleGfxVeilMember(Sprite *sprites);      /* the two he was just drawn with get tiles that half of him is left of */
void member_veil_start(void);

/* sprite_list.c */
void battle_sprites_clear(void);        /* the places a frame takes anew */
Sprite *battle_side_sprite_take(void);  /* one for the sides of a wide picture, behind the others; NULL: no more */
void battle_sprites_show(void);
void sprite_list_start(void);

/* battle_sounds.c */
extern u8 member_menu_sound[MEMBERS];   /* $6198: 1 for the members the second pad steers (party_battle_setup.c) */
void BattleGfxSendSound(void);
void battle_sounds_forget_effect(void);
void battle_sounds_start(void);

/* battle_timer.c */
void BattleGfxDrawTimer(void);
void battle_timer_show(void);
void battle_timer_take_over(void);
void battle_timer_start(void);

/* battler_facing.c */
void BattleGfxReportFacing(void);

/* battler_sprites.c. A member's two sprites, the upper one first: his figure, whose movement goes on with it; the
   second one beside him for the Image; or upside down below him. */
typedef enum { MEMBER_HIMSELF, MEMBER_IMAGE, MEMBER_REFLECTION } MemberPicture;
Sprite *BattleGfxPutMemberSprites(u8 member, MemberPicture which);
void BattleGfxPutMemberExtra(u8 member);        /* the sign over his head */
void BattleGfxPutEnemySprites(u8 enemy, bool reflection);
bool member_drawn_mirrored(const MemberFigure *figure); /* by his flip and by the pose he is in */

/* member_drawing.c, armour_drawing.c */
void BattleGfxDrawMember(u8 member);
void BattleGfxDrawImage(u8 member);
void member_drawing_start(void);
void BattleGfxDrawArmour(u8 member, Sprite *rider);     /* rider: his two sprites */
bool armour_tiles_asked(void);
void armour_tiles_show(void);
void armour_drawing_start(void);

/* figure_drawing.c, figure_places.c */
void BattleGfxDrawFigures(void);
void figure_drawing_start(void);
void BattleGfxRememberPartyState(void);
void BattleGfxListParty(void);
void BattleGfxReadCharacterFlags(void);
void BattleGfxClearPartyRecords(void);
void figure_places_start(void);

/* party_battle_setup.c, party_stand.c */
typedef struct GivenPlace { bool given; s16 ground_x, y; } GivenPlace;
extern GivenPlace member_places_given[MEMBERS]; /* $6246: by the battle's record */
void BattleGfxSetUpParty(void);
void party_setup_start(void);
void BattleGfxPlaceParty(void);
void BattleGfxRedoPartySetOut(void);
void BattleGfxStartParty(void);

/* party_pictures.c */
extern PosePicture poses_before_change[LOOK_POSES];     /* $7F:8000: of the one member who vanishes or comes back */
extern bool countdown_mirrored[MEMBERS];        /* $E9D2: which of countdown_tiles he needs (member_drawing.c) */
void BattleGfxUpdatePoses(void);
void BattleGfxSendFigureQuarter(u8 member);
void BattleGfxLoadLook(u8 member, u8 look);
void BattleGfxLoadSharedSpriteColours(void);
void party_pictures_start(void);

/* status_colours.c, status_pictures.c */
extern bool member_change_busy;         /* $7B6A: somebody vanishes or comes back: the next one waits */
void BattleGfxShowStatusColours(void);
void status_pictures_forget(void);      /* each member has his own look again, whole and in no change */
void status_pictures_start(void);

/* vblank_transfers.c */
void BattleGfxSendFrame(void);
void BattleGfxSendScreenRows(void);
void BattleGfxSendWindowRows(void);
void BattleGfxSendAnimationPicture(void);
void vblank_transfers_start(void);

/* frame_interrupt.c, frame_services.c */
void frame_interrupt_start(void);
void BattleGfxReadPad(void);
void frame_has_passed(void);            /* the main program, if it waits for the frame, goes on */
void frame_services_start(void);

/* display_setup.c */
void display_setup_start(void);

#endif
