/* kefka_light.c: Kefka turns the Light of Judgment on the ruined world (tools/convert/kefka_judgment.py). The world lies
   under the tower as it does under the airship. The player moves the light over it, and where he holds it, it strikes. */
#include "menu/menu.h"
#include "sound/sound.h"
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

#include <stdlib.h>

enum { FLAG_STRUCK_HIS_TOWN = 0x4B1, FLAG_STRUCK_A_TOWN = 0x4B2 };      /* what the script asks afterwards */
enum { MIDDLE_X = 0x80, MIDDLE_Y = 0x78 };      /* of the picture, where the light meets the ground */
enum { SQUARE_DOTS = WORLD_SQUARE / WORLD_DOT, ROUND_DOTS = WORLD_ROUND / WORLD_DOT };

/* Where the towns of the ruined world are entered. The script names one by its number here. */
static const MapPlace towns[] = {
    { 69, 184 },    /* Maranda */
    { 113, 95 },    /* South Figaro */
    { 130, 179 },   /* Tzen */
    { 140, 209 },   /* Albrook */
    { 146, 76 },    /* Nikeah */
    { 38, 45 },     /* Kohlingen */
    { 34, 156 },    /* Jidoor */
    { 237, 135 },   /* Mobliz */
    { 251, 230 },   /* Thamasa */
    { 43, 130 },    /* Zozo */
    { 115, 33 },    /* Narshe */
    { 50, 17 }      /* the Colosseum */
};

typedef struct Light {
    u8 town;                            /* the one that is meant */
    bool song_goes_on;                  /* when it strikes */
    s16 speed_x, speed_y;               /* of the light over the ground, in 256ths of a dot a frame */
    u16 held;                           /* frames */
    u16 radius;                         /* of the blast, in 256ths of a dot */
    u8 chance;                          /* place in random_table, for the flicker */
    u8 strength;                        /* of the ground's colours, in 256ths */
} Light;

static WindowTable light_windows;
static const WindowEdges NO_WINDOW = { 255, 0 };

/* ---- the ground ---- */

/* Seen from higher up than the airship goes, and only a little aslant. */
static void show_ground(void)
{
    world_heading_set(0);
    world_centre_screen_x = MIDDLE_X;
    world_view.centre_y = MIDDLE_Y;
    world_view.ground_lines_level = SCREEN_LINES;
    world_view.ground = (WorldGroundView){ .lines = SCREEN_LINES, .scale = 0xC000, .distance_first = 0x5800,
                                           .distance_last = 0xC000 };
    WorldGroundPerspective();
    for (unsigned layer = LAYER_1; layer <= LAYER_SPRITES; layer++) {
        picture.window_use[layer] = 0;
    }
    picture.window_use[LAYER_BACKDROP] = NSHVC_WIN1 | NSHVC_WIN2;
    picture.sub = 0;
    picture.window_main = 0;
    picture.window_sub = 0;
    picture.math_black = REGION_NEVER;
    picture.math_off = REGION_OUTSIDE;
    picture.math_with_sub = false;
    picture.math_subtract = false;
    picture.math_half = false;
    picture.math_layers = SHOW_1 | SHOW_2;
    WorldGroundFromLine(0);
}

static u32 moved(u32 place, s16 speed)
{
    return (u32)((int)place + speed + WORLD_ROUND) % WORLD_ROUND;
}

/* The shortest way from the light to a place of the map, which goes round. */
static int way_to(u32 from, u8 square)
{
    int way = square * SQUARE_DOTS + SQUARE_DOTS / 2 - (int)(from / WORLD_DOT);

    return way > ROUND_DOTS / 2 ? way - ROUND_DOTS : way < -ROUND_DOTS / 2 ? way + ROUND_DOTS : way;
}

/* The town that lies in the light, COUNT(towns) for none. */
static unsigned town_struck(void)
{
    enum { NEAR = 30 };
    unsigned n = 0;

    while (n < COUNT(towns) && (abs(way_to(world_place_x, towns[n].x)) > NEAR
                                || abs(way_to(world_place_y, towns[n].y)) > NEAR)) {
        n++;
    }
    return n;
}

/* ---- the player's hand ---- */

static s16 pushed(s16 speed, bool back, bool on, s16 most)
{
    enum { GAINS = 0x28, LOSES = 0x60 };
    int wanted = back == on ? 0 : on ? most : -most;
    int step = wanted == 0 || (speed > 0) != (wanted > 0) || abs(speed) > most ? LOSES : GAINS;

    if (speed < wanted) {
        return (s16)(speed + step > wanted ? wanted : speed + step);
    }
    return (s16)(speed - step < wanted ? wanted : speed - step);
}

/* The light gathers speed as long as it is moved. While it burns it only creeps. */
static void steer(Light *light)
{
    enum { FASTEST = 0x600, CREEPS = 0x80, EFFECT_BEAM = 0x51 };
    bool burns = (buttons.bare & BUTTON_A) != 0;
    s16 most = burns ? CREEPS : FASTEST;

    light->speed_x = pushed(light->speed_x, buttons.bare & BUTTON_LEFT, buttons.bare & BUTTON_RIGHT, most);
    light->speed_y = pushed(light->speed_y, buttons.bare & BUTTON_UP, buttons.bare & BUTTON_DOWN, most);
    world_place_x = moved(world_place_x, light->speed_x);
    world_place_y = moved(world_place_y, light->speed_y);
    if (burns && light->held == 0) {
        SoundSendDirect(SOUND_EFFECT, EFFECT_BEAM, SOUND_MIDDLE, 0);
    }
    light->held = burns ? light->held + 1 : light->held >= 4 ? light->held - 4 : 0;
}

