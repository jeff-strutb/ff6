; The doors at the head of the world program's bank, for far calls from the other programs.

; @routine EE:0000 WorldDoorRun
; WHAT IT DOES: Door to the world map: runs it until the party goes into a place or an event
; takes over.
; HOW: A jump, so that the caller's address does not depend on what follows.
; WAITS: as the world map does.
; Entry: nothing. Exit: nothing.
    %at($EE0000, $EE0000)
WorldDoorRun:
    jmp.w WorldEnter

; @routine EE:0003 WorldDoorGroundStraight
; WHAT IT DOES: Door to the working out of the tilted ground's tables for a map that is not turned.
; HOW: A jump.
; WAITS: no.
; Entry: the view at $87 to $90. Exit: nothing.
    %at($EE0003, $EE0003)
WorldDoorGroundStraight:
    jmp.w WorldFarGroundScale

; @routine EE:0006 WorldDoorGroundTurned
; WHAT IT DOES: Door to the working out of the tilted ground's tables for a map turned to a
; heading. Nothing found calls it.
; HOW: A jump.
; WAITS: no.
; Entry: the view at $87 to $90, the heading at $73. Exit: nothing.
    %at($EE0006, $EE0006)
WorldDoorGroundTurned:
    jmp.w WorldFarGroundTurned

; @routine EE:0009 WorldDoorLowMemoryAside
; WHAT IT DOES: Door to the copy of the low work RAM from $0520 on to its keeping place at
; $7E:F120.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE0009, $EE0009)
WorldDoorLowMemoryAside:
    jmp.w WorldFarKeepFieldState

; @routine EE:000C WorldDoorLowMemoryBack
; WHAT IT DOES: Door to the copy that brings the low work RAM from $0520 on back from $7E:F120.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE000C, $EE000C)
WorldDoorLowMemoryBack:
    jmp.w WorldFarFieldStateBack

; @routine EE:000F WorldDoorDiscWidths
; WHAT IT DOES: Door to the working out of a disc's half width on each line. Nothing found
; calls it.
; HOW: A jump.
; WAITS: no.
; Entry: the radius at $58, in 1/256 dots. Exit: nothing; the widths are at $BC62.
    %at($EE000F, $EE000F)
WorldDoorDiscWidths:
    jmp.w WorldFarNumberTable

; @routine EE:0012 WorldDoorTunnelRide
; WHAT IT DOES: Door to the ride through the tunnel, which event command $AE asks for.
; HOW: A jump.
; WAITS: as the ride does.
; Entry: nothing. Exit: nothing.
    %at($EE0012, $EE0012)
WorldDoorTunnelRide:
    jmp.w WorldTunnelRideSetUp

; @routine EE:0015 WorldDoorFarFlight
; WHAT IT DOES: Door to the flight seen from afar, which event command $BF asks for.
; HOW: A jump.
; WAITS: as the scene does.
; Entry: nothing. Exit: nothing.
    %at($EE0015, $EE0015)
WorldDoorFarFlight:
    jmp.w WorldSceneSecondSetUp
