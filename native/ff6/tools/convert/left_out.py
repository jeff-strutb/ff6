"""left_out.py: what the native game leaves out of the original's data: the Sprint Shoes.

The party dashes on a map while a button is held (src/field/party_walk_level.c), so the relic for it is nowhere to be
had: not in a shop, a chest or anybody's first gear, and no message speaks of it. Its record stays, as items go by
number, but nothing gives one. The builder's converter does the same (builder/src/core/convert/parts.h).
"""
SPRINT_SHOES = 0xE6
NOTHING = 0xFF
FIRST_RELICS = (19, 20)         # their places in the record of how a character begins
SHOES_MONEY = 15                # hundreds: their price, which their chest has in their place

NEW_LINE, NEW_PAGE = 0x01, 0x13
DOUBLES_MY_SPEED = 184          # its second page says so of the shoes
RELICS_EXPLAINED = 1746         # the first line of its second page does


def goods(items):
    """A shop's goods without them; the others move up."""
    left = [item for item in items if item != SPRINT_SHOES]
    return left + [NOTHING] * (len(items) - len(left))


def first_gear(start):
    """What a character begins with (the record of 22 bytes) without them."""
    return [NOTHING if at in FIRST_RELICS and value == SPRINT_SHOES else value for at, value in enumerate(start)]


def message(number, text):
    """A message (with its codes and the zero that ends it) without what it says of them."""
    if number not in (DOUBLES_MY_SPEED, RELICS_EXPLAINED):
        return text
    page = text.index(NEW_PAGE)
    if number == DOUBLES_MY_SPEED:
        return text[:page] + b'\0'
    return text[:page + 1] + text[text.index(NEW_LINE, page) + 1:]
