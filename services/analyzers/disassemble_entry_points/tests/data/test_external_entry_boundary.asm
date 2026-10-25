; Reproduces two adjacent exported entry points where the earlier body's
; fall-through reaches the later entry. Ghidra first selects both entries,
; then creates them as a batch; creating the earlier function carves the later
; entry out when its function is subsequently created.

OPTION CASEMAP:NONE

PUBLIC fixture_entry
PUBLIC preceding_entry
PUBLIC later_entry

.code
fixture_entry PROC
    ret
fixture_entry ENDP

preceding_entry LABEL BYTE
    nop
    nop
    nop

later_entry LABEL BYTE
    ret

END
