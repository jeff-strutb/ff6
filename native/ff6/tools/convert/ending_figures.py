"""ending_figures.py: the ending's credits, names and figures (src/data/ending_figures_tables.h).

The original draws the credits' words into sprites while a scene opens; here each word is a picture already."""
from convert.menu_core import HOLD, sprite_lists

BANK = 0xC20000                 # the credits' lists, texts and cards
CAST = 14
SWAYERS = 6

# ---- the credits ----

HEADING, NAME = 0x0B, 0x09      # a letter's look: palettes 5 and 4, tiles from 0x100 on
LARGE = 0x80                    # in a piece's place across: 16 dots
LETTER = 8                      # dots from one to the next


def word(rom, text, look):
    """The picture of a text that ends with a 0: a piece for each letter. The game's longest has 15, so that the place
    across never comes near the bit for the size."""
    letters = []
    while rom.u8(text + len(letters))[0]:
        letters += rom.u8(text + len(letters))
    size = LARGE if look == NAME else 0
    picture = bytearray([len(letters)])
    for n, letter in enumerate(letters):
        picture += bytes([n * LETTER & 0xFF | size, 0, letter, look])
    return bytes(picture)


def scenes(rom):
    """Each scene's headings and names as (place of the list, count), and its cards as (place, lines)."""
    ver = rom.ver
    return [
        ((ver(0x9DC0, 0x9DA4), 1), (ver(0x9C44, 0x9C30), 2),                    # producer
         [(ver(0x9894, 0x988C), 3)]),
        ((ver(0x9DC4, 0x9DA8), 10), (ver(0x9C4C, 0x9C38), 24),                  # director
         [(ver(0x98A0, 0x9898), 5), (ver(0x98B4, 0x98AC), 6), (ver(0x98CC, 0x98C4), 6), (ver(0x98E4, 0x98DC), 6),
          (ver(0x98FC, 0x98F4), 3), (ver(0x9908, 0x9900), 4), (ver(0x9918, 0x9910), 6)]),
        ((ver(0x9DEC, 0x9DD0), 6), (ver(0x9CAC, 0x9C98), 16),                   # planners
         [(ver(0x9930, 0x9928), 8), (ver(0x9950, 0x9948), 6), (ver(0x9968, 0x9960), 6), (ver(0x9980, 0x9978), 4)]),
        ((ver(0x9E04, 0x9DE8), 8), (ver(0x9CEC, 0x9CD8), 25),                   # designers
         [(ver(0x9990, 0x9988), 4), (ver(0x99A0, 0x9998), 5), (ver(0x99B4, 0x99AC), 9), (ver(0x99D8, 0x99D0), 9),
          (ver(0x99FC, 0x99F4), 9), (ver(0x9A20, 0x9A18), 5), (ver(0x9A34, 0x9A2C), 5)]),
        ((ver(0x9E24, 0x9E08), ver(9, 8)), (ver(0x9D50, 0x9D3C), ver(28, 26)),  # engineers
         [(ver(0x9A48, 0x9A40), 4), (ver(0x9A58, 0x9A50), 6), (ver(0x9A70, 0x9A68), 6),
          (ver(0x9A88, 0x9A80), ver(9, 6)), (ver(0x9AAC, 0x9A98), 6), (ver(0x9AC4, 0x9AB0), 6),
          (ver(0x9ADC, 0x9AC8), 6)]),
        ((ver(0x9E48, 0x9E28), ver(57, 58)), None,                              # thanks
         [(ver(0x9AF4, 0x9AE0), 10), (ver(0x9B1C, 0x9B08), 10), (ver(0x9B44, 0x9B30), 9), (ver(0x9B68, 0x9B54), 8),
          (ver(0x9B88, 0x9B74), 6), (ver(0x9BA0, 0x9B8C), 5), (ver(0x9BB4, 0x9BA0), ver(9, 10))]),
        ((ver(0x9F2C, 0x9F10), ver(27, 26)), None,                              # the last names
         [(ver(0x9BD8, 0x9BC8), 6), (ver(0x9BF0, 0x9BE0), 6)]
         + ver([(0x9C08, 5)], []) + [(ver(0x9C1C, 0x9BF8), ver(5, 7)), (ver(0x9C30, 0x9C14), ver(5, 7))])]


