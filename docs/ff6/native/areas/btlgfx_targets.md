# Choosing targets, hands and texts of the battle: what has no native form of its own

Every other routine of the seventeen record files is named in the native file of the same name, by itself or in the header
of the routine it is merged into.

The texts of the windows are drawn by plain calls (window_text.c). There are no text codes to read, so these are gone:

- C1:4E57 BattleGfxLoadText: copied a text's codes, its place and its width
- C1:66AE BattleGfxDrawWindowText: went through the codes
- C1:66E9 BattleGfxNextTextByte: `text++`
- C1:66FF BattleGfxDoTextCode: the jump by a code's number
- C1:6744 BattleGfxTextCodeNothing: the codes that do nothing
- C1:6745 BattleGfxTextNewLine: each line has a pen of its own
- C1:6799 BattleGfxTextSetAttributes: `pen.palette`
- C2:BB11 BattleGfxTextSpecialName: the caller names the list itself, BattleGfxTextSummonName or BattleGfxTextSwordtechName

No text in the cartridge has a code that leads to these:

- C1:675C BattleGfxTextTwoDigits
- C1:6A08 BattleGfxTextStateName, in the Japanese version an item's name. The states' names are drawn by
  BattleGfxDrawConditions
- C1:6A7F BattleGfxTextItemName
- C1:6843 BattleGfxTextMemberGaugeB: a third gauge that is never drawn. Its values ($61A6) are gone with it
- C1:6078 BattleGfxMessageDim: dimmed letters in a message

Merged in a way that the names alone do not tell:

- C1:6A35 BattleGfxTextItemKind is, in the Japanese version, the name of a spell or an esper: BattleGfxTextAttackName. In the
  US version it is the word for an item's kind, which no text has
- C1:B514 BattleGfxResetHands put the hands' tiles and colours into memory. They never change, so BattleGfxDrawHands has them

What is not the same as in the original:

- Hit points, magic points and their most are read where the battle's rules put them (member_panels), not from a copy that the
  display took in the frame before.
- The picker by chance gives the battle's rules a battler's number and not two sets of bits.
- Letters of a message that would go beyond the 256 dots of its line are cut off. The original drew them over other memory. No
  text is so long.
- An enemy's place left of the screen or above it counts as it is when the nearest enemy is looked for, not as one far to the
  right. Such an enemy cannot be seen, so he cannot be chosen either.
- A count of the first targets set ($7B6B) that nobody reads is left out.

The bugs of the original that are fixed here are in docs/ff6/native/ORIGINAL_BUGS.md.
