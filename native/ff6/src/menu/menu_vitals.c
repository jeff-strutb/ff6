/* menu_vitals.c: a character's level, hit points and magic points in the menus, and the limits they keep to. */
#include "menu/menu_core.h"
#include "menu/menu_items.h"

/*
 * @routine C3:0D92 MenuLimitHitPoints
 * WHAT IT DOES: Keeps hit points to 9999.
 */
u16 MenuLimitHitPoints(u16 points)
{
    enum { MOST = 9999 };

    return points > MOST ? MOST : points;
}

/*
 * @routine C3:0D9F MenuLimitMagicPoints
 * WHAT IT DOES: Keeps magic points to 999.
 */
u16 MenuLimitMagicPoints(u16 points)
{
    enum { MOST = 999 };

    return points > MOST ? MOST : points;
}

/*
 * @routine C3:0D65 MenuAddBoost
 * @routine C3:0D86 MenuBoostNone
 * @routine C3:0D87 MenuBoostEighth
 * @routine C3:0D88 MenuBoostQuarter
 * @routine C3:0D89 MenuBoostHalf
 * WHAT IT DOES: Adds to a limit of hit or magic points the share that equipment gives.
 */
u16 MenuAddBoost(u16 most, MostBonus bonus)
{
    switch (bonus) {
    case MOST_PLAIN:
        break;
    case MOST_AND_QUARTER:
        return (u16)(most + most / 4);
    case MOST_AND_HALF:
        return (u16)(most + most / 2);
    case MOST_AND_EIGHTH:
        return (u16)(most + most / 8);
    }
    return most;
}

/*
 * @routine C3:0D2B MenuHasMagic
 * WHAT IT DOES: Tells if the character on view has a use for magic points: everybody as soon as one esper is owned,
 * before that Gogo and who knows a spell.
 */
bool MenuHasMagic(void)
{
    return menu_has_magic(&game, menu_member);
}

bool menu_has_magic(const Game *in, const Character *who)
{
    enum { GOGO = 12 };

    for (unsigned i = 0; i < sizeof in->espers; i++) {
        if (in->espers[i] != 0) {
            return true;
        }
    }
    if (who->number >= GOGO) {
        return who->number == GOGO;
    }
    for (unsigned spell = 0; spell < SPELLS; spell++) {
        if (in->spells[who->number][spell] == SPELL_LEARNT) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C3:0C6C MenuVitals
 * @routine C3:0D21 MenuVitalsNumber
 * WHAT IT DOES: Writes a character's level, hit points and most hit points, and, if he has any use for them, magic
 * points and most magic points; if not, blanks in their place.
 */
void MenuVitals(const VitalsPlaces *places, u8 colour)
{
    enum { DIGITS = 4 };
    static const u8 blanks[] = {
        LETTER_EMPTY, LETTER_EMPTY, LETTER_EMPTY, LETTER_EMPTY, LETTER_EMPTY, LETTER_EMPTY,
        LETTER_EMPTY, LETTER_EMPTY, LETTER_EMPTY, LETTER_EMPTY, LETTER_EMPTY, LETTER_EMPTY, 0
    };
    MenuPlace label = places->mp;

    MenuNumber(places->level, menu_member->level, 2, colour);
    MenuNumber(places->hp_most, MenuLimitHitPoints(MenuAddBoost(menu_member->hp_most, menu_member->hp_bonus)), DIGITS,
               colour);
    MenuCapHitPoints(menu_member);
    MenuNumber(places->hp, menu_member->hp, DIGITS, colour);
    if (!MenuHasMagic()) {
        label.x -= 3;                   /* the word in front of them goes too */
        MenuText(label, blanks, colour);
        return;
    }
    MenuNumber(places->mp_most, MenuLimitMagicPoints(MenuAddBoost(menu_member->mp_most, menu_member->mp_bonus)), DIGITS,
               colour);
    MenuCapMagicPoints(menu_member);
    MenuNumber(places->mp, menu_member->mp, DIGITS, colour);
}
