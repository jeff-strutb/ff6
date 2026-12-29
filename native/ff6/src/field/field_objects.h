/*
 * field_objects.h: the people and things on a field map: where they are, what
 * moves them, how they are drawn; the party's leader among them, his steps,
 * and the characters' levels when they join.
 */
#ifndef FF6_FIELD_OBJECTS_H
#define FF6_FIELD_OBJECTS_H

#include "data/field_events_tables.h"
#include "field/field_events.h"
#include "system/game.h"
#include "video/picture.h"

/* ==== the objects ==== */

/* Numbers of objects. The first sixteen are the characters, by their number in `game`. The last is OBJECT_NOBODY
   (field_events.h), a spare record that stands for an empty place and that event commands may write to. */
enum {
    OBJECT_MAP_FIRST = CHARACTERS,      /* 32 of the map's own */
    OBJECT_CAMERA = 48,                 /* what the screen follows when an event moves it; never drawn */
    OBJECTS = OBJECT_NOBODY + 1
};

typedef enum { FACING_UP, FACING_RIGHT, FACING_DOWN, FACING_LEFT } Facing;

/* The way of a walk. The eight from 9 on go two tiles one way for one tile the other (direction_moves). */
typedef enum {
    DIRECTION_NONE, DIRECTION_UP, DIRECTION_RIGHT, DIRECTION_DOWN, DIRECTION_LEFT,
    DIRECTION_UP_RIGHT, DIRECTION_DOWN_RIGHT, DIRECTION_DOWN_LEFT, DIRECTION_UP_LEFT,
    DIRECTION_LAST = 16
} Direction;

typedef enum {
    MOVED_BY_NOTHING, MOVED_BY_SCRIPT, MOVED_BY_PLAYER, MOVED_BY_CHANCE,
    MOVED_BY_EVENT,                     /* stands still until no event runs, then goes back to movement_kept */
    MOVED_BY_ROUNDS,                    /* field_walkers.c */
    MOVED_BY_HOLDING                    /* a way of Narshe: kefka_narshe.c */
} ObjectMover;

typedef struct ObjectMovement {         /* $087C */
    ObjectMover mover;                  /* bits 0 to 3 */
    bool passes_others;                 /* bit 4: a script walks it through whoever stands in the way */
    bool keeps_facing;                  /* bit 5: does not turn to who speaks to it */
    bool acts_on_touch;                 /* bit 6: its event starts when a character stands beside it, not by speaking */
    bool on_layer_2;                    /* bit 7: belongs to the map's second layer; is in nobody's way */
} ObjectMovement;

/* What it rides. */
typedef enum { ON_FOOT, ON_CHOCOBO, ON_ARMOR, ON_RAFT } Vehicle;

/* How far in front the halves are drawn, when that is fixed and not the ground's to say. A vehicle is behind whatever
   this is; the last kind, which only Kefka's story asks for, brings a walking armor to the front as well. */
typedef enum { DEPTH_BY_GROUND, DEPTH_HEAD_IN_FRONT, DEPTH_IN_FRONT, DEPTH_BEHIND, DEPTH_ARMOR_IN_FRONT } FixedDepth;

typedef struct ObjectLook {             /* $0868 */
    bool walks;                         /* bit 0: its pose changes as it walks. A special object: it is mirrored */
    FixedDepth depth;                   /* bits 1 and 2 */
    Facing facing_kept;                 /* bits 3 and 4: to turn back to after an event */
    Vehicle vehicle;                    /* bits 5 and 6 */
    bool rider_shown;                   /* bit 7; on foot it is the mark of a special object */
} ObjectLook;

/* Which of three groups of sprites it is drawn in ($088C bits 6 and 7). Only the usual ones are in anybody's way. */
typedef enum { GROUP_USUAL, GROUP_OVER, GROUP_UNDER } SpriteGroup;

/* A pose that changes by the clock and not by walking ($088C bits 0 to 5). */
typedef enum { CLOCK_ONE, CLOCK_MIRRORS, CLOCK_TWO, CLOCK_FOUR } ClockWay;
typedef struct ObjectClock {
    bool on;                            /* bit 5 */
    ClockWay way;                       /* bits 3 and 4: one pose, one and its mirror image, two in turn, or four. A
                                           special object has 1 to 4 pictures loaded by it, and shows 1, 1, 2 or 4 */
    u8 first;                           /* bits 0 to 2: place in clock_pictures */
    u8 slowness;                        /* $0868 bits 5 and 6: 0 for 4 frames a pose, each one more doubles them. The
                                           same number is in look.vehicle, where it only keeps it from being special */
} ObjectClock;

