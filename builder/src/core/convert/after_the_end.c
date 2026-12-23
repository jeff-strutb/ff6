/* after_the_end.c: the event scripts before and behind the ending, which let the player save the game that was won.
 *
 * The original stays on the last picture for ever. The script behind it puts everybody back on the airship, with the
 * tower as it was before they went in, so that the game can go on from there. The ending changes for its scenes some
 * flags that tell who is with the party: a script before it keeps them. The patch with the bonus content brings such
 * scripts of its own; these are for a game without it. */
#include <string.h>

#include "bonus_parts.h"

enum { NOBODY = 0x31, SETZER = 9, MEMBERS = 14 };

/* commands of a script */
enum {
    PARTY = 0x46, WHERE = 0x3F, MAKE = 0x3D, AWAY = 0x3E, PLACES_ANEW = 0x45, IN_FRONT = 0x47,
    HEAL = 0x8B, REFRESH = 0x8C, CURE = 0x88, CAME_FROM = 0x6C, MAP = 0x6B,
    HIDE = 0x42, SHOW = 0x41, FADE_IN = 0x96, FADED = 0x5C,
    MESSAGE = 0x4B, BY_ANSWER = 0xB6, IF = 0xC0,        /* IF: the flag is clear, or with SET added set */
    SAVE = 0x67, TITLE = 0xED,
    FULL = 0x7F, KNOCKED_OUT = 0x4000, SET = 0x8000
};
enum { IF_BYTES = 6, FLAG_BYTES = 2, ASK_BYTES = 10 };  /* ASK: the message and the jump by its answer */

/* A flag that the ending changes, and the one it is kept in: those are the tower's, whose use is over by then. */
static const struct { int flag, kept_in; } KEPT[] = {
    { 0x2E3, 0x62 }, { 0x2F3, 0x63 }, { 0x2F0, 0x64 }, { 0x3F5, 0x65 }, { 0x2FF, 0x67 }
};
#define THEY_ARE_KEPT 0x66
static const int ENDING_PEOPLE[] = { 0x39A, 0x39C, 0x39D, 0x39E, 0x39F };       /* who stand in the ending's scenes */
/* The jump to the ending: this, its place, and then what is behind it. */
static const uint8_t ENDING_BEGINS[] = { IF, 0x2F, 0x02 }, BEHIND_THAT[] = { 0xFE, 0xB0, 0x04 };
/* The three parties' ways through the tower, its switches and doors, and the last fight. */
static const int TOWER_CLEAR[] = {
    0x1CC, 0x1CD, 0x2BC, 0x71, 0x67, 0x66, 0x65, 0x64, 0x63, 0x62, 0x80, 0x7F, 0xD0, 0x6AA, 0x6AB,
    0x2C4, 0x2C5, 0x2C6, 0x2C7, 0x2C8, 0x2C9, 0x2CA, 0x2CB, 0x2CC, 0x2CD, 0x2CE, 0x2CF, 0x2BE, 0x1CE
};
static const int TOWER_SET[] = { 0x6A5, 0x6A7, 0x6A6 };
enum { SEEN = 0x74, SET_IF_NOT_SEEN = 0x6AF, CLEAR_IF_NOT_SEEN = 0x6B2 };

/* Each question with its two answers, by language. */
static const char *const QUESTIONS[2][2] = {
    { "Save cleared game data?\n> Yes\n> No", "Return to the title screen\nwithout saving?\n> No\n> Yes" },
    { "クリアデータを\nセーブしますか?\n> はい\n> いいえ", "セーブしないで\nタイトルに もどりますか?\n> いいえ\n> はい" }
};

static void put_english(Bytes *out, const char *text)
{
    static const char LETTERS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?";
    for (; *text; text++) {
        const char *letter = strchr(LETTERS, *text);
        if (*text != '\n' && *text != '>' && *text != ' ' && !letter) {
            fail("there is no such letter: %c", *text);
        }
        put8(out, *text == '\n' ? 0x01 : *text == '>' ? 0x15 : *text == ' ' ? 0x7F : 0x20 + (int)(letter - LETTERS));
    }
    put8(out, 0);
}

void add_questions(bool japanese, uint32_t first_message)
{
    Blocks messages = section_blocks("dialog_messages"), all = { 0 };
    for (size_t n = 0; n < blocks_count(&messages); n++) {
        if (n < first_message || n >= first_message + 2) {
            Bytes text = block_of(&messages, n);
            put(&all.data, text.data, text.size);
        } else if (japanese) {
            put_text(&all.data, QUESTIONS[1][n - first_message]);
        } else {
            put_english(&all.data, QUESTIONS[0][n - first_message]);
        }
        block_ends(&all);
    }
    section_change_blocks("dialog_messages", &all);
}

static void put_flag(Bytes *out, int number, bool on)
{
    put8(out, 0xD0 + 2 * (number >> 8) + !on);
    put8(out, number & 0xFF);
}

static void put_place(Bytes *out, uint32_t place)
{
    put16(out, (int)(place & 0xFFFF));
    put8(out, (int)(place >> 16));
}

/* A jump when the flag is clear, or with SET added when it is set. */
static void put_if(Bytes *out, int flag, uint32_t place)
{
    put8(out, IF);
    put16(out, flag);
    put_place(out, place);
}

static void put_whom(Bytes *out, int command, int who)
{
    put8(out, command);
    put8(out, who);
}

