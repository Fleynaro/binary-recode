; Module purpose: Isolates the Reference analyzer's Found Code bookmark for an instruction operand that points to
; valid, otherwise unowned code. The entry returns before the target, so entry-point disassembly cannot reach it.

OPTION CASEMAP:NONE

PUBLIC reference_found_code_entry

.code

; Provides the only seeded function and exposes a direct LEA address reference to the hidden code target.
reference_found_code_entry PROC
    lea rax, reference_found_code_target
    ret
reference_found_code_entry ENDP

; Supplies a minimal valid subroutine that can be discovered only from the entry's LEA operand.
reference_found_code_target PROC
    jmp short reference_found_code_cmov
    nop
reference_found_code_cmov:
    cmovl rbx, rax
    ret
reference_found_code_target ENDP

END