/* An object that is a single sprite with pictures of its own ($0889 to $088B, in place of an event). */
typedef struct SpecialPicture {
    u8 place;                           /* where its tiles go: pairs from tile SPRITE_TILES_MAP on; 0 to 127 */
    bool mirrored;                      /* what look.walks becomes when the map opens */
    bool large;                         /* 32 by 32 dots, not 16; the same bit of a map's record as keeps_facing */
    bool rides;                         /* on another object, `carrier` */
    u8 carrier;                         /* its number */
    u8 shift_x, shift_y;                /* dots from its place, or from its carrier's */
} SpecialPicture;

typedef struct Object {
    CharacterPlace state;               /* $0867: shown and present; row, slot and party only of a character */
    ObjectLook look;
    s32 x, y;                           /* $0869, $086C: place on the map in 1/256 dots */
    u8 height;                          /* $086F: dots off the ground */
    s16 speed_x, speed_y;               /* $0871, $0873: 1/256 dots a frame */
    u8 speed;                           /* $0875: number, 0 to 5 (object_speed_factors) */
    u8 pose_drawn;                      /* $0876: taken over from `pose` one frame in four */
    u8 pose;                            /* $0877: number in `poses` */
    u8 pictures;                        /* $0879: number in object_picture_sets */
    MapPlace tile;                      /* $087A: the tile it is on, as last worked out */
    ObjectMovement movement;            /* $087C */
    ObjectMovement movement_kept;       /* $087D: goes back to it after an event */
    Direction direction;                /* $087E */
    Facing facing;                      /* $087F */
    u8 palette;                         /* $0880, $0881 bits 1 to 3: 0 to 7 */
    u8 upper_priority, lower_priority;  /* their bits 4 and 5: PRIORITY_ */
    u8 wait;                            /* $0882: turns the script waits */
    u32 script;                         /* $0883: place in event_script, whose parts move objects */
    u8 steps_left;                      /* $0886: tiles left of the walk */
    u8 jump_left;                       /* $0887 bits 0 to 5: frames left of a jump */
    bool jump_high;                     /* bit 6 */
    u8 level;                           /* $0888: FLOOR_ bits of the tile it stands on; on a bridge FLOOR_BRIDGE */
    u32 event;                          /* $0889: what it starts, a place in event_script */
    SpecialPicture special;
    SpriteGroup group;                  /* $088C */
    ObjectClock clock;
    u16 map;                            /* $088D: map it is on */
    u8 tile_slot;                       /* $088F: number of its place among the sprites' tiles */
    bool placed_by_script;              /* a script showed it or put it where it is, and it has not moved since */
} Object;

extern Object objects[OBJECTS];         /* $0867 on */

/* How a half is drawn against the tiles of the map that stand in front. */
enum { PRIORITY_BEHIND = 2, PRIORITY_FRONT = 3 };

static inline u8 object_number(const Object *object) { return (u8)(object - objects); }
/* Its place in whole dots, and whether it is exactly on a tile. */
static inline s32 object_dots_x(const Object *object) { return object->x >> 8; }
static inline s32 object_dots_y(const Object *object) { return object->y >> 8; }
static inline bool object_on_whole_tile(const Object *object) { return ((object->x | object->y) & 0xFFF) == 0; }
static inline void object_put(Object *object, MapPlace tile)
{
    object->x = (s32)tile.x << 12;
    object->y = (s32)tile.y << 12;
}
static inline bool object_is_special(const Object *object)
{
    return object->look.rider_shown && object->look.vehicle == ON_FOOT;
}
/* Whether it takes up the tile it stands on. */
static inline bool object_takes_tile(const Object *object)
{
    return !object->movement.on_layer_2 && !object_is_special(object) && object->group == GROUP_USUAL;
}

/* ---- lists of objects, by number ---- */

/* The order they are handled and drawn in, the party's leader first ($0803). Only the first 24 are. Behind the length
   the numbers of longer lists before it stay. */
extern u8 object_order[OBJECTS];
extern u8 object_order_length;          /* $DD */
extern bool object_order_stale;         /* $0798: to be made anew; the event script waits for it */
static inline Object *leader_object(void) { return &objects[object_order[0]]; }

enum { PARTY_PLACES = 4 };
extern u8 party_objects[PARTY_PLACES];  /* $07FB: who is in the shown party's places; OBJECT_NOBODY for empty */
extern u8 current_object;               /* $DA: whose turn it is */

/* The number of who stands on each tile of the map, by row and column ($7E2000). It has a place for every number a
   MapPlace can hold. */
enum { TILE_FREE = 0xFF };
extern u8 object_on_tile[256][256];

