/* bonus_scripts.c: the bonus content's event scripts, moved to behind the game's own.
 *
 * In the Game Boy Advance version they lie between others of that version. They are followed here from where they are
 * begun, command by command; what no command reaches is left out. What is reached lies behind the original's scripts in
 * the same order without gaps, with every place written in them changed to the new one. */
#include <string.h>

#include "bonus_parts.h"

#define SCRIPTS 0x7A0000        /* all of them: a place in the scripts counts from here */
#define SCRIPTS_BYTES 0x60000   /* the cartridge ends there */
#define RETURN 0xFE
#define TITLE 0x66
#define NOTHING 0xFF            /* behind a jump that is always taken */
#define WORLD_MAPS 3            /* the maps whose scripts are the world's */
#define MAP 0x1FF
#define CHOICE 0x15             /* in a message: before each answer */
#define MESSAGE 0x3FFF
#define MOST_WAITING 4096
#define MOST_PLACES 64          /* in one command */

/* Where new scripts go on in ones that the original has as well: their places there and here. */
static const struct { uint32_t there, here; } ORIGINALS[] = {
    { 0x2EBEA, 0x0CB25 }, { 0x3147D, 0x14EB1 }, { 0x31486, 0x14EBA }, { 0x3148F, 0x14EC3 }, { 0x31357, 0x05EA9 },
    { 0x31361, 0x05EB3 }, { 0x31DF2, 0x155B0 }, { 0x32C1C, 0x0C6AC }, { 0x32D57, 0x0CB95 }
};

/* The kinds of scripts: of the maps, of the world on foot, and in a vehicle there. */
typedef enum ScriptKind { FIELD, WALK, RIDE } ScriptKind;

/* The commands of each length, as numbers in hexadecimal. */
typedef struct Lengths {
    int length;
    const char *commands;
} Lengths;

static const Lengths FIELD_LENGTHS[] = {
    { 1, "38 39 3A 3B 45 47 49 4A 4E 4F 54 5B 5C 66 67 75 7B 82 8E 8F 90 91 92 93 94 95 96 97 9A 9D A2 A6 A8 A9 AA AB "
         "AC AD AE AF B1 BB BF DE DF E0 E1 E2 E3 E4 F7 F8 FA FB FD FE" },
    { 2, "35 36 3D 3E 41 42 46 50 52 55 56 57 58 59 5A 62 63 68 77 78 7C 7D 80 81 86 87 8D 98 9B 9C A1 A7 B0 B4 B5 B8 "
         "B9 BA D0 D1 D2 D3 D4 D5 D6 D7 D8 D9 DA DB DC DD E5 E6 E7 F0 F2 F3 F4 F9" },
    { 3, "37 3F 40 43 44 48 4B 4C 4D 5D 5E 5F 60 64 65 70 71 72 7E 7F 83 84 85 8B 8C BC EF F1" },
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

/* Where a place is written in a script, and the command that it is in. */
typedef struct Written {
    uint32_t at, command;
} Written;

static uint32_t s_base;
static const Blocks *s_messages;
static uint32_t *s_lengths;             /* of the commands that were found, by their places */
static uint32_t *s_places;              /* by the same: where they are here */
static Written *s_written;
static size_t s_written_count;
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
        count_answers(rom16(SCRIPTS + at + 1) & MESSAGE);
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
    command.ends = code == RETURN || code == 0x4F || code == TITLE;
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

/* Where the original has the script that begins at a place there, or 0. */
static uint32_t of_the_original(uint32_t place)
{
    for (size_t n = 0; n < COUNT(ORIGINALS); n++) {
        if (ORIGINALS[n].there == place) {
            return ORIGINALS[n].here;
        }
    }
    return 0;
}

void scripts_begin(uint32_t base, const Blocks *messages)
{
    s_base = base;
    s_messages = messages;
    s_answers = 0;
    s_lengths = memory(SCRIPTS_BYTES * sizeof *s_lengths);
    s_places = memory(SCRIPTS_BYTES * sizeof *s_places);
    s_written = memory(SCRIPTS_BYTES * sizeof *s_written);
    s_written_count = 0;
}

void script_follow(uint32_t place)
{
    Waiting *waiting = memory(MOST_WAITING * sizeof *waiting);
    size_t count = 0;
    waiting[count++] = (Waiting){ place, FIELD };
    while (count) {
        uint32_t at = waiting[--count].place;
        ScriptKind kind = waiting[count].kind;
        while (!of_the_original(at)) {
            if (at >= SCRIPTS_BYTES || count + MOST_PLACES > MOST_WAITING) {
                fail("the new scripts go on too far");
            }
            if (s_lengths[at]) {
                break;
            }
            Command command = kind == FIELD ? field_command(at) : world_command(at, kind);
            s_lengths[at] = command.length;
            for (int n = 0; n < command.places_count; n++) {
                s_written[s_written_count++] = (Written){ command.places[n], at };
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

Bytes scripts_finish(void)
{
    Bytes out = { 0 };
    uint32_t end = 0;
    for (uint32_t at = 0; at < SCRIPTS_BYTES; at++) {
        if (!s_lengths[at]) {
            continue;
        }
        if (at < end) {
            fail("two commands of the scripts lie over each other at %05X", (unsigned)at);
        }
        s_places[at] = s_base + (uint32_t)out.size;
        put_rom(&out, SCRIPTS + at, s_lengths[at]);
        end = at + s_lengths[at];
    }
    for (size_t n = 0; n < s_written_count; n++) {
        const Written *written = &s_written[n];
        uint32_t to = script_moved(rom24(SCRIPTS + written->at));
        uint8_t *place = out.data + s_places[written->command] - s_base + (written->at - written->command);
        for (int i = 0; i < 3; i++) {
            place[i] = (uint8_t)(to >> 8 * i);
        }
    }
    return out;
}

uint32_t script_moved(uint32_t place)
{
    uint32_t here = of_the_original(place);
    if (!here && (place >= SCRIPTS_BYTES || !s_places[place])) {
        fail("a new script leads to %05X, where there is none", (unsigned)place);
    }
    return here ? here : s_places[place];
}
