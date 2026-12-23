/* bonus_scripts.c: the bonus content's event scripts, moved to behind the game's own.
 *
 * In the patched cartridge they lie far behind the others. They are followed here from where they are begun, command by
 * command, so that every place written in them can be moved too; what no command reaches is left out. */
#include <string.h>

#include "bonus_parts.h"

#define SCRIPTS 0xCA0000
#define RETURN 0xFE
#define NOTHING 0xFF            /* behind a jump that is always taken */
#define WORLD_MAPS 3            /* the maps whose scripts are the world's */
#define MAP 0x1FF
#define CHOICE 0x15             /* in a message: before each answer */
#define MESSAGE 0x3FFF
#define MOST_WAITING 4096
#define MOST_PLACES 64          /* in one command */

/* The patch has the Excalipoor in the bag while an event flag is set. With us it is a thing like others: the commands
 * that set and clear the flag become our own two, which give or take one of the new items, here the first. */
enum { POOR_FLAG = 0xE4, SET_FLAG = 0xD2, CLEAR_FLAG = 0xD3, GIVE_NEW_ITEM = 0x66, TAKE_NEW_ITEM = 0x68 };

/* Where the stretches of new scripts begin, and their bytes. */
static const struct { uint32_t start, size; } STRETCHES[] = {
    { 0x2FE20, 0x140 }, { 0x270000, 0x4130 }, { 0x35F000, 0x90 }
};

/* The commands of each length, as numbers in hexadecimal. */
typedef struct Lengths {
    int length;
    const char *commands;
} Lengths;

static const Lengths FIELD_LENGTHS[] = {
    { 1, "38 39 3A 3B 45 47 49 4A 4E 4F 54 5B 5C 67 75 7B 82 8E 8F 90 91 92 93 94 95 96 97 9A 9D A2 A6 A8 A9 AA AB AC "
         "AD AE AF B1 BB BF DE DF E0 E1 E2 E3 E4 ED F7 F8 FA FB FD FE" },
    { 2, "35 36 3D 3E 41 42 46 50 52 55 56 57 58 59 5A 62 63 77 78 7C 7D 80 81 86 87 8D 98 9B 9C A1 A7 B0 B4 B5 B8 B9 "
         "BA D0 D1 D2 D3 D4 D5 D6 D7 D8 D9 DA DB DC DD E5 E6 E7 F0 F2 F3 F4 F9" },
    { 3, "37 3F 40 43 44 48 4B 4C 4D 5D 5E 5F 60 64 65 70 71 72 7E 7F 84 85 8B 8C BC EF F1" },
    { 4, "51 53 61 79 88 89 8A 99 B2 BD E8 E9 EA EB F5 F6" },
    { 5, "3C 69 7A B3 B7" },
    { 6, "6A 6B 6C" },
    { 0, NULL }
};
static const Lengths OBJECT_LENGTHS[] = {
    { 2, "C8 C9 E0 E1 E2 E3 E4 E5 E6 FA FB FC FD" }, { 3, "D5" }, { 4, "F9" }, { 0, NULL }
};
static const Lengths WALK_LENGTHS[] = {
    { 2, "E0" }, { 3, "C5 C6 C7 C8 C9" }, { 4, "D4" }, { 5, "D5" }, { 6, "D2 D3" }, { 0, NULL }
};
static const Lengths RIDE_LENGTHS[] = {
    { 2, "C0 E0" }, { 3, "C1 C2 C3 C4 C5 C6 C7 C8 C9 CA CB CC CD CE CF DE" }, { 6, "D2 D3" }, { 0, NULL }
};

/* A command taken apart: its bytes, where the places in it are, whether it ends the script, and what kind goes on
 * behind it. */
typedef struct Command {
    uint32_t length, places[MOST_PLACES];
    int places_count;
    bool ends;
    ScriptKind follows;
} Command;

typedef struct Waiting {
    uint32_t place;
    ScriptKind kind;
} Waiting;

static uint32_t s_base;
static const Blocks *s_messages;
static Bytes s_out;
static bool *s_seen;                    /* by the place in s_out */
static int s_answers;                   /* of the message shown last */

