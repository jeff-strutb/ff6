# The bag, the skills and magic in the menu: what has no native form of its own

Merged into another routine:

- C3:50F5 MenuAttackRecord: an index into `attack_records`
- C3:8321 MenuItemRecordOffset: an index into `item_records`
- C3:50EC MenuListEntry: an index into `menu_list_entries`
- C3:4EDD MenuMemberRecord: `menu_party[menu_chosen_number].character`
- C3:4FB5 MenuSpellNames, C3:5266 MenuLoreNames, C3:5328 MenuSwordTechNames, C3:5409 MenuMonsterNames, C3:54FA
  MenuEsperNames, C3:57C1 MenuDanceNames: each told where a table of names is and how wide; the names are arrays by
  number
- C3:8308 MenuItemDescriptionTables: `item_texts`, given to MenuExplain
- C3:5B3D MenuEsperMapPlace, C3:809F MenuMapPlace: MENU_PLACE, with the layer, column and row

Empty routines:

- C3:2089 MenuMemberSwitchEnd, C3:597C MenuEsperPageNothing, C3:81C6 MenuListCursorStays, C3:8ABF MenuItemUseNothing:
  a bare return that others jumped to

Nothing reaches it:

- C3:8052 MenuItemColourAtHand
- C3:8BF8 MenuItemWouldHelpAnyone

Tables with no native form: the jump tables of the bag's three choices, of the skills' pages, of a sliding list and of
the description's task. They are a `switch` or an array of functions.

Small effects of the machine that are left out:

- A description was copied letter by letter to a buffer and written from there. Here the text itself is pointed to.
- The US list of rare items cleared the last byte of their flags. Here only the flags of the version's own rare items
  are looked at, 20, Japanese 30.
- An esper's line without a spell or a bonus had an empty description. Here it is one blank letter, as everywhere else;
  neither shows anything.
- On the screens for using an item and for casting, the name was written a second time to no effect.
- After an item's details, the mark beside the bag's list went on with the step and beginning left in its task's place.
  Here they are given.
- The question whether Dispel would help looked at one more bit of the fourth byte of states, which a character outside
  a battle never has.
- The pictures of the elements were set up in another order, which does not show.

The bugs of the original that are fixed in these files are not listed here but with all others, in
docs/ff6/native/ORIGINAL_BUGS.md.
