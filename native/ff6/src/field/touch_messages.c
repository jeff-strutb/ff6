/*
 * touch_messages.c: the messages that say which button of a pad does something, as they are while the touch controls
 * are in use: they name what is on the screen instead (input/touch.h).
 */
#include <string.h>

#include "field/field_events.h"
#include "input/touch.h"

/* \n is a new line and \f a new page; a page has four lines. Those of the US version
   break by themselves; one in Japanese has room for 18 letters. */
typedef struct TouchMessage { u16 number; const char *text; } TouchMessage;
static const TouchMessage messages_english[] = {
    { 55, "You'll fight using 3 different groups. Touch \"Party\" to switch between them.\f"
          "Your job is to defeat the commander of the guards before his men reach \x02. Save her, or else~" },
    { 607, "Touch what you want to choose. Cancel a choice with \"Back\". View the Main Menu with \"Menu\"." },
    { 610, "Run from some battles by holding \"Run\"." },
    { 612, "When choosing a spell's target, touch \"All\" to select multiple targets." },
    { 613, "During a battle, touch \"Row\" or \"Def.\".\f\"Defense\" cuts received damage in half, and works until "
           "your next command input." },
    { 616, "In the back row, damage and attack power are halved.\f"
           "Change rows using the Main Menu: touch a character twice." },
    { 878, "You'll fight in 3 groups.\nTouch \"Party\" to switch between them.\f"
           "Defeat Kefka before his men reach Banon. Otherwise, you lose!" },
    { 934, "Hold \"Ride\", or push the stick up, to go forward.\nSteer with the stick.\f"
           "Touch \"Get Off\" to dismount. Careful! Once you get off, the bird'll return to its pen!" },
    { 1315, "Stick:\nLeft-right: direction\nUp-down: altitude\f"
            "Hold \"Fly\" to move forward. Touch \"Deck\" to go amidships. There you can change your party,\f"
            "or purchase items.\nTouch \"Land\" to land.\nTouch \"Fly\" to lift off." },
    { 1318, "Touch the small map to put it away, and \"Map\" to view it.\f"
            "Hold \"Slide\" and use the stick to move in all directions.\f"
            "Push the stick all the way to a side for high speed turns." },
    { 2615, "Split up into 2 parties.\nTouch \"Party\" to switch between groups." },
    { 2963, "   Divide into 3 groups.\n   Touch \"Party\" to switch\n   between them." },
    { 3129, "Touch \"Party\" to switch between the three parties." }
};
static const TouchMessage messages_japanese[] = {
    { 55, "3つのパーティーに わかれて\nたたかいます。\n『パーティ』で パーティーを\nきりかえてください。\f"
          "ðのいるところまで\nせめこまれたら、まけです。\fそのまえに、てきの\nガードリーダーを\n"
          "たおしてください。" },
    { 607, "さわって えらぶ。\n『もどる』で キャンセル。\n『メニュー』で\nメインメニューだっ!" },
    { 616, "こうれつにすると\nうけるダメージが はんぶん。\nそのかわり\nこうげきりょくも はんぶん。\f"
           "メニューで キャラに\n2かい さわると かえられる。" },
    { 629, "「ひっさつけん」は じぶんで\nなまえを かえることができる。\fメニューの「とくしゅ」の\n"
           "「ひっさつけん」で わざを\nえらんで、なまえを つける。\n『おわり』で けってい。" },
    { 878, "3つのパーティーに わかれて\nたたかいます。\n『パーティ』で パーティーを\nきりかえてください。\f"
           "バナンのいるところまで\nせめこまれたら、まけです。\nそのまえに、ケフカを\nたおしてください。" },
    { 934, "『はしる』か\nスティックのうえで まえに。\nみぎとひだりで むきをきめる。\f"
           "おりるときは『おりる』。\nおりてしまうと、チョコボは\nこやに かえってしまう。\nきをつけて!" },
    { 1315, "スティックの\nみぎとひだりで せんかい。\nうえとしたで こうど。\n『とぶ』で まえにすすむ。\f"
            "『デッキ』で なかに はいる。\n ここで、パーティーを\n いれかえたり、アイテムを\n"
            " かったりできる。\f『おりる』で ちゃくりく。\n『とぶ』で りりく。" },
    { 1318, "ちいさいマップは\nさわると きえる。\n『マップ』で またみられる。\f"
            "『スライド』を おしながら\nスティックを たおすと\nむきをかえずに いどう。\n"
            "ちゃくりくのときに べんり!\fスティックを みぎか ひだりに\nいっぱいに たおすと\n"
            "はやく せんかいする!" },
    { 2615, "\n 2つのパーティーに\n わかれます。『パーティ』で\n きりかえることができます。" },
    { 2963, "   3つのパーティに\n   わかれます。\n   『パーティ』で\n   きりかえることができます。" },
    { 3129, "『パーティ』で 3つの\nパーティーを きりかえる。" }
};

