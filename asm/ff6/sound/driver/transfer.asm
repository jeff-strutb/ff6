; transfer.asm: taking songs, samples and tables from the S-CPU while the
; driver runs.
;
; The S-CPU sends blocks. A block opens with a kind in port 1 and an address
; in ports 2 and 3, and each step after it brings one to three bytes. Port 0
; counts the steps, never 0, and the driver answers each with the same count. $F0
; in port 0 ends a block; $F0 in port 1 then ends the transfer.

org !AT_ReceiveTransfer

; @routine SPC:0E38 ReceiveTransfer
; WHAT IT DOES: Command $FE, and part of starting a song: takes blocks of data from the
; S-CPU into memory.
; HOW: Waits until port 0 holds a count, read twice the same. Port 1 is the block's
; kind, answered in port 1: $F0 ends the transfer, else its low three bits pick from
; TransferModes: 1 to 3 for that many bytes a step, 7 for moves within memory, the rest
; skip. An address below $1A00 or from $F500 up is skipped too, to protect the driver
; and the per-track words. The kind's routine is entered by RET once the S-CPU has
; moved on, and jumps back to the next block at $0E40.
; WAITS: for the S-CPU, at every step.
; Entry: nothing. Exit: nothing kept; the ports cleared.
ReceiveTransfer:
    mov.b x,!PORT0
    beq ReceiveTransfer
    cmp.b x,!PORT0
    bne ReceiveTransfer
.next_block:
    mov.b a,!PORT1
    cmp a,#$F0
    beq .end_of_transfer
    mov.b !PORT1,a
    and a,#$07
    asl a
    push a
    movw ya,!PORT2
    movw !zPointer,ya
    pop a
    cmp y,#$1A
    bcc .out_of_bounds
    cmp y,#$F5
    bcc .kind_known
.out_of_bounds:
    mov a,#$00
.kind_known:
    mov.b !PORT0,x
    mov y,a
    mov.w a,TransferModes+1+y
    push a
    mov.w a,TransferModes+y
    push a
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
    ; to the kind's routine
.read_again:
    mov.b x,!PORT0
    cmp.b x,!PORT0
    bne .read_again
    ret
.end_of_transfer:
    mov.b !PORT0,x
    jmp ClearPorts

; @routine SPC:0E76 ReceiveTriples
; WHAT IT DOES: Takes a block of three bytes a step: samples.
; HOW: Ports 1 to 3 go to zPointer on; the answer goes out after the first is safe,
; since the S-CPU writes port 1 last. Reaching page $F5 skips the rest.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step; zPointer the address. Exit: to the next block
; at $0E40, X the last count.
ReceiveTriples:
    mov y,#$00
    mov.b a,!PORT1
    mov (!zPointer)+y,a
    mov.b !PORT0,x
    inc y
    mov.b a,!PORT2
    mov (!zPointer)+y,a
    inc y
    mov.b a,!PORT3
    mov (!zPointer)+y,a
    clrc
    adc !zPointer,#$03
    adc !zPointer+1,#$00
    cmp !zPointer+1,#$F5
    beq SkipTransfer
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
.read_again:
    mov.b x,!PORT0
    cmp.b x,!PORT0
    bne .read_again
    mov a,#$FF
    mov y,#$F0
    cmp.b y,!PORT0
    beq .end_of_block
    cmpw ya,!PORT0
    bne ReceiveTriples
    mov.b !zParam1,y
    jmp SetDriverMode
.end_of_block:
    jmp ReceiveTransfer_next_block

; @routine SPC:0EB2 ReceiveWords
; WHAT IT DOES: Takes a block of two bytes a step: sequences and tables.
; HOW: As ReceiveTriples, from ports 2 and 3.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step; zPointer the address. Exit: to the next block
; at $0E40, X the last count.
ReceiveWords:
    mov y,#$00
    mov.b a,!PORT2
    mov (!zPointer)+y,a
    mov.b !PORT0,x
    inc y
    mov.b a,!PORT3
    mov (!zPointer)+y,a
    incw !zPointer
    incw !zPointer
    cmp !zPointer+1,#$F5
    beq SkipTransfer
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
.read_again:
    mov.b x,!PORT0
    cmp.b x,!PORT0
    bne .read_again
    mov a,#$FF
    mov y,#$F0
    cmp.b y,!PORT0
    beq .end_of_block
    cmpw ya,!PORT0
    bne ReceiveWords
    mov.b !zParam1,y
    jmp SetDriverMode