/* Frees the tile an object is on, if it is noted there and not somebody else. */
static inline void object_leave_tile(const Object *object)
{
    u8 *who = &object_on_tile[object->tile.y][object->tile.x];

    if (*who == object_number(object)) {
        *who = TILE_FREE;
    }
}

/* ==== the ground ==== */

/* What each kind of tile of the open map is like, copied by field_map from its TileProperties. */
enum {
    FLOOR_UPPER = 0x01, FLOOR_LOWER = 0x02, FLOOR_BRIDGE = 0x04,    /* on a bridge one walks above or below */
    FLOOR_EITHER = FLOOR_UPPER | FLOOR_LOWER,
    FLOOR_BITS = 0x07,                  /* all three: nobody can stand there, but one can speak across it */
    FLOOR_HEAD_IN_FRONT = 0x08, FLOOR_FEET_IN_FRONT = 0x10,         /* that half goes before the map's front tiles */
    FLOOR_DOOR = 0x20,
    FLOOR_SLOPE_UP_RIGHT = 0x40, FLOOR_SLOPE_DOWN_RIGHT = 0x80,
    FLOOR_SLOPE = FLOOR_SLOPE_UP_RIGHT | FLOOR_SLOPE_DOWN_RIGHT,
    FLOOR_WALL = 0xF7                   /* the whole of it: a wall, and none of the bits has its meaning */
};
enum {
    EXIT_RIGHT = 0x01, EXIT_LEFT = 0x02, EXIT_DOWN = 0x04, EXIT_UP = 0x08,  /* the tile may be left that way */
    EXIT_LADDER = 0x40,                 /* the leader is seen from behind */
    EXIT_WANDERERS = 0x80,              /* objects moved by chance may step there */
    EXIT_WALL = 0xFF
};
extern u8 tile_floors[256];             /* $7E7600: FLOOR_ */
extern u8 tile_exit_bits[256];          /* $7E7700: EXIT_ */

extern u8 layer1_mask_x, layer1_mask_y; /* $86, $87: the first layer's last column and row; places go round by them.
                                           field_map sets them */

/* The leader's surroundings. */
enum { ROUND_COLUMNS = 3, ROUND_ROWS = 4, ROUND_ABOVE = 4, ROUND_LEADER = 7, ROUND_BELOW = 10 };
extern u8 tiles_round_leader[ROUND_ROWS * ROUND_COLUMNS];   /* $A3: kinds of tile, by rows; his own is ROUND_LEADER */
extern u8 tile_above_leader_floors;     /* $B6 */
extern u8 leader_tile_floors;           /* $B8 */
extern u8 leader_tile_exits;            /* $B9 */
extern u8 party_level;                  /* $B2: the floor the leader is on, FLOOR_UPPER or FLOOR_LOWER; on a bridge the
                                           one he came by */
extern bool field_step_taken;           /* $57: the leader has begun a step; what goes by steps clears it */

/* ==== touching ==== */

typedef enum { TOUCH_NONE, TOUCH_NOTED, TOUCH_STARTED } TouchState;
extern TouchState touch_state;          /* $055E: a character beside an object that acts on touch */

/* ==== the screen's movement ==== */

typedef struct LayerSpeed { s16 x, y; } LayerSpeed;     /* 1/256 dots a frame */
extern LayerSpeed scroll_speed[3];      /* $73: the map's three layers, as they follow the leader or the camera */
extern LayerSpeed pan_speed[3];         /* $0547: added to it: a layer's own movement, and an event's */
extern u8 pan_target_y;                 /* $0558: the row the camera goes to; the column: field_events.h */
extern u8 shake_objects;                /* $7F: dots an earthquake moves the sprites up. field_frame sets it */

/* ==== the sprites ==== */

/* The field's sprites as the main program makes them; the frame work shows them in the next frame (picture.sprites).
   Small ones are 16 by 16 dots, large ones 32 by 32. Places:
       0 to 15     drawn over the rest: 8 upper halves, 8 lower. 3 to 7 the event timer (field_frame)
       16 to 55    upper halves and vehicles, the first object's in the highest places; not the leader's on foot
       56 to 59    overlay pieces in front of the characters (field_map)
       62          the leader's upper half, in front
       64 to 103   lower halves
       104 to 107  overlay pieces behind the characters (field_map)
       110, 111    the leader's upper half when it goes behind the others, and his lower half
       112 to 127  drawn under the rest: 8 upper halves, 8 lower
   Their places, like the layers' scrolls, are given just as the record has them (video/picture.h). */
extern Sprite field_sprites[SPRITES];