/* The codes of a text (dialog_script.c), and its letters as they follow each other. A name's code is itself. */
enum { CODE_NEW_LINE = 0x01, CODE_NEW_PAGE = 0x13 };
typedef struct LetterRow { u8 first; const char *signs; } LetterRow;
static const LetterRow rows_english[] = {
    { 0x20, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?" }, { 0x60, "-:" }, { 0x63, "'" },
    { 0x65, ".,~" }, { 0x7F, " " }, { 0x02, "\x02" }
};
static const LetterRow rows_japanese[] = {
    { 0x20, "バばビびブぶベべボぼガがギぎグぐゲげゴごザざジじズずゼぜゾぞダだヂぢヅづデでドどヴ" },
    { 0x49, "パぱピぴプぷペぺポぽ" }, { 0x53, "0123456789" },
    { 0x60, "ハはヒひフふヘへホほカかキきクくケけコこサさシしスすセせソそタた" },
    { 0x80, "チちツつテてトとウうアあイいエえオおナなニにヌぬネねノのマまミみ" },
    { 0xA0, "ムむメめモもラらリりルるレれロろヤやユゆヨよワわンんヲをッっャゃ" },
    { 0xC0, "ュゅョょァーィ‥ゥ!ェ?ォ、/:「」。+" }, { 0xD5, "『』" }, { 0xF0, "ð" }, { 0xFF, " " }
};

/* The next sign of a text, and the text on; 0 at its end. */
static u32 next_sign(const char **text)
{
    const u8 *at = (const u8 *)*text;
    unsigned more = at[0] >= 0xE0 ? 2 : at[0] >= 0xC0 ? 1 : 0;
    u32 sign = more == 2 ? at[0] & 0x0Fu : more == 1 ? at[0] & 0x1Fu : at[0];

    if (sign == 0) {
        return 0;
    }
    for (at++; more > 0; at++, more--) {
        sign = sign << 6 | (*at & 0x3Fu);
    }
    *text = (const char *)at;
    return sign;
}

static u8 letter_of(u32 sign)
{
    const LetterRow *rows = VER(rows_english, rows_japanese);
    size_t count = VER(COUNT(rows_english), COUNT(rows_japanese));

    if (sign == '\n') {
        return CODE_NEW_LINE;
    }
    if (sign == '\f') {
        return CODE_NEW_PAGE;
    }
    for (size_t i = 0; i < count; i++) {
        const char *row = rows[i].signs;
        u8 letter = rows[i].first;

        for (u32 there = next_sign(&row); there != 0; there = next_sign(&row), letter++) {
            if (there == sign) {
                return letter;
            }
        }
    }
    return letter_of(' ');
}

const u8 *field_touch_message(u16 number)
{
    enum { OPENS = 0x73, CLOSES = 0x62 };
    static u8 letters[256];
    const TouchMessage *messages = VER(messages_english, messages_japanese);
    size_t count = VER(COUNT(messages_english), COUNT(messages_japanese));
    const char *text = NULL;
    bool quotes = false;
    size_t length = 0;

    for (size_t i = 0; i < count && touch_shows(); i++) {
        if (messages[i].number == number) {
            text = messages[i].text;
        }
    }
    if (text == NULL) {
        return NULL;
    }
    for (u32 sign = next_sign(&text); sign != 0 && length < COUNT(letters) - 1; sign = next_sign(&text)) {
        if (sign == '"') {
            quotes = !quotes;
            letters[length++] = quotes ? OPENS : CLOSES;
        } else {
            letters[length++] = letter_of(sign);
        }
    }
    letters[length] = 0;
    return letters;
}