.end_of_block:
    jmp ReceiveTransfer_next_block

; @routine SPC:0EE6 ReceiveBytes
; WHAT IT DOES: Takes a block of one byte a step.
; HOW: As ReceiveWords, from port 3, but the answer goes out before the port is read,
; so the S-CPU may already have changed it.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step; zPointer the address. Exit: to the next block
; at $0E40, X the last count.
ReceiveBytes:
    mov y,#$00
    mov.b !PORT0,x
    mov.b a,!PORT3
    mov (!zPointer)+y,a
    incw !zPointer
    cmp !zPointer+1,#$F5
    beq SkipTransfer
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
.read_again:
    mov.b x,!PORT0
    cmp.b x,!PORT0
    bne .read_again
    mov a,#$FF
    mov y,#$F0
    cmp.b y,!PORT0
    beq .end_of_block
    cmpw ya,!PORT0
    bne ReceiveBytes
    mov.b !zParam1,y
    jmp SetDriverMode
.end_of_block:
    jmp ReceiveTransfer_next_block

; @routine SPC:0F13 SkipTransfer
; WHAT IT DOES: Lets a block pass that must not be stored.
; HOW: Follows the counts to the block's end. It does not answer them, so an S-CPU that
; waits for its answer waits for ever.
; WAITS: for the S-CPU, at every step.
; Entry: X the last count. Exit: to the next block at $0E40, X the count then.
SkipTransfer:
    cmp.b x,!PORT0
    beq SkipTransfer
.read_again:
    mov.b x,!PORT0
    cmp.b x,!PORT0
    bne .read_again
    mov a,#$FF
    mov y,#$F0
    cmp.b y,!PORT0
    beq .end_of_block
    cmpw ya,!PORT0
    bne SkipTransfer
    mov.b !zParam1,y
    jmp SetDriverMode
.end_of_block:
    jmp ReceiveTransfer_next_block

; @routine SPC:0F31 MoveBlocks
; WHAT IT DOES: Moves blocks within the memory, to close the gaps between samples a new
; song does not need.
; HOW: Three steps a move: the address to move from (the block's own), the one to move
; to, and the length, each in ports 2 and 3. A forward copy; length 0 would copy all 64
; KB. The next move's first step follows, or the block's end.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step; zPointer the address to move from. Exit: to the
; next block at $0E40, X the last count.
MoveBlocks:
    movw ya,!PORT2
    movw !zPointer2,ya
    mov.b !PORT0,x
    call NextTransferWord
    movw ya,!PORT2
    movw !zTemp,ya
    mov.b !PORT0,x
    mov y,#$00
.next_byte:
    mov a,(!zPointer)+y
    mov (!zPointer2)+y,a
    inc y
    bne .same_page
    inc.b !zPointer+1
    inc.b !zPointer2+1
.same_page:
    decw !zTemp
    bne .next_byte
    call NextTransferWord
    bcs .end_of_block
    movw ya,!PORT2
    movw !zPointer,ya
    mov.b !PORT0,x
    call NextTransferWord
    bra MoveBlocks
.end_of_block:
    jmp ReceiveTransfer_next_block

; @routine SPC:0F64 NextTransferWord
; WHAT IT DOES: Waits for the next step of a move.
; HOW: The count changed and read twice the same. The carry is set for the block's end;
; for a step it is cleared by a CLRC that hides in the operand of a MOV.
; WAITS: for the S-CPU.
; Entry: X the last count. Exit: X the count now, C set at the block's end.
NextTransferWord:
    mov a,#$FF
    mov y,#$F0
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
.read_again:
    mov.b x,!PORT0
    cmp.b x,!PORT0
    bne .read_again
    cmp.b y,!PORT0
    beq .end_of_block
    cmpw ya,!PORT0
    bne .step
    mov.b !zParam1,y
    jmp SetDriverMode
.end_of_block:
    setc
    db !MOV_Y_IMMEDIATE
    ; (hidden in the operand above)
.step:
    clrc
    ret