static uint32_t length_of(const Lengths *lengths, int command, uint32_t otherwise)
{
    static const char DIGITS[] = "0123456789ABCDEF";
    for (; lengths->commands; lengths++) {
        for (const char *at = lengths->commands; ; at += 3) {
            if (at[0] == DIGITS[command >> 4] && at[1] == DIGITS[command & 15]) {
                return (uint32_t)lengths->length;
            }
            if (!at[2]) {
                break;
            }
        }
    }
    return otherwise;
}

/* Where a place of the patched cartridge's scripts is in ours, which begin at `base`. */
static uint32_t moved(uint32_t place, uint32_t base)
{
    for (size_t n = 0; n < COUNT(STRETCHES); n++) {
        if (place >= STRETCHES[n].start && place < STRETCHES[n].start + STRETCHES[n].size) {
            return base + place - STRETCHES[n].start;
        }
        base += STRETCHES[n].size;
    }
    return place;
}

uint32_t script_moved(uint32_t place)
{
    return moved(place, s_base);
}

static uint32_t moved_message(uint32_t number)
{
    return number < FIRST_OWN_MESSAGE ? number : number - FIRST_OWN_MESSAGE + FIRST_NEW_MESSAGE;
}

void scripts_begin(uint32_t base, const Blocks *messages)
{
    s_base = base;
    s_messages = messages;
    s_answers = 0;
    s_out = (Bytes){ 0 };
    put_zeros(&s_out, BONUS_SCRIPT_BYTES);
    memset(s_out.data, RETURN, s_out.size);
    s_seen = memory(BONUS_SCRIPT_BYTES);
}

const Bytes *scripts_done(void)
{
    return &s_out;
}

static int script8(uint32_t at)
{
    return rom8(SCRIPTS + at);
}

static void has_place(Command *command, uint32_t at)
{
    if (command->places_count == MOST_PLACES) {
        fail("a script's command has too many places in it");
    }
    command->places[command->places_count++] = at;
}

/* The number of answers in a message, or as many as before when it has none. */
static void count_answers(uint32_t message)
{
    Bytes text = block_of(s_messages, message);
    int count = 0;
    for (size_t i = 0; i < text.size; i++) {
        count += text.data[i] == CHOICE;
    }
    s_answers = count ? count : s_answers;
}

static uint32_t flags_bytes(int command)        /* of a command that asks for flags: itself and those */
{
    return 1 + 2 * ((uint32_t)(command & 7) + 1);
}

static Command field_command(uint32_t at)
{
    int code = script8(at), second = script8(at + 1);
    Command command = { .follows = FIELD };
    if (code == NOTHING) {
        command.length = 1;
        command.ends = true;
        return command;
    }
    if (code < 0x35) {                          /* an object's movements */
        command.length = (uint32_t)(second & 0x7F) + 2;
        for (uint32_t move = at + 2; move < at + command.length; ) {
            int order = script8(move);
            if (order == 0xF9) {
                has_place(&command, move + 1);
            }
            move += length_of(OBJECT_LENGTHS, order, 1);
        }
        return command;
    }
    if (code == 0x73 || code == 0x74) {         /* a piece of map */
        command.length = 5 + (uint32_t)(script8(at + 3) * script8(at + 4));
        return command;
    }
    if (code == 0xB6) {                         /* a jump by the answer */
        command.length = 1 + 3 * (uint32_t)s_answers;
        for (uint32_t n = 0; n < (uint32_t)s_answers; n++) {
            has_place(&command, at + 1 + 3 * n);
        }
        command.ends = true;
        return command;
    }
    if (code >= 0xC0 && code < 0xD0) {          /* a jump by flags */
        command.length = flags_bytes(code) + 3;
        has_place(&command, at + flags_bytes(code));
        return command;
    }
    switch (code) {
    case 0x48:
    case 0x4B:
        count_answers(moved_message(rom16(SCRIPTS + at + 1) & MESSAGE));
        break;
    case 0xB2:
    case 0xBD:
        has_place(&command, at + 1);
        break;
    case 0xB3:
    case 0xB7:
    case 0x7A:
        has_place(&command, at + 2);
        break;
    case 0x6A:
    case 0x6B:
        if ((rom16(SCRIPTS + at + 1) & MAP) < WORLD_MAPS) {
            command.follows = (script8(at + 5) & 3) == 1 ? RIDE : WALK;
        }
        break;
    }
    command.length = length_of(FIELD_LENGTHS, code, 0);
    if (command.length == 0) {
        fail("a script has the command %02X, which there is not", (unsigned)code);
    }
    command.ends = code == RETURN || code == 0x4F || code == 0xED;
    return command;
}

