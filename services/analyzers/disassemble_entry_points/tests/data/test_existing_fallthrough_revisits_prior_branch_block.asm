; A later branch block falls through into an instruction decoded by an earlier block in the same flow walk.
option casemap:none

.code

PUBLIC fixture_entry

fixture_entry PROC
    jmp shared_target

back_edge:
    inc rax

shared_target:
    test rcx, rcx
    jz back_edge
    ret
fixture_entry ENDP

END