/* Their tiles. First tile and count:
       0, 192      the 24 places for people's poses, 4 to a row, each 4 tiles across and 2 down
       192, 64     the map's 16 overlay pictures (field_map)
       256, 128    the map's special objects, or the portrait an event asked for
       288, 224    the tiles all maps share; the timer's digits from 352 on take the place of some (field_frame)
       512, 64     the infusion rig of Kefka's story (infusion.c) */
extern TileSet field_sprite_tiles;
enum { FIELD_SPRITE_TILES = 576 };
enum { SPRITE_TILES_OVERLAY = 192, SPRITE_TILES_MAP = 256, SPRITE_TILES_COMMON = 288, SPRITE_TILES_TIMER = 352 };

extern u8 field_frame_count;            /* $45: drives what changes by the clock. field_frame counts it */
extern u8 portrait_number;              /* $0795: the portrait an event asked to have loaded */

/* ==== routines for the rest of the field ==== */

/* event_character_setup.c: the four commands are of the form EventCommand (field_events.h) */
EventTurn EventRaiseToAverageLevel(const u8 *operand);
EventTurn EventTakeOffEquipment(const u8 *operand);
EventTurn EventSetCharacterName(const u8 *operand);
EventTurn EventSetUpCharacter(const u8 *operand);
EventTurn EventSetLevel(const u8 *operand);
EventTurn EventAllMagicPoints(const u8 *operand);
EventTurn EventPutInHand(const u8 *operand);
EventTurn EventTeachSpell(const u8 *operand);
void EventLearnSkillsOfLevel(const Character *character);

/* character_places.c, object_character_flags.c: between the objects and `game` */
void ObjectSavePlaces(void);
void ObjectRestoreMaps(void);
void ObjectRestorePlaces(void);
void ObjectSavePalettes(void);
void ObjectRestorePalettes(void);
void ObjectLoadCharacterFlags(void);
void ObjectSaveCharacterFlags(void);

/* object_order.c */
void ObjectLeavePartyPlace(const Object *object);
void ObjectBuildOrder(void);

/* object_moves.c, object_motion.c, object_speed.c */
void ObjectMoveSome(void);              /* six of the order a frame, all in four: whoever may start a step does */
void ObjectMoveAll(void);               /* everybody by his speed */
void ObjectChoosePicture(Object *object);
void ObjectFindTile(Object *object);
void ScrollFollowObject(const Object *object);  /* the screen goes with the leader; with the camera while it is held */

/* object_sprite_slots.c, object_tiles.c, object_sprites.c, object_vram_load.c */
void ObjectTakeSlot(Object *object);
void ObjectGiveUpSlot(const Object *object);
void ObjectGiveSlotsAll(void);
void ObjectResetForMap(void);
void ObjectSendPictures(void);          /* frame work: a quarter of the poses into the sprites' tiles */
void ObjectSendOnePose(u8 pictures, u8 pose, TileSet *to, u32 first_tile);  /* its six tiles, one after the other */
void SpriteBuildAll(void);
void FieldLoadObjectPalettes(void);
void FieldLoadPortrait(void);
void ObjectLoadSpecialGraphicsAll(void);

/* object_touch.c */
void ObjectStartTouchEvent(void);

/* party_arrival.c, party_switch.c, party_step_effects.c */
void FieldPartyPlaceOnMap(void);
void FieldPartyStandStill(void);
void FieldPartySetLevel(void);
void FieldGatherWornEffects(void);
void FieldCheckPartySwitch(void);
void FieldSwitchParty(void);            /* to the next of the three parties that has anybody */
const Object *field_next_leader(void);  /* who leads that one; NULL when there is no other */
void FieldSwitchToParty(u8 wanted);     /* to this one, or if it has nobody to the next that has */
void FieldGatherParty(void);
void FieldStepPoisonAndHeal(void);

/* ==== between this part's own files ==== */

/* object_layer.c */
void ObjectRaiseLayer(Object *object);
void ObjectFixedLayer(Object *object);
void ObjectMiddleLayer(Object *object);
void ObjectLowerLayer(Object *object, u8 kind);         /* kind: of the tile ahead */

/* object_motion.c: turns it, with the pose for standing that way */
void ObjectFace(Object *object, Facing facing);

/* object_speed.c */
typedef struct TileStep { s8 x, y; } TileStep;
extern const TileStep direction_steps[DIRECTION_UP_LEFT + 1];   /* by direction: to the next tile */
static inline void object_stop(Object *object) { object->speed_x = object->speed_y = 0; }
MapPlace ObjectTileAhead(Object *object, Direction direction);  /* also works out the tile it is on */
void ObjectSetSpeed(Object *object);