/* A flag made like another, in a script that begins at `at`. */
static void put_copy(Bytes *out, uint32_t at, int one, int like)
{
    put_flag(out, one, false);
    put_if(out, like, at + (uint32_t)out->size + IF_BYTES + FLAG_BYTES);
    put_flag(out, one, true);
}

static void put_people_away(Bytes *out)
{
    for (size_t n = 0; n < COUNT(ENDING_PEOPLE); n++) {
        put_flag(out, ENDING_PEOPLE[n], false);
    }
}

/* What is run in the ending's place, and goes on with it. */
static Bytes before_the_ending(uint32_t at, uint32_t ending)
{
    Bytes out = { 0 };
    for (size_t n = 0; n < COUNT(KEPT); n++) {
        put_copy(&out, at, KEPT[n].kept_in, KEPT[n].flag);
    }
    put_flag(&out, THEY_ARE_KEPT, true);
    put_people_away(&out);
    put_if(&out, SET | THEY_ARE_KEPT, ending);          /* which is so */
    return out;
}

/* A question, and where each of its answers goes on. */
static void put_question(Bytes *out, uint32_t message, uint32_t first, uint32_t second)
{
    put8(out, MESSAGE);
    put16(out, (int)message);
    put8(out, BY_ANSWER);
    put_place(out, first);
    put_place(out, second);
}

static void put_load_map(Bytes *out, int map, int x, int y, int how)
{
    put8(out, MAP);
    put16(out, map);
    put8(out, x);
    put8(out, y);
    put8(out, how);
}

/* The script behind the ending, as it is at a place. */
static Bytes behind_the_ending(uint32_t at, uint32_t first_message)
{
    static const uint8_t ALL_WELL[] = { PLACES_ANEW, HEAL, NOBODY, FULL, REFRESH, NOBODY, FULL, CURE, NOBODY };
    static const uint8_t FROM_AIRSHIP[] = { CAME_FROM, 1, 0, 137, 197, 0 };
    Bytes out = { 0 };
    put_whom(&out, PARTY, 1);
    put8(&out, PLACES_ANEW);
    put_people_away(&out);
    uint32_t copies = COUNT(KEPT) * (FLAG_BYTES + IF_BYTES + FLAG_BYTES);
    put_if(&out, THEY_ARE_KEPT, at + (uint32_t)out.size + IF_BYTES + copies);
    for (size_t n = 0; n < COUNT(KEPT); n++) {
        put_copy(&out, at, KEPT[n].flag, KEPT[n].kept_in);
    }

    put_whom(&out, MAKE, SETZER);
    put8(&out, PLACES_ANEW);
    put_whom(&out, WHERE, SETZER);
    put8(&out, 1);
    for (int who = 0; who < MEMBERS; who++) {
        if (who != SETZER) {
            put_whom(&out, WHERE, who);
            put8(&out, 0);
        }
    }
    put8(&out, PLACES_ANEW);
    put8(&out, IN_FRONT);
    for (int who = 0; who < MEMBERS; who++) {
        if (who != SETZER) {
            put_whom(&out, AWAY, who);
        }
    }
    put(&out, ALL_WELL, sizeof ALL_WELL);
    put16(&out, KNOCKED_OUT);
    put(&out, FROM_AIRSHIP, sizeof FROM_AIRSHIP);
    for (size_t n = 0; n < COUNT(TOWER_CLEAR); n++) {
        put_flag(&out, TOWER_CLEAR[n], false);
    }
    for (size_t n = 0; n < COUNT(TOWER_SET); n++) {
        put_flag(&out, TOWER_SET[n], true);
    }
    put_if(&out, SET | SEEN, at + (uint32_t)out.size + IF_BYTES + 2 * FLAG_BYTES);
    put_flag(&out, SET_IF_NOT_SEEN, true);
    put_flag(&out, CLEAR_IF_NOT_SEEN, false);

    put_load_map(&out, 0x0DF, 8, 8, 0x40);
    put_whom(&out, HIDE, NOBODY);
    put8(&out, FADE_IN);
    put8(&out, FADED);
    uint32_t asks = at + (uint32_t)out.size, sure = asks + ASK_BYTES, leaves = sure + ASK_BYTES, saves = leaves + 1;
    put_question(&out, first_message, saves, sure);
    put_question(&out, first_message + 1, asks, leaves);
    put8(&out, TITLE);
    put_load_map(&out, 0x300B, 16, 8, 0xC0);
    put_whom(&out, SHOW, NOBODY);
    put8(&out, SAVE);
    put8(&out, TITLE);
    return out;
}

/* Both scripts, behind the original's in the room there is. Gives back the second's place. */
uint32_t add_scripts_after_the_end(uint32_t at, uint32_t first_message)
{
    Bytes own = section("event_script"), jump = { 0 };
    uint32_t begins = 0;
    int count = 0;
    for (uint32_t n = 0; n < at && n + 9 <= own.size; n++) {
        if (memcmp(own.data + n, ENDING_BEGINS, 3) == 0 && memcmp(own.data + n + 6, BEHIND_THAT, 3) == 0) {
            begins = n + 3;
            count++;
        }
    }
    if (count != 1) {
        fail("the ending does not begin where it did");
    }
    Bytes before = before_the_ending(at, bits_at(own.data + begins, 0, 24));
    uint32_t behind_at = at + (uint32_t)before.size;
    Bytes behind = behind_the_ending(behind_at, first_message);
    put_place(&jump, at);
    section_put("event_script", begins, &jump);
    section_put("event_script", at, &before);
    section_put("event_script", behind_at, &behind);
    return behind_at;
}