/* ---- the light ---- */

/* The beam comes from the tower and ends in a disc on the ground. */
static void beam_draws(Light *light)
{
    enum { TOWER_X = 137, FAR_ASIDE = 0x60, LEAST_RADIUS = 7, FROM_LINE = -24 };       /* its square */
    int aside = way_to(world_place_x, TOWER_X) / 16;
    int radius = LEAST_RADIUS + light->held / 5;
    int width, flicker;

    light->chance++;
    flicker = random_table[light->chance] & 7;
    width = 1 + light->held / 24 + (flicker & 1);
    aside = aside > FAR_ASIDE ? FAR_ASIDE : aside < -FAR_ASIDE ? -FAR_ASIDE : aside;

    WorldWindowsFill(&light_windows, NO_WINDOW);
    WorldWindowLineDraw(&light_windows, 0, EDGE_LEFT, (WindowPoint){ MIDDLE_X + aside - width, FROM_LINE },
                        (WindowPoint){ MIDDLE_X - width, MIDDLE_Y });
    WorldWindowLineDraw(&light_windows, 0, EDGE_RIGHT, (WindowPoint){ MIDDLE_X + aside + width, FROM_LINE },
                        (WindowPoint){ MIDDLE_X + width, MIDDLE_Y });
    WorldCircleWidths((u16)(radius * 256));
    WorldCircleWindow(&light_windows, 1, MIDDLE_X, MIDDLE_Y, (u16)radius);
    WorldWindowsShow(&light_windows);
    flicker += 6 + light->held / 6;
    picture.fixed_colour = world_light((u8)flicker, (u8)flicker, (u8)(flicker + 8 > 31 ? 31 : flicker + 8));
}

static void ground_goes_on(void)
{
    WorldGroundFromLine(0);
    WorldMoveSea();
    WorldGroundScrollLarge();
}

/* The song breaks off, and there is none on the map that comes after this either, until the script starts one. */
static void strike_begins(Light *light)
{
    enum { EFFECT_BLAST = 0x74, SILENCE = 0 };
    unsigned struck = town_struck();

    event_flag_set(FLAG_STRUCK_HIS_TOWN, struck == light->town);
    event_flag_set(FLAG_STRUCK_A_TOWN, struck < COUNT(towns));
    if (!light->song_goes_on) {
        game.song = SILENCE;
        SoundRequest(SOUND_SONG, SILENCE, 0, 0);
    }
    SoundSendDirect(SOUND_EFFECT, EFFECT_BLAST, SOUND_MIDDLE, 0);
    light->radius = 0x1000;
    light->strength = 0xF0;
    WorldPaletteSplit();
    WorldSmallMapHide();
    WorldSmallMapMarksHide();
}

/* A disc of fire that grows from the place, and a paler one within it. The world grows dark round them. */
static void blast_grows(Light *light)
{
    enum { GROWS = 0x160, FADES = 3, LEAST = 0x60, INNER_LATER = 0x2000 };

    light->radius += GROWS;
    light->chance++;
    if (light->strength > LEAST) {
        light->strength -= FADES;
        WorldPaletteDim(light->strength);
    }
    WorldWindowsFill(&light_windows, NO_WINDOW);
    WorldCircleWidths(light->radius);
    WorldCircleWindow(&light_windows, 0, MIDDLE_X, MIDDLE_Y, light->radius >> 8);
    WorldWindowsShow(&light_windows);
    picture.fixed_colour = light->radius < INNER_LATER ? world_light(31, 31, 31)
                                                       : world_light(31, 12 + (random_table[light->chance] & 7), 2);
}

/*
 * WHAT IT DOES: The scene of the light, from its first glimmer until it has struck somewhere and the picture is dark.
 * HOW: The script's two bytes are the town that is meant, and whether the song goes on when the light strikes. Two event
 * flags say afterwards whether it struck that town, and whether it struck one at all.
 */
Flow WorldSceneJudgment(void)
{
    enum { START, AIMS, STRIKES };
    enum { HOLDS = 80, DARKENS = 0xA000, FULLEST = 0xFE00 };
    Light *light;
    FlowStep *step = FLOW_ENTER(light);

    switch (step->at) {
    case START:
        light->town = WorldScriptTakeByte();
        light->song_goes_on = WorldScriptTakeByte() != 0;
        world_shadow_hide();
        WorldSpriteRowsHide();
        WorldPicturesClear();
        WorldSpritesHide();
        WorldSmallMapShow();
        show_ground();
        world_brightness = 1;
        world_brightness_wanted = WORLD_FULL_LIGHT;
        step->at = AIMS;
        break;
    case AIMS:
        WorldBrightnessStepNow();
        MenuDoorButtonsRead();
        steer(light);
        if (light->held > HOLDS) {
            strike_begins(light);
            step->at = STRIKES;
        }
        break;
    case STRIKES:
        WorldBrightnessStepNow();
        if (world_brightness == 0) {
            return flow_done();
        }
        if (light->radius >= DARKENS) {
            world_brightness_wanted = 0;
        }
        break;
    }
    ground_goes_on();
    if (step->at == AIMS) {
        beam_draws(light);
        WorldSmallMapMarks();
    } else if (light->radius < FULLEST) {
        blast_grows(light);
    }
    return flow_wait();
}