/* object_script.c, object_script_flow.c, object_script_looks.c. A command stands at object->script, its operands behind
   it, and it moves the place on itself. It gives the object whose script is read on in the same turn, or NULL when the
   turn is over. */
void ObjectMoveScript(Object *object);
void ObjectWalkOn(Object *object);      /* one tile of the walk that direction, speed and steps_left say */
Object *ObjectCmdSetEventBit0(Object *object);
Object *ObjectCmdSetEventBit1(Object *object);
Object *ObjectCmdSetEventBit2(Object *object);
Object *ObjectCmdClearEventBit0(Object *object);
Object *ObjectCmdClearEventBit1(Object *object);
Object *ObjectCmdClearEventBit2(Object *object);
Object *ObjectCmdPutAt(Object *object);
Object *ObjectCmdPutAtParty(Object *object);
Object *ObjectCmdJumpLow(Object *object);
Object *ObjectCmdJumpHigh(Object *object);
Object *ObjectCmdWait(Object *object);
Object *ObjectCmdStartEvent(Object *object);
Object *ObjectCmdMaybeJumpBack(Object *object);
Object *ObjectCmdMaybeJumpAhead(Object *object);
Object *ObjectCmdJumpBack(Object *object);
Object *ObjectCmdJumpAhead(Object *object);
Object *ObjectCmdEnd(Object *object);
Object *ObjectCmdWalkPicturesOn(Object *object);
Object *ObjectCmdWalkPicturesOff(Object *object);
Object *ObjectCmdSetLayer(Object *object);
Object *ObjectCmdSetVehicle(Object *object);
Object *ObjectCmdFaceUp(Object *object);
Object *ObjectCmdFaceRight(Object *object);
Object *ObjectCmdFaceDown(Object *object);
Object *ObjectCmdFaceLeft(Object *object);
Object *ObjectCmdShow(Object *object);
Object *ObjectCmdHide(Object *object);

/* Byte n of the command its script is at, 0 the command itself. */
static inline u8 object_operand(const Object *object, u32 n) { return event_script[object->script + n]; }
/* The camera and the party's leader take the screen along: as ScrollFollowObject, for any other object nothing. */
void ObjectTakeScreenAlong(const Object *object);

/* object_touch.c: true when a character was found touching the object, whose turn is then over */
bool ObjectCheckTouched(const Object *object);

/* object_sprite_slots.c: who has each of the 24 places for a pose ($10F7); OBJECT_NOBODY for a free one */
enum { TILE_SLOTS = 24, TILE_SLOTS_A_FRAME = 6 };
extern u8 tile_slot_objects[TILE_SLOTS];
static inline u16 tile_slot_tile(u8 slot) { return (u16)(slot / 4 * 32 + slot % 4 * 4); }

/* object_vram_load.c */
void ObjectClearPlaceMap(void);
void FieldLoadCommonObjectTiles(void);
void FieldClearObjectTiles(void);

/* object_sprites.c: a group of sprites is filled from its highest place down. Takes the next `count` places in both
   parts of the group and gives the first of each; false when the group is full, which no map brings about. */
bool SpriteTakePlaces(SpriteGroup group, unsigned count, Sprite **upper, Sprite **lower);
/* Where a person's lower half is in the picture; the upper one is right above it. */
void object_in_picture(const Object *object, s16 *x, s16 *y);
extern bool leader_head_behind;         /* $B4: the leader's upper half goes behind the others, under a bridge */

/* special_sprites.c, vehicle_sprites.c */
void ObjectDrawSpecial(const Object *object);
void ObjectDrawWalkingArmor(const Object *object);
void ObjectDrawRaft(const Object *object);
void ObjectDrawChocobo(const Object *object);

/* party_step.c, party_step_effects.c, party_talk.c */
void FieldPartyControl(void);
void FieldStepClearPartyFlags(void);
void FieldStepCount(void);
void FieldPartyTalk(void);
bool field_party_stands(void);          /* and could act */
const Object *field_person_ahead(void); /* whom the standing party can speak to, if he has something to say; or NULL */

/* party_walk_level.c */
bool FieldStartStep(Object *leader, Direction direction);       /* false when the step is refused */
bool field_may_dash(void);              /* here and now: the button for it does something */
u8 field_walk_speed(void);
void FieldLeaderHeadToFront(void);
void FieldLeaderHeadUnderBridge(Direction direction);
void FieldLeaderPriorityHere(void);
void FieldLeaderPriorityAhead(Direction direction);
void FieldTilesRoundLeader(void);       /* tiles_round_leader and the leader's floors and exits */

#endif
