/* convert_battle.c: the battle's rules, commands, monsters and stages (the game's src/data/battle_*_tables.h). */
#include "bonus_parts.h"

#define MONSTERS 384

/* Rows of bytes, each from tables of its own. */
static void pack_side_by_side(const char *name, uint32_t first, uint32_t second, uint32_t count)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < count; n++) {
        put8(&out, rom8(first + n));
        put8(&out, rom8(second + n));
    }
    pack_bytes(name, &out, 2);
}

/* ---- the attacks and how a command comes to one ---- */

#define ATTACKS 256
#define ATTACK 14               /* bytes of a record: ten bytes, then four of states */
#define EFFECT 9                /* place of its effect */
#define NO_EFFECT 0
#define COMMANDS 30
#define TOOLS 5

void put_attack(Bytes *out, const uint8_t *record)
{
    put(out, record, EFFECT);
    put8(out, record[EFFECT] >= 0x80 ? NO_EFFECT : record[EFFECT]);
    put_zeros(out, 2);
    put(out, record + EFFECT + 1, 4);
}

void convert_battle_rules(void)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < ATTACKS; n++) {
        put_attack(&out, rom_at(0xC46AC0 + n * ATTACK, ATTACK));
    }
    pack_bytes("attack_records", &out, 16);

    /* The rules of aiming as the battle keeps them, whose bits 2 and 3 are bits 3 and 4 here, and the loader. */
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < COMMANDS; n++) {
        int ways = rom8(ver(0xC2278A, 0xC22785) + n);
        put8(&out, (ways & 0xE1) | (ways & 0x18) >> 1);
        put8(&out, ways >> 1 & 3);
    }
    pack_bytes("command_loads", &out, 2);

    /* The cartridge has what to take off the item's number to get the attack's. */
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < TOOLS; n++) {
        int item = rom8(ver(0xC22778, 0xC22773) + n);
        put8(&out, item);
        put8(&out, item - rom8(ver(0xC2277D, 0xC22778) + n));
    }
    pack_bytes("tool_attacks", &out, 2);

    pack_rom("change_to_item_chances", ver(0xC23DC5, 0xC23DAD), 8, 1);
    pack_rom("change_to_items", 0xC47F40, 32, 4);
    pack_rom("sketch_attacks", 0xCF4300, 384, 2);
}

/* ---- what the commands are like, the attacks they draw, and the order of the spell lists ---- */

enum { CAN_BE_LENT = 1, CAN_BE_MIMICKED = 2, IMPS_CAN = 4 };    /* bits of a command's first byte */

#define FIRST_RELIC_BIT 0x04    /* for the last of the commands that relics change; each before it has the next bit */

static void pack_commands(void)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < COMMANDS; n++) {
        int flags = rom8(0xCFFE00 + n * 2);
        put8(&out, (flags & CAN_BE_LENT) != 0);
        put8(&out, (flags & CAN_BE_MIMICKED) != 0);
        put8(&out, (flags & IMPS_CAN) != 0);
        put8(&out, rom8(0xCFFE00 + n * 2 + 1));
    }
    pack_bytes("command_data", &out, 4);
    pack_side_by_side("numbered_commands", ver(0xC24E3C, 0xC24E24), ver(0xC24E41, 0xC24E29), 5);

    /* The game tries them from the last to the first. */
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 5; n++) {
        put8(&out, rom8(ver(0xC25452, 0xC2543A) + 4 - n));
        put8(&out, rom8(ver(0xC25457, 0xC2543F) + 4 - n));
        put8(&out, FIRST_RELIC_BIT << n);
    }
    pack_bytes("relic_commands", &out, 3);
    pack_rom("commands_at_random", 0xC204D0, 4, 1);
    pack_rom("commands_when_berserk", 0xC204D4, 4, 1);
    pack_rom("commands_without_targets", ver(0xC24E46, 0xC24E2E), 4, 1);
}