static Command world_command(uint32_t at, ScriptKind kind)
{
    int code = script8(at);
    Command command = { .follows = kind };
    if (code >= 0xB0 && code < 0xC0) {
        command.length = flags_bytes(code) + 3;
        has_place(&command, at + flags_bytes(code));
        return command;
    }
    if (kind == RIDE) {
        command.length = code < 0x80 ? 2 : length_of(RIDE_LENGTHS, code, 1);
    } else {
        command.length = length_of(WALK_LENGTHS, code, 1);
        if (code == 0xD4 || code == 0xD5) {
            has_place(&command, at + (code == 0xD4 ? 1 : 2));
        }
    }
    command.ends = code == 0xFF;
    /* one that loads a map goes on as one of the field's */
    if ((code == 0xD2 || code == 0xD3) && (rom16(SCRIPTS + at + 1) & MAP) >= WORLD_MAPS) {
        command.follows = FIELD;
    }
    return command;
}

/* A command of ours, with its places and its message moved. */
static Bytes written(uint32_t at, const Command *command, ScriptKind kind)
{
    Bytes out = { 0 };
    put_rom(&out, SCRIPTS + at, command->length);
    int code = out.data[0];
    if (kind == FIELD && (code == SET_FLAG || code == CLEAR_FLAG) && out.data[1] == POOR_FLAG) {
        out.data[0] = code == SET_FLAG ? GIVE_NEW_ITEM : TAKE_NEW_ITEM;
        out.data[1] = 0;
    }
    if (kind == FIELD && (code == 0x48 || code == 0x4B)) {
        uint32_t word = word_at(out.data, 1);
        word = (word & ~(uint32_t)MESSAGE) | moved_message(word & MESSAGE);
        out.data[1] = (uint8_t)word;
        out.data[2] = (uint8_t)(word >> 8);
    }
    for (int n = 0; n < command->places_count; n++) {
        uint32_t to = script_moved(rom24(SCRIPTS + command->places[n]));
        for (int i = 0; i < 3; i++) {
            out.data[command->places[n] - at + (uint32_t)i] = (uint8_t)(to >> 8 * i);
        }
    }
    return out;
}

void script_follow(uint32_t place, ScriptKind kind)
{
    Waiting *waiting = memory(MOST_WAITING * sizeof *waiting);
    size_t count = 0;
    waiting[count++] = (Waiting){ place, kind };
    while (count) {
        uint32_t at = waiting[--count].place;
        kind = waiting[count].kind;
        while (at >= OWN_SCRIPTS) {
            uint32_t to = moved(at, 0);
            if (to == at) {
                fail("a new script lies elsewhere than the others: %06X", (unsigned)at);
            }
            if (s_seen[to]) {
                break;
            }
            s_seen[to] = true;
            Command command = kind == FIELD ? field_command(at) : world_command(at, kind);
            Bytes ours = written(at, &command, kind);
            if (to + ours.size > s_out.size || count + (size_t)command.places_count > MOST_WAITING) {
                fail("the new scripts go on too far");
            }
            memcpy(s_out.data + to, ours.data, ours.size);
            for (int n = 0; n < command.places_count; n++) {
                waiting[count++] = (Waiting){ rom24(SCRIPTS + command.places[n]), kind };
            }
            if (command.ends) {
                break;
            }
            at += command.length;
            kind = command.follows;
        }
    }
}

Bytes script_changed(uint32_t at, int answers)
{
    s_answers = answers;
    Command command = field_command(at);
    for (int n = 0; n < command.places_count; n++) {
        script_follow(rom24(SCRIPTS + command.places[n]), FIELD);
    }
    return written(at, &command, FIELD);
}
