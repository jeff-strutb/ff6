"""advance.py: reading the player's two cartridges of the game's Game Boy Advance version, whose bonus content is for
this game too (bonus.py).

That version is the original's program turned into another machine's, and most of its tables are as they were. So the
other parts' readers can take a table from there as well: `Advance` has what `Cartridge` has, but a place is one in the
file.

Its texts are the version's own. There are two stores of them in each language: of the dialogue, with the names shown in
it, and of the menus. A letter is a number of the font in up to three bytes, and the fonts have their letters in no
order; the Japanese dialogue is there twice, with and without kanji, and here it is the one without, as in the original.
`text` gives a text in letters, with the marks below for what is not one.
"""
import hashlib
import os
import struct

from .cartridge import Cartridge, ROOT

FILES = {
    'us': ('Final Fantasy VI Advance (USA).gba', 'e9a2a58bc56ace26cb56d0cf5cdad1a10aa5dedf'),
    'jp': ('Final Fantasy VI Advance (Japan).gba', '1850fedde7305c4baf42e0594aaabe17c549d7e2'),
}
DIALOGUE = {'us': 0x174454, 'jp': 0x17E518}
MENUS = {'us': 0x1654F8, 'jp': 0x1727FC}

LINE, PAGE, ANSWER, CENTRED, PAUSE, WAIT = '\n', '\f', '>', '|', '\b', '\r'
SELECT = '\t'                           # the button's name
KIND = '\v'                             # the little picture in front of an item's or a spell's name
PICTURES = {'us': range(0xA2, 0xB6), 'jp': range(0x16D, 0x181)}

# The letters by their numbers in the font; a dot where one is not used here, or stands below.
ENGLISH_ROW = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789'     # the first text of both stores
ENGLISH = {
    'dialogue': {0x00: ' ', 0x0A: '.', 0x16: '!', 0x18: "'", 0x19: ':', 0x1E: ',', 0x20: '?', 0x34: '-', 0x39: '”',
                 0x3C: '(', 0x3D: ')', 0x25F: '“'},
    'menus': {0x00: ' ', 0x11: '.', 0x2B: "'", 0x2F: '?', 0x33: '-', 0x36: ':', 0x37: ',', 0x42: '/'},
}
JAPANESE_ROWS = {
    'dialogue': (
        (0x02, 'いの。‥か「」なたしう!てんにっはことあるまがーをく、だられでもきおすン?りちよじさえそわルけつスやせどラゃフみ'),
        (0x3A, 'ドょイッろカめトリば0アクマガレねげゅタシぞロケひへオほナウバむィダごジず『』ぐェふ'),
        (0x65, '1ぜチざムテぶボグブデ'), (0x73, 'びパサ『』ギゴ'), (0x7B, 'コプメぬ'), (0x81, 'ヒ'), (0x84, 'ホャぎモ'),
        (0x8E, 'ビエ'), (0x91, 'ゆ'), (0x93, 'ベ'), (0x95, 'ョ'), (0x97, 'べポュ'), (0x9B, 'ぼ'), (0x9D, 'ズゾ'),
        (0xA0, 'ァハ'), (0xA3, '2キニ'), (0xA7, '5ミ3'), (0xAC, 'ザ'), (0xB0, 'セ'), (0xB3, 'ピ'), (0xBC, 'づ'),
        (0xC2, 'ヤ'), (0xC6, 'ワ'), (0xC8, 'ツ'), (0xCA, 'ネゲ'), (0xE8, '4'), (0xEE, 'ヌ'), (0xF4, 'ォ'), (0x117, 'ヴ'),
        (0x13C, 'ヘ'), (0x17D, 'ぽ'), (0x199, 'ぴ'), (0x2E2, '1'), (0x308, '03')),
    'menus': (
        (0x01, ' ういのーんかきンたるくしをまルすてとこス'), (0x17, 'つ'), (0x19, 'り'), (0x1A, 'イょドじラ'), (0x20, 'なアせ'),
        (0x24, 'ッ「」がリにクちフらト'), (0x30, 'でれ'), (0x33, 'レど'), (0x36, 'けはさロゅマみげダや'), (0x40, 'ふタウサっジだブ'),
        (0x4B, 'あィお'), (0x4F, 'シほ'), (0x52, 'グもプ'), (0x56, 'ェ'), (0x58, 'ナわぶガぜよひムバめコテPベカえデむ'),
        (0x6B, 'び'), (0x6D, 'オそ'), (0x70, '1ボメばモ?エH'), (0x7A, 'ビ'), (0x7C, 'ゃろ'), (0x80, 'ゾへゆぼざニ'),
        (0x87, 'ゴュパ'), (0x8C, 'セャぎずぐズミチぞ'), (0x99, 'ザケョァソね'), (0x9F, 'ツ'), (0xA8, 'ポ'),
        (0xAD, 'ご'), (0xB1, 'ハ'), (0xB4, 'ヴ'), (0xBB, '/'), (0xC1, 'ギワ'), (0xD1, 'ヌ'),
        (0xD5, '8'), (0xD9, 'づ'), (0xE5, 'ぽ'), (0xEB, 'ぴ')),
}
# what stands for more than a letter; WAITS are left out but for WAIT, in what is said in a battle
MARKS = {
    ('us', 'dialogue'): {0x0E: '', 0x10E: LINE, 0x10F: '', 0x135: PAUSE, 0x136: WAIT, 0x138: PAGE, 0x139: ANSWER,
                         0x140: CENTRED, 0x142: ''},
    ('us', 'menus'): {0x04: '', 0x9D: LINE},
    ('jp', 'dialogue'): {0x00: ' ', 0x01: '', 0x5E4: LINE, 0x5E5: '', 0x60C: WAIT, 0x60E: PAGE, 0x60F: ANSWER,
                         0x616: CENTRED, 0x615: '', 0x618: ''},
    ('jp', 'menus'): {0x00: '', 0x168: LINE},
}
SELECT_LETTERS = {'us': 'Select', 'jp': (0x1C0, 0x172, 0x243, 0x172, 0x210, 0x173)}