static void pack_attacks(void)
{
    pack_rom("control_attacks", 0xCF3D00, MONSTERS, 4);
    pack_rom("rage_attacks", 0xCF4600, 256, 2);
    /* One for every monster, not only for the 256 whose rage can be learnt. */
    pack_rom("monster_attack_looks", 0xCF37C0, MONSTERS, 1);
    pack_rom("dance_steps", 0xCFFE80, 8, 4);
    /* The game holds a random byte against the last limit first; the order does not show. */
    pack_rom("dance_step_limits", 0xC205CE, 3, 1);
    pack_rom("dance_grounds", 0xD1F9AB, 8, 1);
    pack_rom("ground_dance", 0xED8E5B, 56, 1);
    pack_rom("slots_attacks", ver(0xC24E4A, 0xC24E32), 8, 1);

    /* The cartridge has each weight less one and the likeliest row place first, which is choice 3. A weight of 256
     * leaves the sum of eight bits as it was, so it is none. */
    Bytes out = { 0 };
    for (uint32_t row = 0; row < 20; row += 4) {
        for (uint32_t choice = 0; choice < 4; choice++) {
            put8(&out, rom8(ver(0xC25269, 0xC25251) + row + 3 - choice) + 1);
        }
    }
    pack_bytes("pick_weights", &out, 4);
}

void convert_battle_commands(void)
{
    pack_commands();
    pack_attacks();
    Bytes out = { 0 };
    for (uint32_t n = 0; n < 6; n++) {
        put8(&out, rom8(ver(0xC2574B, 0xC25733) + n));
        put8(&out, rom8(ver(0xC25751, 0xC25739) + n));
        put8(&out, rom8(ver(0xC25757, 0xC2573F) + n));
    }
    pack_bytes("spell_order_moves", &out, 3);
}

/* ---- the monsters, the battles and the monsters' scripts ---- */

#define MONSTER_BYTES 32
#define BATTLES 576

#define ATTACK_ORDER 15         /* place in the lengths of orders that serves all attacks */
#define FIRST_ORDER 0xF0
#define SCRIPT_END 0xFF
#define STEP_BYTES 4            /* an order and three bytes behind it */
#define NO_SCRIPT_STEP 0xFFFF

/* A MonsterRecord. A monster's own states are three bytes, and two bits of the fourth beside other marks. Floating,
 * the fourth byte's highest state, is written as the lowest bit of the third. */
void put_monster(Bytes *out, const uint8_t *record)
{
    int third = record[29] & 0xFE, floats = (record[29] & 1) << 7;
    put(out, record + 20, 3);                   /* the states it is guarded against */
    put8(out, 0);
    put(out, record + 27, 2);                   /* the ones it has */
    put8(out, third);
    put8(out, (record[30] & 0x84) | floats);
    put8(out, 0);                               /* the ones that last */
    put8(out, record[28]);
    put8(out, third);
    put8(out, floats);
    put(out, record + 8, 8);
    put8(out, record[16]);
    put(out, record, 8);
    put(out, record + 23, 4);
    put8(out, record[31]);
    put8(out, record[17] & 0x1F);
    put8(out, record[17] >> 5);
    put(out, record + 18, 2);
    put8(out, record[30] & 0x82);
    put8(out, record[30] & 1);
}

/* A BattleRecord. The ways to stand are kept turned over, a bit for each that is not allowed. */
void put_battle(Bytes *out, const uint8_t *record)
{
    int start = record[0], options = record[1], more = record[3];
    put8(out, ~start >> 4 & 15);
    put8(out, start & 15);
    put8(out, options >> 1 & 1);
    put8(out, options >> 2 & 1);
    put8(out, options >> 3 & 1);
    put8(out, options >> 7 & 1);
    put8(out, record[2]);
    put8(out, more & 1);
    put8(out, more >> 1 & 1);
    put8(out, more >> 2 & 1);
    put8(out, more >> 7 & 1);
    put8(out, more >> 3 & 7);
}

/* A FormationMonsters: the monsters' numbers have their ninth bits together in the last byte. */
void put_formation_monsters(Bytes *out, const uint8_t *record)
{
    for (int n = 0; n < 6; n++) {
        put16(out, record[2 + n] | (record[14] >> n & 1) << 8);
    }
    put8(out, record[1] & 0x3F);
    put8(out, 0);
}

