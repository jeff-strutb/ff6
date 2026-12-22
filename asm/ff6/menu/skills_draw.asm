; Drawing the skills screen: windows, the kinds of skills, the member's data, the scrolling.

; @routine C3:4C80 MenuSkillsDraw
; WHAT IT DOES: Draws the whole skills screen: windows, the member with his face, and the names
; of the seven kinds of skills, those he has in white and the others pale.
; HOW: Nine window descriptions, then the names with the attributes that MenuSkillsMark leaves
; at $79. Layers 2 and 1 are sent before the names are written, layer 3 after.
; WAITS: no.
; Entry: the member at $28. Exit: nothing.
    %at($C34C80, $C3533D)
MenuSkillsDraw:
    stz.b menu_screen_value_2
    jsr.w MenuAskAlsoReset
    lda.b #$01
    sta.w BG1SC
    jsr.w MenuClearLayer2
    jsr.w MenuClearLayer2Second
    ldy.w #ver($4DA4,$546A)
    jsr.w MenuWindowHere
    ldy.w #ver($4DA0,$5466)
    jsr.w MenuWindowHere
    ldy.w #ver($4DA8,$546E)
    jsr.w MenuWindowHere
    ldy.w #ver($4D9C,$5462)
    jsr.w MenuWindowHere
    ldy.w #ver($4D98,$545E)
    jsr.w MenuWindowHere
    ldy.w #ver($4DB0,$5476)
    jsr.w MenuWindowHere
    ldy.w #ver($4DAC,$5472)
    jsr.w MenuWindowHere
    ldy.w #ver($4DB8,$547E)
    jsr.w MenuWindowHere
    ldy.w #ver($4DB4,$547A)
if !JP
    jsr.w MenuWindowHere
else
    jsr.w MenuWindowHere
endif
if !JP
    jsr.w MenuSendLayer2
else
    jsr.w MenuSendLayer2
endif
if !JP
    jsr.w MenuSkillsDrawMember
else
    jsr.w MenuSkillsDrawMember
endif
if !JP
    jsr.w MenuSendLayer1
else
    jsr.w MenuSendLayer1
endif
if !JP
    jsr.w MenuClearLayer3
else
    jsr.w MenuClearLayer3
endif
if !JP
    jsr.w MenuClearLayer3Second
else
    jsr.w MenuClearLayer3Second
endif
if !JP
    jsr.w MenuClearLayer3Third
else
    jsr.w MenuClearLayer3Third
endif
if !JP
    jsr.w MenuSkillDescriptionTiles
else
    jsr.w MenuSkillDescriptionTiles
endif
if !JP
    jsr.w MenuSmallSwordTechNames
endif
    jsr.w MenuSkillsMark
    lda.b skill_kind_attributes
    sta.b menu_text_attribute
    ldy.w #ver($5C48,$62A0)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    lda.b skill_kind_attributes+1
    sta.b menu_text_attribute
    ldy.w #ver($5C51,$62A8)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    lda.b skill_kind_attributes+2
    sta.b menu_text_attribute
    ldy.w #ver($5C59,$62AE)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    lda.b skill_kind_attributes+3
    sta.b menu_text_attribute
    ldy.w #ver($5C63,$62B7)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    lda.b skill_kind_attributes+4
    sta.b menu_text_attribute
    ldy.w #ver($5C6B,$62C0)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    lda.b skill_kind_attributes+5
    sta.b menu_text_attribute
    ldy.w #ver($5C72,$62C9)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    lda.b skill_kind_attributes+6
    sta.b menu_text_attribute
    ldy.w #ver($5C79,$62D0)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jmp.w MenuSendLayer3

; @routine C3:4D27 MenuSkillsDrawMember
; WHAT IT DOES: Clears the two maps of layer 1 that the skills screen uses and draws the member.
; HOW: Three labels from a list of texts, then the member's data.
; WAITS: no.
; Entry: the member at $28. Exit: nothing.
    %at($C34D27, $C353E7)
MenuSkillsDrawMember:
    jsr.w MenuClearLayer1
    jsr.w MenuClearLayer1Second
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #ver($5C81,$62D6)
    ldy.w #$0006
    jsr.w MenuTextList
    jmp.w MenuSkillsMemberData

; @routine C3:4D3D MenuSkillsMark
; WHAT IT DOES: Finds out which of the seven kinds of skills a member can use.
; HOW: Every attribute at $79 is set pale; each of his four battle commands is then looked for in
; a list of seven commands, and what is found becomes white. Magic stands twice at the head of
; the list, for Espers and Magic. For character 12 the Espers go pale again.
; WAITS: no.
; Entry: the member at $28. Exit: carry clear for characters below 12.
    %at($C34D3D, $C353FD)
MenuSkillsMark:
    lda.b #$24
    ldx.b zero_word
.L1:
    sta.b skill_kind_attributes,x
    inx
    cpx.w #$0007
    bne .L1
    jsr.w MenuMemberRecord
    phy
    ldx.w #$0004
.L2:
    phx
    ldx.b zero_word
.L3:
    lda.w menu_send_first_from,y
    cmp.l skill_kind_commands,x
    bne .L4
    lda.b #$20
    sta.b skill_kind_attributes,x
.L4:
    inx
    cpx.w #$0007
    bne .L3
    iny
    plx
    dex
    bne .L2
    ply
    lda.w zero_word,y
    cmp.b #$0C
    bne .L5
    lda.b #$24
    sta.b skill_kind_attributes
.L5:
    rts