def credits(rom, first_list):
    """The words' pictures as items for sprite_lists, the cards' lines and the cards."""
    words, lines, cards = [], [], []
    for headings, names, scene_cards in scenes(rom):
        made = {}               # by the place in work RAM where the original builds a word: which scene's it is matters
        for texts, look in ((headings, HEADING), (names, NAME)):
            if texts is None:
                continue
            place, count = texts
            entries = rom.u16(BANK | place, 2 * count)
            for text, built in zip(entries[0::2], entries[1::2]):
                made[built] = first_list + len(words)
                words.append((word(rom, BANK | text, look), HOLD))
        for place, count in scene_cards:
            cards.append((len(lines), count))
            for n in range(count):
                at = BANK | place + 4 * n
                lines.append((made[rom.u16(at)[0]], *rom.u8(at + 2, 2)))
    return words, lines, cards


# ---- the rest ----


def figure_lists(rom):
    """In the order of the LIST_ numbers of ending_figures_tables.h, up to LIST_SWAYERS."""
    return [rom.ver(us, jp) for us, jp in (
        (0xCFF56E, 0xCFF51E), (0xC292FA, 0xC292F2), (0xCFF647, 0xCFF5F7), (0xC29497, 0xC2948F),        # to Shadow
        (0xCFF450, 0xCFF400), (0xCFF5B4, 0xCFF564), (0xCFF515, 0xCFF4C5),                               # to Mog
        (0xCFF458, 0xCFF408), (0xCFF47C, 0xCFF42C), (0xCFF473, 0xCFF423),                               # small ones
        (0xCFF47F, 0xCFF42F), (0xCFF485, 0xCFF435), (0xCFF48B, 0xCFF43B), (0xCFF491, 0xCFF441),
        (0xCFF5FA, 0xCFF5AA), (0xD8EC93, 0xD8ED1D),                                                     # Cyan, Edgar
        (0xCFF8AB, 0xCFF85B), (0xC28E38, 0xC28E28),                                                     # title, "as"
        (0xC28D0B, 0xC28CFB), (0xCFF772, 0xCFF722), (0xCFF74F, 0xCFF6FF),                               # to the flyer
        (0xC28D3E, 0xC28D2E), (0xC28D91, 0xC28D81))]                                                    # the pair


def build(rom, pack):
    lists = figure_lists(rom)

    # The original adds the middle of the sway in twice.
    swayers = []
    for table in (rom.ver(0xCFF7B5, 0xCFF765), rom.ver(0xCFF7CD, 0xCFF77D), rom.ver(0xCFF7E5, 0xCFF795)):
        for at in range(table, table + 4 * SWAYERS, 4):
            lists.append(0xCF0000 | rom.u16(at)[0])
            middle, down = rom.u8(at + 2, 2)
            swayers.append((middle * 2 & 0xFF, down))
    pack.records('ending_swayers', '%dB' % (2 * SWAYERS),
                 [sum(swayers[n:n + SWAYERS], ()) for n in range(0, len(swayers), SWAYERS)])
    # They begin at bytes of the program itself, by the places of their tasks: every second from the 32nd on.
    pack.numbers('ending_swayer_angles', 'u8', rom.u8(rom.ver(0xC3CB68, 0xC3DAE3) + 32, 2 * SWAYERS)[0::2])

    names = rom.ver(0xC28DE4, 0xC28DD4)
    across = []
    for at in range(names, names + 6 * CAST, 3):
        lists.append(BANK | rom.u16(at)[0])
        across.append(rom.u8(at + 2)[0])
    pack.raw('ending_full_name_across', bytes(across), 2)

    words, lines, cards = credits(rom, len(lists))
    sprite_lists(rom, pack, 'ending_figures_pictures', lists + words)
    pack.records('ending_credit_lines', 'H2B', lines)
    pack.records('ending_credit_cards', '2H', cards)

    legs = rom.s16(rom.ver(0xC3CE6E, 0xC3DDEC), 7 * 4)          # the fourth of each is not used
    pack.records('ending_flyer_legs', '2hH', [legs[at:at + 3] for at in range(0, len(legs), 4)])
    pack.numbers('ending_hop_steps', 's8', rom.s8(rom.ver(0xCFF55E, 0xCFF50E), 16))

    # As their names in ending_figures_tables.h.
    places = [rom.ver(us, jp) for us, jp in (
        (0xC29754, 0xC2974C), (0xC2974C, 0xC29744), (0xC29744, 0xC2973C), (0xC2973C, 0xC29734),
        (0xC297F4, 0xC297EC), (0xC29794, 0xC2978C), (0xC297B4, 0xC297AC), (0xC297D4, 0xC297CC),
        (0xC29834, 0xC2982C), (0xC29814, 0xC2980C), (0xC2957C, 0xC29574), (0xC29774, 0xC2976C))]
    pack.raw('ending_figures_colours', b''.join(rom.bytes(place, 32) for place in places), 32)
