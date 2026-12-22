; The work RAM that the ending's ground tables overwrite: kept before them, put back after.

; @routine D4:CF3B EndingMemoryKeep
; WHAT IT DOES: Keeps the work RAM from $0600 to $0B4B while the ending uses it for the ground's tables.
; HOW: Copies it byte by byte to $7F:4000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D4CF3B, $D4CF3B)
EndingMemoryKeep:
    ldx.b zero_word
.L1:
    lda.w ending_ground_cosine_first,x
    sta.l ending_memory_kept,x
    inx
    cpx.w #$054C
    bne .L1
    rtl

; @routine D4:CF4B EndingMemoryPutBack
; WHAT IT DOES: Puts the work RAM from $0600 to $0B4B back once the ending is over.
; HOW: Copies it byte by byte from $7F:4000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D4CF4B, $D4CF4B)
EndingMemoryPutBack:
    ldx.b zero_word
.L1:
    lda.l ending_memory_kept,x
    sta.w ending_ground_cosine_first,x
    inx
    cpx.w #$054C
    bne .L1
    rtl