class Advance(Cartridge):
    def __init__(self, version):
        name, sha1 = FILES[version]
        path = os.path.join(ROOT, 'references', name)
        with open(path, 'rb') as f:
            self.data = f.read()
        if hashlib.sha1(self.data).hexdigest() != sha1:
            raise SystemExit('wrong dump: ' + path)
        self.version = version
        self.jp = version == 'jp'
        self.stores = {'dialogue': self._store(DIALOGUE[version]), 'menus': self._store(MENUS[version])}
        self.letters = {store: self._letters(store) for store in self.stores}

    def _offset(self, place):
        if not 0 <= place < len(self.data):
            raise ValueError('not a place in the cartridge: %06X' % place)
        return place

    def _store(self, place):
        """Where each text of a store begins. The head says how many there are and how often each is there."""
        versions = self.u8(place + 8)[0]
        count, size = self.u24(place + 9)[0], self.u32(place + 12)[0]
        starts = self.u32(place + 16, count * versions)
        ends = dict(zip(sorted(set(starts)), sorted(set(starts))[1:] + [size]))
        return [(place + start, ends[start] - start) for start in starts[::versions]]

    def codes(self, store, number):
        """A text's numbers of letters: seven bits in a byte, or eleven or sixteen in two or three."""
        data = self.bytes(*self.stores[store][number])
        out, at = [], 0
        while at < len(data):
            lead = data[at]
            if lead < 0x80:
                code, size = lead, 1
            elif lead < 0xE0:
                code, size = (lead & 0x1F) << 6 | data[at + 1] & 0x3F, 2
            else:
                code, size = (lead & 0x0F) << 12 | (data[at + 1] & 0x3F) << 6 | data[at + 2] & 0x3F, 3
            out.append(code)
            at += size
        return out

    def _letters(self, store):
        if self.jp:
            letters = {first + n: letter for first, row in JAPANESE_ROWS[store] for n, letter in enumerate(row)}
        else:
            letters = dict(zip(self.codes(store, 0), ENGLISH_ROW))
            letters.update(ENGLISH[store])
        letters.update(dict.fromkeys(PICTURES[self.version], KIND) if store == 'menus' else {})
        letters.update(MARKS[self.version, store])
        return letters

    def text(self, store, number):
        codes, letters, select = self.codes(store, number), self.letters[store], SELECT_LETTERS[self.version]
        out, at = '', 0
        while at < len(codes):
            if self.jp and tuple(codes[at:at + len(select)]) == select:
                out += SELECT
                at += len(select)
                continue
            if codes[at] not in letters:
                raise ValueError('text %d of the %s has the unknown letter %X' % (number, store, codes[at]))
            out += letters[codes[at]]
            at += 1
        return out if self.jp else out.replace(select, SELECT)

    def picture(self, number):
        """Which little picture is in front of a name in the menus' store."""
        return self.codes('menus', number)[0] - PICTURES[self.version][0]


def both():
    """The two cartridges, American and Japanese, or None if one is not there."""
    if not all(os.path.exists(os.path.join(ROOT, 'references', name)) for name, _ in FILES.values()):
        return None
    return Advance('us'), Advance('jp')


def dots(data):
    """Tiles as this machine has them, two dots of sixteen colours in a byte, the left one low: a byte a dot."""
    return bytes(value for byte in data for value in (byte & 0x0F, byte >> 4))
