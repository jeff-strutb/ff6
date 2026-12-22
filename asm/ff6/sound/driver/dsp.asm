; dsp.asm: writing the DSP's registers.

org !AT_WriteDsp

; @routine SPC:0648 WriteDsp
; WHAT IT DOES: Writes one DSP register.
; HOW: The register's number, then its value.
; WAITS: no.
; Entry: Y the register, A the value. Exit: A, X and Y kept.
WriteDsp:
    mov.b !DSP_ADDRESS,y
    mov.b !DSP_DATA,a
    ret

org !AT_WriteDspDirect

; @routine SPC:0FE8 WriteDspDirect
; WHAT IT DOES: Command $FD: the S-CPU writes a DSP register itself.
; HOW: The first parameter is the register, the second the value. A register the driver
; shadows is overwritten again on the next tick.
; WAITS: no.
; Entry: zParam1, zParam2. Exit: nothing kept.
WriteDspDirect:
    mov.b y,!zParam1
    mov.b a,!zParam2
    jmp WriteDsp
