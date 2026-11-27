; Module purpose: Pins the Reference subroutine gate when a direct jump targets its own fallthrough.

OPTION CASEMAP:NONE

PUBLIC reference_jump_to_next_entry

.code

; The LEA exposes the hidden target only as an instruction-derived operand reference.
reference_jump_to_next_entry PROC
    lea rax, reference_jump_to_next_target
    ret
reference_jump_to_next_entry ENDP

; Ghidra's PseudoDisassembler rejects this body because the direct jump target is its fallthrough.
reference_jump_to_next_target PROC
    jmp SHORT reference_jump_to_next_after_jump
reference_jump_to_next_after_jump:
    ret
reference_jump_to_next_target ENDP

END
