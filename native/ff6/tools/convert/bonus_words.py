"""bonus_words.py: the bonus content's words, from the Game Boy Advance version's texts (advance.py) into this game's
letters and lines.

The Japanese texts were made for lines of eighteen letters, as they are here, and names of eight. The English ones are
longer than this game has room for: in the dialogue the game breaks the lines itself, so there a line's end is kept only
where it was meant; the menus' texts and what is said in a battle are broken here; and the names that are too long are
shortened as the original's are."""
from .advance import ANSWER, CENTRED, KIND, LINE, PAGE, PAUSE, SELECT, WAIT

LETTERS = {
    'us': ((0x20, 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?/:”\'-.,…;#+()%~'), (0x73, '“'),
           (0x7F, ' ')),
    'jp': ((0x20, 'バばビびブぶベべボぼガがギぎグぐゲげゴごザざジじズずゼぜゾぞダだヂぢヅづデでドどヴ'),
           (0x49, 'パぱピぴプぷペぺポぽ'), (0x53, '0123456789'),
           (0x60, 'ハはヒひフふヘへホほカかキきクくケけコこサさシしスすセせソそタた'),
           (0x80, 'チちツつテてトとウうアあイいエえオおナなニにヌぬネねノのマまミみ'),
           (0xA0, 'ムむメめモもラらリりルるレれロろヤやユゆヨよワわンんヲをッっャゃ'),
           (0xC0, 'ュゅョょァーィ‥ゥ!ェ?ォ、/:「」。+'), (0xD5, '『』'), (0xFF, ' ')),
}
CODES = {version: {letter: first + n for first, row in rows for n, letter in enumerate(row)}
         for version, rows in LETTERS.items()}
MENU_LETTERS = 0x60                     # in English the menus' and the battles' letters stand so much further on
BLANK, NAME_BLANK = 0xFF, 0xFE          # the menus' and the battles' in English: in texts, and inside a name

# codes of the dialogue
NEW_LINE, SECOND, NEW_PAGE, BLANKS, CHOICE = b'\x01', b'\x10', b'\x13', b'\x14', b'\x15'
Y_BUTTON = {'us': 'Y', 'jp': '『Y』'}    # what does here what the Select button does there
# the Latin letters of the Japanese fonts, on a page of their own
PAGED = {'Y': b'\x1E\x53', 'H': b'\x1E\x57', 'P': b'\x1E\x59'}
READ = b'\x05'                          # in what is said in a battle: for the reader

LINES = 4                               # of a page
LINE_LETTERS = 18
LINE_DOTS = 220
MEANT = 34                              # a line that the next word would still have fitted into, by letters
MENU_LETTERS_IN_LINE, MENU_LINES = 32, 2
SAID_LETTERS = 30

FIRST_ITEM_PICTURE = {'us': 0xD7, 'jp': 0xE2}
SPELL_PICTURES = {'us': {17: 0xE8, 18: 0xE9, 19: 0xEA}, 'jp': {17: 0xF7, 18: 0xF5, 19: 0xF6}}

# English names that are too long without their blanks too, and two texts
SHORTENED = {
    'Zwill Crossblade': 'ZwillXblade', 'Gravija': 'Gravja', 'Leviathan': 'Leviathn', 'Gilgamesh': 'Gilgamsh',
    '1000 Needles': '1000Needls', '10,000 Needles?': '10000Ndls?', 'Dark Messenger': 'DarkMssngr',
    'Armodullahan': 'Armdullahn', 'Crystal Dragon': 'CrystlDrgn', 'Shield Dragon': 'ShieldDrgn',
    'Dragon Aevis': 'DrgnAevis', 'Great Dragon': 'GreatDrgn', 'Magic Dragon': 'MagicDrgn',
    'Flan Princess': 'FlanPrncss', 'Malboro Menace': 'MlbrMenace', 'Dark Behemoth': 'DrkBehemth',
    'Omega Weapon': 'OmegaWeapn', 'Skull Dragon': 'SkullDrgn', 'Storm Dragon': 'StormDrgn',
    'Earth Dragon': 'EarthDrgn', 'Kaiser Dragon': 'KaiserDrgn',
    'Sharpened Claw': 'SharpClaw', 'Needle Breath': 'NeedleBrth', 'Jarring Blow': 'JarringBlw',
    'Mystery Waltz': 'MystrWaltz', 'Megaton Punch': 'MegatnPnch', 'Megaton Smash': 'MegatnSmsh',
    'Heavenly Wrath': 'HeavnWrath',
    'Ceremonial crown awarded for overcoming the challenges of the Soul Shrine.':
        'Crown awarded for overcoming the Soul Shrine\'s challenges.',
    'Increases the damage dealt by each ally\'s next physical attack.':
        'Increases the damage of each ally\'s next physical attack.',
}


