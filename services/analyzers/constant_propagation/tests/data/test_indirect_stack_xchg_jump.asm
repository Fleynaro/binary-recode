; Reproduces the GTA5 indirect tail-jump value flow through XCHG and RSP restoration.
; The block remains unowned while Constant Propagation analyzes the computed destination.

OPTION CASEMAP:NONE

PUBLIC fixture_entry
PUBLIC orphan_stack_jump
PUBLIC computed_jump_site
PUBLIC computed_target

.code
fixture_entry PROC
    ret
fixture_entry ENDP

; This mirrors GTA5: preserve RBP at [RSP], exchange the slot with the LEA target,
; advance RSP, then load the target through [RSP-8].
orphan_stack_jump LABEL BYTE
    mov qword ptr [rsp], rbp
    lea rbp, computed_target
    xchg qword ptr [rsp], rbp
    lea rsp, [rsp + 8]
computed_jump_site LABEL BYTE
    jmp qword ptr [rsp - 8]

computed_target PROC
    ret
computed_target ENDP

END
