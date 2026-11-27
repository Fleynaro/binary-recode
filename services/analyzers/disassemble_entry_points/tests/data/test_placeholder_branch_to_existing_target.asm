; Two placeholder roots branch to one target. The second queue must skip the target because it is an existing block
; start in Ghidra's Listing; this contrasts with the same-phase fall-through fixture, where an existing instruction
; is parsed again as a continuation inside a new block.
option casemap:none

.code

PUBLIC fixture_entry
PUBLIC fixture_branch_seed
PUBLIC fixture_fallthrough_seed

fixture_entry PROC
    ret
fixture_entry ENDP

fixture_branch_seed PROC
    jmp shared_target
fixture_branch_seed ENDP

fixture_fallthrough_seed PROC
    jmp shared_target
fixture_fallthrough_seed ENDP

shared_target:
    ret

END