; @routine C3:4D7F MenuMagicDraw
; WHAT IT DOES: Draws the spell list with its heading.
; HOW: The heading's place gets "MP" and blanks; the Japanese version has two texts there. The
; vertical blank then sends the second map of layer 3.
; WAITS: for the part of a line outside the picture.
; Entry: the member at $28. Exit: nothing.
    %at($C34D7F, $C3543F)
MenuMagicDraw:
    jsr.w MenuClearLayer1
    jsr.w MenuMagicList
    jsr.w MenuMagicLines
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($5C87,$62DC)
    jsr.w MenuTextHere
if !JP
    ldy.w #$62E5
    jsr.w MenuTextHere
endif
    jsr.w MenuStatusPortraitStart
    jmp.w MenuAskLayer3Second

; @routine C3:4DBC MenuSkillsLineTables
; WHAT IT DOES: Sets up the three per-line transfers of the skills screen: one that moves layer 3
; down, one that moves layer 1 sideways and one that scrolls the list on layer 1.
; HOW: Channel 5 sends the ROM table C3:4E26 to $2112, channel 6 the table copied to $7E:9A09 to
; $210D, channel 7 the one that MenuListScrollTable builds at $7E:9849 to $210E. Bits in $43 have
; the vertical blank turn them on.
; WAITS: no.
; Entry: the list's first row at $49. Exit: nothing.
    %at($C34DBC, $C35482)
MenuSkillsLineTables:
    lda.b #$02
    sta.w DMAP5
    lda.b #$12
    sta.w BBAD5
    ldy.w #ver($4E26,$54EC)
    sty.w A1T5L
    lda.b #$C3
    sta.w A1B5
    lda.b #$C3
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    jsr.w MenuListScrollTable
    ldx.b zero_word
.L1:
    lda.l menu_sideways_table_rom,x
    sta.l menu_layer_line_table,x
    inx
    cpx.w #$000D
    bne .L1
    lda.b #$02
    sta.w DMAP6
    lda.b #$0D
    sta.w BBAD6
    ldy.w #$9A09
    sty.w A1T6L
    lda.b #$7E
    sta.w A1B6
    lda.b #$7E
    sta.w DASB6
    lda.b #$02
    sta.w DMAP7
    lda.b #$0E
    sta.w BBAD7
    ldy.w #$9849
    sty.w A1T7L
    lda.b #$7E
    sta.w A1B7
    lda.b #$7E
    sta.w DASB7
    lda.b #$C0
    tsb.b menu_table_channels
    rts

; @routine C3:4E2D MenuListScrollTable
; WHAT IT DOES: Builds the per-line table that scrolls a skill list to its first row.
; HOW: Copies the table C3:4E7F to $7E:9849. Its middle entries, a count of lines and a word
; each, get 16 lines added for every row at $49; the head and the end are copied as they are.
; WAITS: no.
; Entry: the first row at $49. Exit: carry set.
    %at($C34E2D, $C354F3)
MenuListScrollTable:
    ldx.b zero_word
.L1:
    lda.l menu_list_scroll_table_rom,x
    sta.l menu_list_scroll_table,x
    inx
    cpx.w #$0012
    bne .L1
.L2:
    lda.l menu_list_scroll_table_rom,x
    sta.l menu_list_scroll_table,x
    inx
    tdc
    lda.b menu_list_map_row
    asl a
    asl a
    asl a
    asl a
    and.b #$FF
    rep #$20
    clc
    adc.l menu_list_scroll_table_rom,x
    sta.l menu_list_scroll_table,x
    sep #$20
    inx
    inx
    cpx.w #ver($005A,$0063)
    bne .L2
.L3:
    lda.l menu_list_scroll_table_rom,x
    sta.l menu_list_scroll_table,x
    inx
    cpx.w #ver($005E,$0067)
    bne .L3
    rts

; @routine C3:4EDD MenuMemberRecord
; WHAT IT DOES: Gives the address of the record of the member on view.
; HOW: The list of four addresses at $6D.
; WAITS: no.
; Entry: the member at $28. Exit: Y is the address.
    %at($C34EDD, $C355AC)
MenuMemberRecord:
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    ldy.b menu_member_records,x
    rts

; @routine C3:4EE5 MenuSkillsMemberData
; WHAT IT DOES: Draws the member's states, two strokes, his level, hit and magic points and the
; esper he wears.
; HOW: The record's address goes to $67, where the drawing routines take it.
; WAITS: no.
; Entry: the member at $28. Exit: nothing.
    %at($C34EE5, $C355B4)
MenuSkillsMemberData:
    jsr.w MenuMemberRecord
    sty.b menu_member_record
    jmp.w .L1
.L1:
    ldy.w #ver($42DD,$42DB)
    ldx.w #ver($4F50,$4748)
    jsr.w MenuAilmentsDraw
    ldy.w #ver($5CD1,$6333)
    jsr.w MenuTextHere
    ldy.w #ver($5CD5,$6337)
    jsr.w MenuTextHere
    ldx.w #ver($4F12,$55E1)
    jsr.w MenuVitals

; @routine C3:4F08 MenuSkillsMemberEsper
; WHAT IT DOES: Writes the name of the esper the member wears.
; HOW: Attribute and place, then the common routine.
; WAITS: no.
; Entry: the record's address at $67. Exit: carry as the text leaves it.
    %at($C34F08, $C355D7)
MenuSkillsMemberEsper:
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($421D,$41DB)
    jmp.w MenuEsperNameDraw