/* For each monster the first one with the same name. Names have ten letters in the US version, eight in the Japanese
 * one. */
static void pack_name_kinds(void)
{
    uint32_t letters = ver(10, 8);
    Found first = { 0 };
    Bytes out = { 0 };
    for (uint32_t n = 0; n < MONSTERS; n++) {
        put16(&out, *found(&first, rom_at(ver(0xCFC050, 0xCFC800) + n * letters, letters), letters, (int)n));
    }
    pack_bytes("monster_name_kinds", &out, 2);
}

/* The steps of the script at a place; gives the place behind it. */
uint32_t put_monster_script(Bytes *steps, uint32_t place)
{
    const uint8_t *lengths = rom_at(ver(0xC21DAF, 0xC21DAA), 16);
    int order;
    do {
        order = rom8(place);
        put_rom(steps, place, STEP_BYTES);
        place += lengths[order >= FIRST_ORDER ? order - FIRST_ORDER : ATTACK_ORDER];
    } while (order != SCRIPT_END);
    return place;
}

/* Every script as steps, and for each monster where its two scripts begin. The second script follows the first; the end
 * mark once more in its place says that there is none. Monsters that share a script share its steps. */
static void pack_scripts(void)
{
    Found scripts = { 0 };
    Bytes steps = { 0 }, pairs = { 0 }, out = { 0 };
    for (uint32_t n = 0; n < MONSTERS; n++) {
        uint32_t offset = rom16(0xCF8400 + n * 2);
        int fresh = (int)(pairs.size / 4);
        int number = *found_number(&scripts, offset, fresh);
        if (number == fresh) {
            put16(&pairs, (int)(steps.size / STEP_BYTES));
            uint32_t behind = put_monster_script(&steps, 0xCF8700 + offset);
            if (rom8(behind) == SCRIPT_END) {
                put16(&pairs, NO_SCRIPT_STEP);
            } else {
                put16(&pairs, (int)(steps.size / STEP_BYTES));
                put_monster_script(&steps, behind);
            }
        }
        put(&out, pairs.data + number * 4, 4);
    }
    pack_bytes("script_steps", &steps, STEP_BYTES);
    pack_bytes("monster_scripts", &out, 4);
}

void convert_battle_script(void)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < MONSTERS; n++) {
        put_monster(&out, rom_at(0xCF0000 + n * MONSTER_BYTES, MONSTER_BYTES));
    }
    pack_bytes("monster_records", &out, 40);
    pack_rom("monster_loot", 0xCF3000, MONSTERS, 4);
    pack_name_kinds();

    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < BATTLES; n++) {
        put_battle(&out, rom_at(0xCF5900 + n * 4, 4));
    }
    pack_bytes("battle_records", &out, 12);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < BATTLES; n++) {
        put_formation_monsters(&out, rom_at(0xCF6200 + n * 15, 15));
    }
    pack_bytes("formation_records", &out, 14);
    pack_rom("battle_replacements", 0xCF3780, 8, 4);
    pack_scripts();
    pack_rom("command_waits", 0xC2067B, 30, 1);
    pack_side_by_side("attack_commands", ver(0xC21DD8, 0xC21DD3), ver(0xC21DE3, 0xC21DDE), 11);
}

/* ---- the last battle's stages and what battles and levels teach ---- */

#define STAGES 3

void convert_battle_flow(void)
{
    /* Each stage is followed by the next. The ways of changing lie two bytes apart. */
    Bytes out = { 0 };
    for (uint32_t stage = 0; stage < STAGES; stage++) {
        put_rom(&out, ver(0xC24AAB, 0xC24A93) + stage * 2, 4);
        put8(&out, rom8(ver(0xC24AB3, 0xC24A9B) + stage * 2));
        put8(&out, 0);
    }
    pack_bytes("last_battle_stages", &out, 6);
    pack_rom("battle_magic_points", ver(0xDFB400, 0xD0FE00), 512, 1);
    pack_rom("terra_spell_levels", 0xECE3C0, 16, 2);
}
