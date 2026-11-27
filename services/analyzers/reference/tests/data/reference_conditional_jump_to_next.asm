; Module purpose: Pins the Reference subroutine gate when a conditional branch target equals its fall-through.

OPTION CASEMAP:NONE

PUBLIC reference_conditional_jump_to_next_entry

.code

; The LEA exposes the hidden target only as an instruction-derived operand reference.
reference_conditional_jump_to_next_entry PROC
    lea rax, reference_conditional_jump_to_next_target
    ret
reference_conditional_jump_to_next_entry ENDP

; Ghidra's PseudoDisassembler rejects a conditional branch whose destination is its fall-through.
reference_conditional_jump_to_next_target PROC
    test eax, eax
    jz SHORT reference_conditional_jump_to_next_after_branch
reference_conditional_jump_to_next_after_branch:
    ret
reference_conditional_jump_to_next_target ENDP

END