def codes(text, version):
    out = b''
    for letter in text:
        if version == 'jp' and letter in PAGED:
            out += PAGED[letter]
            continue
        out += bytes([CODES[version][letter]])
    return out


def one_letter_marks(text):
    """The marks that this game has a letter of its own for; and a quotation's first where there are only last ones."""
    text = text.replace('...', '…')
    return ''.join('“' if letter == '”' and (n == 0 or text[n - 1] in (' ', LINE, PAGE, CENTRED)) else letter
                   for n, letter in enumerate(text))


# ---- the dialogue ----

def unbroken(page):
    """An English page without the ends of lines that only came from their length."""
    lines = page.split(LINE)
    out = lines[0]
    for before, line in zip(lines, lines[1:]):
        meant = (not before or not line or before[0] in (ANSWER, CENTRED) or line[0] in (ANSWER, CENTRED)
                 or len(before) + 1 + len(line.split(' ')[0]) <= MEANT)
        out += (LINE if meant else ' ') + line
    return out


def centred(line, version, widths):
    """How many blanks go before it; none if it is as long as a line or longer."""
    if version == 'jp':
        return (LINE_LETTERS - len(line)) // 2
    blank = widths[CODES[version][' ']]
    return max(0, LINE_DOTS - sum(widths[CODES[version][letter]] for letter in line)) // 2 // blank


def dialogue(text, version, widths):
    """A message. `widths` are the letters', in dots."""
    text = text.replace(SELECT, Y_BUTTON[version])
    if version == 'us':
        text = PAGE.join(map(unbroken, one_letter_marks(text).split(PAGE)))
    pages = []
    for page in text.split(PAGE):
        lines = page.split(LINE)
        if len(lines) > LINES:          # the question and its answers are a page of their own
            first = next(n for n, line in enumerate(lines) if ANSWER in line) - 1
            pages += [lines[:first], lines[first:]]
        else:
            pages.append(lines)
    return NEW_PAGE.join(NEW_LINE.join(dialogue_line(line, version, widths) for line in page) for page in pages) + b'\0'


def dialogue_line(line, version, widths):
    out = b''
    if line.startswith(CENTRED):
        line = line[1:]
        blanks = centred(line, version, widths)
        out = BLANKS + bytes([blanks]) if blanks else b''
    if ANSWER in line:
        line = line.lstrip(' ')
    for letter in line:
        if letter in (ANSWER, PAUSE):
            out += CHOICE if letter == ANSWER else SECOND
        else:
            out += codes(letter, version)
    return out


# ---- the menus and the battles ----

def broken(text, longest):
    """Lines of whole words."""
    lines = ['']
    for word in text.split():
        if lines[-1] and len(lines[-1]) + 1 + len(word) > longest:
            lines.append('')
        lines[-1] += (' ' if lines[-1] else '') + word
    return lines


def menu_text(text, version):
    lines = [line.rstrip() for line in text.split(LINE)]
    if version == 'us':
        text = ' '.join(lines)
        lines = broken(one_letter_marks(SHORTENED.get(text, text)), MENU_LETTERS_IN_LINE)
    if len(lines) > MENU_LINES:
        raise ValueError('a text has too many lines: ' + text)
    return NEW_LINE.join(menu_codes(line, version) for line in lines) + b'\0'


def menu_codes(text, version, blank=BLANK):
    if version == 'jp':
        return codes(text, version)
    return bytes(blank if letter == ' ' else CODES[version][letter] + MENU_LETTERS for letter in text)


def said(text, version):
    """What is said in a battle: each line waits for the reader, but for a last one that did not there either."""
    if version == 'us':
        text = one_letter_marks(text)
        lines = text.split(WAIT + LINE)
        text = lines[0] + ''.join((' ' if before[-1].isalpha() else WAIT + LINE) + line
                                  for before, line in zip(lines, lines[1:]))
        text = LINE.join((WAIT + LINE).join(broken(line.rstrip(WAIT), SAID_LETTERS)) + WAIT * line.endswith(WAIT)
                         for line in text.split(LINE))
    return b''.join({WAIT: READ, LINE: NEW_LINE}.get(letter) or menu_codes(letter, version) for letter in text) + b'\0'


def name(text, version, letters):
    """A name without its little picture, of so many letters."""
    text = text.lstrip(KIND).rstrip()
    if version == 'us' and len(text) > letters:
        text = SHORTENED.get(text, text.replace(' ', ''))
    if len(text) > letters:
        raise ValueError('a name is too long: ' + text)
    return menu_codes(text, version, NAME_BLANK).ljust(letters, bytes([BLANK]))


def item_name(rom, number, letters):
    return (bytes([FIRST_ITEM_PICTURE[rom.version] + rom.picture(number)])
            + name(rom.text('menus', number), rom.version, letters))


def spell_name(rom, number, letters):
    return (bytes([SPELL_PICTURES[rom.version][rom.picture(number)]])
            + name(rom.text('menus', number), rom.version, letters))
